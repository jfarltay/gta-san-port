package com.matrix.gtasan

import android.app.Activity
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.TextView
import kotlin.math.hypot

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
        frame.addView(scene, FrameLayout.LayoutParams(-1, -1))
        frame.addView(VirtualControlsView(this), FrameLayout.LayoutParams(-1, -1))
        val status = TextView(this).apply {
            text = "GTA SAN • TOUCH CONTROL TEST • ENGINE NOT INTEGRATED"
            textSize = 11f
            setTextColor(Color.WHITE)
            setPadding(18, 12, 18, 12)
            setBackgroundColor(0x88090018.toInt())
        }
        frame.addView(status, FrameLayout.LayoutParams(-1, -2))
        setContentView(frame)
    }

    override fun onResume() { super.onResume(); if (::scene.isInitialized) scene.onResume(); immersive() }
    override fun onPause() { if (::scene.isInitialized) scene.onPause(); super.onPause() }

    private inner class VirtualControlsView(context: android.content.Context) : View(context) {
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
        private var pointer = -1
        private var dx = 0f
        private var dy = 0f
        private var baseX = 0f
        private var baseY = 0f
        private var radius = 0f
        private val active = mutableSetOf<Int>()

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            radius = (width.coerceAtMost(height) * 0.105f).coerceAtLeast(48f)
            baseX = radius * 1.55f
            baseY = height - radius * 1.55f
            paint.style = Paint.Style.FILL
            paint.color = 0x553FFFFFF.toInt()
            canvas.drawCircle(baseX, baseY, radius, paint)
            paint.color = 0x99FFFFFF.toInt()
            canvas.drawCircle(baseX + dx, baseY + dy, radius * 0.42f, paint)
            drawButton(canvas, width - radius * 1.5f, height - radius * 1.55f, "JUMP", 1)
            drawButton(canvas, width - radius * 2.9f, height - radius * 1.2f, "ACTION", 2)
            drawButton(canvas, width - radius * 1.25f, height - radius * 3.0f, "RUN", 3)
        }

        private fun drawButton(canvas: Canvas, x: Float, y: Float, label: String, id: Int) {
            paint.color = if (id in active) 0xCCF4A340.toInt() else 0x668FFFFFF.toInt()
            canvas.drawCircle(x, y, radius * 0.52f, paint)
            paint.color = Color.WHITE
            paint.textAlign = Paint.Align.CENTER
            paint.textSize = radius * 0.19f
            canvas.drawText(label, x, y + paint.textSize * 0.35f, paint)
        }

        override fun onTouchEvent(event: MotionEvent): Boolean {
            val x = event.x
            val y = event.y
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                    val id = event.getPointerId(event.actionIndex)
                    if (x < width * 0.48f) {
                        pointer = id
                        updateStick(x, y)
                    } else {
                        val button = buttonAt(x, y)
                        if (button != 0) active.add(button)
                    }
                }
                MotionEvent.ACTION_MOVE -> {
                    if (pointer != -1) {
                        val index = event.findPointerIndex(pointer)
                        if (index >= 0) updateStick(event.getX(index), event.getY(index))
                    }
                }
                MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_CANCEL -> {
                    val id = event.getPointerId(event.actionIndex)
                    if (id == pointer) {
                        pointer = -1
                        dx = 0f; dy = 0f
                        NativeEngine.setVirtualInput(0f, 0f, 0)
                    }
                    active.clear()
                }
            }
            invalidate()
            return true
        }

        private fun updateStick(x: Float, y: Float) {
            var xAxis = (x - baseX) / radius
            var yAxis = (y - baseY) / radius
            val length = hypot(xAxis, yAxis)
            if (length > 1f) { xAxis /= length; yAxis /= length }
            dx = xAxis * radius * 0.58f
            dy = yAxis * radius * 0.58f
            NativeEngine.setVirtualInput(xAxis, yAxis, active.fold(0) { acc, value -> acc or (1 shl (value - 1)) })
        }

        private fun buttonAt(x: Float, y: Float): Int {
            val buttons = listOf(
                Triple(width - radius * 1.5f, height - radius * 1.55f, 1),
                Triple(width - radius * 2.9f, height - radius * 1.2f, 2),
                Triple(width - radius * 1.25f, height - radius * 3.0f, 3)
            )
            return buttons.firstOrNull { hypot(x - it.first, y - it.second) < radius * 0.65f }?.third ?: 0
        }
    }
}
