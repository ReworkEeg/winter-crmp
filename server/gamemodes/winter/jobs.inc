// ===================== Работы =====================

new const gJobName[JOB_MAX][] = { "Безработный", "Грузчик", "Курьер", "Водитель автобуса" };
new const gJobLevel[JOB_MAX] = { 0, 1, 2, 3 };
new const gJobPay[JOB_MAX] = { 0, 120, 280, 90 };
new const gJobExp[JOB_MAX] = { 0, 1, 2, 1 };
new const gJobVehModel[JOB_MAX] = { 0, 0, 482, 431 };
new const gJobDesc[JOB_MAX][] =
{
    "",
    "Носите ящики со склада к точке разгрузки. $120 за ящик.",
    "Развозите заказы по адресам на фургоне. $280 за доставку.",
    "Возите пассажиров по маршруту из 6 остановок. $90 за остановку."
};

new const gBusRoute[] = { P_BUS_1, P_BUS_2, P_BUS_3, P_BUS_4, P_BUS_5, P_BUS_6 };
new const gCourierPoints[] = { P_COURIER_1, P_COURIER_2, P_COURIER_3, P_COURIER_4 };

stock JobCenterDialog(playerid)
{
    new text[400], line[96];
    for (new j = 1; j < JOB_MAX; j++)
    {
        if (pLevel[playerid] >= gJobLevel[j])
            format(line, sizeof line, WHITE_HEX "%s  " GREEN_HEX "$%d\n", gJobName[j], gJobPay[j]);
        else
            format(line, sizeof line, GREY_HEX "%s (с %d уровня)  " GREY_HEX "$%d\n", gJobName[j], gJobLevel[j], gJobPay[j]);
        strcat(text, line);
    }
    if (pJob[playerid] != JOB_NONE) strcat(text, RED_HEX "Уволиться");
    ShowPlayerDialog(playerid, DLG_JOBCENTER, DIALOG_STYLE_LIST, "Центр занятости", text, "Выбрать", "Закрыть");
}

stock JobCenterResponse(playerid, response, listitem)
{
    if (!response) return 1;
    new job = listitem + 1;
    if (job >= JOB_MAX)
    {
        JobQuit(playerid);
        return 1;
    }
    JobTake(playerid, job);
    return 1;
}

stock JobTake(playerid, job)
{
    if (pLevel[playerid] < gJobLevel[job])
    {
        new s[96];
        format(s, sizeof s, RED_HEX "Эта работа доступна с %d уровня.", gJobLevel[job]);
        Notify(playerid, s);
        return 0;
    }
    if (pShift[playerid]) JobEndShift(playerid);

    pJob[playerid] = job;
    new s[160];
    format(s, sizeof s, "Вы устроились: " YELLOW_HEX "%s" WHITE_HEX ". %s", gJobName[job], gJobDesc[job]);
    Notify(playerid, s);
    SavePlayer(playerid);
    QuestEvent(playerid, QS_TAKEJOB, job);
    JobStartShift(playerid);
    return 1;
}

stock JobQuit(playerid)
{
    if (pShift[playerid]) JobEndShift(playerid);
    pJob[playerid] = JOB_NONE;
    Notify(playerid, "Вы уволились с работы.");
    SavePlayer(playerid);
}

stock JobStartShift(playerid)
{
    new job = pJob[playerid];
    if (job == JOB_NONE)
    {
        Notify(playerid, "Вы нигде не работаете. Устройтесь в Центре занятости.");
        return 0;
    }
    if (pShift[playerid]) return 0;

    pShift[playerid] = true;
    pJobStep[playerid] = 0;
    pShiftEarned[playerid] = 0;

    switch (job)
    {
        case JOB_LOADER:
        {
            JobSetCp(playerid, P_LOADER_TAKE, P_LOADER_DROP);
            Notify(playerid, "Смена началась. Возьмите ящик на складе (красный маркер).");
        }
        case JOB_COURIER, JOB_BUS:
        {
            new p = (job == JOB_COURIER) ? P_COURIER_DEPOT : P_BUS_DEPOT;
            // Транспорт ставим рядом с депо
            new Float:x = gPoint[p][0] + 4.0 * floatsin(-(gPoint[p][3] + 90.0), degrees);
            new Float:y = gPoint[p][1] + 4.0 * floatcos(-(gPoint[p][3] + 90.0), degrees);
            pJobVeh[playerid] = CreateVehicle(gJobVehModel[job], x, y, gPoint[p][2] + 1.0, gPoint[p][3], 1, 1, -1);
            PutPlayerInVehicle(playerid, pJobVeh[playerid], 0);
            if (job == JOB_COURIER)
            {
                JobNextCourier(playerid);
                Notify(playerid, "Смена началась. Доставьте заказ по адресу (красный маркер).");
            }
            else
            {
                JobSetCp(playerid, gBusRoute[0], gBusRoute[1]);
                Notify(playerid, "Смена началась. Езжайте по маршруту, остановки отмечены маркером.");
            }
        }
    }
    HudUpdate(playerid);
    return 1;
}

