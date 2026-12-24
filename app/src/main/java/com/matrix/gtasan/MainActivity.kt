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
import android.widget.FrameLayout
import android.content.SharedPreferences
import android.media.AudioManager
import android.animation.ObjectAnimator
import android.animation.AnimatorSet
import android.animation.ValueAnimator
import android.view.animation.AccelerateDecelerateInterpolator
import android.view.animation.OvershootInterpolator

class MainActivity : Activity() {
    private lateinit var prefs: SharedPreferences
    private var language = "en"
    private lateinit var heroArt: ImageView
    private lateinit var gameDataStatus: TextView
    private lateinit var folderImportButton: Button
    private lateinit var zipImportButton: Button
    private lateinit var importProgressBar: ProgressBar
    private lateinit var importProgressLabel: TextView
    private var importInProgress = false
    private var importStartedAt = 0L
    private var importPercent = 0
    private var importPhase = "Waiting"
    private val importTimerHandler = android.os.Handler(android.os.Looper.getMainLooper())
    private val importTimer = object : Runnable {
        override fun run() {
            if (!importInProgress || !::importProgressLabel.isInitialized) return
            val elapsed = ((android.os.SystemClock.elapsedRealtime() - importStartedAt) / 1000L)
                .coerceAtLeast(0L)
            importProgressLabel.text = "$importPhase • $importPercent% • ${formatImportTime(elapsed)}"
            importTimerHandler.postDelayed(this, 1000L)
        }
    }
    private fun formatImportTime(seconds: Long): String =
        String.format(java.util.Locale.US, "%02d:%02d", seconds / 60, seconds % 60)
    private lateinit var uiFeedback: UiFeedback
    private lateinit var audioManager: AudioManager
    private fun tr(key: String): String {
        val all = mapOf(
            "ar" to mapOf("title" to "GTA SAN", "subtitle" to "نسخة أندرويد • الرسومات والأداء", "language" to "اللغة", "presets" to "إعدادات الرسومات", "choose" to "اختر جودة الرسومات", "resolution" to "دقة العرض", "output" to "دقة الشاشة", "scale" to "مقياس التصيير", "fps" to "معدل الإطارات والسلاسة", "cap" to "حد معدل الإطارات", "advanced" to "إعدادات الرسومات المتقدمة", "game" to "ملفات اللعبة", "folder" to "استيراد مجلد", "zip" to "استيراد ZIP", "play" to "ابدأ GTA San Andreas", "about" to "محرك SA-MODERN الأصلي • تكامل أندرويد قيد التحقق"),
            "en" to mapOf("title" to "GTA SAN", "subtitle" to "ANDROID PORT • GRAPHICS & PERFORMANCE", "language" to "Language", "presets" to "GRAPHICS PRESETS", "choose" to "Choose a quality profile", "resolution" to "RESOLUTION", "output" to "Output resolution", "scale" to "Render scale", "fps" to "FRAME RATE & SMOOTHNESS", "cap" to "Frame-rate cap", "advanced" to "ADVANCED GRAPHICS", "game" to "GAME DATA", "folder" to "Import folder", "zip" to "Import ZIP", "play" to "PLAY GTA SAN ANDREAS", "about" to "SA-MODERN Game Core • Android integration validation"),
            "es" to mapOf("title" to "GTA SAN", "subtitle" to "PUERTO ANDROID • GRÁFICOS Y RENDIMIENTO", "language" to "Idioma", "presets" to "PERFILES GRÁFICOS", "choose" to "Elige calidad", "resolution" to "RESOLUCIÓN", "output" to "Resolución de salida", "scale" to "Escala de renderizado", "fps" to "FPS Y FLUIDEZ", "cap" to "Límite de FPS", "advanced" to "GRÁFICOS AVANZADOS", "game" to "DATOS DEL JUEGO", "folder" to "Importar carpeta", "zip" to "Importar ZIP", "play" to "JUGAR • MOTOR EN PROGRESO", "about" to "Motor nativo aún no integrado"),
            "fr" to mapOf("title" to "GTA SAN", "subtitle" to "PORT ANDROID • GRAPHIQUES ET PERFORMANCES", "language" to "Langue", "presets" to "PROFILS GRAPHIQUES", "choose" to "Choisir la qualité", "resolution" to "RÉSOLUTION", "output" to "Résolution de sortie", "scale" to "Échelle de rendu", "fps" to "FPS ET FLUIDITÉ", "cap" to "Limite FPS", "advanced" to "GRAPHIQUES AVANCÉS", "game" to "DONNÉES DU JEU", "folder" to "Importer dossier", "zip" to "Importer ZIP", "play" to "JOUER • MOTEUR EN COURS", "about" to "Moteur non intégré"),
            "tr" to mapOf("title" to "GTA SAN", "subtitle" to "ANDROID PORTU • GRAFİK VE PERFORMANS", "language" to "Dil", "presets" to "GRAFİK PROFİLLERİ", "choose" to "Kalite profili seç", "resolution" to "ÇÖZÜNÜRLÜK", "output" to "Çıkış çözünürlüğü", "scale" to "İşleme ölçeği", "fps" to "KARE HIZI VE AKICILIK", "cap" to "FPS sınırı", "advanced" to "GELİŞMİŞ GRAFİKLER", "game" to "OYUN VERİLERİ", "folder" to "Klasör aktar", "zip" to "ZIP aktar", "play" to "OYNA • MOTOR GELİŞTİRİLİYOR", "about" to "Motor henüz entegre değil"),
            "fa" to mapOf("title" to "GTA SAN", "subtitle" to "نسخه اندروید • گرافیک و عملکرد", "language" to "زبان", "presets" to "تنظیمات گرافیکی", "choose" to "کیفیت را انتخاب کنید", "resolution" to "وضوح تصویر", "output" to "وضوح خروجی", "scale" to "مقیاس رندر", "fps" to "نرخ فریم و روانی", "cap" to "محدودیت فریم", "advanced" to "گرافیک پیشرفته", "game" to "داده‌های بازی", "folder" to "وارد کردن پوشه", "zip" to "وارد کردن ZIP", "play" to "اجرا • موتور در حال توسعه", "about" to "موتور هنوز ادغام نشده"),
            "ur" to mapOf("title" to "GTA SAN", "subtitle" to "اینڈرائیڈ پورٹ • گرافکس اور کارکردگی", "language" to "زبان", "presets" to "گرافکس پروفائلز", "choose" to "معیار منتخب کریں", "resolution" to "ریزولوشن", "output" to "آؤٹ پٹ ریزولوشن", "scale" to "رینڈر اسکیل", "fps" to "فریم ریٹ اور روانی", "cap" to "فریم حد", "advanced" to "ایڈوانس گرافکس", "game" to "گیم ڈیٹا", "folder" to "فولڈر درآمد کریں", "zip" to "ZIP درآمد کریں", "play" to "کھیلیں • انجن زیر تکمیل", "about" to "انجن ابھی شامل نہیں"),
            "ru" to mapOf("title" to "GTA SAN", "subtitle" to "ANDROID PORT • ГРАФИКА И ПРОИЗВОДИТЕЛЬНОСТЬ", "language" to "Язык", "presets" to "ПРОФИЛИ ГРАФИКИ", "choose" to "Выберите качество", "resolution" to "РАЗРЕШЕНИЕ", "output" to "Выходное разрешение", "scale" to "Масштаб рендеринга", "fps" to "ЧАСТОТА КАДРОВ", "cap" to "Ограничение FPS", "advanced" to "РАСШИРЕННАЯ ГРАФИКА", "game" to "ДАННЫЕ ИГРЫ", "folder" to "Импорт папки", "zip" to "Импорт ZIP", "play" to "ИГРАТЬ • ДВИЖОК В РАЗРАБОТКЕ", "about" to "Движок ещё не интегрирован")
        )
        return all[language]?.get(key) ?: all["en"]?.get(key) ?: key
    }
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
    private fun animateEntrance(group: android.view.ViewGroup) {
        for (i in 0 until group.childCount) {
            val child = group.getChildAt(i)
            child.alpha = 0f
            child.translationY = dp(22).toFloat()
            child.animate().alpha(1f).translationY(0f).setStartDelay((i * 65L).coerceAtMost(900L)).setDuration(620).setInterpolator(OvershootInterpolator(0.82f)).start()
            if (child is android.view.ViewGroup) animateEntrance(child)
            if (child is Button) child.setOnTouchListener { view, event ->
                when (event.actionMasked) {
                    android.view.MotionEvent.ACTION_DOWN -> { uiFeedback.playClick(); view.animate().scaleX(0.94f).scaleY(0.92f).translationZ(dp(3).toFloat()).setDuration(75).setInterpolator(AccelerateDecelerateInterpolator()).start() }
                    android.view.MotionEvent.ACTION_UP, android.view.MotionEvent.ACTION_CANCEL -> view.animate().scaleX(1f).scaleY(1f).translationZ(0f).setDuration(280).setInterpolator(OvershootInterpolator(1.7f)).start()
                }
                false
            }
        }
    }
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
        audioManager = getSystemService(AUDIO_SERVICE) as AudioManager
        uiFeedback = UiFeedback(this).also { it.configure(prefs.getBoolean("ui_sounds", true), prefs.getInt("ui_sound_level", 65), prefs.getString("audio_mode", "Medium") ?: "Medium") }
        language = prefs.getString("language", "en") ?: "en"
        val stage = FrameLayout(this)
        val backdrop = ImageView(this).apply { setImageResource(R.drawable.gta_san_clean_bg); scaleType = ImageView.ScaleType.CENTER_CROP; contentDescription = "Los Santos animated launcher backdrop" }
        stage.addView(backdrop, FrameLayout.LayoutParams(-1, -1))
        val shade = View(this).apply { background = GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(0x44060012, 0x99060012.toInt(), 0xDD05030A.toInt())) }
        stage.addView(shade, FrameLayout.LayoutParams(-1, -1))
        val root = ScrollView(this).apply { setBackgroundColor(Color.TRANSPARENT); isFillViewport = true; overScrollMode = View.OVER_SCROLL_NEVER }
        val content = vertical().apply { setPadding(dp(18), dp(18), dp(18), dp(28)); setBackgroundColor(Color.TRANSPARENT) }
        root.addView(content)
        stage.addView(root, FrameLayout.LayoutParams(-1, -1))
        ObjectAnimator.ofFloat(backdrop, View.SCALE_X, 1.0f, 1.09f).apply { duration = 18000; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator(); start() }
        ObjectAnimator.ofFloat(backdrop, View.SCALE_Y, 1.0f, 1.09f).apply { duration = 18000; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator(); start() }
        ObjectAnimator.ofFloat(backdrop, View.TRANSLATION_X, -dp(8).toFloat(), dp(8).toFloat()).apply { duration = 12000; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator(); start() }
        heroArt = ImageView(this).apply { visibility = View.GONE; contentDescription = "Los Santos background is animated behind the controls" };
        val artX = ObjectAnimator.ofFloat(heroArt, View.SCALE_X, 1f, 1.045f).apply { duration = 9000; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator() }; val artY = ObjectAnimator.ofFloat(heroArt, View.SCALE_Y, 1f, 1.045f).apply { duration = 9000; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator() }; AnimatorSet().apply { playTogether(artX, artY); start() }
        gap(content, 12)
        content.addView(label(tr("title"), 30f, Color.rgb(240, 185, 72), true).apply { alpha = 0f; animate().alpha(1f).translationY(0f).setDuration(850).start() })
        val langItems = listOf("English" to "en", "العربية" to "ar", "Español" to "es", "Français" to "fr", "Türkçe" to "tr", "فارسی" to "fa", "اردو" to "ur", "Русский" to "ru")
        val langSpinner = Spinner(this).apply { adapter = ArrayAdapter(this@MainActivity, android.R.layout.simple_spinner_dropdown_item, langItems.map { it.first }); setSelection(langItems.indexOfFirst { it.second == language }.coerceAtLeast(0)); onItemSelectedListener = object : AdapterView.OnItemSelectedListener { override fun onNothingSelected(parent: AdapterView<*>?) {}; override fun onItemSelected(parent: AdapterView<*>?, view: View?, position: Int, id: Long) { val code = langItems[position].second; if (code != language) { prefs.edit().putString("language", code).apply(); recreate() } } } }
        content.addView(label(tr("language"), 13f, Color.LTGRAY, true)); content.addView(langSpinner, LinearLayout.LayoutParams(-1, dp(44)))
        content.addView(label(tr("subtitle"), 11f, Color.LTGRAY, true))
        gap(content, 12)
        val profileCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }
        content.addView(profileCard)
        profileCard.addView(label(tr("presets"), 17f, Color.rgb(240, 185, 72), true))
        presetLabel = label(tr("choose")); profileCard.addView(presetLabel)
        val row = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }; profileCard.addView(row)
        listOf("Very Low", "Low", "Medium", "High").forEach { name ->
            row.addView(Button(this).apply { text = name; textSize = 10f; setOnClickListener { applyProfile(name) } }, LinearLayout.LayoutParams(0, dp(48), 1f))
        }
        qualityLabel = label("World detail: Custom", 13f, Color.LTGRAY); profileCard.addView(qualityLabel)
        gap(content)
        val displayCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(displayCard)
        displayCard.addView(label(tr("resolution"), 17f, Color.rgb(240, 185, 72), true))
        resolution = addSpinner(displayCard, tr("output"), resolutions, prefs.getString("resolution", "Device native") ?: "Device native") { save("resolution", it) }
        scale = addSpinner(displayCard, tr("scale"), scales, prefs.getString("scale", "0.75×") ?: "0.75×") { save("scale", it) }
        gap(content)
        val performanceCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(performanceCard)
        performanceCard.addView(label(tr("fps"), 17f, Color.rgb(240, 185, 72), true))
        fps = addSpinner(performanceCard, tr("cap"), fpsCaps, prefs.getString("fps", "60") ?: "60") { save("fps", it) }
        addToggle(performanceCard, "Stable frame pacing", "frame_pacing", true)
        addToggle(performanceCard, "Dynamic resolution scaling", "dynamic_resolution", true)
        addToggle(performanceCard, "Stream textures to reduce RAM spikes", "texture_streaming", true)
        gap(content)
        val detailCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(detailCard)
        detailCard.addView(label(tr("advanced"), 17f, Color.rgb(240, 185, 72), true))
        shadows = addToggle(detailCard, "Shadows", "shadows", false)
        reflections = addToggle(detailCard, "Reflections", "reflections", false)
        effects = addToggle(detailCard, "Post-processing effects", "effects", true)
        addSpinner(detailCard, "Texture quality", listOf("Low", "Medium", "High", "Ultra"), prefs.getString("textures", "Medium") ?: "Medium") { save("textures", it) }
        addSpinner(detailCard, "View distance", listOf("Short", "Low", "Medium", "High", "Ultra"), prefs.getString("distance", "Medium") ?: "Medium") { save("distance", it) }
        addSpinner(detailCard, "Anti-aliasing", listOf("Off", "FXAA", "2×", "4×", "8×"), prefs.getString("aa", "Off") ?: "Off") { save("aa", it) }
        gap(content)
        // Audio and tactile-feel controls are part of the Android host UI, not a claim of system-wide DSP.
        val audioCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }
        content.addView(audioCard)
        audioCard.addView(label(if (language == "ar") "الصوت واستجابة الواجهة" else "AUDIO & TOUCH FEEDBACK", 17f, Color.rgb(240, 185, 72), true))
        addToggle(audioCard, if (language == "ar") "مؤثرات ضغط الأزرار" else "Button and menu sound effects", "ui_sounds", true).setOnCheckedChangeListener { _, enabled ->
            save("ui_sounds", enabled)
            uiFeedback.configure(enabled, prefs.getInt("ui_sound_level", 65), prefs.getString("audio_mode", "Medium") ?: "Medium")
            if (enabled) uiFeedback.playConfirm()
        }
        addSpinner(audioCard, if (language == "ar") "نمط المؤثرات الصوتية" else "Sound feedback profile",
            listOf("Normal", "Medium", "Ultra"), prefs.getString("audio_mode", "Medium") ?: "Medium") {
            save("audio_mode", it)
            uiFeedback.configure(prefs.getBoolean("ui_sounds", true), prefs.getInt("ui_sound_level", 65), it)
            uiFeedback.playConfirm()
        }
        audioCard.addView(label(if (language == "ar") "مستوى صوت الوسائط في الجهاز" else "Device media volume", 13f, Color.LTGRAY, true))
        val maxVolume = audioManager.getStreamMaxVolume(AudioManager.STREAM_MUSIC).coerceAtLeast(1)
        val volumeBar = SeekBar(this).apply {
            max = maxVolume
            progress = audioManager.getStreamVolume(AudioManager.STREAM_MUSIC).coerceIn(0, maxVolume)
            setOnSeekBarChangeListener(object : SeekBar.OnSeekBarChangeListener {
                override fun onProgressChanged(bar: SeekBar?, value: Int, fromUser: Boolean) {
                    if (fromUser) audioManager.setStreamVolume(AudioManager.STREAM_MUSIC, value, 0)
                }
                override fun onStartTrackingTouch(bar: SeekBar?) {}
                override fun onStopTrackingTouch(bar: SeekBar?) { uiFeedback.playConfirm() }
            })
        }
        audioCard.addView(volumeBar, LinearLayout.LayoutParams(-1, dp(44)))
        val volumeRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
        val down = Button(this).apply { text = if (language == "ar") "خفض الصوت −" else "VOLUME −"; isAllCaps = false
            setOnClickListener { audioManager.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_LOWER, 0); volumeBar.progress = audioManager.getStreamVolume(AudioManager.STREAM_MUSIC) } }
        val up = Button(this).apply { text = if (language == "ar") "رفع الصوت +" else "VOLUME +"; isAllCaps = false
            setOnClickListener { audioManager.adjustStreamVolume(AudioManager.STREAM_MUSIC, AudioManager.ADJUST_RAISE, 0); volumeBar.progress = audioManager.getStreamVolume(AudioManager.STREAM_MUSIC) } }
        volumeRow.addView(down, LinearLayout.LayoutParams(0, dp(48), 1f))
        volumeRow.addView(up, LinearLayout.LayoutParams(0, dp(48), 1f))
        audioCard.addView(volumeRow)
        audioCard.addView(label(if (language == "ar") "ملاحظة: مستوى الوسائط يتبع حد الجهاز؛ أنماط الصوت تضبط مؤثرات الواجهة حالياً." else "Note: media volume follows Android's device limit; profiles currently tune app UI feedback.", 11f, Color.GRAY))
        gap(content)
        val importCard = vertical().apply { background = panel(); setPadding(dp(14), dp(12), dp(14), dp(12)) }; content.addView(importCard)
        importCard.addView(label(tr("game"), 17f, Color.rgb(240, 185, 72), true))
        importCard.addView(label("Import your compatible GTA San Andreas PC 1.0 folder or ZIP. The native game frontend starts after the data and renderer pass validation.", 13f, Color.LTGRAY))
        gameDataStatus = label("GAME DATA: " + GameDataStatus.inspect(java.io.File(filesDir, "game-data")), 12f, Color.rgb(255, 205, 90), true)
        importCard.addView(gameDataStatus)
        importProgressLabel = label("IMPORT: 0% • 00:00", 12f, Color.rgb(110, 230, 180), true)
        importCard.addView(importProgressLabel)
        importProgressBar = ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal).apply {
            max = 100
            progress = 0
            isIndeterminate = false
        }
        importCard.addView(importProgressBar, LinearLayout.LayoutParams(-1, dp(10)).apply {
            topMargin = dp(6)
            bottomMargin = dp(8)
        })
        val importRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }; importCard.addView(importRow)
        folderImportButton = Button(this).apply {
            text = tr("folder")
            setOnClickListener {
                if (!importInProgress) startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), 71)
            }
        }
        zipImportButton = Button(this).apply {
            text = tr("zip")
            setOnClickListener {
                if (!importInProgress) {
                    val i = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
                        type = "application/zip"
                        addCategory(Intent.CATEGORY_OPENABLE)
                    }
                    startActivityForResult(i, 72)
                }
            }
        }
        importRow.addView(folderImportButton, LinearLayout.LayoutParams(0, dp(52), 1f))
        importRow.addView(zipImportButton, LinearLayout.LayoutParams(0, dp(52), 1f))
        val nativeStatus = try { NativeEngine.getStatus() } catch (error: UnsatisfiedLinkError) { "Native bridge failed to load: ${error.message}" }
        content.addView(label("NATIVE STATUS: " + nativeStatus, 11f, Color.LTGRAY))
        content.addView(Button(this).apply {
            text = tr("play")
            setOnClickListener {
                val readiness = GameDataStatus.inspect(java.io.File(filesDir, "game-data"))
                gameDataStatus.text = "GAME DATA: $readiness"
                if (!readiness.startsWith("Ready")) {
                    Toast.makeText(this@MainActivity,
                        if (language == "ar") "استورد مجلد GTA San Andreas PC متوافق أولاً" else "Import a compatible GTA San Andreas PC folder first",
                        Toast.LENGTH_LONG).show()
                    root.post { root.smoothScrollTo(0, (importCard.top - dp(12)).coerceAtLeast(0)) }
                    return@setOnClickListener
                }
                startActivity(Intent(this@MainActivity, GameRenderActivity::class.java))
            }
        }, LinearLayout.LayoutParams(-1, dp(58)))
        content.addView(Button(this).apply { text = if (language == "ar") "إعدادات أزرار التحكم والجيروسكوب" else "TOUCH & GYROSCOPE CONTROLS"; setOnClickListener { startActivity(Intent(this@MainActivity, ControlsActivity::class.java)) } }, LinearLayout.LayoutParams(-1, dp(54)))
        content.addView(label(tr("about"), 11f, Color.GRAY))

        // Independent native menu controls, no text baked into the background artwork.
        val menuPanel = vertical().apply {
            background = GradientDrawable().apply {
                setColor(0xB80A0712.toInt())
                cornerRadius = dp(18).toFloat()
                setStroke(dp(1), 0xAAE040FB.toInt())
            }
            setPadding(dp(12), dp(10), dp(12), dp(10))
        }
        menuPanel.addView(label("LOS SANTOS  •  MATRIX PORT", 13f, Color.rgb(255, 205, 90), true))
        fun menuButton(caption: String, target: View, accent: Int, symbol: String) {
            val b = Button(this).apply {
                text = symbol + "   " + caption
                textSize = 14f
                isAllCaps = false
                setTextColor(Color.WHITE)
                background = GradientDrawable().apply {
                    setColor(0xCC160F20.toInt())
                    cornerRadius = dp(12).toFloat()
                    setStroke(dp(2), accent)
                }
                elevation = dp(5).toFloat()
                setOnClickListener {
                    root.post { root.smoothScrollTo(0, (target.top - dp(12)).coerceAtLeast(0)) }
                    animate().scaleX(0.96f).scaleY(0.94f).setDuration(90).withEndAction {
                        animate().scaleX(1f).scaleY(1f).setDuration(260).setInterpolator(OvershootInterpolator(2.0f)).start()
                    }.start()
                }
            }
            menuPanel.addView(b, LinearLayout.LayoutParams(-1, dp(48)).apply { bottomMargin = dp(5) })
            ObjectAnimator.ofFloat(b, View.TRANSLATION_X, -dp(3).toFloat(), dp(3).toFloat()).apply {
                duration = 2400L + menuPanel.childCount * 170L
                repeatCount = ValueAnimator.INFINITE
                repeatMode = ValueAnimator.REVERSE
                interpolator = AccelerateDecelerateInterpolator()
                start()
            }
        }
        menuButton(tr("play"), importCard, Color.rgb(40, 255, 90), "▶")
        menuButton(tr("presets"), profileCard, Color.rgb(0, 210, 255), "◈")
        menuButton(tr("fps"), performanceCard, Color.rgb(255, 190, 40), "⚡")
        menuButton(if (language == "ar") "الصوت واللمس" else "AUDIO & TOUCH", audioCard, Color.rgb(255, 90, 120), "♫")
        menuButton(tr("advanced"), detailCard, Color.rgb(210, 40, 255), "⚙")
        menuButton(tr("language"), langSpinner, Color.rgb(0, 220, 190), "文")
        content.addView(menuPanel, 2)
        menuPanel.alpha = 0f
        menuPanel.translationY = dp(26).toFloat()
        menuPanel.animate().alpha(1f).translationY(0f).setDuration(900).setInterpolator(OvershootInterpolator(0.7f)).start()

        setContentView(stage)
        root.alpha = 0f; root.animate().alpha(1f).setDuration(650).start()
        animateEntrance(content)
        ObjectAnimator.ofFloat(shade, View.ALPHA, 0.82f, 1f).apply { duration = 4200; repeatCount = ValueAnimator.INFINITE; repeatMode = ValueAnimator.REVERSE; interpolator = AccelerateDecelerateInterpolator(); start() }
    }
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (resultCode != RESULT_OK || data?.data == null) return
        val uri = data.data!!
        if (importInProgress) return
        importInProgress = true
        importStartedAt = android.os.SystemClock.elapsedRealtime()
        importPercent = 0
        importPhase = if (requestCode == 71) "Scanning selected folder" else "Extracting ZIP"
        importProgressBar.progress = 0
        importProgressLabel.text = "$importPhase • 0% • 00:00"
        importTimerHandler.removeCallbacks(importTimer)
        importTimerHandler.post(importTimer)
        folderImportButton.isEnabled = false
        zipImportButton.isEnabled = false
        gameDataStatus.text = "GAME DATA: Importing and validating..."
        Thread {
            val result = try {
                when (requestCode) {
                    71 -> GameDataImporter.importFolder(this, uri) { percent, copied, total, phase ->
                        runOnUiThread {
                            importPercent = percent
                            importPhase = if (total > 0L) {
                                "$phase • ${android.text.format.Formatter.formatFileSize(this, copied)} / ${android.text.format.Formatter.formatFileSize(this, total)}"
                            } else phase
                            importProgressBar.progress = percent
                        }
                    }
                    72 -> GameDataImporter.importZip(this, uri)
                    else -> "Unsupported import type"
                }
            } catch (error: Exception) {
                "Import failed: ${error.message ?: error.javaClass.simpleName}"
            }
            runOnUiThread {
                importInProgress = false
                importTimerHandler.removeCallbacks(importTimer)
                folderImportButton.isEnabled = true
                zipImportButton.isEnabled = true
                val succeeded = result.startsWith("Validated:")
                importPercent = if (succeeded) 100 else importPercent
                importProgressBar.progress = importPercent
                val elapsed = ((android.os.SystemClock.elapsedRealtime() - importStartedAt) / 1000L)
                    .coerceAtLeast(0L)
                importPhase = if (succeeded) "Import complete" else "Import failed"
                importProgressLabel.text = "$importPhase • $importPercent% • ${formatImportTime(elapsed)}"
                gameDataStatus.text = "GAME DATA: " + GameDataStatus.inspect(java.io.File(filesDir, "game-data"))
                Toast.makeText(this, result, Toast.LENGTH_LONG).show()
            }
        }.start()
    }
    override fun onDestroy() { uiFeedback.release(); super.onDestroy() }
    override fun onWindowFocusChanged(hasFocus: Boolean) { super.onWindowFocusChanged(hasFocus); if (hasFocus) immersive() }
}
