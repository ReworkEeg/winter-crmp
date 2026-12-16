package ru.winterrp.launcher

import android.app.Activity
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.view.ViewGroup
import android.widget.Button
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import org.json.JSONArray
import java.net.HttpURLConnection
import java.net.URL
import java.util.concurrent.Executors

class MainActivity : Activity() {

    private val io = Executors.newSingleThreadExecutor()
    private val main = Handler(Looper.getMainLooper())
    private val prefs by lazy { getSharedPreferences("launcher", Context.MODE_PRIVATE) }

    private lateinit var serverName: TextView
    private lateinit var serverStatus: TextView
    private lateinit var nickname: EditText

    private val refresh = object : Runnable {
        override fun run() {
            refreshServer()
            main.postDelayed(this, 15_000)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        findViewById<TextView>(R.id.title).text = BuildConfig.PROJECT_NAME.uppercase()
        serverName = findViewById(R.id.serverName)
        serverStatus = findViewById(R.id.serverStatus)
        nickname = findViewById(R.id.nickname)

        serverName.text = BuildConfig.PROJECT_NAME
        findViewById<TextView>(R.id.serverAddress).text =
            "${BuildConfig.SERVER_HOST}:${BuildConfig.SERVER_PORT}"
        nickname.setText(prefs.getString("nick", ""))

        findViewById<Button>(R.id.play).setOnClickListener { play() }
        setupLinks()
        loadNews()
    }

    override fun onResume() {
        super.onResume()
        main.post(refresh)
    }

    override fun onPause() {
        super.onPause()
        main.removeCallbacks(refresh)
        prefs.edit().putString("nick", nickname.text.toString().trim()).apply()
    }

    override fun onDestroy() {
        super.onDestroy()
        io.shutdownNow()
    }

    private fun refreshServer() {
        io.execute {
            val info = ServerQuery.query(BuildConfig.SERVER_HOST, BuildConfig.SERVER_PORT)
            main.post {
                if (info == null) {
                    serverStatus.text = "● Сервер недоступен"
                    serverStatus.setTextColor(getColor(R.color.offline))
                } else {
                    if (info.hostname.isNotBlank()) serverName.text = info.hostname
                    serverStatus.text = "● Онлайн: ${info.players} / ${info.maxPlayers}   ·   пинг ${info.pingMs} мс"
                    serverStatus.setTextColor(getColor(R.color.online))
                }
            }
        }
    }

    private fun play() {
        val nick = nickname.text.toString().trim()
        if (!Regex("^[A-Za-z]+_[A-Za-z]+$").matches(nick)) {
            Toast.makeText(this, "Ник должен быть в формате Имя_Фамилия (латиницей)", Toast.LENGTH_LONG).show()
            return
        }
        prefs.edit().putString("nick", nick).apply()

        val address = "${BuildConfig.SERVER_HOST}:${BuildConfig.SERVER_PORT}"
        val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        clipboard.setPrimaryClip(ClipData.newPlainText("server", address))

        val pkg = BuildConfig.CLIENT_PACKAGE
        val launch = if (pkg.isNotBlank()) packageManager.getLaunchIntentForPackage(pkg) else null
        if (launch != null) {
            launch.putExtra("nickname", nick)
            launch.putExtra("host", BuildConfig.SERVER_HOST)
            launch.putExtra("port", BuildConfig.SERVER_PORT)
            Toast.makeText(this, "Адрес $address скопирован", Toast.LENGTH_SHORT).show()
            startActivity(launch)
        } else {
            Toast.makeText(this, "Клиент игры не установлен. Открываю страницу загрузки…", Toast.LENGTH_LONG).show()
            openUrl(BuildConfig.CLIENT_DOWNLOAD_URL)
        }
    }

    private fun setupLinks() {
        val container = findViewById<LinearLayout>(R.id.links)
        val links = listOf(
            "Сайт" to BuildConfig.SITE_URL,
            "Telegram" to BuildConfig.TELEGRAM_URL,
            "VK" to BuildConfig.VK_URL,
        ).filter { it.second.isNotBlank() }

        val pad = (6 * resources.displayMetrics.density).toInt()
        for ((label, url) in links) {
            val b = Button(this).apply {
                text = label
                isAllCaps = false
                setTextColor(getColor(R.color.text))
                setBackgroundResource(R.drawable.btn_small)
                setOnClickListener { openUrl(url) }
            }
            val lp = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
            lp.setMargins(pad, 0, pad, 0)
            container.addView(b, lp)
        }
    }

    private fun loadNews() {
        val url = BuildConfig.NEWS_URL
        if (url.isBlank()) return
        io.execute {
            val items = try {
                val conn = URL(url).openConnection() as HttpURLConnection
                conn.connectTimeout = 5000
                conn.readTimeout = 5000
                val body = conn.inputStream.bufferedReader().use { it.readText() }
                val arr = JSONArray(body)
                (0 until arr.length()).map {
                    val o = arr.getJSONObject(it)
                    o.optString("title") to o.optString("text")
                }
            } catch (e: Exception) {
                emptyList()
            }
            main.post { showNews(items) }
        }
    }

    private fun showNews(items: List<Pair<String, String>>) {
        if (items.isEmpty()) return
        findViewById<TextView>(R.id.newsHeader).visibility = android.view.View.VISIBLE
        val container = findViewById<LinearLayout>(R.id.news)
        val d = resources.displayMetrics.density
        for ((title, text) in items) {
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setBackgroundResource(R.drawable.card)
                setPadding((14 * d).toInt(), (12 * d).toInt(), (14 * d).toInt(), (12 * d).toInt())
            }
            card.addView(TextView(this).apply {
                this.text = title
                textSize = 16f
                setTextColor(getColor(R.color.text))
                setTypeface(typeface, android.graphics.Typeface.BOLD)
            })
            card.addView(TextView(this).apply {
                this.text = text
                textSize = 14f
                setTextColor(getColor(R.color.muted))
            })
            val lp = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            lp.topMargin = (10 * d).toInt()
            container.addView(card, lp)
        }
    }

    private fun openUrl(url: String) {
        if (url.isBlank()) return
        try {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
        } catch (e: Exception) {
            Toast.makeText(this, "Не удалось открыть ссылку", Toast.LENGTH_SHORT).show()
        }
    }
}
