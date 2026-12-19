// ===================== Аккаунты =====================

stock AccountsInit()
{
    DbExec("CREATE TABLE IF NOT EXISTS accounts (" \
        "id INTEGER PRIMARY KEY AUTOINCREMENT," \
        "name TEXT UNIQUE COLLATE NOCASE," \
        "hash TEXT, salt TEXT," \
        "money INTEGER DEFAULT 0, level INTEGER DEFAULT 1," \
        "admin INTEGER DEFAULT 0, skin INTEGER DEFAULT 60," \
        "x REAL, y REAL, z REAL, a REAL," \
        "regdate INTEGER)");

    // Новые поля (для баз от версии 0.1). Ошибка «колонка уже есть» безвредна.
    if (!DbHasColumn("accounts", "exp"))   DbExec("ALTER TABLE accounts ADD COLUMN exp INTEGER DEFAULT 0");
    if (!DbHasColumn("accounts", "job"))   DbExec("ALTER TABLE accounts ADD COLUMN job INTEGER DEFAULT 0");
    if (!DbHasColumn("accounts", "qstep")) DbExec("ALTER TABLE accounts ADD COLUMN qstep INTEGER DEFAULT 0");
    if (!DbHasColumn("accounts", "qprog")) DbExec("ALTER TABLE accounts ADD COLUMN qprog INTEGER DEFAULT 0");
}

stock DbHasColumn(const table[], const column[])
{
    new q[96], buf[64], found = 0;
    format(q, sizeof q, "PRAGMA table_info(%s)", table);
    new DBResult:r = db_query(gDB, q);
    if (!r) return 0;
    for (new i = 0, n = db_num_rows(r); i < n; i++)
    {
        db_get_field(r, 1, buf, sizeof buf);
        if (!strcmp(buf, column)) { found = 1; break; }
        db_next_row(r);
    }
    db_free_result(r);
    return found;
}

stock ShowRegister(playerid, const err[] = "")
{
    new text[300];
    format(text, sizeof text,
        "Добро пожаловать на " ICE_HEX SERVER_NAME WHITE_HEX "!\n\nАккаунт " YELLOW_HEX "%s" WHITE_HEX " не найден.\nПридумайте пароль (%d-%d символов):%s%s",
        PlayerName(playerid), PASS_MIN, PASS_MAX, (err[0] ? ("\n\n") : ("")), err);
    ShowPlayerDialog(playerid, DLG_REGISTER, DIALOG_STYLE_PASSWORD, "Регистрация", text, "Далее", "Выход");
}

stock ShowLogin(playerid, const err[] = "")
{
    new text[256];
    format(text, sizeof text, "С возвращением, " YELLOW_HEX "%s" WHITE_HEX "!\n\nВведите пароль:%s%s",
        PlayerName(playerid), (err[0] ? ("\n\n") : ("")), err);
    ShowPlayerDialog(playerid, DLG_LOGIN, DIALOG_STYLE_PASSWORD, "Вход", text, "Войти", "Выход");
}

stock AccountLookup(playerid)
{
    new name[MAX_PLAYER_NAME * 2 + 1], q[160];
    SqlEscape(PlayerName(playerid), name);
    format(q, sizeof q, "SELECT id, hash, salt FROM accounts WHERE name='%s' LIMIT 1", name);
    new DBResult:r = db_query(gDB, q);
    if (r && db_num_rows(r) > 0)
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
    if (r) db_free_result(r);
}

stock SavePlayer(playerid)
{
    if (!pLogged[playerid]) return 0;

    if (GetPlayerState(playerid) != PLAYER_STATE_WASTED && GetPlayerState(playerid) != PLAYER_STATE_NONE)
    {
        GetPlayerPos(playerid, pPos[playerid][0], pPos[playerid][1], pPos[playerid][2]);
        GetPlayerFacingAngle(playerid, pPos[playerid][3]);
    }

    new q[400];
    format(q, sizeof q,
        "UPDATE accounts SET money=%d, level=%d, exp=%d, admin=%d, skin=%d, job=%d, qstep=%d, qprog=%d, x=%f, y=%f, z=%f, a=%f WHERE id=%d",
        GetPlayerMoney(playerid), pLevel[playerid], pExp[playerid], pAdmin[playerid], pSkin[playerid],
        pJob[playerid], pQStep[playerid], pQProg[playerid],
        pPos[playerid][0], pPos[playerid][1], pPos[playerid][2], pPos[playerid][3], pID[playerid]);
    DbExec(q);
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

stock OnLoggedIn(playerid)
{
    pLogged[playerid] = true;
    SetPlayerScore(playerid, pLevel[playerid]);
    HudCreateForPlayer(playerid);
    PointsShowIcons(playerid);
    SpawnLogged(playerid);
}

stock RegisterResponse(playerid, response, const inputtext[])
{
    if (!response) return KickWithDelay(playerid);

    new len = strlen(inputtext);
    if (len < PASS_MIN || len > PASS_MAX)
    {
        ShowRegister(playerid, RED_HEX "Неверная длина пароля.");
        return 1;
    }

    MakeSalt(pSalt[playerid], 17);
    HashPassword(inputtext, pSalt[playerid], pHash[playerid], 17);

    new name[MAX_PLAYER_NAME * 2 + 1], q[320];
    SqlEscape(PlayerName(playerid), name);
    format(q, sizeof q,
        "INSERT INTO accounts (name, hash, salt, money, skin, x, y, z, a, regdate) VALUES ('%s','%s','%s',%d,%d,%f,%f,%f,%f,%d)",
        name, pHash[playerid], pSalt[playerid], START_MONEY, DEFAULT_SKIN,
        gPoint[P_SPAWN][0], gPoint[P_SPAWN][1], gPoint[P_SPAWN][2], gPoint[P_SPAWN][3], gettime());
    DbExec(q);

    format(q, sizeof q, "SELECT id FROM accounts WHERE name='%s' LIMIT 1", name);
    new DBResult:r = db_query(gDB, q), buf[16];
    if (r)
    {
        db_get_field(r, 0, buf, sizeof buf);
        pID[playerid] = strval(buf);
        db_free_result(r);
    }

    pNewbie[playerid] = true;
    pQStep[playerid] = 0;
    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, START_MONEY);
    OnLoggedIn(playerid);
    return 1;
}

