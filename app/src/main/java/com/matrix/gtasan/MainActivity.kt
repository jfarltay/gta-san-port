package com.matrix.gtasan

import android.app.Activity
import android.os.Bundle
import android.content.Intent
import android.view.View
import android.view.WindowManager
import android.widget.Button
import android.widget.TextView
import android.widget.Toast

class MainActivity : Activity() {
    @Suppress("DEPRECATION")
    private fun enterImmersiveMode() {
        window.setFlags(
            WindowManager.LayoutParams.FLAG_FULLSCREEN,
            WindowManager.LayoutParams.FLAG_FULLSCREEN
        )
        window.decorView.systemUiVisibility = (
            View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                or View.SYSTEM_UI_FLAG_LAYOUT_STABLE
                or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                or View.SYSTEM_UI_FLAG_FULLSCREEN
            )
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enterImmersiveMode()

        val layout = android.widget.LinearLayout(this).apply {
            orientation = android.widget.LinearLayout.VERTICAL
            setPadding(32, 48, 32, 32)
            setBackgroundColor(android.graphics.Color.rgb(16, 16, 15))
        }
        val title = TextView(this).apply {
            text = "GTA SAN"
            textSize = 40f
            setTextColor(android.graphics.Color.rgb(230, 184, 74))
        }
        val status = TextView(this).apply {
            text = "Android launcher prototype — native game runtime is not integrated yet."
            setTextColor(android.graphics.Color.WHITE)
        }
        val folder = Button(this).apply { text = "Import game folder" }
        val zip = Button(this).apply { text = "Import ZIP archive" }
        val play = Button(this).apply {
            text = "PLAY (runtime pending)"
            setOnClickListener {
                Toast.makeText(this@MainActivity, "Native runtime is not ready yet.", Toast.LENGTH_LONG).show()
            }
        }
        folder.setOnClickListener {
            startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), 71)
        }
        zip.setOnClickListener {
            val i = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                type = "application/zip"
                addCategory(Intent.CATEGORY_OPENABLE)
            }
            startActivityForResult(i, 72)
        }
        layout.addView(title)
        layout.addView(status)
        layout.addView(folder)
        layout.addView(zip)
        layout.addView(play)
        setContentView(layout)
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) enterImmersiveMode()
    }
}
