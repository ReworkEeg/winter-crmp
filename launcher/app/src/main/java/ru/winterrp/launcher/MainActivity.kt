package ru.winterrp.launcher

import android.app.Activity
import android.app.AlertDialog
import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.graphics.Typeface
import android.net.Uri
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.text.InputType
import android.view.Gravity
import android.view.View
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

    data class Server(val name: String, val host: String, val port: Int)

    private class ServerCard(val server: Server, val root: LinearLayout, val title: TextView, val status: TextView)

    private val io = Executors.newCachedThreadPool()
    private val main = Handler(Looper.getMainLooper())
    private val prefs by lazy { getSharedPreferences("launcher", Context.MODE_PRIVATE) }

    private lateinit var nickname: EditText
    private val cards = ArrayList<ServerCard>()
    private var selected = 0

    private val refresh = object : Runnable {
        override fun run() {
            refreshServers()
            main.postDelayed(this, 15_000)
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        findViewById<TextView>(R.id.title).text = BuildConfig.PROJECT_NAME.uppercase()
        findViewById<TextView>(R.id.version).text = "Лаунчер v${BuildConfig.VERSION_NAME}"
        nickname = findViewById(R.id.nickname)
        nickname.setText(prefs.getString("nick", ""))

        selected = prefs.getInt("server", 0)
        buildServerList()

        findViewById<Button>(R.id.playOnline).setOnClickListener {
            val s = cards.getOrNull(selected)?.server ?: return@setOnClickListener
            connect(s.host, s.port)
        }
        findViewById<Button>(R.id.playSingle).setOnClickListener { playSingle() }
        findViewById<Button>(R.id.playIp).setOnClickListener { showIpDialog() }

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
        prefs.edit().putString("nick", nickname.text.toString().trim()).putInt("server", selected).apply()
    }

    override fun onDestroy() {
        super.onDestroy()
        io.shutdownNow()
    }

    // ---------------------------------------------------------------- серверы

    private fun parseServers(): List<Server> =
        BuildConfig.SERVERS.split(';').mapNotNull { entry ->
            val parts = entry.split('|')
            if (parts.size != 2) return@mapNotNull null
            parseAddress(parts[1].trim())?.let { (h, p) -> Server(parts[0].trim(), h, p) }
        }

    private fun parseAddress(text: String): Pair<String, Int>? {
        val t = text.trim()
        if (t.isEmpty()) return null
        val idx = t.lastIndexOf(':')
        if (idx <= 0) return t to 7777
        val port = t.substring(idx + 1).toIntOrNull() ?: return null
        if (port !in 1..65535) return null
        return t.substring(0, idx) to port
    }

    private fun dp(v: Int) = (v * resources.displayMetrics.density).toInt()

    private fun buildServerList() {
        val container = findViewById<LinearLayout>(R.id.servers)
        val servers = parseServers()
        if (selected >= servers.size) selected = 0

        servers.forEachIndexed { i, server ->
            val root = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setPadding(dp(16), dp(12), dp(16), dp(12))
                isClickable = true
            }
            val title = TextView(this).apply {
                text = server.name
                textSize = 17f
                setTextColor(getColor(R.color.text))
                setTypeface(typeface, Typeface.BOLD)
            }
            val status = TextView(this).apply {
                text = "Проверяем…"
                textSize = 14f
                setTextColor(getColor(R.color.muted))
            }
            val addr = TextView(this).apply {
                text = "${server.host}:${server.port}"
                textSize = 12f
                setTextColor(getColor(R.color.muted))
            }
            root.addView(title)
            root.addView(status)
            root.addView(addr)
            root.setOnClickListener {
                selected = i
                updateSelection()
            }
            val lp = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            lp.topMargin = dp(10)
            container.addView(root, lp)
            cards += ServerCard(server, root, title, status)
        }
        updateSelection()
    }

    private fun updateSelection() {
        cards.forEachIndexed { i, c ->
            c.root.setBackgroundResource(if (i == selected) R.drawable.card_selected else R.drawable.card)
        }
    }

    private fun refreshServers() {
        for (card in cards) {
            io.execute {
                val info = ServerQuery.query(card.server.host, card.server.port)
                main.post {
                    if (info == null) {
                        card.status.text = "● Сервер недоступен"
                        card.status.setTextColor(getColor(R.color.offline))
                    } else {
                        if (info.hostname.isNotBlank()) card.title.text = info.hostname
                        card.status.text = "● Онлайн ${info.players}/${info.maxPlayers}  ·  пинг ${info.pingMs} мс"
                        card.status.setTextColor(getColor(R.color.online))
                    }
                }
            }
        }
    }

    // ---------------------------------------------------------------- запуск

    private fun validNick(): String? {
        val nick = nickname.text.toString().trim()
        if (!Regex("^[A-Za-z]+_[A-Za-z]+$").matches(nick)) {
            Toast.makeText(this, "Ник должен быть в формате Имя_Фамилия (латиницей)", Toast.LENGTH_LONG).show()
            nickname.requestFocus()
            return null
        }
        prefs.edit().putString("nick", nick).apply()
        return nick
    }

    private fun connect(host: String, port: Int) {
        val nick = validNick() ?: return
        val address = "$host:$port"
        val clipboard = getSystemService(Context.CLIPBOARD_SERVICE) as ClipboardManager
        clipboard.setPrimaryClip(ClipData.newPlainText("server", address))

        val pkg = BuildConfig.CLIENT_PACKAGE
        val launch = if (pkg.isNotBlank()) packageManager.getLaunchIntentForPackage(pkg) else null
        if (launch != null) {
            launch.putExtra("nickname", nick)
            launch.putExtra("host", host)
            launch.putExtra("port", port)
            Toast.makeText(this, "Адрес $address скопирован", Toast.LENGTH_SHORT).show()
            startActivity(launch)
            return
        }
        AlertDialog.Builder(this)
            .setTitle("Клиент не установлен")
            .setMessage("Для игры онлайн нужен мобильный клиент CRMP.\n\nАдрес сервера $address скопирован — вставьте его в клиенте после установки.")
            .setPositiveButton("Скачать") { _, _ -> openUrl(BuildConfig.CLIENT_DOWNLOAD_URL) }
            .setNegativeButton("Закрыть", null)
            .show()
    }

    private fun playSingle() {
        val pkg = BuildConfig.SINGLE_PACKAGE
        val launch = if (pkg.isNotBlank()) packageManager.getLaunchIntentForPackage(pkg) else null
        if (launch != null) {
            startActivity(launch)
            return
        }
        AlertDialog.Builder(this)
            .setTitle("Одиночная игра")
            .setMessage("Для одиночной игры нужна GTA: San Andreas из Google Play.\n\nХотите поиграть на своём сервере? Запустите сервер на компьютере в той же Wi-Fi сети и нажмите «Подключиться по IP».")
            .setPositiveButton("Google Play") { _, _ -> openStore(pkg) }
            .setNegativeButton("Закрыть", null)
            .show()
    }

    private fun showIpDialog() {
        val recent = prefs.getString("recent_ip", "") ?: ""
        val input = EditText(this).apply {
            hint = "192.168.0.10:7777"
            setText(recent)
            inputType = InputType.TYPE_CLASS_TEXT or InputType.TYPE_TEXT_VARIATION_URI
            setSingleLine()
        }
        val info = TextView(this).apply {
            text = "Свой сервер на компьютере в той же Wi-Fi сети или любой сервер по адресу."
            setTextColor(getColor(R.color.muted))
            textSize = 13f
        }
        val status = TextView(this).apply {
            textSize = 14f
            setPadding(0, dp(8), 0, 0)
        }
        val box = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(dp(20), dp(8), dp(20), 0)
            addView(info)
            addView(input)
            addView(status)
        }

        val dialog = AlertDialog.Builder(this)
            .setTitle("Подключиться по IP")
            .setView(box)
            .setPositiveButton("Подключиться", null)
            .setNeutralButton("Проверить", null)
            .setNegativeButton("Отмена", null)
            .create()

        dialog.setOnShowListener {
            dialog.getButton(AlertDialog.BUTTON_NEUTRAL).setOnClickListener {
                val addr = parseAddress(input.text.toString())
                if (addr == null) {
                    status.text = "Неверный адрес"
                    status.setTextColor(getColor(R.color.offline))
                    return@setOnClickListener
                }
                status.text = "Проверяем…"
                status.setTextColor(getColor(R.color.muted))
                io.execute {
                    val res = ServerQuery.query(addr.first, addr.second)
                    main.post {
                        if (res == null) {
                            status.text = "● Сервер не отвечает"
                            status.setTextColor(getColor(R.color.offline))
                        } else {
                            status.text = "● ${res.hostname}\nОнлайн ${res.players}/${res.maxPlayers}, пинг ${res.pingMs} мс"
                            status.setTextColor(getColor(R.color.online))
                        }
                    }
                }
            }
            dialog.getButton(AlertDialog.BUTTON_POSITIVE).setOnClickListener {
                val addr = parseAddress(input.text.toString())
                if (addr == null) {
                    status.text = "Неверный адрес"
                    status.setTextColor(getColor(R.color.offline))
                    return@setOnClickListener
                }
                prefs.edit().putString("recent_ip", "${addr.first}:${addr.second}").apply()
                dialog.dismiss()
                connect(addr.first, addr.second)
            }
        }
        dialog.show()
    }

    // ---------------------------------------------------------------- ссылки и новости

    private fun setupLinks() {
        val container = findViewById<LinearLayout>(R.id.links)
        val links = listOf(
            "Сайт" to BuildConfig.SITE_URL,
            "Telegram" to BuildConfig.TELEGRAM_URL,
            "VK" to BuildConfig.VK_URL,
        ).filter { it.second.isNotBlank() }
        if (links.isEmpty()) container.visibility = View.GONE

        for ((label, url) in links) {
            val b = Button(this).apply {
                text = label
                isAllCaps = false
                setTextColor(getColor(R.color.text))
                setBackgroundResource(R.drawable.btn_small)
                setOnClickListener { openUrl(url) }
            }
            val lp = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
            lp.setMargins(dp(4), 0, dp(4), 0)
            container.addView(b, lp)
        }
    }

    private val builtInNews = listOf(
        "Открытие Winter RP" to "Зима пришла в город! Пройдите обучение у инструктора Ивана и получите первую премию.",
        "Работы" to "Грузчик, курьер и водитель автобуса. С каждым уровнем открываются новые профессии.",
    )

    private fun loadNews() {
        val url = BuildConfig.NEWS_URL
        if (url.isBlank()) {
            showNews(builtInNews)
            return
        }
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
                builtInNews
            }
            main.post { showNews(items) }
        }
    }

    private fun showNews(items: List<Pair<String, String>>) {
        val container = findViewById<LinearLayout>(R.id.news)
        container.removeAllViews()
        for ((title, text) in items) {
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                setBackgroundResource(R.drawable.card)
                setPadding(dp(14), dp(12), dp(14), dp(12))
            }
            card.addView(TextView(this).apply {
                this.text = title
                textSize = 16f
                setTextColor(getColor(R.color.text))
                setTypeface(typeface, Typeface.BOLD)
            })
            card.addView(TextView(this).apply {
                this.text = text
                textSize = 14f
                setTextColor(getColor(R.color.muted))
            })
            val lp = LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT)
            lp.topMargin = dp(10)
            container.addView(card, lp)
        }
    }

    private fun openUrl(url: String) {
        if (url.isBlank()) {
            Toast.makeText(this, "Ссылка ещё не настроена", Toast.LENGTH_SHORT).show()
            return
        }
        try {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url)))
        } catch (e: Exception) {
            Toast.makeText(this, "Не удалось открыть ссылку", Toast.LENGTH_SHORT).show()
        }
    }

    private fun openStore(pkg: String) {
        try {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse("market://details?id=$pkg")))
        } catch (e: Exception) {
            openUrl("https://play.google.com/store/apps/details?id=$pkg")
        }
    }
}
