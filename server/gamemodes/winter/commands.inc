// ===================== Команды =====================

stock HandleCommand(playerid, const cmdtext[])
{
    new cmd[32], a1[32], a2[32];
    GetParam(cmdtext, 0, cmd);
    GetParam(cmdtext, 1, a1);
    GetParam(cmdtext, 2, a2);

    if (!strcmp(cmd, "/menu", true) || !strcmp(cmd, "/mm", true)) return ShowMainMenu(playerid), 1;
    if (!strcmp(cmd, "/help", true))  return ShowHelp(playerid), 1;
    if (!strcmp(cmd, "/gps", true))   return ShowGps(playerid), 1;
    if (!strcmp(cmd, "/quest", true)) return QuestShowDialog(playerid), 1;
    if (!strcmp(cmd, "/job", true))   return ShowJobMenu(playerid), 1;
    if (!strcmp(cmd, "/stats", true)) return ShowStats(playerid), 1;

    if (!strcmp(cmd, "/pos", true))
    {
        new Float:x, Float:y, Float:z, Float:a, s[96];
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        format(s, sizeof s, "Позиция: %.2f, %.2f, %.2f  угол %.1f", x, y, z, a);
        SendClientMessage(playerid, COLOR_GREY, s);
        return 1;
    }

    // ---------------- админ-команды
    if (!strcmp(cmd, "/makeadmin", true))
    {
        // Первого админа назначают через RCON: /rcon login <пароль>, затем /makeadmin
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
        Notify(target, s);
        Notify(playerid, "Готово.");
        return 1;
    }

    if (pAdmin[playerid] < 1 && !IsPlayerAdmin(playerid)) return 0;

    if (!strcmp(cmd, "/points", true))
    {
        new text[900], line[64];
        for (new p = 0; p < P_MAX; p++)
        {
            format(line, sizeof line, YELLOW_HEX "%s" WHITE_HEX " — %s\n", gPointKey[p], gPointName[p]);
            strcat(text, line);
        }
        ShowPlayerDialog(playerid, DLG_INFO, DIALOG_STYLE_MSGBOX, "Точки (/setpoint ключ)", text, "OK", "");
        return 1;
    }

    if (!strcmp(cmd, "/setpoint", true))
    {
        new p = PointByKey(a1);
        if (p == -1)
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /setpoint [ключ]. Список ключей: /points");
            return 1;
        }
        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        PointSet(p, x, y, z, a);
        new s[96];
        format(s, sizeof s, "Точка «%s» перенесена сюда.", gPointName[p]);
        Notify(playerid, s);
        return 1;
    }

    if (!strcmp(cmd, "/gotop", true))
    {
        new p = PointByKey(a1);
        if (p == -1)
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /gotop [ключ]. Список ключей: /points");
            return 1;
        }
        SetPlayerPos(playerid, gPoint[p][0], gPoint[p][1], gPoint[p][2] + 0.5);
        return 1;
    }

    if (!strcmp(cmd, "/tp", true))
    {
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

    if (!strcmp(cmd, "/veh", true) || !strcmp(cmd, "/car", true))
    {
        new model = a1[0] ? strval(a1) : 400;
        if (model < 400 || model > 611)
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /veh [модель 400-611]");
            return 1;
        }
        if (pAdminCar[playerid] != INVALID_VEHICLE_ID) DestroyVehicle(pAdminCar[playerid]);
        new Float:x, Float:y, Float:z, Float:a;
        GetPlayerPos(playerid, x, y, z);
        GetPlayerFacingAngle(playerid, a);
        pAdminCar[playerid] = CreateVehicle(model, x, y, z + 1.0, a, -1, -1, -1);
        PutPlayerInVehicle(playerid, pAdminCar[playerid], 0);
        return 1;
    }

    if (pAdmin[playerid] < 2 && !IsPlayerAdmin(playerid)) return 0;

    if (!strcmp(cmd, "/givemoney", true))
    {
        new target = strval(a1), amount = strval(a2);
        if (!a1[0] || !a2[0] || !IsPlayerConnected(target) || !pLogged[target])
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /givemoney [id] [сумма]");
            return 1;
        }
        GivePlayerMoney(target, amount);
        SavePlayer(target);
        Notify(playerid, "Готово.");
        return 1;
    }

    if (!strcmp(cmd, "/setlevel", true))
    {
        new target = strval(a1), lvl = strval(a2);
        if (!a1[0] || !a2[0] || !IsPlayerConnected(target) || !pLogged[target] || lvl < 1)
        {
            SendClientMessage(playerid, COLOR_GREY, "Использование: /setlevel [id] [уровень]");
            return 1;
        }
        pLevel[target] = lvl;
        pExp[target] = 0;
        SetPlayerScore(target, lvl);
        HudUpdate(target);
        QuestEvent(target, QS_LEVEL, 0);
        SavePlayer(target);
        Notify(playerid, "Готово.");
        return 1;
    }
    return 0;
}
