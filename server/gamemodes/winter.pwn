/*
    Winter RP — игровой режим для CRMP (API SA:MP 0.3e).

    Модули (папка winter/):
      config   — настройки
      util     — утилиты, база данных
      points   — точки на карте (меняются в игре: /setpoint)
      player   — данные игрока, опыт и уровни
      hud      — интерфейс на экране
      npc      — NPC и разговоры с ними
      quests   — задания и обучение
      jobs     — работы: грузчик, курьер, водитель автобуса
      menu     — меню, GPS, помощь, больница
      account  — регистрация и вход
      commands — команды
*/

#include <a_samp>

#include "winter/config.inc"
#include "winter/util.inc"
#include "winter/points.inc"
#include "winter/player.inc"
#include "winter/hud.inc"
#include "winter/npc.inc"
#include "winter/quests.inc"
#include "winter/jobs.inc"
#include "winter/menu.inc"
#include "winter/account.inc"
#include "winter/commands.inc"

main()
{
    print("\n  " MODE_VERSION " загружен\n");
}

forward AutoSave();
public AutoSave()
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && !IsPlayerNPC(i)) SavePlayer(i);
    }
}

forward SyncTime();
public SyncTime()
{
    new h, m, s;
    gettime(h, m, s);
    SetWorldTime((h + MOSCOW_UTC) % 24);
}

public OnGameModeInit()
{
    SetGameModeText(MODE_VERSION);
    UsePlayerPedAnims();
    DisableInteriorEnterExits();
    ShowPlayerMarkers(1);
    ShowNameTags(1);
    SetWeather(9);

    gDB = db_open("winter.db");
    AccountsInit();
    PointsInit();
    HudInit();

    AddPlayerClass(DEFAULT_SKIN, gPoint[P_SPAWN][0], gPoint[P_SPAWN][1], gPoint[P_SPAWN][2], gPoint[P_SPAWN][3], 0, 0, 0, 0, 0, 0);

    SyncTime();
    SetTimer("SyncTime", 60 * 1000, true);
    SetTimer("AutoSave", 5 * 60 * 1000, true);
    NpcInit();
    return 1;
}

public OnGameModeExit()
{
    AutoSave();
    db_close(gDB);
    return 1;
}

public OnPlayerConnect(playerid)
{
    if (IsPlayerNPC(playerid))
    {
        NpcOnConnect(playerid);
        return 1;
    }
    ResetPlayerData(playerid);
    SetPlayerColor(playerid, COLOR_WHITE);
    SendClientMessage(playerid, COLOR_ICE, "*** " SERVER_NAME " — зима пришла. Добро пожаловать!");
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    if (IsPlayerNPC(playerid))
    {
        NpcOnDisconnect(playerid);
        return 1;
    }
    if (pShift[playerid]) JobEndShift(playerid);
    SavePlayer(playerid);
    if (pAdminCar[playerid] != INVALID_VEHICLE_ID) DestroyVehicle(pAdminCar[playerid]);
    ResetPlayerData(playerid);
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    if (IsPlayerNPC(playerid))
    {
        new n = NpcByPlayer(playerid);
        if (n != -1) NpcSetSpawn(playerid, n);
        return 1;
    }
    if (pLogged[playerid])
    {
        SpawnLogged(playerid);
        return 1;
    }
    TogglePlayerSpectating(playerid, true);
    SetPlayerCameraPos(playerid, gPoint[P_SPAWN][0] + 40.0, gPoint[P_SPAWN][1] + 40.0, gPoint[P_SPAWN][2] + 30.0);
    SetPlayerCameraLookAt(playerid, gPoint[P_SPAWN][0], gPoint[P_SPAWN][1], gPoint[P_SPAWN][2]);
    AccountLookup(playerid);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    if (IsPlayerNPC(playerid)) return 1;
    return pLogged[playerid] ? 1 : 0;
}

public OnPlayerSpawn(playerid)
{
    if (IsPlayerNPC(playerid))
    {
        NpcOnSpawn(playerid);
        return 1;
    }
    if (!pLogged[playerid]) return KickWithDelay(playerid);

    SetPlayerSkin(playerid, pSkin[playerid]);
    SetPlayerScore(playerid, pLevel[playerid]);
    HudShow(playerid);

    if (pNewbie[playerid])
    {
        pNewbie[playerid] = false;
        ShowWelcome(playerid);
    }
    else
    {
        QuestAnnounceStep(playerid);
    }
    QuestGuide(playerid);
    return 1;
}

