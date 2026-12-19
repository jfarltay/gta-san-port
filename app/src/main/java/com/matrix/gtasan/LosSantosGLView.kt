package com.matrix.gtasan

import android.content.Context
import android.opengl.GLES20
import android.opengl.GLSurfaceView
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.nio.FloatBuffer
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10
import kotlin.math.roundToInt
import kotlin.math.sin

/**
 * Diagnostic OpenGL ES scene rendered to a low-resolution framebuffer and
 * upscaled to the full device surface. This is a render-path test, not GTA gameplay.
 */
class LosSantosGLView(context: Context, private val requestedWidth: Int? = null, private val requestedHeight: Int? = null, private val renderScale: Float = 1f, private val targetFps: Int? = null, private val framePacing: Boolean = true, private val dynamicResolution: Boolean = false) : GLSurfaceView(context) {
    init {
        setEGLContextClientVersion(2)
        preserveEGLContextOnPause = true
        setRenderer(SceneRenderer(requestedWidth, requestedHeight, renderScale, targetFps, framePacing, dynamicResolution))
        renderMode = RENDERMODE_CONTINUOUSLY
    }

    private class SceneRenderer(private val requestedWidth: Int?, private val requestedHeight: Int?, private val renderScale: Float, private val targetFps: Int?, private val framePacing: Boolean, private val dynamicResolution: Boolean) : Renderer {
        private var program = 0
        private var position = 0
        private var color = 0
        private var textureProgram = 0
        private var texturePosition = 0
        private var textureUv = 0
        private var textureSampler = 0
        private var framebuffer = 0
        private var colorTexture = 0
        private var surfaceWidth = 1
        private var surfaceHeight = 1
        private var targetWidth = 640
        private var targetHeight = 360
        private var baseWidth = 640
        private var baseHeight = 360
        private var currentScale = renderScale.coerceIn(0.5f, 2f)
        private var frameSamples = 0
        private var averageWorkNs = 0.0
        private var phase = 0f
        private var nextFrameNs = 0L

        private val vertices: FloatBuffer = floatBuffer(floatArrayOf(
            -1f, -1f, 1f, -1f, -1f, 1f, 1f, 1f
        ))
        private val uvs: FloatBuffer = floatBuffer(floatArrayOf(
            0f, 1f, 1f, 1f, 0f, 0f, 1f, 0f
        ))

        override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
            NativeEngine.onGlContextChanged(true)
            GLES20.glClearColor(0.08f, 0.02f, 0.16f, 1f)
            val vertexShader = compile(GLES20.GL_VERTEX_SHADER,
                "attribute vec2 aPosition; void main(){ gl_Position=vec4(aPosition,0.0,1.0); }")
            val fragmentShader = compile(GLES20.GL_FRAGMENT_SHADER,
                "precision mediump float; uniform vec4 uColor; void main(){ gl_FragColor=uColor; }")
            program = link(vertexShader, fragmentShader)
            position = GLES20.glGetAttribLocation(program, "aPosition")
            color = GLES20.glGetUniformLocation(program, "uColor")

            val textureVertex = compile(GLES20.GL_VERTEX_SHADER,
                "attribute vec2 aPosition; attribute vec2 aUv; varying vec2 vUv; void main(){ vUv=aUv; gl_Position=vec4(aPosition,0.0,1.0); }")
            val textureFragment = compile(GLES20.GL_FRAGMENT_SHADER,
                "precision mediump float; varying vec2 vUv; uniform sampler2D uTexture; void main(){ gl_FragColor=texture2D(uTexture,vUv); }")
            textureProgram = link(textureVertex, textureFragment)
            texturePosition = GLES20.glGetAttribLocation(textureProgram, "aPosition")
            textureUv = GLES20.glGetAttribLocation(textureProgram, "aUv")
            textureSampler = GLES20.glGetUniformLocation(textureProgram, "uTexture")
        }

        private fun compile(type: Int, source: String): Int {
            val shader = GLES20.glCreateShader(type)
            GLES20.glShaderSource(shader, source)
            GLES20.glCompileShader(shader)
            val status = IntArray(1)
            GLES20.glGetShaderiv(shader, GLES20.GL_COMPILE_STATUS, status, 0)
            if (status[0] == 0) {
                val message = GLES20.glGetShaderInfoLog(shader)
                GLES20.glDeleteShader(shader)
                throw IllegalStateException("Shader compilation failed: $message")
            }
            return shader
        }

