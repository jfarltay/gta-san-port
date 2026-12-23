package com.matrix.gtasan

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFormat
import android.media.AudioTrack
import android.os.Handler
import android.os.Looper
import kotlin.math.PI
import kotlin.math.exp
import kotlin.math.sin

/**
 * Small synthesized UI sounds. Uses short shaped PCM envelopes rather than
 * ToneGenerator's harsh fixed beep; game audio remains owned by the game mixer.
 */
class UiFeedback(context: Context) {
    private val handler = Handler(Looper.getMainLooper())
    private var enabled = true
    private var level = 65
    private var profile = "Medium"
    private val activeTracks = mutableSetOf<AudioTrack>()

    fun configure(isEnabled: Boolean, soundLevel: Int, mode: String) {
        enabled = isEnabled
        level = soundLevel.coerceIn(0, 100)
        profile = when (mode) {
            "Normal" -> "Normal"
            "Ultra" -> "Ultra"
            else -> "Medium"
        }
    }

    private fun effectiveGain(): Float {
        val modeGain = when (profile) {
            "Normal" -> 0.55f
            "Ultra" -> 0.95f
            else -> 0.75f
        }
        return (level / 100f * modeGain).coerceIn(0f, 1f)
    }

    private fun synthesize(confirm: Boolean): ShortArray {
        val sampleRate = 48_000
        val durationMs = if (confirm) 92 else 38
        val count = sampleRate * durationMs / 1000
        val out = ShortArray(count)
        val gain = effectiveGain() * if (confirm) 0.34f else 0.23f
        for (i in 0 until count) {
            val t = i.toDouble() / sampleRate
            val x = i.toDouble() / count
            val envelope = if (confirm) {
                (1.0 - exp(-x * 26.0)) * exp(-x * 5.4)
            } else {
                (1.0 - exp(-x * 65.0)) * exp(-x * 8.5)
            }
            val sweep = if (confirm) 1180.0 - 260.0 * x else 2050.0 - 720.0 * x
            val fundamental = sin(2.0 * PI * sweep * t)
            val overtone = sin(2.0 * PI * sweep * 1.48 * t) * 0.20
            val second = if (confirm && x > 0.48) {
                sin(2.0 * PI * 1760.0 * t) * 0.22
            } else 0.0
            out[i] = ((fundamental + overtone + second) * envelope * gain * Short.MAX_VALUE)
                .toInt().coerceIn(Short.MIN_VALUE.toInt(), Short.MAX_VALUE.toInt()).toShort()
        }
        return out
    }

    private fun play(confirm: Boolean) {
        if (!enabled || effectiveGain() <= 0.001f) return
        val pcm = synthesize(confirm)
        val format = AudioFormat.Builder()
            .setEncoding(AudioFormat.ENCODING_PCM_16BIT)
            .setSampleRate(48_000)
            .setChannelMask(AudioFormat.CHANNEL_OUT_MONO)
            .build()
        val attributes = AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_ASSISTANCE_SONIFICATION)
            .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
            .build()
        val track = runCatching {
            AudioTrack.Builder()
                .setAudioAttributes(attributes)
                .setAudioFormat(format)
                .setTransferMode(AudioTrack.MODE_STATIC)
                .setBufferSizeInBytes(pcm.size * 2)
                .build()
        }.getOrNull() ?: return
        val written = track.write(pcm, 0, pcm.size, AudioTrack.WRITE_BLOCKING)
        if (written <= 0) {
            track.release()
            return
        }
        synchronized(activeTracks) { activeTracks.add(track) }
        runCatching { track.play() }
        handler.postDelayed({
            runCatching { track.stop() }
            runCatching { track.release() }
            synchronized(activeTracks) { activeTracks.remove(track) }
        }, pcm.size * 1000L / 48_000L + 100L)
    }

    fun playClick() = play(false)
    fun playConfirm() = play(true)

    fun release() {
        handler.removeCallbacksAndMessages(null)
        synchronized(activeTracks) {
            activeTracks.forEach { track ->
                runCatching { track.stop() }
                runCatching { track.release() }
            }
            activeTracks.clear()
        }
    }
}