stock LoginResponse(playerid, response, const inputtext[])
{
    if (!response) return KickWithDelay(playerid);

    new hash[17];
    HashPassword(inputtext, pSalt[playerid], hash);
    if (!inputtext[0] || strcmp(hash, pHash[playerid]) != 0)
    {
        pTries[playerid]++;
        if (pTries[playerid] >= MAX_LOGIN_TRIES)
        {
            SendClientMessage(playerid, COLOR_RED, "Слишком много неверных попыток.");
            return KickWithDelay(playerid);
        }
        new err[80];
        format(err, sizeof err, RED_HEX "Неверный пароль. Осталось попыток: %d", MAX_LOGIN_TRIES - pTries[playerid]);
        ShowLogin(playerid, err);
        return 1;
    }

    new q[200];
    format(q, sizeof q, "SELECT money, level, exp, admin, skin, job, qstep, qprog, x, y, z, a FROM accounts WHERE id=%d", pID[playerid]);
    new DBResult:r = db_query(gDB, q), buf[24], money;
    if (r)
    {
        db_get_field(r, 0, buf, sizeof buf); money = strval(buf);
        db_get_field(r, 1, buf, sizeof buf); pLevel[playerid] = strval(buf);
        db_get_field(r, 2, buf, sizeof buf); pExp[playerid] = strval(buf);
        db_get_field(r, 3, buf, sizeof buf); pAdmin[playerid] = strval(buf);
        db_get_field(r, 4, buf, sizeof buf); pSkin[playerid] = strval(buf);
        db_get_field(r, 5, buf, sizeof buf); pJob[playerid] = strval(buf);
        db_get_field(r, 6, buf, sizeof buf); pQStep[playerid] = strval(buf);
        db_get_field(r, 7, buf, sizeof buf); pQProg[playerid] = strval(buf);
        for (new i = 0; i < 4; i++)
        {
            db_get_field(r, 8 + i, buf, sizeof buf);
            pPos[playerid][i] = floatstr(buf);
        }
        db_free_result(r);
    }
    if (pLevel[playerid] < 1) pLevel[playerid] = 1;
    if (pJob[playerid] < 0 || pJob[playerid] >= JOB_MAX) pJob[playerid] = JOB_NONE;
    if (pQStep[playerid] >= sizeof gSteps) pQStep[playerid] = -1;

    ResetPlayerMoney(playerid);
    GivePlayerMoney(playerid, money);
    Notify(playerid, GREEN_HEX "Вы успешно вошли в аккаунт.");
    OnLoggedIn(playerid);
    return 1;
}

stock ShowWelcome(playerid)
{
    ShowPlayerDialog(playerid, DLG_WELCOME, DIALOG_STYLE_MSGBOX, ICE_HEX "Добро пожаловать в Winter RP!",
        "Зима пришла в город, и ваша история начинается здесь.\n\n" \
        YELLOW_HEX "Как играть:\n" WHITE_HEX \
        "• " YELLOW_HEX "MENU" WHITE_HEX " (кнопка на экране, клавиша Y, команда /menu) — главное меню.\n" \
        "• Красный маркер на карте показывает, куда идти.\n" \
        "• Жёлтые значки (i) — NPC и важные места: подойдите к ним.\n" \
        "• Работы дают деньги и опыт, с уровнем открываются новые.\n\n" \
        "Первое задание: поговорите с " YELLOW_HEX "инструктором Иваном" WHITE_HEX " — он рядом.",
        "Начать", "");
}
