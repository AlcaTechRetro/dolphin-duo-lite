// Copyright 2015 Dolphin Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#include "Core/PowerPC/JitArm64/Jit.h"

#include <optional>

#include "Common/Arm64Emitter.h"
#include "Common/BitSet.h"
#include "Common/CommonTypes.h"
#include "Common/StringUtil.h"

#include "Core/Core.h"
#include "Core/CoreTiming.h"
#include "Core/PowerPC/Gekko.h"
#include "Core/PowerPC/JitArm64/JitArm64_RegCache.h"
#include "Core/PowerPC/JitArm64/Jit_Util.h"
#include "Core/PowerPC/MMU.h"
#include "Core/PowerPC/PPCTables.h"
#include "Core/PowerPC/PowerPC.h"

using namespace Arm64Gen;

// Whether a quantized access can be done with the fixed-point conversion instructions. They divide
// (loads) or multiply (stores) by a power of two between 2^0 and 2^32, with the same result as the
// multiplication in the asm routines. The scale is a signed 6-bit value, so 32 and up is negative.
static bool CanInlineQuantized(EQuantizeType type, u32 scale)
{
  return type >= EQuantizeType::QUANTIZE_U8 && type <= EQuantizeType::QUANTIZE_S16 && scale < 32;
}

static bool IsQuantizedTypeSigned(EQuantizeType type)
{
  return type == EQuantizeType::QUANTIZE_S8 || type == EQuantizeType::QUANTIZE_S16;
}

static bool IsQuantizedType8Bit(EQuantizeType type)
{
  return type == EQuantizeType::QUANTIZE_U8 || type == EQuantizeType::QUANTIZE_S8;
}

