package ru.winterrp.launcher

import java.net.DatagramPacket
import java.net.DatagramSocket
import java.net.InetAddress
import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.nio.charset.Charset

/** Ответ сервера на запрос информации (протокол запросов SA:MP / CRMP). */
data class ServerInfo(
    val hostname: String,
    val gamemode: String,
    val players: Int,
    val maxPlayers: Int,
    val passworded: Boolean,
    val pingMs: Long,
)

object ServerQuery {
    private val cp1251: Charset = Charset.forName("windows-1251")

    /** Блокирующий вызов: выполняйте не в UI-потоке. Возвращает null, если сервер не ответил. */
    fun query(host: String, port: Int, timeoutMs: Int = 2500): ServerInfo? {
        return try {
            val addr = InetAddress.getByName(host)
            val ip = addr.address
            if (ip.size != 4) return null

            val req = ByteBuffer.allocate(11).order(ByteOrder.LITTLE_ENDIAN)
            req.put("SAMP".toByteArray(Charsets.US_ASCII))
            req.put(ip)
            req.putShort(port.toShort())
            req.put('i'.code.toByte())

            DatagramSocket().use { socket ->
                socket.soTimeout = timeoutMs
                val started = System.currentTimeMillis()
                socket.send(DatagramPacket(req.array(), 11, addr, port))

                val buf = ByteArray(2048)
                val resp = DatagramPacket(buf, buf.size)
                socket.receive(resp)
                val ping = System.currentTimeMillis() - started

                val bb = ByteBuffer.wrap(buf, 0, resp.length).order(ByteOrder.LITTLE_ENDIAN)
                if (resp.length < 11 + 5) return null
                bb.position(11)
                val passworded = bb.get().toInt() != 0
                val players = bb.short.toInt() and 0xFFFF
                val maxPlayers = bb.short.toInt() and 0xFFFF
                val hostname = readString(bb)
                val gamemode = readString(bb)
                ServerInfo(hostname, gamemode, players, maxPlayers, passworded, ping)
            }
        } catch (e: Exception) {
            null
        }
    }

    private fun readString(bb: ByteBuffer): String {
        if (bb.remaining() < 4) return ""
        val len = bb.int
        if (len <= 0 || len > bb.remaining()) return ""
        val bytes = ByteArray(len)
        bb.get(bytes)
        return String(bytes, cp1251)
    }
}