stock JobEndShift(playerid)
{
    if (!pShift[playerid]) return;
    pShift[playerid] = false;
    DisablePlayerRaceCheckpoint(playerid);
    RemovePlayerAttachedObject(playerid, 0);
    SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
    if (pJobVeh[playerid] != INVALID_VEHICLE_ID)
    {
        DestroyVehicle(pJobVeh[playerid]);
        pJobVeh[playerid] = INVALID_VEHICLE_ID;
    }
    if (IsPlayerConnected(playerid))
    {
        new s[96];
        format(s, sizeof s, "Смена окончена. Заработано: " GREEN_HEX "$%d", pShiftEarned[playerid]);
        Notify(playerid, s);
        HudUpdate(playerid);
    }
}

stock JobSetCp(playerid, p, nextp)
{
    pJobTarget[playerid] = p;
    DisablePlayerRaceCheckpoint(playerid);
    SetPlayerRaceCheckpoint(playerid, 0, gPoint[p][0], gPoint[p][1], gPoint[p][2],
        gPoint[nextp][0], gPoint[nextp][1], gPoint[nextp][2], (pJob[playerid] == JOB_LOADER) ? 2.0 : 5.0);
}

stock JobNextCourier(playerid)
{
    new p;
    do
    {
        p = gCourierPoints[random(sizeof gCourierPoints)];
    }
    while (p == pJobTarget[playerid]);
    JobSetCp(playerid, p, P_COURIER_DEPOT);
}

stock JobPay(playerid)
{
    new job = pJob[playerid];
    GiveMoneyMsg(playerid, gJobPay[job]);
    pShiftEarned[playerid] += gJobPay[job];
    GiveExp(playerid, gJobExp[job]);
    QuestEvent(playerid, QS_JOBRUNS, job);
    HudUpdate(playerid);
}

stock JobOnRaceCheckpoint(playerid)
{
    if (!pShift[playerid]) return 0;
    new job = pJob[playerid];

    if (job != JOB_LOADER && !IsPlayerInVehicle(playerid, pJobVeh[playerid]))
    {
        Notify(playerid, RED_HEX "Нужно быть в рабочем транспорте.");
        return 1;
    }

    switch (job)
    {
        case JOB_LOADER:
        {
            if (IsPlayerInAnyVehicle(playerid)) return 1;
            if (pJobStep[playerid] == 0)
            {
                pJobStep[playerid] = 1;
                SetPlayerAttachedObject(playerid, 0, 1271, 1, 0.20, 0.45, 0.0, 0.0, 90.0, 0.0, 0.6, 0.6, 0.6);
                SetPlayerSpecialAction(playerid, SPECIAL_ACTION_CARRY);
                JobSetCp(playerid, P_LOADER_DROP, P_LOADER_TAKE);
                GameTextForPlayer(playerid, "~w~Carry the box", 1500, 4);
            }
            else
            {
                pJobStep[playerid] = 0;
                RemovePlayerAttachedObject(playerid, 0);
                SetPlayerSpecialAction(playerid, SPECIAL_ACTION_NONE);
                JobSetCp(playerid, P_LOADER_TAKE, P_LOADER_DROP);
                JobPay(playerid);
            }
        }
        case JOB_COURIER:
        {
            JobPay(playerid);
            JobNextCourier(playerid);
        }
        case JOB_BUS:
        {
            JobPay(playerid);
            pJobStep[playerid] = (pJobStep[playerid] + 1) % sizeof gBusRoute;
            new nxt = (pJobStep[playerid] + 1) % sizeof gBusRoute;
            JobSetCp(playerid, gBusRoute[pJobStep[playerid]], gBusRoute[nxt]);
        }
    }
    return 1;
}

stock JobOnVehicleDeath(vehicleid)
{
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && pShift[i] && pJobVeh[i] == vehicleid)
        {
            Notify(i, RED_HEX "Рабочий транспорт уничтожен.");
            JobEndShift(i);
        }
    }
}

stock JobOnExitVehicle(playerid, vehicleid)
{
    if (pShift[playerid] && pJobVeh[playerid] == vehicleid)
    {
        Notify(playerid, "Вы вышли из рабочего транспорта. Вернитесь в него или закончите смену в меню.");
    }
}
