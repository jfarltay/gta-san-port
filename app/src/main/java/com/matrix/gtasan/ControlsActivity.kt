package com.matrix.gtasan

import android.app.Activity
import android.os.Bundle
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.view.View
import android.view.WindowManager
import android.widget.*

class ControlsActivity : Activity() {
    private val prefs by lazy { getSharedPreferences("gtasan_controls", MODE_PRIVATE) }
    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()
    private fun text(value: String, size: Float = 15f) = TextView(this).apply {
        this.text = value; textSize = size; setTextColor(Color.WHITE)
        setPadding(dp(4), dp(8), dp(4), dp(8))
    }
    private fun card() = LinearLayout(this).apply {
        orientation = LinearLayout.VERTICAL; setPadding(dp(14), dp(12), dp(14), dp(12))
        background = GradientDrawable().apply {
            setColor(Color.rgb(30, 27, 35)); cornerRadius = dp(16).toFloat()
            setStroke(dp(1), Color.rgb(105, 78, 130))
        }
    }
    private fun toggle(parent: LinearLayout, title: String, key: String, default: Boolean) {
        parent.addView(Switch(this).apply {
            text = title; setTextColor(Color.WHITE); isChecked = prefs.getBoolean(key, default)
            setOnCheckedChangeListener { _, value -> prefs.edit().putBoolean(key, value).apply() }
        }, LinearLayout.LayoutParams(-1, dp(52)))
    }
    private fun slider(parent: LinearLayout, title: String, key: String, min: Int, max: Int, initial: Int, suffix: String) {
        val value = text("", 13f); parent.addView(text(title, 16f)); parent.addView(value)
        val seek = SeekBar(this).apply { this.max = max - min; progress = (prefs.getInt(key, initial).coerceIn(min,max)-min) }
        fun show(v: Int) { value.text = "$v$suffix"; prefs.edit().putInt(key,v).apply() }
        show(seek.progress + min)
        seek.setOnSeekBarChangeListener(object: SeekBar.OnSeekBarChangeListener {
            override fun onProgressChanged(bar: SeekBar?, progress: Int, fromUser: Boolean) { show(progress + min) }
            override fun onStartTrackingTouch(bar: SeekBar?) {}
            override fun onStopTrackingTouch(bar: SeekBar?) {}
        })
        parent.addView(seek)
    }
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        @Suppress("DEPRECATION")
        window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION)
        val root = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(dp(16),dp(14),dp(16),dp(20)); setBackgroundColor(Color.rgb(12,10,16)) }
        root.addView(text("GTA SAN • CONTROL SETTINGS", 22f).apply { setTextColor(Color.rgb(240,185,72)); setTypeface(null,Typeface.BOLD) })
        val scroll = ScrollView(this); val body = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }; scroll.addView(body); root.addView(scroll,LinearLayout.LayoutParams(-1,0,1f))
        val motion = card(); body.addView(motion); motion.addView(text("MOTION & GYROSCOPE",17f))
        toggle(motion,"Enable gyroscope aiming","gyro_enabled",true)
        slider(motion,"Gyroscope sensitivity","gyro_sensitivity",10,300,100,"%")
        slider(motion,"Gyroscope smoothing","gyro_smoothing",0,90,35,"%")
        val touch = card(); body.addView(touch,LinearLayout.LayoutParams(-1,-2).apply { topMargin=dp(12) }); touch.addView(text("TOUCH CONTROLS",17f))
        slider(touch,"Virtual joystick size","stick_size",70,150,100,"%")
        slider(touch,"Action button size","button_size",60,180,100,"%")
        slider(touch,"Control opacity","control_opacity",20,100,65,"%")
        toggle(touch,"Show virtual controls","controls_visible",true)
        val layout = card(); body.addView(layout,LinearLayout.LayoutParams(-1,-2).apply { topMargin=dp(12) }); layout.addView(text("BUTTON POSITIONS",17f))
        layout.addView(text("Move each on-screen action button by changing its horizontal and vertical screen position.",13f))
        slider(layout,"Jump button • horizontal","jump_x",5,95,91,"%")
        slider(layout,"Jump button • vertical","jump_y",5,95,78,"%")
        slider(layout,"Action button • horizontal","action_x",5,95,75,"%")
        slider(layout,"Action button • vertical","action_y",5,95,83,"%")
        slider(layout,"Run button • horizontal","run_x",5,95,92,"%")
        slider(layout,"Run button • vertical","run_y",5,95,50,"%")
        layout.addView(Button(this).apply {
            text = "RESET BUTTON POSITIONS"
            setOnClickListener {
                prefs.edit().putInt("jump_x",91).putInt("jump_y",78)
                    .putInt("action_x",75).putInt("action_y",83)
                    .putInt("run_x",92).putInt("run_y",50).apply()
                Toast.makeText(this@ControlsActivity,"Button positions reset. Reopen the game to apply.",Toast.LENGTH_SHORT).show()
            }
        })
        root.addView(Button(this).apply { text="SAVE & RETURN"; setOnClickListener { finish() } },LinearLayout.LayoutParams(-1,dp(54)))
        setContentView(root)
    }
}