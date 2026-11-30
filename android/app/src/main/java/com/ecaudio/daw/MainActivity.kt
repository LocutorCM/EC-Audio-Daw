package com.ecaudio.daw

import android.app.Activity
import android.content.Intent
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import android.media.MediaPlayer
import android.net.Uri
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.widget.Toast
import kotlin.math.max
import kotlin.math.min

class MainActivity : Activity() {
    private var player: MediaPlayer? = null
    private lateinit var screen: DawView
    private val audioUris = mutableListOf<Uri>()
    private val audioNames = mutableListOf<String>()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.statusBarColor = Color.rgb(7, 11, 18)
        window.navigationBarColor = Color.rgb(7, 11, 18)
        screen = DawView(this)
        screen.importAction = { openAudioPicker() }
        screen.playAction = { playFirstTrack() }
        screen.stopAction = { stopPlayback() }
        setContentView(screen)
    }

    private fun openAudioPicker() {
        val intent = Intent(Intent.ACTION_OPEN_DOCUMENT).apply {
            addCategory(Intent.CATEGORY_OPENABLE)
            type = "audio/*"
            putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true)
        }
        startActivityForResult(intent, 901)
    }

    @Deprecated("Legacy callback used for compatibility with Android 7+")
    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        super.onActivityResult(requestCode, resultCode, data)
        if (requestCode != 901 || resultCode != RESULT_OK || data == null) return
        val selected = mutableListOf<Uri>()
        data.clipData?.let { clip ->
            for (i in 0 until clip.itemCount) selected.add(clip.getItemAt(i).uri)
        } ?: data.data?.let { selected.add(it) }
        selected.forEach { uri ->
            try { contentResolver.takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION) } catch (_: Exception) {}
            audioUris.add(uri)
            audioNames.add(uri.lastPathSegment?.substringAfterLast('/')?.take(20) ?: "Audio ${audioUris.size}")
        }
        screen.trackNames = audioNames.toList()
        screen.invalidate()
        Toast.makeText(this, "${selected.size} audio file(s) imported", Toast.LENGTH_SHORT).show()
    }

    private fun playFirstTrack() {
        if (audioUris.isEmpty()) {
            Toast.makeText(this, "Import an audio file first", Toast.LENGTH_SHORT).show()
            return
        }
        try {
            player?.release()
            player = MediaPlayer().apply {
                setDataSource(this@MainActivity, audioUris.first())
                setOnPreparedListener { it.start(); screen.playing = true; screen.invalidate() }
                setOnCompletionListener { screen.playing = false; screen.invalidate() }
                setOnErrorListener { _, _, _ ->
                    screen.playing = false
                    Toast.makeText(this@MainActivity, "This audio file could not be played", Toast.LENGTH_LONG).show()
                    true
                }
                prepareAsync()
            }
        } catch (e: Exception) {
            Toast.makeText(this, "Audio error: ${e.localizedMessage}", Toast.LENGTH_LONG).show()
        }
    }

    private fun stopPlayback() {
        player?.let { try { if (it.isPlaying) it.pause(); it.seekTo(0) } catch (_: Exception) {} }
        screen.playing = false
        screen.invalidate()
    }

    override fun onDestroy() {
        player?.release()
        player = null
        super.onDestroy()
    }
}

private class DawView(context: android.content.Context) : View(context) {
    var importAction: (() -> Unit)? = null
    var playAction: (() -> Unit)? = null
    var stopAction: (() -> Unit)? = null
    var trackNames: List<String> = emptyList()
    var playing = false
    private val bg = Color.rgb(7, 11, 18)
    private val panel = Color.rgb(13, 20, 31)
    private val panel2 = Color.rgb(20, 30, 44)
    private val grid = Color.rgb(38, 52, 70)
    private val white = Color.rgb(225, 235, 247)
    private val muted = Color.rgb(119, 137, 160)
    private val cyan = Color.rgb(39, 197, 221)
    private val blue = Color.rgb(66, 139, 232)
    private val violet = Color.rgb(151, 99, 229)
    private val pink = Color.rgb(212, 73, 177)
    private val colors = intArrayOf(cyan, blue, violet, pink, violet, cyan)
    private val paint = Paint(Paint.ANTI_ALIAS_FLAG)
    private var importBounds = RectF()
    private var playBounds = RectF()
    private var stopBounds = RectF()

    private fun box(c: Canvas, r: RectF, color: Int, radius: Float = 8f) {
        paint.style = Paint.Style.FILL; paint.color = color
        c.drawRoundRect(r, radius, radius, paint)
    }
    private fun label(c: Canvas, value: String, x: Float, y: Float, size: Float, color: Int, bold: Boolean = false) {
        paint.style = Paint.Style.FILL; paint.color = color; paint.textSize = size
        paint.typeface = if (bold) Typeface.create("sans-serif", Typeface.BOLD) else Typeface.create("sans-serif", Typeface.NORMAL)
        c.drawText(value, x, y, paint)
    }
    private fun stroke(c: Canvas, x1: Float, y1: Float, x2: Float, y2: Float, color: Int, width: Float = 1f) {
        paint.style = Paint.Style.STROKE; paint.color = color; paint.strokeWidth = width
        c.drawLine(x1, y1, x2, y2, paint); paint.style = Paint.Style.FILL
    }

