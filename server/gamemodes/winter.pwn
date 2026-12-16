/*
    Winter RP — базовый игровой режим для CRMP (совместим с SA:MP 0.3e API).

    Что есть:
      - регистрация и вход (аккаунты в SQLite: scriptfiles/winter.db)
      - сохранение денег, уровня, скина, позиции, админ-уровня
      - зимняя погода и время
      - команды: /help, /stats, /car, /pos, /makeadmin, /tp, /givemoney

    Важно: координаты спавна ниже — заглушка. Карта Criminal Russia отличается
    от San Andreas: зайди на сервер, встань в нужное место, введи /pos и
    подставь свои координаты в SPAWN_X/Y/Z/A.
*/

#include <a_samp>

#define SERVER_NAME     "Winter RP"
#define MODE_VERSION    "Winter RP 0.1"

#define SPAWN_X         (1958.33)
#define SPAWN_Y         (1343.12)
#define SPAWN_Z         (15.36)
#define SPAWN_A         (270.0)
#define DEFAULT_SKIN    (60)
#define START_MONEY     (5000)

#define DIALOG_REGISTER (1001)
#define DIALOG_LOGIN    (1002)
#define DIALOG_HELP     (1003)

#define MAX_LOGIN_TRIES (3)
#define PASS_MIN        (6)
#define PASS_MAX        (32)

#define COLOR_WHITE     (0xFFFFFFFF)
#define COLOR_GREY      (0xAFAFAFFF)
#define COLOR_ICE       (0x9FD8FFFF)
#define COLOR_RED       (0xFF5555FF)
#define COLOR_GREEN     (0x66DD66FF)

new DB:gDB;

new bool:pLogged[MAX_PLAYERS];
new pID[MAX_PLAYERS];
new pLevel[MAX_PLAYERS];
new pAdmin[MAX_PLAYERS];
new pSkin[MAX_PLAYERS];
new pTries[MAX_PLAYERS];
new pSalt[MAX_PLAYERS][17];
new pHash[MAX_PLAYERS][17];
new Float:pPos[MAX_PLAYERS][4];
new pCar[MAX_PLAYERS] = { INVALID_VEHICLE_ID, ... };

main()
{
    print("\n  " #MODE_VERSION " загружен\n");
}

// ---------------------------------------------------------------- утилиты

stock PlayerName(playerid)
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);
    return name;
}

// Экранирование одинарных кавычек для SQLite.
stock SqlEscape(const src[], dest[], size = sizeof dest)
{
    new j = 0;
    for (new i = 0; src[i] != '\0' && j < size - 2; i++)
    {
        if (src[i] == '\'')
        {
            dest[j++] = '\'';
        }
        dest[j++] = src[i];
    }
    dest[j] = '\0';
}

// Простой солёный хеш с многократными итерациями (в 0.3e нет встроенного
// SHA-256). Для серьёзного проекта замените на плагин bcrypt.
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
    for (new i = 0; i < size - 1; i++)
    {
        out[i] = 'a' + random(26);
    }
    out[size - 1] = '\0';
}

stock ResetPlayer(playerid)
{
    pLogged[playerid] = false;
    pID[playerid] = 0;
    pLevel[playerid] = 1;
    pAdmin[playerid] = 0;
    pSkin[playerid] = DEFAULT_SKIN;
    pTries[playerid] = 0;
    pSalt[playerid][0] = '\0';
    pHash[playerid][0] = '\0';
    pPos[playerid][0] = SPAWN_X;
    pPos[playerid][1] = SPAWN_Y;
    pPos[playerid][2] = SPAWN_Z;
    pPos[playerid][3] = SPAWN_A;
    pCar[playerid] = INVALID_VEHICLE_ID;
}

stock ShowRegister(playerid, const err[] = "")
{
    new text[256];
    format(text, sizeof text,
        "Добро пожаловать на " #SERVER_NAME "!\n\nАккаунт %s не найден.\nПридумайте пароль (%d-%d символов):%s%s",
        PlayerName(playerid), PASS_MIN, PASS_MAX, (err[0] ? ("\n\n") : ("")), err);
    ShowPlayerDialog(playerid, DIALOG_REGISTER, DIALOG_STYLE_PASSWORD, "Регистрация", text, "Далее", "Выход");
}

stock ShowLogin(playerid, const err[] = "")
{
    new text[256];
    format(text, sizeof text,
        "С возвращением, %s!\n\nВведите пароль:%s%s",
        PlayerName(playerid), (err[0] ? ("\n\n") : ("")), err);
    ShowPlayerDialog(playerid, DIALOG_LOGIN, DIALOG_STYLE_PASSWORD, "Вход", text, "Войти", "Выход");
}

