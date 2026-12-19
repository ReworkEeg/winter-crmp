// ===================== Утилиты =====================

new DB:gDB;

stock PlayerName(playerid)
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);
    return name;
}

stock DbExec(const q[])
{
    new DBResult:r = db_query(gDB, q);
    if (r) db_free_result(r);
}

// Экранирование одинарных кавычек для SQLite.
stock SqlEscape(const src[], dest[], size = sizeof dest)
{
    new j = 0;
    for (new i = 0; src[i] != '\0' && j < size - 2; i++)
    {
        if (src[i] == '\'') dest[j++] = '\'';
        dest[j++] = src[i];
    }
    dest[j] = '\0';
}

// Солёный итеративный хеш (в 0.3e нет встроенного SHA-256).
// Для серьёзного проекта замените на плагин bcrypt.
stock HashPassword(const pass[], const salt[], out[], size = sizeof out)
{
    new h1 = 0x811C9DC5, h2 = 0x1505;
    for (new round = 0; round < 4096; round++)
    {
        for (new i = 0; salt[i] != '\0'; i++)
        {
            h1 = (h1 ^ salt[i]) * 0x01000193;
            h2 = ((h2 << 5) + h2) ^ salt[i];
        }
        for (new i = 0; pass[i] != '\0'; i++)
        {
            h1 = (h1 ^ pass[i]) * 0x01000193;
            h2 = ((h2 << 5) + h2) ^ (pass[i] + round);
        }
        h1 ^= h2 >>> 7;
        h2 ^= h1 << 3;
    }
    format(out, size, "%08x%08x", h1, h2);
}

stock MakeSalt(out[], size = sizeof out)
{
    for (new i = 0; i < size - 1; i++) out[i] = 'a' + random(26);
    out[size - 1] = '\0';
}

// idx-й аргумент команды (0 — сама команда)
stock GetParam(const cmdtext[], idx, out[], size = sizeof out)
{
    new cur = 0, i = 0, j = 0;
    while (cmdtext[i] != '\0')
    {
        while (cmdtext[i] == ' ') i++;
        if (cmdtext[i] == '\0') break;
        j = 0;
        while (cmdtext[i] != '\0' && cmdtext[i] != ' ')
        {
            if (cur == idx && j < size - 1) out[j++] = cmdtext[i];
            i++;
        }
        if (cur == idx)
        {
            out[j] = '\0';
            return 1;
        }
        cur++;
    }
    out[0] = '\0';
    return 0;
}

stock Notify(playerid, const text[])
{
    new s[160];
    format(s, sizeof s, ICE_HEX "[Winter] " WHITE_HEX "%s", text);
    SendClientMessage(playerid, COLOR_WHITE, s);
}

forward DelayedKick(playerid);
public DelayedKick(playerid)
{
    Kick(playerid);
}

stock KickWithDelay(playerid)
{
    SetTimerEx("DelayedKick", 300, false, "i", playerid);
    return 1;
}
