package com.matrix.gtasan

import android.app.Activity
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.os.Bundle
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.view.KeyEvent
import android.os.Handler
import android.os.Looper
import android.view.MotionEvent
import android.view.Gravity
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.TextView
import kotlin.math.hypot

class GameRenderActivity : Activity(), SensorEventListener {
    private lateinit var sensorManager: SensorManager
    private var gyroSensor: Sensor? = null
    private var gyroEnabled = true
    private var gyroSensitivity = 1.0f
    private var gyroSmoothing = 0.35f
    private var smoothedYaw = 0f
    private var smoothedPitch = 0f
    private var hardwareButtons = 0
    private var stickScale = 1.0f
    private var buttonScale = 1.0f
    private var controlOpacity = 65
    private var controlsVisible = true
    private var jumpX = 91
    private var jumpY = 78
    private var actionX = 75
    private var actionY = 83
    private var runX = 92
    private var runY = 50
    private lateinit var scene: SurfaceView
    private lateinit var status: TextView
    private lateinit var controls: VirtualControlsView
    private val statusHandler = Handler(Looper.getMainLooper())
    private val statusTicker = object : Runnable {
        override fun run() {
            if (::status.isInitialized) {
                val nativeStatus = runCatching { NativeEngine.getStatus() }
                    .getOrElse { "Native status unavailable: ${it.message}" }
                val dataStatus = runCatching { NativeEngine.getGameDataStatus() }.getOrElse { "game-data status unavailable" }
                val input = runCatching { NativeEngine.getGameInputSnapshot() }.getOrNull()
                val inputStatus = if (input != null && input.size >= 11) {
                    "Frame input: move=${"%.2f".format(input[0])},${"%.2f".format(input[1])} " +
                        "look=${"%.2f".format(input[2])},${"%.2f".format(input[3])} buttons=${input[4].toInt()}"
                } else "Frame input: unavailable"
                status.text = "ANDROID HOST • GTA RUNTIME NOT LINKED\n$nativeStatus\n$inputStatus\nGame data: $dataStatus"
            }
            statusHandler.postDelayed(this, 500L)
        }
    }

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
        sensorManager = getSystemService(SENSOR_SERVICE) as SensorManager
        gyroSensor = sensorManager.getDefaultSensor(Sensor.TYPE_GYROSCOPE)
        val controlPrefs = getSharedPreferences("gtasan_controls", MODE_PRIVATE)
        gyroEnabled = controlPrefs.getBoolean("gyro_enabled", true)
        gyroSensitivity = controlPrefs.getInt("gyro_sensitivity", 100).coerceIn(10, 300) / 100f
        gyroSmoothing = controlPrefs.getInt("gyro_smoothing", 35).coerceIn(0, 90) / 100f
        stickScale = controlPrefs.getInt("stick_size", 100).coerceIn(70, 150) / 100f
        buttonScale = controlPrefs.getInt("button_size", 100).coerceIn(60, 180) / 100f
        controlOpacity = controlPrefs.getInt("control_opacity", 65).coerceIn(20, 100)
        controlsVisible = controlPrefs.getBoolean("controls_visible", true)
        jumpX = controlPrefs.getInt("jump_x", 91).coerceIn(5, 95)
        jumpY = controlPrefs.getInt("jump_y", 78).coerceIn(5, 95)
        actionX = controlPrefs.getInt("action_x", 75).coerceIn(5, 95)
        actionY = controlPrefs.getInt("action_y", 83).coerceIn(5, 95)
        runX = controlPrefs.getInt("run_x", 92).coerceIn(5, 95)
        runY = controlPrefs.getInt("run_y", 50).coerceIn(5, 95)
        NativeEngine.mountGameData(java.io.File(filesDir, "game-data").absolutePath)
        val graphics = getSharedPreferences("gtasan_graphics", MODE_PRIVATE)
        val resolution = graphics.getString("resolution", "Device native") ?: "Device native"
        val dimensions = Regex("(\\d+)\\s*[×x]\\s*(\\d+)").find(resolution)
        val targetWidth = dimensions?.groupValues?.get(1)?.toIntOrNull() ?: 0
        val targetHeight = dimensions?.groupValues?.get(2)?.toIntOrNull() ?: 0
        val renderScale = (graphics.getString("scale", "0.75×") ?: "0.75×")
            .replace("×", "").toFloatOrNull() ?: 0.75f
        val fpsText = graphics.getString("fps", "60") ?: "60"
        val fpsCap = fpsText.toIntOrNull() ?: 60
        fun qualityIndex(value: String?, values: List<String>, fallback: Int): Int =
            values.indexOf(value).let { if (it < 0) fallback else it }
        val textureQuality = qualityIndex(graphics.getString("textures", "Medium"), listOf("Low","Medium","High","Ultra"), 1)
        val viewDistance = qualityIndex(graphics.getString("distance", "Medium"), listOf("Short","Low","Medium","High","Ultra"), 2)
        val antiAliasing = qualityIndex(graphics.getString("aa", "Off"), listOf("Off","FXAA","2×","4×","8×"), 0)
        val memoryBudget = (graphics.getString("memory_budget", "256 MB") ?: "256 MB").substringBefore(" ").toIntOrNull() ?: 256
        NativeEngine.configureGraphics(
            targetWidth, targetHeight, fpsCap, renderScale,
            graphics.getBoolean("shadows", false),
            graphics.getBoolean("reflections", false),
            textureQuality, viewDistance, antiAliasing, memoryBudget,
            graphics.getBoolean("effects", true),
            graphics.getBoolean("texture_streaming", true),
            graphics.getBoolean("adaptive_memory", true)
        )
        scene = SurfaceView(this)
        scene.holder.setFormat(android.graphics.PixelFormat.RGBA_8888)
        scene.holder.addCallback(object : SurfaceHolder.Callback {
            override fun surfaceCreated(holder: SurfaceHolder) { NativeEngine.setSurface(holder.surface) }
            override fun surfaceChanged(holder: SurfaceHolder, format: Int, width: Int, height: Int) { NativeEngine.onSurfaceChanged(width, height); NativeEngine.setSurface(holder.surface) }
            override fun surfaceDestroyed(holder: SurfaceHolder) { NativeEngine.setSurface(null) }
        })
        val frame = FrameLayout(this)
        frame.addView(scene, FrameLayout.LayoutParams(-1, -1))
        controls = VirtualControlsView(this)
        frame.addView(controls, FrameLayout.LayoutParams(-1, -1))
        val keyboardPanel = android.widget.HorizontalScrollView(this).apply {
            visibility = View.GONE
            isHorizontalScrollBarEnabled = false
            setBackgroundColor(0xCC090912.toInt())
        }
        val keyboardRow = android.widget.LinearLayout(this).apply {
            orientation = android.widget.LinearLayout.HORIZONTAL
            setPadding(6, 4, 6, 4)
        }
        val keyCodes = listOf(
            "ESC" to KeyEvent.KEYCODE_ESCAPE, "TAB" to KeyEvent.KEYCODE_TAB,
            "Q" to KeyEvent.KEYCODE_Q, "W" to KeyEvent.KEYCODE_W,
            "E" to KeyEvent.KEYCODE_E, "R" to KeyEvent.KEYCODE_R,
            "A" to KeyEvent.KEYCODE_A, "S" to KeyEvent.KEYCODE_S,
            "D" to KeyEvent.KEYCODE_D, "F" to KeyEvent.KEYCODE_F,
            "SPACE" to KeyEvent.KEYCODE_SPACE, "SHIFT" to KeyEvent.KEYCODE_SHIFT_LEFT,
            "CTRL" to KeyEvent.KEYCODE_CTRL_LEFT, "ENTER" to KeyEvent.KEYCODE_ENTER,
            "1" to KeyEvent.KEYCODE_1, "2" to KeyEvent.KEYCODE_2,
            "3" to KeyEvent.KEYCODE_3, "4" to KeyEvent.KEYCODE_4,
            "5" to KeyEvent.KEYCODE_5, "6" to KeyEvent.KEYCODE_6,
            "7" to KeyEvent.KEYCODE_7, "8" to KeyEvent.KEYCODE_8,
            "9" to KeyEvent.KEYCODE_9, "0" to KeyEvent.KEYCODE_0,
            "↑" to KeyEvent.KEYCODE_DPAD_UP, "↓" to KeyEvent.KEYCODE_DPAD_DOWN,
            "←" to KeyEvent.KEYCODE_DPAD_LEFT, "→" to KeyEvent.KEYCODE_DPAD_RIGHT,
            "F1" to KeyEvent.KEYCODE_F1, "F2" to KeyEvent.KEYCODE_F2,
            "F3" to KeyEvent.KEYCODE_F3, "F4" to KeyEvent.KEYCODE_F4,
            "F5" to KeyEvent.KEYCODE_F5, "F6" to KeyEvent.KEYCODE_F6,
            "F7" to KeyEvent.KEYCODE_F7, "F8" to KeyEvent.KEYCODE_F8,
            "F9" to KeyEvent.KEYCODE_F9, "F10" to KeyEvent.KEYCODE_F10,
            "F11" to KeyEvent.KEYCODE_F11, "F12" to KeyEvent.KEYCODE_F12
        )
        keyCodes.forEach { (caption, code) ->
            val key = android.widget.Button(this).apply {
                text = caption
                textSize = 10f
                isAllCaps = false
                setPadding(5, 0, 5, 0)
                setOnTouchListener { _, event ->
                    when (event.actionMasked) {
                        MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> controls.setKeyboardKey(code, true)
                        MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_CANCEL -> controls.setKeyboardKey(code, false)
                    }
                    true
                }
            }
            keyboardRow.addView(key, android.widget.LinearLayout.LayoutParams(dp(58), dp(48)).apply { rightMargin = dp(4) })
        }
        keyboardPanel.addView(keyboardRow)
        frame.addView(keyboardPanel, FrameLayout.LayoutParams(-1, dp(56), Gravity.BOTTOM))
        val keyboardToggle = TextView(this).apply {
            text = "⌨"
            textSize = 22f
            gravity = Gravity.CENTER
            setTextColor(Color.WHITE)
            setBackgroundColor(0xAA17101F.toInt())
            setOnClickListener {
                keyboardPanel.visibility = if (keyboardPanel.visibility == View.VISIBLE) View.GONE else View.VISIBLE
                text = if (keyboardPanel.visibility == View.VISIBLE) "✕" else "⌨"
            }
        }
        frame.addView(keyboardToggle, FrameLayout.LayoutParams(dp(54), dp(48), Gravity.RIGHT or Gravity.BOTTOM))
        status = TextView(this).apply {
            text = "ANDROID HOST • GTA RUNTIME NOT LINKED"
            textSize = 11f
            maxLines = 4
            setLineSpacing(2f, 1.05f)
            setTextColor(Color.WHITE)
            setPadding(18, 12, 18, 12)
            setBackgroundColor(0x88090018.toInt())
        }
        frame.addView(status, FrameLayout.LayoutParams(-1, -2))
        setContentView(frame)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
    }

    override fun onResume() {
        super.onResume()
        NativeEngine.onAppResume()
        if (gyroEnabled) gyroSensor?.let { sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME) }
        statusHandler.removeCallbacks(statusTicker)
        statusHandler.post(statusTicker)
        immersive()
    }


    override fun onSensorChanged(event: SensorEvent) {
        if (event.sensor.type == Sensor.TYPE_GYROSCOPE && gyroEnabled) {
            val blend = (1f - gyroSmoothing * 0.9f).coerceIn(0.05f, 1f)
            smoothedYaw += (event.values[0] - smoothedYaw) * blend
            smoothedPitch += (event.values[1] - smoothedPitch) * blend
            NativeEngine.setMotionInput(smoothedYaw * gyroSensitivity, smoothedPitch * gyroSensitivity)
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    private fun controllerMask(keyCode: Int): Int = when (keyCode) {
        KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_SPACE -> 1 shl 0
        KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X, KeyEvent.KEYCODE_E -> 1 shl 1
        KeyEvent.KEYCODE_BUTTON_Y, KeyEvent.KEYCODE_F -> 1 shl 2
        KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_SHIFT_LEFT -> 1 shl 3
        KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_R2, KeyEvent.KEYCODE_CTRL_LEFT -> 1 shl 4
        KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_ENTER -> 1 shl 5
        KeyEvent.KEYCODE_BUTTON_SELECT, KeyEvent.KEYCODE_ESCAPE -> 1 shl 6
        KeyEvent.KEYCODE_BUTTON_THUMBL, KeyEvent.KEYCODE_Q -> 1 shl 7
        KeyEvent.KEYCODE_BUTTON_THUMBR, KeyEvent.KEYCODE_R -> 1 shl 8
        KeyEvent.KEYCODE_TAB -> 1 shl 9
        KeyEvent.KEYCODE_1 -> 1 shl 10
        KeyEvent.KEYCODE_2 -> 1 shl 11
        KeyEvent.KEYCODE_3 -> 1 shl 12
        KeyEvent.KEYCODE_4 -> 1 shl 13
        KeyEvent.KEYCODE_5 -> 1 shl 14
        KeyEvent.KEYCODE_6 -> 1 shl 15
        KeyEvent.KEYCODE_7 -> 1 shl 16
        KeyEvent.KEYCODE_8 -> 1 shl 17
        KeyEvent.KEYCODE_9 -> 1 shl 18
        else -> 0
    }


    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        if (event.source and android.view.InputDevice.SOURCE_JOYSTICK == android.view.InputDevice.SOURCE_JOYSTICK &&
            event.action == MotionEvent.ACTION_MOVE) {
            fun axis(axis: Int): Float {
                val value = event.getAxisValue(axis)
                return if (kotlin.math.abs(value) < 0.16f) 0f else value
            }
            val leftX = axis(MotionEvent.AXIS_X)
            val leftY = axis(MotionEvent.AXIS_Y)
            val rightX = axis(MotionEvent.AXIS_Z).takeIf { it != 0f } ?: axis(MotionEvent.AXIS_RX)
            val rightY = axis(MotionEvent.AXIS_RZ).takeIf { it != 0f } ?: axis(MotionEvent.AXIS_RY)
            NativeEngine.setGamepadMove(leftX, leftY)
            NativeEngine.setMotionInput(rightX, rightY)
            return true
        }
        return super.onGenericMotionEvent(event)
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        NativeEngine.setKeyState(event.keyCode, event.action != KeyEvent.ACTION_UP)
        if (::controls.isInitialized) {
            val directional = event.keyCode in setOf(
                KeyEvent.KEYCODE_W, KeyEvent.KEYCODE_A, KeyEvent.KEYCODE_S, KeyEvent.KEYCODE_D,
                KeyEvent.KEYCODE_DPAD_UP, KeyEvent.KEYCODE_DPAD_DOWN,
                KeyEvent.KEYCODE_DPAD_LEFT, KeyEvent.KEYCODE_DPAD_RIGHT
            )
            if (directional) {
                controls.setKeyboardKey(event.keyCode, event.action != KeyEvent.ACTION_UP)
                return true
            }
        }
        val bit = controllerMask(event.keyCode)
        if (bit != 0) {
            if (event.action == KeyEvent.ACTION_DOWN) hardwareButtons = hardwareButtons or bit
            if (event.action == KeyEvent.ACTION_UP) hardwareButtons = hardwareButtons and bit.inv()
            if (::controls.isInitialized) controls.setHardwareButtons(hardwareButtons)
            return true
        }
        return super.dispatchKeyEvent(event)
    }

    // The native render worker owns EGL on its dedicated thread.
    override fun onPause() {
        statusHandler.removeCallbacks(statusTicker)
        sensorManager.unregisterListener(this)
        controls.resetControls()
        hardwareButtons = 0
        NativeEngine.setMotionInput(0f, 0f)
        NativeEngine.setGamepadMove(0f, 0f)
        NativeEngine.setVirtualInput(0f, 0f, 0)
        NativeEngine.onAppPause()
        window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        super.onPause()
    }

    override fun onDestroy() {
        statusHandler.removeCallbacks(statusTicker)
        super.onDestroy()
    }

    private inner class VirtualControlsView(context: android.content.Context) : View(context) {
        fun resetControls() = clearAllControls()
        private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
        private var pointer = -1
        private var dx = 0f
        private var dy = 0f
        private var baseX = 0f
        private var baseY = 0f
        private var radius = 0f
        private val pressedPointers = mutableMapOf<Int, Int>()
        private val active = mutableSetOf<Int>()
        private var externalButtons = 0
        private val keyboardPressed = mutableSetOf<Int>()
        private var touchX = 0f
        private var touchY = 0f
        fun setHardwareButtons(mask: Int) { externalButtons = mask; sendInput(); invalidate() }
        fun setKeyboardKey(code: Int, down: Boolean) {
            if (down) keyboardPressed.add(code) else keyboardPressed.remove(code)
            NativeEngine.setKeyState(code, down)
            sendInput()
        }

        override fun onDraw(canvas: Canvas) {
            super.onDraw(canvas)
            if (!controlsVisible) return
            radius = (width.coerceAtMost(height) * 0.105f).coerceAtLeast(48f) * stickScale
            baseX = radius * 1.55f
            baseY = height - radius * 1.55f
            paint.style = Paint.Style.FILL
            val alpha = (controlOpacity * 2.55f).toInt().coerceIn(0,255)
            paint.color = (alpha / 2 shl 24) or 0x003FFFFFF
            canvas.drawCircle(baseX, baseY, radius, paint)
            paint.color = (alpha shl 24) or 0x00FFFFFF
            canvas.drawCircle(baseX + dx, baseY + dy, radius * 0.42f, paint)
            drawButton(canvas, width * jumpX / 100f, height * jumpY / 100f, "JUMP", 1)
            drawButton(canvas, width * actionX / 100f, height * actionY / 100f, "ACTION", 2)
            drawButton(canvas, width * runX / 100f, height * runY / 100f, "RUN", 3)
        }

        private fun drawButton(canvas: Canvas, x: Float, y: Float, label: String, id: Int) {
            val alpha = (controlOpacity * 2.55f).toInt().coerceIn(0,255)
            paint.color = if (id in active) (alpha shl 24) or 0x00F4A340 else ((alpha * 0.68f).toInt() shl 24) or 0x00FFFFFF
            canvas.drawCircle(x, y, radius * 0.52f * buttonScale, paint)
            paint.color = Color.WHITE
            paint.textAlign = Paint.Align.CENTER
            paint.textSize = radius * 0.19f * buttonScale
            canvas.drawText(label, x, y + paint.textSize * 0.35f, paint)
        }

        override fun onTouchEvent(event: MotionEvent): Boolean {
            if (!controlsVisible) return false
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> {
                    val index = event.actionIndex
                    val id = event.getPointerId(index)
                    val x = event.getX(index)
                    val y = event.getY(index)
                    if (x < width * 0.48f && pointer == -1) {
                        pointer = id
                        updateStick(x, y)
                    } else {
                        // Track non-stick pointers even when they start outside a button.
                        val button = buttonAt(x, y)
                        pressedPointers[id] = button
                        if (button != 0) active.add(button)
                        sendInput()
                    }
                }
                MotionEvent.ACTION_MOVE -> {
                    var buttonsChanged = false
                    for (index in 0 until event.pointerCount) {
                        val id = event.getPointerId(index)
                        val x = event.getX(index)
                        val y = event.getY(index)
                        if (id == pointer) {
                            updateStick(x, y)
                        } else if (id in pressedPointers) {
                            val nextButton = buttonAt(x, y)
                            if (pressedPointers[id] != nextButton) {
                                pressedPointers[id] = nextButton
                                buttonsChanged = true
                            }
                        }
                    }
                    if (buttonsChanged) {
                        active.clear()
                        active.addAll(pressedPointers.values.filter { it != 0 })
                        sendInput()
                    }
                }
                MotionEvent.ACTION_POINTER_UP, MotionEvent.ACTION_UP -> {
                    val id = event.getPointerId(event.actionIndex)
                    if (id == pointer) {
                        pointer = -1
                        dx = 0f
                        dy = 0f
                    }
                    pressedPointers.remove(id)
                    active.clear()
                    active.addAll(pressedPointers.values.filter { it != 0 })
                    sendInput()
                }
                MotionEvent.ACTION_CANCEL -> clearAllControls()
            }
            invalidate()
            return true
        }

        private fun clearAllControls() {
            pointer = -1
            dx = 0f
            dy = 0f
            pressedPointers.clear()
            active.clear()
            sendInput(0f, 0f)
            invalidate()
        }

        override fun onWindowFocusChanged(hasWindowFocus: Boolean) {
            super.onWindowFocusChanged(hasWindowFocus)
            if (!hasWindowFocus) clearAllControls()
        }

        override fun onDetachedFromWindow() {
            clearAllControls()
            super.onDetachedFromWindow()
        }

        private fun updateStick(x: Float, y: Float) {
            if (radius <= 0f) return
            var xAxis = (x - baseX) / radius
            var yAxis = (y - baseY) / radius
            val length = hypot(xAxis, yAxis)
            if (length > 1f) { xAxis /= length; yAxis /= length }
            dx = xAxis * radius * 0.58f
            dy = yAxis * radius * 0.58f
            sendInput(xAxis, yAxis)
        }

        private fun sendInput(xAxis: Float = if (radius > 0f) dx / (radius * 0.58f) else 0f,
                              yAxis: Float = if (radius > 0f) dy / (radius * 0.58f) else 0f) {
            touchX = xAxis
            touchY = yAxis
            val keyX = (if (KeyEvent.KEYCODE_D in keyboardPressed || KeyEvent.KEYCODE_DPAD_RIGHT in keyboardPressed) 1f else 0f) -
                (if (KeyEvent.KEYCODE_A in keyboardPressed || KeyEvent.KEYCODE_DPAD_LEFT in keyboardPressed) 1f else 0f)
            val keyY = (if (KeyEvent.KEYCODE_S in keyboardPressed || KeyEvent.KEYCODE_DPAD_DOWN in keyboardPressed) 1f else 0f) -
                (if (KeyEvent.KEYCODE_W in keyboardPressed || KeyEvent.KEYCODE_DPAD_UP in keyboardPressed) 1f else 0f)
            var keyMask = 0
            keyboardPressed.forEach { keyMask = keyMask or controllerMask(it) }
            val mask = active.fold(externalButtons or keyMask) { acc, value -> acc or (1 shl (value - 1)) }
            NativeEngine.setVirtualInput(if (keyX != 0f) keyX else touchX,
                if (keyY != 0f) keyY else touchY, mask)
        }

        private fun buttonAt(x: Float, y: Float): Int {
            val buttons = listOf(
                Triple(width * jumpX / 100f, height * jumpY / 100f, 1),
                Triple(width * actionX / 100f, height * actionY / 100f, 2),
                Triple(width * runX / 100f, height * runY / 100f, 3)
            )
            return buttons.firstOrNull {
                hypot(x - it.first, y - it.second) < radius * 0.65f * buttonScale
            }?.third ?: 0
        }
    }
}