stock SavePlayer(playerid)
{
    if (!pLogged[playerid]) return 0;

    if (GetPlayerState(playerid) != PLAYER_STATE_WASTED)
    {
        GetPlayerPos(playerid, pPos[playerid][0], pPos[playerid][1], pPos[playerid][2]);
        GetPlayerFacingAngle(playerid, pPos[playerid][3]);
    }

    new q[300];
    format(q, sizeof q,
        "UPDATE accounts SET money=%d, level=%d, admin=%d, skin=%d, x=%f, y=%f, z=%f, a=%f WHERE id=%d",
        GetPlayerMoney(playerid), pLevel[playerid], pAdmin[playerid], pSkin[playerid],
        pPos[playerid][0], pPos[playerid][1], pPos[playerid][2], pPos[playerid][3], pID[playerid]);
    db_free_result(db_query(gDB, q));
    return 1;
}

stock SpawnLogged(playerid)
{
    SetSpawnInfo(playerid, NO_TEAM, pSkin[playerid],
        pPos[playerid][0], pPos[playerid][1], pPos[playerid][2], pPos[playerid][3],
        0, 0, 0, 0, 0, 0);
    TogglePlayerSpectating(playerid, false);
    SpawnPlayer(playerid);
}

// ---------------------------------------------------------------- события

public OnGameModeInit()
{
    SetGameModeText(MODE_VERSION);
    UsePlayerPedAnims();
    DisableInteriorEnterExits();
    ShowPlayerMarkers(1);
    SetWeather(9);       // пасмурно, туман
    SetWorldTime(20);

    gDB = db_open("winter.db");
    db_free_result(db_query(gDB,
        "CREATE TABLE IF NOT EXISTS accounts (" \
        "id INTEGER PRIMARY KEY AUTOINCREMENT," \
        "name TEXT UNIQUE COLLATE NOCASE," \
        "hash TEXT, salt TEXT," \
        "money INTEGER DEFAULT 0, level INTEGER DEFAULT 1," \
        "admin INTEGER DEFAULT 0, skin INTEGER DEFAULT 60," \
        "x REAL, y REAL, z REAL, a REAL," \
        "regdate INTEGER)"));

    AddPlayerClass(DEFAULT_SKIN, SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, 0, 0, 0, 0, 0, 0);
    SetTimer("AutoSave", 5 * 60 * 1000, true);
    return 1;
}

public OnGameModeExit()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i)) SavePlayer(i);
    }
    db_close(gDB);
    return 1;
}

forward AutoSave();
public AutoSave()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i)) SavePlayer(i);
    }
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

