// SPDX-License-Identifier: GPL-2.0-or-later

package org.dolphinemu.dolphinemu.utils

import android.content.Intent
import android.content.IntentFilter
import android.os.BatteryManager
import android.os.SystemClock
import android.widget.Toast
import androidx.lifecycle.lifecycleScope
import com.google.android.material.dialog.MaterialAlertDialogBuilder
import kotlinx.coroutines.Job
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import org.dolphinemu.dolphinemu.BuildConfig
import org.dolphinemu.dolphinemu.NativeLibrary
import org.dolphinemu.dolphinemu.R
import org.dolphinemu.dolphinemu.activities.EmulationActivity
import java.io.File
import java.io.IOException
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Measures the speed of the running game from save slot 1, so that builds and settings can be
 * compared on the device itself. Results are added to SpeedTests.csv in the user directory.
 */
object SpeedTest {
    private const val SLOT = 0
    private const val SETTLE_MS = 4000L
    private const val MEASURE_SECONDS = 15
    private const val FILE_NAME = "SpeedTests.csv"
    private const val HEADER =
        "date,build,game,fps,speed_percent,slowest_second,max_speed_percent,battery_percent,battery_temp"

    private var job: Job? = null

    private class Result(
        val fps: Double, val vps: Double, val slowestSecond: Double, val maxSpeed: Double
    )

    fun start(activity: EmulationActivity) {
        if (job?.isActive == true)
            return

        if (NativeLibrary.GetUnixTimeOfStateSlot(SLOT) == 0L) {
            Toast.makeText(activity, R.string.speed_test_no_state, Toast.LENGTH_LONG).show()
            return
        }

        if (EmulationActivity.hasUserPausedEmulation)
            activity.handleMenuAction(EmulationActivity.MENU_ACTION_UNPAUSE_EMULATION)

        Toast.makeText(activity, R.string.speed_test_running, Toast.LENGTH_LONG).show()

        job = activity.lifecycleScope.launch {
            val result = measure()
            if (result == null)
                Toast.makeText(activity, R.string.speed_test_stopped, Toast.LENGTH_LONG).show()
            else
                finish(activity, result)
        }
    }

    /** Loads the state and counts frames. Returns null if the game was paused or stopped. */
    private suspend fun measure(): Result? {
        NativeLibrary.LoadState(SLOT)
        delay(SETTLE_MS)

        val startTime = SystemClock.elapsedRealtimeNanos()
        val start = NativeLibrary.GetFrameCounts()
        var lastTime = startTime
        var last = start
        var slowest = Double.MAX_VALUE
        var maxSpeed = 0.0

        repeat(MEASURE_SECONDS) {
            delay(1000)
            if (!NativeLibrary.IsRunningAndUnpaused())
                return null

            val time = SystemClock.elapsedRealtimeNanos()
            val counts = NativeLibrary.GetFrameCounts()
            slowest = minOf(slowest, (counts[0] - last[0]) * 1e9 / (time - lastTime))
            maxSpeed += NativeLibrary.GetMaxSpeed() / MEASURE_SECONDS
            lastTime = time
            last = counts
        }

        val seconds = (lastTime - startTime) / 1e9
        return Result(
            (last[0] - start[0]) / seconds, (last[1] - start[1]) / seconds, slowest, maxSpeed
        )
    }

    private fun finish(activity: EmulationActivity, result: Result) {
        val game = NativeLibrary.GetCurrentGameID()
        val refreshRate = if (game.length > 3 && game[3] in "PDFHISXY") 50.0 else 59.94
        val speed = 100 * result.vps / refreshRate

        val battery =
            activity.registerReceiver(null, IntentFilter(Intent.ACTION_BATTERY_CHANGED))
        val level = battery?.getIntExtra(BatteryManager.EXTRA_LEVEL, -1) ?: -1
        val temperature = (battery?.getIntExtra(BatteryManager.EXTRA_TEMPERATURE, 0) ?: 0) / 10.0

        val date = SimpleDateFormat("yyyy-MM-dd HH:mm", Locale.US).format(Date())
        val row = String.format(
            Locale.US, "%s,%s,%s,%.1f,%.0f,%.1f,%.0f,%d,%.1f", date, BuildConfig.DUO_LABEL, game,
            result.fps, speed, result.slowestSecond, 100 * result.maxSpeed, level, temperature
        )

        var message = String.format(
            Locale.US, "%.1f fps at %.0f%% game speed\nSlowest second: %.1f fps\n" +
                    "The game could run at %.0f%%",
            result.fps, speed, result.slowestSecond, 100 * result.maxSpeed
        )
        try {
            val file = File(DirectoryInitialization.getUserDirectory(), FILE_NAME)
            val earlier = if (file.exists()) file.readLines() else emptyList()
            message += describeEarlier(earlier, game)
            if (earlier.isEmpty())
                file.writeText(HEADER + "\n")
            file.appendText(row + "\n")
            message += "\n\nSaved in " + file.path
        } catch (e: IOException) {
            message += "\n\nCould not save the result: " + e.message
        }

        if (activity.isFinishing || activity.isDestroyed)
            return

        MaterialAlertDialogBuilder(activity)
            .setTitle(activity.getString(R.string.speed_test) + ": " + BuildConfig.DUO_LABEL)
            .setMessage(message)
            .setPositiveButton(R.string.ok, null)
            .show()
    }

    /** The averages of the latest results of up to three builds for the same game. */
    private fun describeEarlier(lines: List<String>, game: String): String {
        val rows = lines.drop(1).map { it.split(",") }.filter { it.size >= 7 && it[2] == game }
        if (rows.isEmpty())
            return ""

        return "\n\nEarlier results for this game:" +
                rows.groupBy { it[1] }.entries.toList().takeLast(3).joinToString("") { (build, r) ->
                    val latest = r.takeLast(5)
                    fun average(i: Int) = latest.mapNotNull { it[i].toDoubleOrNull() }.average()
                    String.format(
                        Locale.US, "\n%s: %.1f fps, %.0f%%, could run at %.0f%% (%d runs)",
                        build, average(3), average(4), average(6), latest.size
                    )
                }
    }
}