    override fun onDraw(c: Canvas) {
        super.onDraw(c)
        val w = width.toFloat()
        val h = height.toFloat()
        val compact = w < 720f
        c.drawColor(bg)

        // Transport header, modeled after the supplied desktop reference.
        box(c, RectF(8f, 8f, w - 8f, 72f), panel, 10f)
        box(c, RectF(17f, 19f, 21f, 60f), cyan, 2f)
        label(c, "EC AUDIO", 30f, 37f, 18f, white, true)
        label(c, "DIGITAL AUDIO WORKSTATION", 31f, 54f, 8f, muted)
        importBounds = RectF(w - 112f, 17f, w - 17f, 49f)
        box(c, importBounds, panel2, 7f)
        label(c, "+ IMPORT", importBounds.left + 12f, 38f, 10f, cyan, true)

        playBounds = RectF(16f, 82f, 61f, 119f)
        stopBounds = RectF(68f, 82f, 113f, 119f)
        box(c, playBounds, if (playing) cyan else panel2, 7f)
        box(c, stopBounds, panel2, 7f)
        label(c, if (playing) "Ⅱ" else "▶", 32f, 107f, 16f, white, true)
        label(c, "■", 84f, 106f, 14f, white, true)
        label(c, "124.00", 126f, 98f, 12f, white, true)
        label(c, "BPM   4/4", 126f, 113f, 8f, muted)
        label(c, "48 kHz  ·  24 bit", w - 119f, 99f, 8f, muted)

        val mixerHeight = if (compact) 178f else 218f
        val arrangeTop = 132f
        val arrangeBottom = h - mixerHeight - 18f
        box(c, RectF(8f, arrangeTop, w - 8f, arrangeBottom), panel, 9f)
        label(c, "ARRANGEMENT", 18f, arrangeTop + 20f, 10f, white, true)
        label(c, "01       09       17       25       33       41       49", 18f, arrangeTop + 39f, 8f, muted)
        val shown = if (trackNames.isEmpty()) listOf("DRUMS", "KICK", "PERC LOOP", "BASS", "SYNTH LEAD", "VOCAL") else trackNames
        val laneTop = arrangeTop + 47f
        val count = min(7, shown.size)
        val laneH = max(34f, (arrangeBottom - laneTop - 8f) / max(1, count))
        shown.take(7).forEachIndexed { i, name ->
            val y = laneTop + i * laneH
            if (y + laneH > arrangeBottom) return@forEachIndexed
            box(c, RectF(13f, y, w - 13f, y + laneH - 3f), if (i % 2 == 0) Color.rgb(17, 27, 41) else Color.rgb(14, 23, 36), 3f)
            val color = colors[i % colors.size]
            label(c, name.uppercase().take(14), 20f, y + 14f, 7f, color, true)
            val left = 118f
            val right = w - 23f
            val center = y + laneH * .57f
            paint.color = color
            paint.strokeWidth = 1.3f
            var x = left
            while (x < right) {
                val amp = 3f + ((x.toInt() * 13 + i * 19) % 13)
                c.drawLine(x, center - amp, x, center + amp, paint)
                x += 3f
            }
            stroke(c, left, y + laneH - 3f, right, y + laneH - 3f, grid)
        }

        // Mixer strips with vertical meters.
        val my = h - mixerHeight - 8f
        box(c, RectF(8f, my, w - 8f, h - 8f), panel, 9f)
        label(c, "MIXER", 18f, my + 19f, 10f, white, true)
        val channels = if (compact) 4 else 7
        val gap = 6f
        val channelW = (w - 34f - gap * (channels - 1)) / channels
        repeat(channels) { i ->
            val x = 13f + i * (channelW + gap)
            val r = RectF(x, my + 28f, x + channelW, h - 17f)
            box(c, r, panel2, 5f)
            val color = colors[i % colors.size]
            box(c, RectF(x, r.top, x + channelW, r.top + 3f), color, 1f)
            val name = when {
                i < shown.size -> shown[i]
                i == channels - 1 -> "MASTER"
                else -> "TRACK"
            }
            label(c, name.uppercase().take(8), x + 4f, r.top + 15f, 6.5f, white, true)
            label(c, "EQ  COMP", x + 4f, r.top + 27f, 6f, muted)
            val meterX = x + channelW * .48f
            val meter = RectF(meterX, r.top + 37f, meterX + max(4f, channelW * .17f), r.bottom - 24f)
            box(c, meter, Color.rgb(7, 13, 22), 2f)
            box(c, RectF(meter.left, meter.bottom - meter.height() * .62f, meter.right, meter.bottom), color, 2f)
            label(c, "-6.0", x + 4f, r.bottom - 7f, 6f, muted)
        }
        label(c, if (trackNames.isEmpty()) "READY  ·  IMPORT AUDIO TO BEGIN" else "${trackNames.size} FILE(S) IN SESSION", 16f, h - 1f, 7f, muted)
    }

    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action == MotionEvent.ACTION_UP) {
            val x = event.x
            val y = event.y
            when {
                importBounds.contains(x, y) -> importAction?.invoke()
                playBounds.contains(x, y) -> playAction?.invoke()
                stopBounds.contains(x, y) -> stopAction?.invoke()
            }
            performClick()
            return true
        }
        return true
    }

    override fun performClick(): Boolean {
        super.performClick()
        return true
    }
}
