package com.matrix.gtasan

import android.app.Activity
import android.os.Bundle
import android.content.Intent
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.view.View
import android.view.WindowManager
import android.widget.*
import android.content.SharedPreferences

class MainActivity : Activity() {
    private lateinit var prefs: SharedPreferences
    private lateinit var resolution: Spinner
    private lateinit var scale: Spinner
    private lateinit var fps: Spinner
    private lateinit var presetLabel: TextView
    private lateinit var qualityLabel: TextView
    private lateinit var shadows: Switch
    private lateinit var reflections: Switch
    private lateinit var effects: Switch
    private val resolutions = listOf("Device native", "426 × 240", "512 × 288", "640 × 360", "854 × 480", "960 × 540", "1280 × 720", "1600 × 900", "1920 × 1080", "2560 × 1440", "3840 × 2160")
    private val scales = listOf("0.50×", "0.60×", "0.70×", "0.75×", "0.85×", "0.90×", "1.00×", "1.10×", "1.25×", "1.50×", "1.75×", "2.00×")
    private val fpsCaps = listOf("10", "15", "20", "24", "30", "40", "45", "50", "60", "72", "90", "120", "144", "165", "180", "240", "300", "360", "480", "600", "Device maximum")
    private data class Profile(val scale: String, val fps: String, val shadows: Boolean, val reflections: Boolean, val effects: Boolean, val distance: String)
    private val profiles = mapOf(
        "Very Low" to Profile("0.50×", "Device maximum", false, false, false, "Short"),
        "Low" to Profile("0.65×", "60", false, false, true, "Low"),
        "Medium" to Profile("0.85×", "45", true, false, true, "Medium"),
        "High" to Profile("1.25×", "45", true, true, true, "High")
    )
    @Suppress("DEPRECATION")
    private fun immersive() {
        window.setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN, WindowManager.LayoutParams.FLAG_FULLSCREEN)
        window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_LAYOUT_STABLE or View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_FULLSCREEN)
    }
    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()
    private fun panel() = GradientDrawable().apply { setColor(Color.rgb(31, 31, 29)); cornerRadius = dp(16).toFloat(); setStroke(dp(1), Color.rgb(75, 63, 42)) }
    private fun label(value: String, size: Float = 15f, color: Int = Color.WHITE, bold: Boolean = false) = TextView(this).apply { text = value; textSize = size; setTextColor(color); if (bold) setTypeface(null, Typeface.BOLD); setPadding(dp(2), dp(5), dp(2), dp(5)) }
    private fun vertical() = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
    private fun gap(parent: LinearLayout, height: Int = 10) { parent.addView(View(this), LinearLayout.LayoutParams(1, dp(height))) }
    private fun save(key: String, value: String) { prefs.edit().putString(key, value).apply() }
    private fun save(key: String, value: Boolean) { prefs.edit().putBoolean(key, value).apply() }
    private fun addSpinner(parent: LinearLayout, title: String, items: List<String>, saved: String, onPick: (String) -> Unit): Spinner {
        parent.addView(label(title, 14f, Color.LTGRAY, true))
        val s = Spinner(this)
        s.adapter = ArrayAdapter(this, android.R.layout.simple_spinner_dropdown_item, items)
        s.setSelection(items.indexOf(saved).let { if (it < 0) 0 else it })
        s.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onNothingSelected(p: AdapterView<*>?) {}
            override fun onItemSelected(p: AdapterView<*>?, v: View?, position: Int, id: Long) { onPick(items[position]) }
        }
        parent.addView(s, LinearLayout.LayoutParams(-1, dp(48)))
        return s
    }
    private fun addToggle(parent: LinearLayout, title: String, key: String, default: Boolean): Switch {
        return Switch(this).apply {
            text = title; setTextColor(Color.WHITE); isChecked = prefs.getBoolean(key, default)
            setOnCheckedChangeListener { _, value -> save(key, value) }
            parent.addView(this, LinearLayout.LayoutParams(-1, dp(48)))
        }
    }
    private fun pick(spinner: Spinner, value: String) {
        val adapter = spinner.adapter as ArrayAdapter<String>
        val i = adapter.getPosition(value)
        if (i >= 0) spinner.setSelection(i)
    }
    private fun applyProfile(name: String) {
        val p = profiles[name] ?: return
        pick(scale, p.scale); pick(fps, p.fps)
        shadows.isChecked = p.shadows; reflections.isChecked = p.reflections; effects.isChecked = p.effects
        save("preset", name); save("distance", p.distance)
        presetLabel.text = name + " preset selected"
        qualityLabel.text = "World detail: " + p.distance
        Toast.makeText(this, name + " profile saved", Toast.LENGTH_SHORT).show()
    }
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState); immersive()
        prefs = getSharedPreferences("gtasan_graphics", MODE_PRIVATE)
        val root = ScrollView(this).apply { setBackgroundColor(Color.rgb(13, 14, 14)); isFillViewport = true }
        val content = vertical().apply { setPadding(dp(18), dp(18), dp(18), dp(28)) }
        root.addView(content)
        content.addView(ImageView(this).apply { setImageResource(R.drawable.gta_sunset); scaleType = ImageView.ScaleType.CENTER_CROP; contentDescription = "Original San Andreas inspired sunset city artwork" }, LinearLayout.LayoutParams(-1, dp(190)))
        gap(content, 12)
        content.addView(label("GTA SAN", 30f, Color.rgb(240, 185, 72), true))
        content.addView(label("ANDROID PORT  •  GRAPHICS & PERFORMANCE", 11f, Color.LTGRAY, true))
        gap(content, 12)
        val profileCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }
        content.addView(profileCard)
        profileCard.addView(label("GRAPHICS PRESETS", 17f, Color.rgb(240, 185, 72), true))
        presetLabel = label("Choose a quality profile"); profileCard.addView(presetLabel)
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }; profileCard.addView(row)
        listOf("Very Low", "Low", "Medium", "High").forEach { name ->
            row.addView(Button(this).apply { text = name; textSize = 10f; setOnClickListener { applyProfile(name) } }, LinearLayout.LayoutParams(0, dp(48), 1f))
        }
        qualityLabel = label("World detail: Custom", 13f, Color.LTGRAY); profileCard.addView(qualityLabel)
        gap(content)
        val displayCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(displayCard)
        displayCard.addView(label("RESOLUTION", 17f, Color.rgb(240, 185, 72), true))
        resolution = addSpinner(displayCard, "Output resolution", resolutions, prefs.getString("resolution", "Device native") ?: "Device native") { save("resolution", it) }
        scale = addSpinner(displayCard, "Render scale (0.5× to 2.0×)", scales, prefs.getString("scale", "0.75×") ?: "0.75×") { save("scale", it) }
        gap(content)
        val performanceCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(performanceCard)
        performanceCard.addView(label("FRAME RATE & SMOOTHNESS", 17f, Color.rgb(240, 185, 72), true))
        fps = addSpinner(performanceCard, "Frame-rate cap (10–600 FPS)", fpsCaps, prefs.getString("fps", "60") ?: "60") { save("fps", it) }
        addToggle(performanceCard, "Stable frame pacing", "frame_pacing", true)
        addToggle(performanceCard, "Dynamic resolution scaling", "dynamic_resolution", true)
        addToggle(performanceCard, "Stream textures to reduce RAM spikes", "texture_streaming", true)
        gap(content)
        val detailCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(detailCard)
        detailCard.addView(label("ADVANCED GRAPHICS", 17f, Color.rgb(240, 185, 72), true))
        shadows = addToggle(detailCard, "Shadows", "shadows", false)
        reflections = addToggle(detailCard, "Reflections", "reflections", false)
        effects = addToggle(detailCard, "Post-processing effects", "effects", true)
        addSpinner(detailCard, "Texture quality", listOf("Low", "Medium", "High", "Ultra"), prefs.getString("textures", "Medium") ?: "Medium") { save("textures", it) }
        addSpinner(detailCard, "View distance", listOf("Short", "Low", "Medium", "High", "Ultra"), prefs.getString("distance", "Medium") ?: "Medium") { save("distance", it) }
        addSpinner(detailCard, "Anti-aliasing", listOf("Off", "FXAA", "2×", "4×", "8×"), prefs.getString("aa", "Off") ?: "Off") { save("aa", it) }
        gap(content)
        val importCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(importCard)
        importCard.addView(label("GAME DATA", 17f, Color.rgb(240, 185, 72), true))
        importCard.addView(label("Import your own compatible PC game folder or ZIP. Native runtime integration is still in progress.", 13f, Color.LTGRAY))
        val importRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }; importCard.addView(importRow)
        importRow.addView(Button(this).apply { text = "Import folder"; setOnClickListener { startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), 71) } }, LinearLayout.LayoutParams(0, dp(52), 1f))
        importRow.addView(Button(this).apply { text = "Import ZIP"; setOnClickListener { val i = Intent(Intent.ACTION_OPEN_DOCUMENT).apply { type = "application/zip"; addCategory(Intent.CATEGORY_OPENABLE) }; startActivityForResult(i, 72) } }, LinearLayout.LayoutParams(0, dp(52), 1f))
        val nativeStatus = try { NativeEngine.getStatus() } catch (error: UnsatisfiedLinkError) { "Native bridge failed to load: ${error.message}" }
        content.addView(label("NATIVE STATUS: " + nativeStatus, 11f, Color.LTGRAY))
        content.addView(Button(this).apply { text = "PLAY  •  GAME ENGINE NOT INTEGRATED"; setOnClickListener { Toast.makeText(this@MainActivity, nativeStatus, Toast.LENGTH_LONG).show() } }, LinearLayout.LayoutParams(-1, dp(58)))
        content.addView(label("Preferences are stored locally. They become active in-game after the native renderer is connected and tested.", 11f, Color.GRAY))
        setContentView(root)
    }
    override fun onWindowFocusChanged(hasFocus: Boolean) { super.onWindowFocusChanged(hasFocus); if (hasFocus) immersive() }
}