public OnPlayerDeath(playerid, killerid, reason)
{
    if (IsPlayerNPC(playerid)) return 1;
    if (pShift[playerid]) JobEndShift(playerid);
    // После смерти — в больницу
    pPos[playerid][0] = gPoint[P_HOSPITAL][0];
    pPos[playerid][1] = gPoint[P_HOSPITAL][1];
    pPos[playerid][2] = gPoint[P_HOSPITAL][2];
    pPos[playerid][3] = gPoint[P_HOSPITAL][3];
    SetSpawnInfo(playerid, NO_TEAM, pSkin[playerid], pPos[playerid][0], pPos[playerid][1], pPos[playerid][2], pPos[playerid][3], 0, 0, 0, 0, 0, 0);
    return 1;
}

public OnPlayerText(playerid, text[])
{
    if (!pLogged[playerid]) return 0;
    new msg[160], Float:x, Float:y, Float:z;
    format(msg, sizeof msg, "%s[%d]: %s", PlayerName(playerid), playerid, text);
    GetPlayerPos(playerid, x, y, z);
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && !IsPlayerNPC(i) && IsPlayerInRangeOfPoint(i, 20.0, x, y, z))
        {
            SendClientMessage(i, COLOR_WHITE, msg);
        }
    }
    return 0;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!pLogged[playerid]) return 1;
    return HandleCommand(playerid, cmdtext);
}

public OnPlayerPickUpPickup(playerid, pickupid)
{
    if (!pLogged[playerid]) return 1;
    new p = PointByPickup(pickupid);
    if (p != -1) InteractPoint(playerid, p);
    return 1;
}

public OnPlayerEnterCheckpoint(playerid)
{
    if (!pLogged[playerid]) return 1;
    new type = pCpType[playerid], p = pCpPoint[playerid];

    if (type == CP_GPS)
    {
        ClearGuideCheckpoint(playerid);
        GameTextForPlayer(playerid, "~w~You have arrived", 2000, 4);
        QuestGuide(playerid);
        QuestEvent(playerid, QS_GOTO, p);
        return 1;
    }
    if (type == CP_QUEST)
    {
        new n = NpcByPoint(p);
        if (n != -1 && QuestIsTalkWith(playerid, n))
        {
            InteractPoint(playerid, p);
            return 1;
        }
        ClearGuideCheckpoint(playerid);
        QuestEvent(playerid, QS_GOTO, p);
        if (pCpType[playerid] == CP_NONE) QuestGuide(playerid);
    }
    return 1;
}

public OnPlayerEnterRaceCheckpoint(playerid)
{
    JobOnRaceCheckpoint(playerid);
    return 1;
}

public OnVehicleDeath(vehicleid, killerid)
{
    JobOnVehicleDeath(vehicleid);
    return 1;
}

public OnPlayerExitVehicle(playerid, vehicleid)
{
    JobOnExitVehicle(playerid, vehicleid);
    return 1;
}

public OnPlayerKeyStateChange(playerid, newkeys, oldkeys)
{
    if (pLogged[playerid] && (newkeys & KEY_YES) && !(oldkeys & KEY_YES))
    {
        ShowMainMenu(playerid);
    }
    return 1;
}

public OnPlayerClickTextDraw(playerid, Text:clickedid)
{
    if (clickedid == gTdMenu)
    {
        CancelSelectTextDraw(playerid);
        ShowMainMenu(playerid);
        return 1;
    }
    return 0;
}

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    switch (dialogid)
    {
        case DLG_REGISTER:  return RegisterResponse(playerid, response, inputtext);
        case DLG_LOGIN:     return LoginResponse(playerid, response, inputtext);
    }
    if (!pLogged[playerid]) return 1;

    switch (dialogid)
    {
        case DLG_WELCOME:   QuestGuide(playerid);
        case DLG_MENU:      return MenuResponse(playerid, response, listitem);
        case DLG_STATS:     if (response) ShowMainMenu(playerid);
        case DLG_QUEST:
        {
            if (response && QuestActive(playerid))
            {
                if (pCpType[playerid] == CP_GPS) ClearGuideCheckpoint(playerid);
                QuestGuide(playerid);
                Notify(playerid, "Цель задания отмечена на карте (если у шага есть место).");
            }
        }
        case DLG_GPS:       return GpsResponse(playerid, response, listitem);
        case DLG_JOB:       return JobMenuResponse(playerid, response, listitem);
        case DLG_HELP:      return HelpResponse(playerid, response, listitem);
        case DLG_HELP_PAGE: if (response) ShowHelp(playerid);
        case DLG_JOBCENTER: return JobCenterResponse(playerid, response, listitem);
        case DLG_NPC_TALK:  return NpcTalkResponse(playerid, response);
        case DLG_NPC_QUEST: QuestEvent(playerid, QS_TALK, pTalkNpc[playerid]);
        case DLG_HOSPITAL:  return HospitalResponse(playerid, response);
    }
    return 1;
}
