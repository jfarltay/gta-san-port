package com.matrix.gtasan

import android.content.Context
import android.media.AudioManager
import android.media.ToneGenerator

/**
 * Lightweight UI-only sound feedback. Does not claim to alter system audio
 * or the upstream game's mixer; the engine audio pipeline will own game DSP.
 */
class UiFeedback(context: Context) {
    private var enabled = true
    private var level = 65
    private var profile = "Medium"
    private var tone: ToneGenerator? = null

    init { tone = ToneGenerator(AudioManager.STREAM_MUSIC, level) }

    fun configure(isEnabled: Boolean, soundLevel: Int, mode: String) {
        enabled = isEnabled
        level = soundLevel.coerceIn(0, 100)
        profile = when (mode) {
            "Normal" -> "Normal"
            "Ultra" -> "Ultra"
            else -> "Medium"
        }
        tone?.release()
        tone = ToneGenerator(AudioManager.STREAM_MUSIC, effectiveLevel())
    }

    private fun effectiveLevel(): Int = when (profile) {
        "Normal" -> (level * 0.65f).toInt()
        "Ultra" -> level
        else -> (level * 0.85f).toInt()
    }.coerceIn(0, 100)

    fun playClick() {
        if (!enabled || effectiveLevel() == 0) return
        tone?.startTone(ToneGenerator.TONE_PROP_BEEP, 32)
    }

    fun playConfirm() {
        if (!enabled || effectiveLevel() == 0) return
        tone?.startTone(ToneGenerator.TONE_PROP_ACK, 55)
    }

    fun release() {
        tone?.release()
        tone = null
    }
}
