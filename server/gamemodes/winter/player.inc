// ===================== Данные игрока =====================

enum
{
    JOB_NONE,
    JOB_LOADER,
    JOB_COURIER,
    JOB_BUS,
    JOB_MAX
}

enum
{
    CP_NONE,
    CP_QUEST,
    CP_GPS
}

new bool:pLogged[MAX_PLAYERS];
new pID[MAX_PLAYERS];
new pLevel[MAX_PLAYERS];
new pExp[MAX_PLAYERS];
new pAdmin[MAX_PLAYERS];
new pSkin[MAX_PLAYERS];
new pJob[MAX_PLAYERS];
new pQStep[MAX_PLAYERS];      // индекс шага в gSteps (или -1 — все задания выполнены)
new pQProg[MAX_PLAYERS];      // прогресс шага (например, сколько рейсов сделано)
new pTries[MAX_PLAYERS];
new pSalt[MAX_PLAYERS][17];
new pHash[MAX_PLAYERS][17];
new Float:pPos[MAX_PLAYERS][4];
new bool:pNewbie[MAX_PLAYERS];

new pCpType[MAX_PLAYERS];
new pCpPoint[MAX_PLAYERS];
new pLastInteract[MAX_PLAYERS];
new pAdminCar[MAX_PLAYERS];

// Смена на работе
new bool:pShift[MAX_PLAYERS];
new pJobStep[MAX_PLAYERS];
new pJobVeh[MAX_PLAYERS];
new pJobTarget[MAX_PLAYERS];
new pShiftEarned[MAX_PLAYERS];

stock ResetPlayerData(playerid)
{
    pLogged[playerid] = false;
    pID[playerid] = 0;
    pLevel[playerid] = 1;
    pExp[playerid] = 0;
    pAdmin[playerid] = 0;
    pSkin[playerid] = DEFAULT_SKIN;
    pJob[playerid] = 0;
    pQStep[playerid] = 0;
    pQProg[playerid] = 0;
    pTries[playerid] = 0;
    pSalt[playerid][0] = '\0';
    pHash[playerid][0] = '\0';
    pPos[playerid][0] = gPoint[P_SPAWN][0];
    pPos[playerid][1] = gPoint[P_SPAWN][1];
    pPos[playerid][2] = gPoint[P_SPAWN][2];
    pPos[playerid][3] = gPoint[P_SPAWN][3];
    pNewbie[playerid] = false;
    pCpType[playerid] = CP_NONE;
    pCpPoint[playerid] = -1;
    pLastInteract[playerid] = 0;
    pAdminCar[playerid] = INVALID_VEHICLE_ID;
    pShift[playerid] = false;
    pJobStep[playerid] = 0;
    pJobVeh[playerid] = INVALID_VEHICLE_ID;
    pJobTarget[playerid] = -1;
    pShiftEarned[playerid] = 0;
}

stock ExpForLevel(level)
{
    return 4 + level * 4;
}

stock GiveExp(playerid, amount)
{
    pExp[playerid] += amount;
    while (pExp[playerid] >= ExpForLevel(pLevel[playerid]))
    {
        pExp[playerid] -= ExpForLevel(pLevel[playerid]);
        pLevel[playerid]++;
        SetPlayerScore(playerid, pLevel[playerid]);
        GameTextForPlayer(playerid, "~b~~h~LEVEL UP!", 3000, 1);
        PlayerPlaySound(playerid, 1057, 0.0, 0.0, 0.0);
        new s[96];
        format(s, sizeof s, "Поздравляем! Вы достигли " YELLOW_HEX "%d" WHITE_HEX " уровня.", pLevel[playerid]);
        Notify(playerid, s);
    }
    HudUpdate(playerid);
}

stock GiveMoneyMsg(playerid, amount)
{
    GivePlayerMoney(playerid, amount);
    new s[32];
    format(s, sizeof s, "~g~+$%d", amount);
    GameTextForPlayer(playerid, s, 2000, 1);
}

// Обычный чекпоинт — для заданий и GPS. Красный (гоночный) — для работы.
stock SetGuideCheckpoint(playerid, type, p)
{
    pCpType[playerid] = type;
    pCpPoint[playerid] = p;
    DisablePlayerCheckpoint(playerid);
    SetPlayerCheckpoint(playerid, gPoint[p][0], gPoint[p][1], gPoint[p][2], 3.0);
}

stock ClearGuideCheckpoint(playerid)
{
    pCpType[playerid] = CP_NONE;
    pCpPoint[playerid] = -1;
    DisablePlayerCheckpoint(playerid);
}
