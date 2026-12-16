package ru.winterrp.launcher

import android.content.Context
import android.graphics.Canvas
import android.graphics.Paint
import android.util.AttributeSet
import android.view.View
import kotlin.random.Random

/** Лёгкая анимация падающего снега на фоне. */
class SnowView @JvmOverloads constructor(
    context: Context, attrs: AttributeSet? = null,
) : View(context, attrs) {

    private class Flake(var x: Float, var y: Float, val r: Float, val speed: Float, val drift: Float)

    private val paint = Paint(Paint.ANTI_ALIAS_FLAG).apply { color = 0xCCFFFFFF.toInt() }
    private val flakes = ArrayList<Flake>()
    private var lastFrame = 0L

    override fun onSizeChanged(w: Int, h: Int, oldw: Int, oldh: Int) {
        flakes.clear()
        val density = resources.displayMetrics.density
        repeat(90) {
            flakes += Flake(
                Random.nextFloat() * w,
                Random.nextFloat() * h,
                (1f + Random.nextFloat() * 2.5f) * density,
                (20f + Random.nextFloat() * 50f) * density,
                (Random.nextFloat() - 0.5f) * 20f * density,
            )
        }
    }

    override fun onDraw(canvas: Canvas) {
        val now = System.nanoTime()
        val dt = if (lastFrame == 0L) 0f else ((now - lastFrame) / 1e9f).coerceAtMost(0.05f)
        lastFrame = now
        for (f in flakes) {
            f.y += f.speed * dt
            f.x += f.drift * dt
            if (f.y > height) { f.y = -f.r; f.x = Random.nextFloat() * width }
            if (f.x < 0) f.x += width else if (f.x > width) f.x -= width
            canvas.drawCircle(f.x, f.y, f.r, paint)
        }
        postInvalidateOnAnimation()
    }
}
