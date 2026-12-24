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
import android.view.SurfaceHolder
import android.view.SurfaceView
import android.view.View
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.TextView
import android.view.Gravity
import kotlin.math.hypot

class GameRenderActivity : Activity(), SensorEventListener {
    private lateinit var sensorManager: SensorManager
    private var gyroSensor: Sensor? = null
    private var gyroEnabled = true
    private var gyroSensitivity = 1.0f
    private var hardwareButtons = 0
    private lateinit var scene: SurfaceView
    private lateinit var status: TextView
    private lateinit var controls: VirtualControlsView
    private lateinit var pcKeyboard: PcKeyboardView
    private var gameDataMounted = false
    private val statusHandler = Handler(Looper.getMainLooper())
    private val statusTicker = object : Runnable {
        override fun run() {
            if (::status.isInitialized) {
                val nativeStatus = runCatching { NativeEngine.getStatus() }
                    .getOrElse { "Native status unavailable: ${it.message}" }
                status.text = "GTA SAN • SA-MODERN GAME CORE • GLES3\n$nativeStatus"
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
        val platformReady = NativeEngine.initializePlatformServices(filesDir.absolutePath, cacheDir.absolutePath)
        val gameDataPath = java.io.File(filesDir, "game-data").absolutePath
        if (!platformReady) android.util.Log.e("GTASAN", "Android platform services initialization failed")
        gameDataMounted = NativeEngine.mountGameData(gameDataPath)
        if (!gameDataMounted) {
            android.util.Log.e("GTASAN", "Game data mount failed: " + NativeEngine.getStatus())
        }
        val graphics = getSharedPreferences("gtasan_graphics", MODE_PRIVATE)
        val resolution = graphics.getString("resolution", "Device native") ?: "Device native"
        val dimensions = Regex("(\\d+)\\s*[×x]\\s*(\\d+)").find(resolution)
        val targetWidth = dimensions?.groupValues?.get(1)?.toIntOrNull() ?: 0
        val targetHeight = dimensions?.groupValues?.get(2)?.toIntOrNull() ?: 0
        val renderScale = (graphics.getString("scale", "0.75×") ?: "0.75×")
            .replace("×", "").toFloatOrNull() ?: 0.75f
        val fpsText = graphics.getString("fps", "60") ?: "60"
        val fpsCap = fpsText.toIntOrNull() ?: 60
        NativeEngine.configureGraphics(
            targetWidth, targetHeight, fpsCap, renderScale,
            graphics.getBoolean("shadows", false),
            graphics.getBoolean("reflections", false)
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
        val savedUi = getSharedPreferences("gtasan_controls", MODE_PRIVATE)
        controls.visibility = if (savedUi.getBoolean("pad_visible", true)) View.VISIBLE else View.GONE
        pcKeyboard = PcKeyboardView(this) { key, down ->
            val keys = controls.currentKeyboardKeys().toMutableSet()
            if (down) keys.add(key) else keys.remove(key)
            controls.setKeyboardKeys(keys)
        }
        val keyboardParams = FrameLayout.LayoutParams(-1, dp(226), Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL)
        keyboardParams.leftMargin = dp(8)
        keyboardParams.rightMargin = dp(8)
        keyboardParams.bottomMargin = dp(8)
        frame.addView(pcKeyboard, keyboardParams)
        pcKeyboard.visibility = if (savedUi.getBoolean("keyboard_visible", false)) View.VISIBLE else View.GONE

        val toolbar = LinearLayout(this).apply {
            orientation = LinearLayout.HORIZONTAL
            gravity = Gravity.CENTER
            setPadding(dp(5), dp(4), dp(5), dp(4))
            setBackgroundColor(0xAA101827.toInt())
        }
        fun toolButton(label: String, action: () -> Unit) {
            val button = TextView(this).apply {
                text = label
                textSize = 12f
                setTextColor(Color.WHITE)
                gravity = Gravity.CENTER
                setPadding(dp(12), dp(8), dp(12), dp(8))
                setBackgroundColor(0xFF34465D.toInt())
                setOnClickListener { action() }
            }
            val params = LinearLayout.LayoutParams(-2, dp(38))
            params.marginEnd = dp(4)
            toolbar.addView(button, params)
        }
        toolButton("PAD") {
            val show = controls.visibility != View.VISIBLE
            controls.visibility = if (show) View.VISIBLE else View.GONE
            savedUi.edit().putBoolean("pad_visible", show).apply()
            if (!show) controls.resetControls()
        }
        toolButton("PC KEYS") {
            val show = pcKeyboard.visibility != View.VISIBLE
            pcKeyboard.visibility = if (show) View.VISIBLE else View.GONE
            savedUi.edit().putBoolean("keyboard_visible", show).apply()
            if (!show) pcKeyboard.releaseAll()
        }
        toolButton("KEY −") {
            pcKeyboard.scaleX = (pcKeyboard.scaleX - 0.08f).coerceAtLeast(0.72f)
            pcKeyboard.scaleY = pcKeyboard.scaleX
        }
        toolButton("KEY +") {
            pcKeyboard.scaleX = (pcKeyboard.scaleX + 0.08f).coerceAtMost(1.38f)
            pcKeyboard.scaleY = pcKeyboard.scaleX
        }
        // Keep the four keyboard controls out of the gameplay view by default.
        // A compact KEYS toggle reveals the existing toolbar only when requested.
        toolbar.visibility = View.GONE
        val toolbarParams = FrameLayout.LayoutParams(-2, -2, Gravity.TOP or Gravity.END)
        toolbarParams.topMargin = dp(170)
        toolbarParams.marginEnd = dp(8)
        frame.addView(toolbar, toolbarParams)

        val keysToggle = TextView(this).apply {
            text = "KEYS"
            textSize = 11f
            setTextColor(Color.WHITE)
            gravity = Gravity.CENTER
            setPadding(dp(10), dp(7), dp(10), dp(7))
            setBackgroundColor(0xDD26364B.toInt())
            elevation = dp(6).toFloat()
            contentDescription = "Show or hide keyboard controls"
            setOnClickListener {
                val show = toolbar.visibility != View.VISIBLE
                toolbar.visibility = if (show) View.VISIBLE else View.GONE
                text = if (show) "×" else "KEYS"
            }
        }
        val keysToggleParams = FrameLayout.LayoutParams(dp(52), dp(36), Gravity.TOP or Gravity.END)
        keysToggleParams.topMargin = dp(126)
        keysToggleParams.marginEnd = dp(8)
        frame.addView(keysToggle, keysToggleParams)

        status = TextView(this).apply {
            text = "GTA SAN • SA-MODERN GAME CORE • GLES3"
            textSize = 11f
            maxLines = 12
            setLineSpacing(2f, 1.05f)
            setTextIsSelectable(true)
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
        // Resume the Android render host even when game data is missing.
        // The native worker can then report the real import/initialization error
        // instead of remaining permanently in app=paused with zero lifecycle events.
        NativeEngine.onAppResume()
        if (gyroEnabled) gyroSensor?.let { sensorManager.registerListener(this, it, SensorManager.SENSOR_DELAY_GAME) }
        statusHandler.removeCallbacks(statusTicker)
        statusHandler.post(statusTicker)
        immersive()
    }


    override fun onSensorChanged(event: SensorEvent) {
        if (event.sensor.type == Sensor.TYPE_GYROSCOPE && gyroEnabled) {
            NativeEngine.setMotionInput(event.values[0] * gyroSensitivity, event.values[1] * gyroSensitivity)
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) = Unit

    private fun dp(value: Int): Int = (value * resources.displayMetrics.density).toInt()

    private fun controllerMask(keyCode: Int): Int = when (keyCode) {
        KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_SPACE -> 1 shl 0
        KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_BUTTON_X -> 1 shl 1
        KeyEvent.KEYCODE_BUTTON_Y -> 1 shl 2
        KeyEvent.KEYCODE_BUTTON_L1, KeyEvent.KEYCODE_BUTTON_L2, KeyEvent.KEYCODE_SHIFT_LEFT -> 1 shl 3
        KeyEvent.KEYCODE_BUTTON_R1, KeyEvent.KEYCODE_BUTTON_R2, KeyEvent.KEYCODE_CTRL_LEFT -> 1 shl 4
        KeyEvent.KEYCODE_BUTTON_START, KeyEvent.KEYCODE_ENTER -> 1 shl 5
        KeyEvent.KEYCODE_BUTTON_SELECT, KeyEvent.KEYCODE_BACK -> 1 shl 6
        KeyEvent.KEYCODE_BUTTON_THUMBL -> 1 shl 7
        KeyEvent.KEYCODE_BUTTON_THUMBR -> 1 shl 8
        else -> 0
    }


    override fun onGenericMotionEvent(event: MotionEvent): Boolean {
        if (event.source and android.view.InputDevice.SOURCE_JOYSTICK == android.view.InputDevice.SOURCE_JOYSTICK &&
            event.action == MotionEvent.ACTION_MOVE) {
            fun axis(axis: Int): Float {
                val value = event.getAxisValue(axis)
                return if (kotlin.math.abs(value) < 0.16f) 0f else value
            }
            val rightX = axis(MotionEvent.AXIS_Z).takeIf { it != 0f } ?: axis(MotionEvent.AXIS_RX)
            val rightY = axis(MotionEvent.AXIS_RZ).takeIf { it != 0f } ?: axis(MotionEvent.AXIS_RY)
            NativeEngine.setMotionInput(rightX, rightY)
            return true
        }
        return super.onGenericMotionEvent(event)
    }

    private fun pcKeyName(keyCode: Int): String? = when (keyCode) {
        KeyEvent.KEYCODE_W -> "W"; KeyEvent.KEYCODE_A -> "A"
        KeyEvent.KEYCODE_S -> "S"; KeyEvent.KEYCODE_D -> "D"
        KeyEvent.KEYCODE_SPACE -> "SPACE"; KeyEvent.KEYCODE_E -> "E"
        KeyEvent.KEYCODE_F -> "F"; KeyEvent.KEYCODE_Q -> "Q"
        KeyEvent.KEYCODE_R -> "R"; KeyEvent.KEYCODE_TAB -> "TAB"
        KeyEvent.KEYCODE_SHIFT_LEFT, KeyEvent.KEYCODE_SHIFT_RIGHT -> "SHIFT"
        KeyEvent.KEYCODE_CTRL_LEFT, KeyEvent.KEYCODE_CTRL_RIGHT -> "CTRL"
        KeyEvent.KEYCODE_ENTER -> "ENTER"; KeyEvent.KEYCODE_ESCAPE -> "ESC"
        KeyEvent.KEYCODE_DPAD_UP -> "↑"; KeyEvent.KEYCODE_DPAD_DOWN -> "↓"
        KeyEvent.KEYCODE_DPAD_LEFT -> "←"; KeyEvent.KEYCODE_DPAD_RIGHT -> "→"
        else -> null
    }

    override fun dispatchKeyEvent(event: KeyEvent): Boolean {
        val bit = controllerMask(event.keyCode)
        if (bit != 0) {
            if (event.action == KeyEvent.ACTION_DOWN) hardwareButtons = hardwareButtons or bit
            if (event.action == KeyEvent.ACTION_UP) hardwareButtons = hardwareButtons and bit.inv()
            if (::controls.isInitialized) controls.setHardwareButtons(hardwareButtons)
            return true
        }
        val key = pcKeyName(event.keyCode)
        if (key != null && ::controls.isInitialized) {
            val keys = controls.currentKeyboardKeys().toMutableSet()
            if (event.action == KeyEvent.ACTION_DOWN) keys.add(key)
            if (event.action == KeyEvent.ACTION_UP) keys.remove(key)
            controls.setKeyboardKeys(keys)
            return true
        }
        return super.dispatchKeyEvent(event)
    }

    // The native render worker owns EGL on its dedicated thread.
    override fun onPause() {
        statusHandler.removeCallbacks(statusTicker)
        sensorManager.unregisterListener(this)
        controls.resetControls()
        if (::pcKeyboard.isInitialized) pcKeyboard.releaseAll()
        hardwareButtons = 0
        NativeEngine.setMotionInput(0f, 0f)
        NativeEngine.setVirtualInput(0f, 0f, 0)
        NativeEngine.onAppPause()
        window.clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        super.onPause()
    }

    override fun onDestroy() {
        statusHandler.removeCallbacks(statusTicker)
        NativeEngine.shutdownPlatformServices()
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
        private var keyboardKeys = emptySet<String>()
        fun currentKeyboardKeys(): Set<String> = keyboardKeys
        fun setKeyboardKeys(keys: Set<String>) { keyboardKeys = keys; sendInput(); invalidate() }
        fun setHardwareButtons(mask: Int) { externalButtons = mask; sendInput(); invalidate() }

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
            val keyX = (if ("D" in keyboardKeys || "→" in keyboardKeys) 1f else 0f) -
                       (if ("A" in keyboardKeys || "←" in keyboardKeys) 1f else 0f)
            val keyY = (if ("S" in keyboardKeys || "↓" in keyboardKeys) 1f else 0f) -
                       (if ("W" in keyboardKeys || "↑" in keyboardKeys) 1f else 0f)
            val mergedX = (xAxis + keyX).coerceIn(-1f, 1f)
            val mergedY = (yAxis + keyY).coerceIn(-1f, 1f)
            var mask = active.fold(externalButtons) { acc, value -> acc or (1 shl (value - 1)) }
            val keyBits = mapOf("SPACE" to 0, "E" to 1, "F" to 2, "SHIFT" to 3,
                "CTRL" to 4, "ENTER" to 5, "ESC" to 6, "Q" to 7, "TAB" to 8)
            keyboardKeys.forEach { key -> keyBits[key]?.let { mask = mask or (1 shl it) } }
            NativeEngine.setVirtualInput(mergedX, mergedY, mask)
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
