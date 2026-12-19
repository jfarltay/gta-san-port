package com.matrix.gtasan

import android.content.Context
import android.opengl.GLES20
import android.opengl.GLSurfaceView
import android.opengl.Matrix
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.nio.FloatBuffer
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10
import kotlin.math.sin

/** Continuous OpenGL ES 2.0 renderer bootstrap. This is a diagnostic scene, not GTA gameplay. */
class LosSantosGLView(context: Context) : GLSurfaceView(context) {
    init {
        setEGLContextClientVersion(2)
        preserveEGLContextOnPause = true
        setRenderer(SceneRenderer())
        renderMode = RENDERMODE_CONTINUOUSLY
    }

    private class SceneRenderer : Renderer {
        private var program = 0
        private var position = 0
        private var color = 0
        private var phase = 0f
        private val vertices: FloatBuffer = ByteBuffer.allocateDirect(12 * 4)
            .order(ByteOrder.nativeOrder()).asFloatBuffer()

        override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
            GLES20.glClearColor(0.08f, 0.02f, 0.16f, 1f)
            val vertexShader = compile(GLES20.GL_VERTEX_SHADER,
                "attribute vec2 aPosition; void main(){ gl_Position=vec4(aPosition,0.0,1.0); }")
            val fragmentShader = compile(GLES20.GL_FRAGMENT_SHADER,
                "precision mediump float; uniform vec4 uColor; void main(){ gl_FragColor=uColor; }")
            program = GLES20.glCreateProgram()
            GLES20.glAttachShader(program, vertexShader)
            GLES20.glAttachShader(program, fragmentShader)
            GLES20.glLinkProgram(program)
            position = GLES20.glGetAttribLocation(program, "aPosition")
            color = GLES20.glGetUniformLocation(program, "uColor")
        }

        private fun compile(type: Int, source: String): Int {
            val shader = GLES20.glCreateShader(type)
            GLES20.glShaderSource(shader, source)
            GLES20.glCompileShader(shader)
            return shader
        }

        override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
            GLES20.glViewport(0, 0, width, height)
            NativeEngine.onSurfaceChanged(width, height)
        }

        private fun rect(left: Float, bottom: Float, right: Float, top: Float, r: Float, g: Float, b: Float) {
            val data = floatArrayOf(left,bottom, right,bottom, left,top, right,top)
            vertices.clear(); vertices.put(data); vertices.position(0)
            GLES20.glUseProgram(program)
            GLES20.glEnableVertexAttribArray(position)
            GLES20.glVertexAttribPointer(position, 2, GLES20.GL_FLOAT, false, 0, vertices)
            GLES20.glUniform4f(color, r, g, b, 1f)
            GLES20.glDrawArrays(GLES20.GL_TRIANGLE_STRIP, 0, 4)
            GLES20.glDisableVertexAttribArray(position)
        }

        override fun onDrawFrame(gl: GL10?) {
            phase += 0.008f
            val glow = (sin(phase.toDouble()).toFloat() + 1f) * 0.5f
            GLES20.glClear(GLES20.GL_COLOR_BUFFER_BIT)
            // Sunset sky bands.
            rect(-1f,-1f,1f,1f,0.28f,0.025f,0.32f)
            rect(-1f,-1f,1f,0.05f,0.95f,0.20f,0.07f)
            rect(-1f,-1f,1f,-0.42f,0.12f,0.025f,0.18f)
            // Sun glow and sun disk.
            rect(-0.34f,0.10f,0.34f,0.78f,1f,0.30f + glow*0.12f,0.10f)
            rect(-0.27f,0.17f,0.27f,0.71f,1f,0.72f,0.24f)
            // Stylized Los Santos skyline.
            rect(-0.95f,-0.55f,-0.78f,0.02f,0.12f,0.08f,0.25f)
            rect(-0.72f,-0.55f,-0.54f,0.28f,0.10f,0.07f,0.23f)
            rect(-0.48f,-0.55f,-0.31f,0.10f,0.16f,0.08f,0.27f)
            rect(-0.25f,-0.55f,-0.08f,0.42f,0.12f,0.07f,0.24f)
            rect(-0.02f,-0.55f,0.16f,0.20f,0.17f,0.08f,0.28f)
            rect(0.22f,-0.55f,0.39f,0.33f,0.10f,0.06f,0.22f)
            rect(0.46f,-0.55f,0.64f,0.12f,0.16f,0.07f,0.25f)
            rect(0.70f,-0.55f,0.91f,0.25f,0.11f,0.06f,0.22f)
            // Road / foreground.
            rect(-1f,-1f,1f,-0.57f,0.035f,0.025f,0.07f)
            rect(-0.06f,-0.98f,0.06f,-0.62f,1f,0.62f,0.18f)
        }
    }
}