public OnPlayerConnect(playerid)
{
    ResetPlayer(playerid);
    SetPlayerColor(playerid, COLOR_WHITE);
    SendClientMessage(playerid, COLOR_ICE, "*** " #SERVER_NAME " — зима пришла. Добро пожаловать!");
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    if (pLogged[playerid])
    {
        SpawnLogged(playerid);
        return 1;
    }

    TogglePlayerSpectating(playerid, true);
    SetPlayerCameraPos(playerid, SPAWN_X + 40.0, SPAWN_Y + 40.0, SPAWN_Z + 30.0);
    SetPlayerCameraLookAt(playerid, SPAWN_X, SPAWN_Y, SPAWN_Z);

    new name[MAX_PLAYER_NAME * 2 + 1], q[160];
    SqlEscape(PlayerName(playerid), name);
    format(q, sizeof q, "SELECT id, hash, salt FROM accounts WHERE name='%s' LIMIT 1", name);
    new DBResult:r = db_query(gDB, q);

    if (db_num_rows(r) > 0)
    {
        new buf[20];
        db_get_field(r, 0, buf, sizeof buf); pID[playerid] = strval(buf);
        db_get_field(r, 1, pHash[playerid], 17);
        db_get_field(r, 2, pSalt[playerid], 17);
        ShowLogin(playerid);
    }
    else
    {
        ShowRegister(playerid);
    }
    db_free_result(r);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    return pLogged[playerid] ? 1 : 0;
}

public OnPlayerDisconnect(playerid, reason)
{
    SavePlayer(playerid);
    if (pCar[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(pCar[playerid]);
    }
    ResetPlayer(playerid);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    if (!pLogged[playerid])
    {
        KickWithDelay(playerid);
        return 1;
    }
    SetPlayerSkin(playerid, pSkin[playerid]);
    SetPlayerScore(playerid, pLevel[playerid]);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason)
{
    pPos[playerid][0] = SPAWN_X;
    pPos[playerid][1] = SPAWN_Y;
    pPos[playerid][2] = SPAWN_Z;
    pPos[playerid][3] = SPAWN_A;
    SetSpawnInfo(playerid, NO_TEAM, pSkin[playerid], SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, 0, 0, 0, 0, 0, 0);
    return 1;
}

public OnPlayerText(playerid, text[])
{
    if (!pLogged[playerid]) return 0;

    new msg[160];
    format(msg, sizeof msg, "%s[%d]: %s", PlayerName(playerid), playerid, text);
    new Float:x, Float:y, Float:z;
    GetPlayerPos(playerid, x, y, z);
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && IsPlayerInRangeOfPoint(i, 20.0, x, y, z))
        {
            SendClientMessage(i, COLOR_WHITE, msg);
        }
    }
    return 0;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (dialogid == DIALOG_REGISTER)
    {
        if (!response) return KickWithDelay(playerid), 1;

        new len = strlen(inputtext);
        if (len < PASS_MIN || len > PASS_MAX)
        {
            ShowRegister(playerid, "{FF5555}Неверная длина пароля.");
            return 1;
        }

        MakeSalt(pSalt[playerid], 17);
        HashPassword(inputtext, pSalt[playerid], pHash[playerid], 17);

        new name[MAX_PLAYER_NAME * 2 + 1], q[300];
        SqlEscape(PlayerName(playerid), name);
        format(q, sizeof q,
            "INSERT INTO accounts (name, hash, salt, money, skin, x, y, z, a, regdate) VALUES ('%s','%s','%s',%d,%d,%f,%f,%f,%f,%d)",
            name, pHash[playerid], pSalt[playerid], START_MONEY, DEFAULT_SKIN,
            SPAWN_X, SPAWN_Y, SPAWN_Z, SPAWN_A, gettime());
        db_free_result(db_query(gDB, q));

        format(q, sizeof q, "SELECT id FROM accounts WHERE name='%s' LIMIT 1", name);
        new DBResult:r = db_query(gDB, q), buf[16];
        db_get_field(r, 0, buf, sizeof buf);
        pID[playerid] = strval(buf);
        db_free_result(r);

        pLogged[playerid] = true;
        ResetPlayerMoney(playerid);
        GivePlayerMoney(playerid, START_MONEY);
        SendClientMessage(playerid, COLOR_GREEN, "Регистрация прошла успешно! Введите /help для списка команд.");
        SpawnLogged(playerid);
        return 1;
    }

    if (dialogid == DIALOG_LOGIN)
    {
        if (!response) return KickWithDelay(playerid), 1;

        new hash[17];
        HashPassword(inputtext, pSalt[playerid], hash);
        if (strcmp(hash, pHash[playerid]) != 0 || !inputtext[0])
        {
            pTries[playerid]++;
            if (pTries[playerid] >= MAX_LOGIN_TRIES)
            {
                SendClientMessage(playerid, COLOR_RED, "Слишком много неверных попыток.");
                KickWithDelay(playerid);
                return 1;
            }
            new err[64];
            format(err, sizeof err, "{FF5555}Неверный пароль. Осталось попыток: %d", MAX_LOGIN_TRIES - pTries[playerid]);
            ShowLogin(playerid, err);
            return 1;
        }

        new q[160];
        format(q, sizeof q, "SELECT money, level, admin, skin, x, y, z, a FROM accounts WHERE id=%d", pID[playerid]);
        new DBResult:r = db_query(gDB, q), buf[24];
        db_get_field(r, 0, buf, sizeof buf); new money = strval(buf);
        db_get_field(r, 1, buf, sizeof buf); pLevel[playerid] = strval(buf);
        db_get_field(r, 2, buf, sizeof buf); pAdmin[playerid] = strval(buf);
        db_get_field(r, 3, buf, sizeof buf); pSkin[playerid] = strval(buf);
        for (new i = 0; i < 4; i++)
        {
            db_get_field(r, 4 + i, buf, sizeof buf);
            pPos[playerid][i] = floatstr(buf);
        }
        db_free_result(r);

        pLogged[playerid] = true;
        ResetPlayerMoney(playerid);
        GivePlayerMoney(playerid, money);
        SendClientMessage(playerid, COLOR_GREEN, "Вы успешно вошли в аккаунт.");
        SpawnLogged(playerid);
        return 1;
    }
    return 0;
}