        private fun link(vertex: Int, fragment: Int): Int {
            val result = GLES20.glCreateProgram()
            GLES20.glAttachShader(result, vertex)
            GLES20.glAttachShader(result, fragment)
            GLES20.glLinkProgram(result)
            val status = IntArray(1)
            GLES20.glGetProgramiv(result, GLES20.GL_LINK_STATUS, status, 0)
            if (status[0] == 0) {
                val message = GLES20.glGetProgramInfoLog(result)
                GLES20.glDeleteProgram(result)
                throw IllegalStateException("Program link failed: $message")
            }
            GLES20.glDeleteShader(vertex)
            GLES20.glDeleteShader(fragment)
            return result
        }

        override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
            surfaceWidth = width.coerceAtLeast(1)
            surfaceHeight = height.coerceAtLeast(1)
            // Use the selected launcher resolution; Device native follows the surface.
            baseWidth = requestedWidth ?: surfaceWidth
            baseHeight = requestedHeight ?: surfaceHeight
            currentScale = renderScale.coerceIn(0.5f, 2f)
            targetWidth = (baseWidth * currentScale).roundToInt().coerceIn(64, 4096)
            targetHeight = (baseHeight * currentScale).roundToInt().coerceIn(64, 4096)
            createFramebuffer()
            NativeEngine.onSurfaceChanged(surfaceWidth, surfaceHeight)
        }

        private fun createFramebuffer() {
            if (framebuffer != 0) GLES20.glDeleteFramebuffers(1, intArrayOf(framebuffer), 0)
            if (colorTexture != 0) GLES20.glDeleteTextures(1, intArrayOf(colorTexture), 0)

            val textures = IntArray(1)
            GLES20.glGenTextures(1, textures, 0)
            colorTexture = textures[0]
            GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, colorTexture)
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MIN_FILTER, GLES20.GL_LINEAR)
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_MAG_FILTER, GLES20.GL_LINEAR)
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_S, GLES20.GL_CLAMP_TO_EDGE)
            GLES20.glTexParameteri(GLES20.GL_TEXTURE_2D, GLES20.GL_TEXTURE_WRAP_T, GLES20.GL_CLAMP_TO_EDGE)
            GLES20.glTexImage2D(GLES20.GL_TEXTURE_2D, 0, GLES20.GL_RGBA,
                targetWidth, targetHeight, 0, GLES20.GL_RGBA, GLES20.GL_UNSIGNED_BYTE, null)

            val buffers = IntArray(1)
            GLES20.glGenFramebuffers(1, buffers, 0)
            framebuffer = buffers[0]
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, framebuffer)
            GLES20.glFramebufferTexture2D(GLES20.GL_FRAMEBUFFER, GLES20.GL_COLOR_ATTACHMENT0,
                GLES20.GL_TEXTURE_2D, colorTexture, 0)
            val status = GLES20.glCheckFramebufferStatus(GLES20.GL_FRAMEBUFFER)
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, 0)
            if (status != GLES20.GL_FRAMEBUFFER_COMPLETE) {
                throw IllegalStateException("Low-resolution framebuffer is incomplete: $status")
            }
        }

        private fun rect(left: Float, bottom: Float, right: Float, top: Float,
                         r: Float, g: Float, b: Float) {
            val data = floatArrayOf(left,bottom, right,bottom, left,top, right,top)
            val buffer = floatBuffer(data)
            GLES20.glUseProgram(program)
            GLES20.glEnableVertexAttribArray(position)
            GLES20.glVertexAttribPointer(position, 2, GLES20.GL_FLOAT, false, 0, buffer)
            GLES20.glUniform4f(color, r, g, b, 1f)
            GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
            GLES20.glDisableVertexAttribArray(position)
        }

        private fun drawUpscaledTexture() {
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, 0)
            GLES20.glViewport(0, 0, surfaceWidth, surfaceHeight)
            GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
            GLES20.glUseProgram(textureProgram)
            GLES20.glActiveTexture(GLES20.GL_TEXTURE0)
            GLES20.glBindTexture(GLES20.GL_TEXTURE_2D, colorTexture)
            GLES20.glUniform1i(textureSampler, 0)
            GLES20.glEnableVertexAttribArray(texturePosition)
            GLES20.glVertexAttribPointer(texturePosition, 2, GLES20.GL_FLOAT, false, 0, vertices)
            GLES20.glEnableVertexAttribArray(textureUv)
            GLES20.glVertexAttribPointer(textureUv, 2, GLES20.GL_FLOAT, false, 0, uvs)
            GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
            GLES20.glDisableVertexAttribArray(texturePosition)
            GLES20.glDisableVertexAttribArray(textureUv)
        }

        private fun updateDynamicResolution(workNs: Long) {
            if (!dynamicResolution) return
            averageWorkNs = if (frameSamples == 0) workNs.toDouble()
                else averageWorkNs * 0.85 + workNs.toDouble() * 0.15
            frameSamples++
            if (frameSamples < 30) return
            frameSamples = 0
            val fps = (targetFps ?: 60).coerceIn(1, 600)
            val budgetNs = 1_000_000_000.0 / fps
            val nextScale = when {
                averageWorkNs > budgetNs * 0.90 -> (currentScale * 0.90f).coerceAtLeast(0.5f)
                averageWorkNs < budgetNs * 0.65 -> (currentScale * 1.05f).coerceAtMost(renderScale.coerceIn(0.5f, 2f))
                else -> currentScale
            }
            if (kotlin.math.abs(nextScale - currentScale) < 0.015f) return
            val nextWidth = (baseWidth * nextScale).roundToInt().coerceIn(64, 4096)
            val nextHeight = (baseHeight * nextScale).roundToInt().coerceIn(64, 4096)
            currentScale = nextScale
            if (nextWidth != targetWidth || nextHeight != targetHeight) {
                targetWidth = nextWidth
                targetHeight = nextHeight
                createFramebuffer()
            }
        }

        override fun onDrawFrame(gl: GL10?) {
            // Optional CPU-side frame pacing for the diagnostic renderer.
            val fps = targetFps
            if (framePacing && fps != null && fps > 0) {
                val frameNs = 1_000_000_000L / fps.coerceIn(1, 600)
                val now = System.nanoTime()
                if (nextFrameNs == 0L || now - nextFrameNs > frameNs * 3L) nextFrameNs = now
                val remaining = nextFrameNs - now
                if (remaining > 0L) {
                    try {
                        val millis = remaining / 1_000_000L
                        val nanos = (remaining % 1_000_000L).toInt()
                        Thread.sleep(millis, nanos)
                    } catch (_: InterruptedException) {
                        Thread.currentThread().interrupt()
                    }
                }
                nextFrameNs += frameNs
            }
            val workStartNs = System.nanoTime()
            GLES20.glBindFramebuffer(GLES20.GL_FRAMEBUFFER, framebuffer)
            GLES20.glViewport(0, 0, targetWidth, targetHeight)
            phase += 0.008f
            val glow = (sin(phase.toDouble()).toFloat() + 1f) * 0.5f
            GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
            rect(-1f,-1f,1f,1f,0.28f,0.025f,0.32f)
            rect(-1f,-1f,1f,0.05f,0.95f,0.20f,0.07f)
            rect(-1f,-1f,1f,-0.42f,0.12f,0.025f,0.18f)
            rect(-0.34f,0.10f,0.34f,0.78f,1f,0.30f + glow*0.12f,0.10f)
            rect(-0.27f,0.17f,0.27f,0.71f,1f,0.72f,0.24f)
            rect(-0.95f,-0.55f,-0.78f,0.02f,0.12f,0.08f,0.25f)
            rect(-0.72f,-0.55f,-0.54f,0.28f,0.10f,0.07f,0.23f)
            rect(-0.48f,-0.55f,-0.31f,0.10f,0.16f,0.08f,0.27f)
            rect(-0.25f,-0.55f,-0.08f,0.42f,0.12f,0.07f,0.24f)
            rect(-0.02f,-0.55f,0.16f,0.20f,0.17f,0.08f,0.28f)
            rect(0.22f,-0.55f,0.39f,0.33f,0.10f,0.06f,0.22f)
            rect(0.46f,-0.55f,0.64f,0.12f,0.16f,0.07f,0.25f)
            rect(0.70f,-0.55f,0.91f,0.25f,0.11f,0.06f,0.22f)
            rect(-1f,-1f,1f,-0.57f,0.035f,0.025f,0.07f)
            rect(-0.06f,-0.98f,0.06f,-0.62f,1f,0.62f,0.18f)
            drawUpscaledTexture()
            updateDynamicResolution(System.nanoTime() - workStartNs)
        }

        companion object {
            private fun floatBuffer(values: FloatArray): FloatBuffer =
                ByteBuffer.allocateDirect(values.size * 4)
                    .order(ByteOrder.nativeOrder()).asFloatBuffer().apply { put(values); position(0) }
        }
    }
}
