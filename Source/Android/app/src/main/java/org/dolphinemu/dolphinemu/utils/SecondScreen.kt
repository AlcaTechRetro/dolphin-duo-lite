// SPDX-License-Identifier: GPL-2.0-or-later

package org.dolphinemu.dolphinemu.utils

import android.app.Presentation
import android.content.Context
import android.hardware.display.DisplayManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.Display
import android.view.SurfaceView
import android.view.WindowManager
import org.dolphinemu.dolphinemu.NativeLibrary
import org.dolphinemu.dolphinemu.activities.EmulationActivity
import org.dolphinemu.dolphinemu.features.settings.model.BooleanSetting

/**
 * Shows the map and similar parts of supported games on a second display, like a Nintendo DS game.
 * The emulator takes these parts out of the game picture (see HudSplit.cpp).
 */
class SecondScreen(private val activity: EmulationActivity) {
    private class Window(context: Context, display: Display) : Presentation(context, display) {
        lateinit var view: SurfaceView

        override fun onCreate(savedInstanceState: Bundle?) {
            super.onCreate(savedInstanceState)
            // Buttons and touches have to keep going to the game.
            window?.addFlags(
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE or
                    WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE or
                    WindowManager.LayoutParams.FLAG_FULLSCREEN
            )
            view = SurfaceView(context)
            setContentView(view)
        }
    }

    private val handler = Handler(Looper.getMainLooper())
    private val tick = Runnable { update() }
    private var window: Window? = null
    private var active = false

    fun start() {
        if (active)
            return
        active = true
        handler.post(tick)
    }

    fun stop() {
        active = false
        handler.removeCallbacks(tick)
        closeWindow()
    }

    private fun update() {
        if (!active)
            return

        if (!isSupportedGame()) {
            closeWindow()
            handler.postDelayed(tick, IDLE_MS)
            return
        }

        val surface = (window ?: openWindow())?.view?.holder?.surface
        // Without a place to show them, the parts stay in the game picture.
        val ready = surface != null && surface.isValid
        NativeLibrary.SetSecondScreenEnabled(ready)
        if (ready)
            NativeLibrary.DrawSecondScreen(surface!!)
        handler.postDelayed(tick, if (ready) INTERVAL_MS else IDLE_MS)
    }

    private fun isSupportedGame(): Boolean =
        DirectoryInitialization.areDolphinDirectoriesReady() &&
            NativeLibrary.IsGameMetadataValid() && BooleanSetting.MAIN_SECOND_SCREEN.boolean &&
            NativeLibrary.GetCurrentGameID() in GAMES

    private fun openWindow(): Window? {
        val displays = activity.getSystemService(DisplayManager::class.java)
            .getDisplays(DisplayManager.DISPLAY_CATEGORY_PRESENTATION)
        val own = activity.windowManager.defaultDisplay.displayId
        val display = displays.firstOrNull { it.displayId != own } ?: return null
        return try {
            Window(activity, display).also {
                it.setOnDismissListener { _ ->
                    window = null
                    NativeLibrary.SetSecondScreenEnabled(false)
                }
                it.show()
                window = it
            }
        } catch (e: WindowManager.InvalidDisplayException) {
            Log.warning("[SecondScreen] The display is gone: ${e.message}")
            null
        }
    }

    private fun closeWindow() {
        val current = window ?: return
        NativeLibrary.SetSecondScreenEnabled(false)
        window = null
        current.dismiss()
    }

    companion object {
        private const val INTERVAL_MS = 33L
        private const val IDLE_MS = 500L

        /** Keep in step with the list in HudSplit.cpp. */
        private val GAMES = setOf("GM4E01")
    }
}
