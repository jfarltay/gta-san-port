package com.matrix.gtasan

import android.app.Activity
import android.os.Bundle
import android.view.View
import android.view.MotionEvent
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.TextView
import android.graphics.Color

class GameRenderActivity : Activity() {
    private lateinit var scene: LosSantosGLView

    @Suppress("DEPRECATION")
    private fun immersive() {
        window.setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN)
        window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or
            View.SYSTEM_UI_FLAG_FULLSCREEN)
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        immersive()
        scene = LosSantosGLView(this)
        val frame = FrameLayout(this)
        frame.setOnTouchListener { _, event ->
            NativeEngine.onTouch(event.actionMasked, event.x, event.y)
            true
        }
        frame.addView(scene, FrameLayout.LayoutParams(-1, -1))
        val status = TextView(this).apply {
            text = "GTA SAN • OpenGL ES 2.0 renderer test\nDiagnostic scene only — game engine not integrated"
            textSize = 13f
            setTextColor(Color.WHITE)
            setPadding(24, 18, 24, 18)
            setBackgroundColor(0x99090018.toInt())
        }
        frame.addView(status, FrameLayout.LayoutParams(-1, -2))
        setContentView(frame)
    }

    override fun onResume() { super.onResume(); if (::scene.isInitialized) scene.onResume(); immersive() }
    override fun onPause() { if (::scene.isInitialized) scene.onPause(); super.onPause() }
}