void JitArm64::psq_lXX(UGeckoInstruction inst)
{
  INSTRUCTION_START
  JITDISABLE(bJITLoadStorePairedOff);

  // X30 is LR
  // X0 is a temporary
  // X1 is the address
  // X2 is the scale
  // Q0 is the return register
  // Q1 is a temporary
  const s32 offset = inst.SIMM_12;
  const bool indexed = inst.OPCD == 4;
  const bool update = inst.OPCD == 57 || (inst.OPCD == 4 && !!(inst.SUBOP6 & 32));
  const int i = indexed ? inst.Ix : inst.I;
  const int w = indexed ? inst.Wx : inst.W;

  // The type and scale are only known here if the value of the GQR is.
  const bool gqr_is_constant = js.constantGqrValid[i];
  const UGQR gqr(gqr_is_constant ? js.constantGqr[i] : 0);
  const bool is_float = gqr_is_constant && gqr.ld_type == EQuantizeType::QUANTIZE_FLOAT;
  const bool is_inline =
      is_float || (gqr_is_constant && CanInlineQuantized(gqr.ld_type, gqr.ld_scale));

  // If fastmem is enabled, the asm routines assume address translation is on.
  FALLBACK_IF(!is_inline && jo.fastmem && !(m_ppc_state.feature_flags & FEATURE_FLAG_MSR_DR));

  gpr.Lock(ARM64Reg::W1, ARM64Reg::W30);
  fpr.Lock(ARM64Reg::Q0);
  if (!is_inline)
  {
    gpr.Lock(ARM64Reg::W0, ARM64Reg::W2, ARM64Reg::W3);
    fpr.Lock(ARM64Reg::Q1);
  }
  else if (jo.memcheck || !jo.fastmem)
  {
    gpr.Lock(ARM64Reg::W0);
  }

  constexpr ARM64Reg type_reg = ARM64Reg::W0;
  constexpr ARM64Reg addr_reg = ARM64Reg::W1;
  constexpr ARM64Reg scale_reg = ARM64Reg::W2;
  ARM64Reg VS = fpr.RW(inst.RS, RegType::Single, false);

  if (inst.RA || update)  // Always uses the register on update
  {
    if (indexed)
      ADD(addr_reg, gpr.R(inst.RA), gpr.R(inst.RB));
    else
      ADDI2R(addr_reg, gpr.R(inst.RA), offset, addr_reg);
  }
  else
  {
    if (indexed)
      MOV(addr_reg, gpr.R(inst.RB));
    else
      MOVI2R(addr_reg, (u32)offset);
  }

  const bool early_update = !jo.memcheck;
  if (update && early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  if (is_inline)
  {
    BitSet32 gprs_in_use = gpr.GetCallerSavedUsed();
    BitSet32 fprs_in_use = fpr.GetCallerSavedUsed();

    // Wipe the registers we are using as temporaries
    if (!update || early_update)
      gprs_in_use[DecodeReg(ARM64Reg::W1)] = false;
    if (jo.memcheck || !jo.fastmem)
      gprs_in_use[DecodeReg(ARM64Reg::W0)] = false;
    fprs_in_use[DecodeReg(ARM64Reg::Q0)] = false;
    if (!jo.memcheck)
      fprs_in_use[DecodeReg(VS)] = false;

    u32 flags = BackPatchInfo::FLAG_LOAD | BackPatchInfo::FLAG_FLOAT;
    if (is_float)
      flags |= BackPatchInfo::FLAG_SIZE_32;
    else if (IsQuantizedType8Bit(gqr.ld_type))
      flags |= BackPatchInfo::FLAG_SIZE_8;
    else
      flags |= BackPatchInfo::FLAG_SIZE_16;
    if (!w)
      flags |= BackPatchInfo::FLAG_PAIR;

    EmitBackpatchRoutine(flags, MemAccessMode::Auto, VS, EncodeRegTo64(addr_reg), gprs_in_use,
                         fprs_in_use);

    if (!is_float)
    {
      const ARM64Reg VD = EncodeRegToDouble(VS);
      const int scale = static_cast<int>(gqr.ld_scale);

      if (IsQuantizedTypeSigned(gqr.ld_type))
      {
        if (IsQuantizedType8Bit(gqr.ld_type))
          m_float_emit.SXTL(8, VD, VD);
        m_float_emit.SXTL(16, VD, VD);
        if (scale != 0)
          m_float_emit.SCVTF(32, VD, VD, scale);
        else
          m_float_emit.SCVTF(32, VD, VD);
      }
      else
      {
        if (IsQuantizedType8Bit(gqr.ld_type))
          m_float_emit.UXTL(8, VD, VD);
        m_float_emit.UXTL(16, VD, VD);
        if (scale != 0)
          m_float_emit.UCVTF(32, VD, VD, scale);
        else
          m_float_emit.UCVTF(32, VD, VD);
      }
    }
  }
  else
  {
    const u8** const routines = w ? single_load_quantized : paired_load_quantized;

    if (gqr_is_constant)
    {
      FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

      MOVI2R(scale_reg, gqr.ld_scale);
      BL(routines[static_cast<u32>(gqr.ld_type.Value())]);
    }
    else
    {
      LDR(IndexType::Unsigned, scale_reg, PPC_REG, PPCSTATE_OFF_SPR(SPR_GQR0 + i));

      FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

      UBFM(type_reg, scale_reg, 16, 18);   // Type
      UBFM(scale_reg, scale_reg, 24, 29);  // Scale

      MOVP2R(ARM64Reg::X30, routines);
      LDR(EncodeRegTo64(type_reg), ARM64Reg::X30, ArithOption(EncodeRegTo64(type_reg), true));
      BLR(EncodeRegTo64(type_reg));
    }

    if (jo.memcheck)
      WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);

    m_float_emit.ORR(EncodeRegToDouble(VS), ARM64Reg::D0, ARM64Reg::D0);
  }

  if (w)
  {
    m_float_emit.FMOV(ARM64Reg::S0, 0x70);  // 1.0 as a Single
    m_float_emit.INS(32, VS, 1, ARM64Reg::Q0, 0);
  }

  const ARM64Reg VS_again = fpr.RW(inst.RS, RegType::Single, true);
  ASSERT(VS == VS_again);

  if (update && !early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  gpr.Unlock(ARM64Reg::W1, ARM64Reg::W30);
  fpr.Unlock(ARM64Reg::Q0);
  if (!is_inline)
  {
    gpr.Unlock(ARM64Reg::W0, ARM64Reg::W2, ARM64Reg::W3);
    fpr.Unlock(ARM64Reg::Q1);
  }
  else if (jo.memcheck || !jo.fastmem)
  {
    gpr.Unlock(ARM64Reg::W0);
  }
}

void JitArm64::psq_stXX(UGeckoInstruction inst)
{
  INSTRUCTION_START
  JITDISABLE(bJITLoadStorePairedOff);

  // X30 is LR
  // X0 is a temporary
  // X1 is the scale
  // X2 is the address
  // Q0 is the store register

  const s32 offset = inst.SIMM_12;
  const bool indexed = inst.OPCD == 4;
  const bool update = inst.OPCD == 61 || (inst.OPCD == 4 && !!(inst.SUBOP6 & 32));
  const int i = indexed ? inst.Ix : inst.I;
  const int w = indexed ? inst.Wx : inst.W;

  // The type and scale are only known here if the value of the GQR is.
  const bool gqr_is_constant = js.constantGqrValid[i];
  const UGQR gqr(gqr_is_constant ? js.constantGqr[i] : 0);

  const bool early_update = !jo.memcheck;

  std::optional<u32> imm_addr;
  if (!inst.RA && !update)
  {
    if (!indexed)
      imm_addr = static_cast<u32>(offset);
    else if (gpr.IsImm(inst.RB))
      imm_addr = gpr.GetImm(inst.RB);
  }
  else if (gpr.IsImm(inst.RA))
  {
    if (!indexed)
      imm_addr = gpr.GetImm(inst.RA) + offset;
    else if (gpr.IsImm(inst.RB))
      imm_addr = gpr.GetImm(inst.RA) + gpr.GetImm(inst.RB);
  }

  const bool gather_pipe_write = jo.optimizeGatherPipe && imm_addr &&
                                 m_mmu.IsOptimizableGatherPipeWrite(*imm_addr) &&
                                 (!update || early_update);

  // Stores which have been seen writing to the gather pipe are faster through the asm routines, as
  // an inlined store would call the MMU each time. See EmitGatherPipeWriteForRoutine.
  const bool prefer_routine =
      !gather_pipe_write && jo.optimizeGatherPipe && jo.fastmem &&
      (m_ppc_state.feature_flags & FEATURE_FLAG_MSR_DR) &&
      js.fifoWriteAddresses.TestBit(js.compilerPC / sizeof(UGeckoInstruction));

  // Whether to inline the store as a float store.
  const bool is_float =
      gqr_is_constant && gqr.st_type == EQuantizeType::QUANTIZE_FLOAT && !prefer_routine;
  const bool is_inline =
      is_float || (gqr_is_constant && !prefer_routine && !gather_pipe_write &&
                   CanInlineQuantized(gqr.st_type, gqr.st_scale));

  // If fastmem is enabled, the asm routines assume address translation is on.
  FALLBACK_IF(!is_inline && jo.fastmem && !(m_ppc_state.feature_flags & FEATURE_FLAG_MSR_DR));

  fpr.Lock(ARM64Reg::Q0);
  if (!is_float)
    fpr.Lock(ARM64Reg::Q1);

  const bool have_single = fpr.IsSingle(inst.RS);

  Arm64FPRCache::ScopedARM64Reg VS =
      fpr.R(inst.RS, have_single ? RegType::Single : RegType::Register);

  if (is_inline)
  {
    if (!have_single)
    {
      auto single_reg = fpr.GetScopedReg();

      if (w)
        m_float_emit.FCVT(32, 64, EncodeRegToDouble(single_reg), EncodeRegToDouble(VS));
      else
        m_float_emit.FCVTN(32, EncodeRegToDouble(single_reg), EncodeRegToDouble(VS));

      VS = std::move(single_reg);
    }
  }
  else
  {
    if (have_single)
    {
      m_float_emit.ORR(ARM64Reg::D0, VS, VS);
    }
    else
    {
      if (w)
        m_float_emit.FCVT(32, 64, ARM64Reg::D0, VS);
      else
        m_float_emit.FCVTN(32, ARM64Reg::D0, VS);
    }
  }

  gpr.Lock(ARM64Reg::W1, ARM64Reg::W2, ARM64Reg::W30);
  if (!is_inline || !jo.fastmem)
    gpr.Lock(ARM64Reg::W0);
  if (!is_inline && !jo.fastmem)
    gpr.Lock(ARM64Reg::W3);

  constexpr ARM64Reg type_reg = ARM64Reg::W0;
  constexpr ARM64Reg scale_reg = ARM64Reg::W1;
  constexpr ARM64Reg addr_reg = ARM64Reg::W2;

  const bool cache_gather_pipe_ptr = gather_pipe_write && is_float;
  if (!cache_gather_pipe_ptr)
    FlushGatherPipePtr();

  const u32 float_flags = BackPatchInfo::FLAG_STORE | BackPatchInfo::FLAG_FLOAT |
                          BackPatchInfo::FLAG_SIZE_32 | (w ? 0 : BackPatchInfo::FLAG_PAIR);
  const u32 float_size = BackPatchInfo::GetFlagSize(float_flags);

  if (!cache_gather_pipe_ptr || update)
  {
    if (inst.RA || update)
    {
      if (indexed)
        ADD(addr_reg, gpr.R(inst.RA), gpr.R(inst.RB));
      else
        ADDI2R(addr_reg, gpr.R(inst.RA), offset, addr_reg);
    }
    else
    {
      if (indexed)
        MOV(addr_reg, gpr.R(inst.RB));
      else
        MOVI2R(addr_reg, (u32)offset);
    }
  }

  if (update && early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  if (cache_gather_pipe_ptr)
  {
    const ARM64Reg ptr = BeginGatherPipeWrite();
    const ARM64Reg value = ByteswapBeforeStore(this, &m_float_emit, ARM64Reg::D0,
                                               EncodeRegToDouble(VS), float_flags, true);
    m_float_emit.STR(float_size, IndexType::Post, value, ptr, float_size >> 3);
    EndGatherPipeWrite(ptr);

    js.fifoBytesSinceCheck += float_size >> 3;
  }
  else if (is_inline)
  {
    ARM64Reg value = VS;
    u32 flags = float_flags;

    if (!is_float)
    {
      constexpr ARM64Reg VD = ARM64Reg::D1;
      const ARM64Reg VN = EncodeRegToDouble(VS);
      const int scale = static_cast<int>(gqr.st_scale);
      const bool is_8_bit = IsQuantizedType8Bit(gqr.st_type);

      if (IsQuantizedTypeSigned(gqr.st_type))
      {
        if (scale != 0)
          m_float_emit.FCVTZS(32, VD, VN, scale);
        else
          m_float_emit.FCVTZS(32, VD, VN);
        m_float_emit.SQXTN(16, VD, VD);
        if (is_8_bit)
          m_float_emit.SQXTN(8, VD, VD);
      }
      else
      {
        if (scale != 0)
          m_float_emit.FCVTZU(32, VD, VN, scale);
        else
          m_float_emit.FCVTZU(32, VD, VN);
        m_float_emit.UQXTN(16, VD, VD);
        if (is_8_bit)
          m_float_emit.UQXTN(8, VD, VD);
      }

      value = ARM64Reg::Q1;
      flags = BackPatchInfo::FLAG_STORE | BackPatchInfo::FLAG_FLOAT |
              (is_8_bit ? BackPatchInfo::FLAG_SIZE_8 : BackPatchInfo::FLAG_SIZE_16) |
              (w ? 0 : BackPatchInfo::FLAG_PAIR);
    }

    BitSet32 gprs_in_use = gpr.GetCallerSavedUsed();
    BitSet32 fprs_in_use = fpr.GetCallerSavedUsed();

    // Wipe the registers we are using as temporaries
    gprs_in_use[DecodeReg(ARM64Reg::W1)] = false;
    if (!update || early_update)
      gprs_in_use[DecodeReg(ARM64Reg::W2)] = false;
    if (!jo.fastmem)
      gprs_in_use[DecodeReg(ARM64Reg::W0)] = false;
    if (!is_float)
      fprs_in_use[DecodeReg(ARM64Reg::Q1)] = false;

    EmitBackpatchRoutine(flags, MemAccessMode::Auto, value, EncodeRegTo64(addr_reg), gprs_in_use,
                         fprs_in_use);
  }
  else if (gqr_is_constant)
  {
    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

    MOVI2R(scale_reg, gqr.st_scale);
    BL((w ? single_store_quantized :
            paired_store_quantized)[static_cast<u32>(gqr.st_type.Value())]);

    if (jo.memcheck)
      WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);
  }
  else
  {
    LDR(IndexType::Unsigned, scale_reg, PPC_REG, PPCSTATE_OFF_SPR(SPR_GQR0 + i));

    FixupBranch gather_pipe_done;
    if (gather_pipe_write)
    {
      TST(scale_reg, LogicalImm(7, GPRSize::B32));  // Type
      FixupBranch quantized = B(CC_NEQ);

      LDR(IndexType::Unsigned, ARM64Reg::X0, PPC_REG, PPCSTATE_OFF(gather_pipe_ptr));
      m_float_emit.REV32(8, ARM64Reg::D0, ARM64Reg::D0);
      m_float_emit.STR(float_size, IndexType::Post, ARM64Reg::D0, ARM64Reg::X0, float_size >> 3);
      STR(IndexType::Unsigned, ARM64Reg::X0, PPC_REG, PPCSTATE_OFF(gather_pipe_ptr));
      gather_pipe_done = B();

      SetJumpTarget(quantized);

      js.fifoBytesSinceCheck += float_size >> 3;
    }

    FlushPPCStateBeforeSlowAccess(ARM64Reg::W30, ARM64Reg::Q1);

    UBFM(type_reg, scale_reg, 0, 2);    // Type
    UBFM(scale_reg, scale_reg, 8, 13);  // Scale

    MOVP2R(ARM64Reg::X30, w ? single_store_quantized : paired_store_quantized);
    LDR(EncodeRegTo64(type_reg), ARM64Reg::X30, ArithOption(EncodeRegTo64(type_reg), true));
    BLR(EncodeRegTo64(type_reg));

    if (jo.memcheck)
      WriteConditionalExceptionExit(EXCEPTION_DSI, ARM64Reg::W30, ARM64Reg::Q1);

    if (gather_pipe_write)
      SetJumpTarget(gather_pipe_done);
  }

  if (update && !early_update)
  {
    gpr.BindToRegister(inst.RA, false);
    MOV(gpr.R(inst.RA), addr_reg);
  }

  gpr.Unlock(ARM64Reg::W1, ARM64Reg::W2, ARM64Reg::W30);
  fpr.Unlock(ARM64Reg::Q0);
  if (!is_inline || !jo.fastmem)
    gpr.Unlock(ARM64Reg::W0);
  if (!is_inline && !jo.fastmem)
    gpr.Unlock(ARM64Reg::W3);
  if (!is_float)
    fpr.Unlock(ARM64Reg::Q1);
}
