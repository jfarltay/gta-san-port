package com.matrix.gtasan

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.view.MotionEvent
import android.view.View
import kotlin.math.max
import kotlin.math.min

/**
 * Floating compact PC keyboard overlay. Drag its title strip to reposition;
 * use a two-finger pinch to resize. Key states are forwarded to the game pad bridge.
 */
class PcKeyboardView(
    context: Context,
    private val onKeyState: (String, Boolean) -> Unit
) : View(context) {
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private val rows = listOf(
        listOf("ESC","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12"),
        listOf("1","2","3","4","5","6","7","8","9","0","-","=","BKSP"),
        listOf("Q","W","E","R","T","Y","U","I","O","P","[","]"),
        listOf("A","S","D","F","G","H","J","K","L",";","'","ENTER"),
        listOf("SHIFT","Z","X","C","V","B","N","M",",",".","/","↑"),
        listOf("CTRL","ALT","SPACE","←","↓","→","TAB")
    )
    private val pressed = mutableSetOf<String>()
    private var currentKey: String? = null
    private var dragPointer = -1
    private var lastX = 0f
    private var lastY = 0f
    private var pinchDistance = 0f
    private var baseScale = 1f
    private val density = resources.displayMetrics.density
    private val headerHeight get() = 24f * density

    init {
        setLayerType(LAYER_TYPE_HARDWARE, null)
        isClickable = true
        alpha = 0.94f
    }

    fun releaseAll() {
        pressed.toList().forEach { onKeyState(it, false) }
        pressed.clear()
        currentKey = null
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val save = canvas.save()
        val pad = 3f * density
        val header = headerHeight
        paint.color = 0xDD101827.toInt()
        canvas.drawRoundRect(0f, 0f, width.toFloat(), height.toFloat(), 10f * density, 10f * density, paint)
        paint.color = 0xFF24364B.toInt()
        canvas.drawRoundRect(0f, 0f, width.toFloat(), header, 9f * density, 9f * density, paint)
        paint.color = Color.WHITE
        paint.textSize = 10f * density
        paint.textAlign = Paint.Align.LEFT
        canvas.drawText("PC KEYBOARD  •  DRAG TO MOVE  •  PINCH TO RESIZE", 9f * density, header * 0.68f, paint)

        val contentTop = header + pad
        val rowGap = 2f * density
        val rowHeight = max(14f * density, (height - contentTop - pad - rowGap * (rows.size - 1)) / rows.size)
        rows.forEachIndexed { rowIndex, keys ->
            val top = contentTop + rowIndex * (rowHeight + rowGap)
            val gap = 2f * density
            val keyWidth = (width - pad * 2 - gap * (keys.size - 1)) / keys.size
            keys.forEachIndexed { keyIndex, key ->
                val left = pad + keyIndex * (keyWidth + gap)
                val rect = RectF(left, top, left + keyWidth, top + rowHeight)
                paint.color = if (key in pressed) 0xFFE7A23B.toInt() else 0xFF34465D.toInt()
                canvas.drawRoundRect(rect, 4f * density, 4f * density, paint)
                paint.color = Color.WHITE
                paint.textAlign = Paint.Align.CENTER
                paint.textSize = min(11f * density, rowHeight * 0.48f)
                val label = if (key == "SPACE") "SPACE" else key
                canvas.drawText(label, rect.centerX(), rect.centerY() + paint.textSize * 0.34f, paint)
            }
        }
        // Resize grip
        paint.color = 0xFF8EB9E8.toInt()
        canvas.drawCircle(width - 8f * density, height - 8f * density, 3.5f * density, paint)
        canvas.restoreToCount(save)
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                val id = event.getPointerId(0)
                if (event.y <= headerHeight) {
                    dragPointer = id
                    lastX = event.rawX
                    lastY = event.rawY
                } else {
                    setCurrentKey(keyAt(event.x, event.y))
                }
                return true
            }
            MotionEvent.ACTION_POINTER_DOWN -> {
                if (event.pointerCount >= 2) {
                    pinchDistance = distance(event)
                    baseScale = scaleX
                }
                return true
            }
            MotionEvent.ACTION_MOVE -> {
                if (event.pointerCount >= 2 && pinchDistance > 0f) {
                    val factor = (distance(event) / pinchDistance).coerceIn(0.72f, 1.38f)
                    val next = (baseScale * factor).coerceIn(0.72f, 1.38f)
                    scaleX = next
                    scaleY = next
                } else if (dragPointer >= 0 && event.getPointerId(event.actionIndex.coerceAtMost(event.pointerCount - 1)) == dragPointer) {
                    translationX += event.rawX - lastX
                    translationY += event.rawY - lastY
                    lastX = event.rawX
                    lastY = event.rawY
                } else if (event.pointerCount == 1) {
                    setCurrentKey(keyAt(event.x, event.y))
                }
                return true
            }
            MotionEvent.ACTION_POINTER_UP -> {
                pinchDistance = 0f
                dragPointer = -1
                releaseAll()
                return true
            }
            MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL -> {
                dragPointer = -1
                pinchDistance = 0f
                releaseAll()
                performClick()
                return true
            }
        }
        return true
    }

    private fun distance(event: MotionEvent): Float {
        if (event.pointerCount < 2) return 0f
        val dx = event.getX(0) - event.getX(1)
        val dy = event.getY(0) - event.getY(1)
        return kotlin.math.sqrt(dx * dx + dy * dy).coerceAtLeast(1f)
    }

    private fun updateKey(x: Float, y: Float, down: Boolean) {
        if (y < headerHeight) return
        val pad = 3f * density
        val contentTop = headerHeight + pad
        val rowGap = 2f * density
        val rowHeight = max(14f * density, (height - contentTop - pad - rowGap * (rows.size - 1)) / rows.size)
        val row = ((y - contentTop) / (rowHeight + rowGap)).toInt()
        if (row !in rows.indices) return
        val keys = rows[row]
        val gap = 2f * density
        val keyWidth = (width - pad * 2 - gap * (keys.size - 1)) / keys.size
        val col = ((x - pad) / (keyWidth + gap)).toInt()
        if (col !in keys.indices) return
        val key = keys[col]
        if (down && pressed.add(key)) onKeyState(key, true)
    }

    private fun keyAt(x: Float, y: Float): String? {
        if (y < headerHeight) return null
        val pad = 3f * density
        val contentTop = headerHeight + pad
        val rowGap = 2f * density
        val rowHeight = max(14f * density, (height - contentTop - pad - rowGap * (rows.size - 1)) / rows.size)
        val row = ((y - contentTop) / (rowHeight + rowGap)).toInt()
        if (row !in rows.indices) return null
        val keys = rows[row]
        val gap = 2f * density
        val keyWidth = (width - pad * 2 - gap * (keys.size - 1)) / keys.size
        val col = ((x - pad) / (keyWidth + gap)).toInt()
        return keys.getOrNull(col)
    }

    private fun setCurrentKey(next: String?) {
        if (next == currentKey) return
        currentKey?.let { pressed.remove(it); onKeyState(it, false) }
        currentKey = next
        next?.let { if (pressed.add(it)) onKeyState(it, true) }
        invalidate()
    }

    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