// ---------------------------------------------------------------- команды

stock GetParam(const cmdtext[], idx, out[], size = sizeof out)
{
    // возвращает idx-й аргумент команды (0 — сама команда)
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

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!pLogged[playerid]) return 1;

    new cmd[32], a1[32], a2[32];
    GetParam(cmdtext, 0, cmd);
    GetParam(cmdtext, 1, a1);
    GetParam(cmdtext, 2, a2);

    if (!strcmp(cmd, "/help", true))
    {
        ShowPlayerDialog(playerid, DIALOG_HELP, DIALOG_STYLE_MSGBOX, "Помощь",
            "/stats — статистика\n/car [модель] — личный транспорт\n/pos — координаты\n\n" \
            "Админ: /tp [id], /givemoney [id] [сумма], /makeadmin [id] [уровень]",
            "OK", "");
        return 1;
    }

    if (!strcmp(cmd, "/stats", true))
    {
        new s[128];
        format(s, sizeof s, "Аккаунт #%d | Уровень: %d | Деньги: $%d | Админ: %d",
            pID[playerid], pLevel[playerid], GetPlayerMoney(playerid), pAdmin[playerid]);
        SendClientMessage(playerid, COLOR_ICE, s);
        return 1;
    }

    if (!strcmp(cmd, "/pos", true))
    {
        new Float:x, Float:y, Float:z, Float:a, s[96];
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        format(s, sizeof s, "Позиция: %.2f, %.2f, %.2f  угол %.1f", x, y, z, a);
        SendClientMessage(playerid, COLOR_GREY, s);
        printf("[pos] %s: %.2f, %.2f, %.2f, %.1f", PlayerName(playerid), x, y, z, a);
        return 1;
    }

    if (!strcmp(cmd, "/car", true))
    {
        new model = a1[0] ? strval(a1) : 400;
        if (model < 400 || model > 611)
        {
            SendClientMessage(playerid, COLOR_RED, "Модель транспорта: 400-611.");
            return 1;
        }
        if (pCar[playerid] != INVALID_VEHICLE_ID) DestroyVehicle(pCar[playerid]);

        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        pCar[playerid] = CreateVehicle(model, x, y, z + 1.0, a, -1, -1, -1);
        LinkVehicleToInterior(pCar[playerid], GetPlayerInterior(playerid));
        SetVehicleVirtualWorld(pCar[playerid], GetPlayerVirtualWorld(playerid));
        PutPlayerInVehicle(playerid, pCar[playerid], 0);
        return 1;
    }

    // ---- админ-команды
    if (!strcmp(cmd, "/makeadmin", true))
    {
        // Первого админа назначают через консоль/RCON: /rcon login, затем /makeadmin.
        if (pAdmin[playerid] < 3 && !IsPlayerAdmin(playerid)) return 0;
        new target = strval(a1), lvl = strval(a2);
        if (!a1[0] || !IsPlayerConnected(target) || !pLogged[target] || lvl < 0 || lvl > 3)
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /makeadmin [id] [0-3]");
            return 1;
        }
        pAdmin[target] = lvl;
        SavePlayer(target);
        new s[96];
        format(s, sizeof s, "%s назначил вам админ-уровень %d.", PlayerName(playerid), lvl);
        SendClientMessage(target, COLOR_GREEN, s);
        SendClientMessage(playerid, COLOR_GREEN, "Готово.");
        return 1;
    }

    if (!strcmp(cmd, "/tp", true))
    {
        if (pAdmin[playerid] < 1) return 0;
        new target = strval(a1);
        if (!a1[0] || !IsPlayerConnected(target))
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /tp [id]");
            return 1;
        }
        new Float:x, Float:y, Float:z;
        GetPlayerPos(target, x, y, z);
        SetPlayerInterior(playerid, GetPlayerInterior(target));
        SetPlayerVirtualWorld(playerid, GetPlayerVirtualWorld(target));
        SetPlayerPos(playerid, x + 1.0, y, z);
        return 1;
    }

    if (!strcmp(cmd, "/givemoney", true))
    {
        if (pAdmin[playerid] < 2) return 0;
        new target = strval(a1), amount = strval(a2);
        if (!a1[0] || !a2[0] || !IsPlayerConnected(target) || !pLogged[target])
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /givemoney [id] [сумма]");
            return 1;
        }
        GivePlayerMoney(target, amount);
        SavePlayer(target);
        SendClientMessage(playerid, COLOR_GREEN, "Готово.");
        return 1;
    }

    return 0;
}
