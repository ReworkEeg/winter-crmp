// ===================== Меню, GPS, помощь =====================

stock ShowMainMenu(playerid)
{
    ShowPlayerDialog(playerid, DLG_MENU, DIALOG_STYLE_LIST, ICE_HEX "Winter RP — меню",
        "Статистика\n" \
        "Задания\n" \
        "GPS-навигатор\n" \
        "Работа\n" \
        "Помощь и обучение\n" \
        "Убрать метку с карты",
        "Выбрать", "Закрыть");
    return 1;
}

stock MenuResponse(playerid, response, listitem)
{
    if (!response) return 1;
    switch (listitem)
    {
        case 0: ShowStats(playerid);
        case 1: QuestShowDialog(playerid);
        case 2: ShowGps(playerid);
        case 3: ShowJobMenu(playerid);
        case 4: ShowHelp(playerid);
        case 5:
        {
            ClearGuideCheckpoint(playerid);
            Notify(playerid, "Метка убрана. Маркер задания вернётся через меню «Задания» > «Маршрут».");
        }
    }
    return 1;
}

stock ShowStats(playerid)
{
    new text[400];
    format(text, sizeof text,
        WHITE_HEX "Имя: " ICE_HEX "%s\n" \
        WHITE_HEX "Аккаунт: " ICE_HEX "#%d\n" \
        WHITE_HEX "Уровень: " ICE_HEX "%d" WHITE_HEX "  (опыт %d/%d)\n" \
        WHITE_HEX "Деньги: " GREEN_HEX "$%d\n" \
        WHITE_HEX "Работа: " ICE_HEX "%s\n" \
        WHITE_HEX "Админ-уровень: " ICE_HEX "%d",
        PlayerName(playerid), pID[playerid], pLevel[playerid], pExp[playerid], ExpForLevel(pLevel[playerid]),
        GetPlayerMoney(playerid), gJobName[pJob[playerid]], pAdmin[playerid]);
    ShowPlayerDialog(playerid, DLG_STATS, DIALOG_STYLE_MSGBOX, "Статистика", text, "Назад", "Закрыть");
    return 1;
}

stock ShowGps(playerid)
{
    new text[512], line[64];
    for (new i = 0; i < sizeof gGpsPoints; i++)
    {
        format(line, sizeof line, "%s\n", gPointName[gGpsPoints[i]]);
        strcat(text, line);
    }
    ShowPlayerDialog(playerid, DLG_GPS, DIALOG_STYLE_LIST, "GPS-навигатор", text, "Проложить", "Назад");
    return 1;
}

stock GpsResponse(playerid, response, listitem)
{
    if (!response) return ShowMainMenu(playerid), 1;
    if (listitem < 0 || listitem >= sizeof gGpsPoints) return 1;
    new p = gGpsPoints[listitem];
    SetGuideCheckpoint(playerid, CP_GPS, p);
    new s[96];
    format(s, sizeof s, "Маршрут до «%s» отмечен на карте.", gPointName[p]);
    Notify(playerid, s);
    return 1;
}

stock ShowJobMenu(playerid)
{
    if (pJob[playerid] == JOB_NONE)
    {
        ShowPlayerDialog(playerid, DLG_JOB, DIALOG_STYLE_MSGBOX, "Работа",
            "Вы нигде не работаете.\n\nУстроиться можно в " YELLOW_HEX "Центре занятости" WHITE_HEX ".\nПроложить туда маршрут?",
            "Маршрут", "Назад");
        return 1;
    }
    new text[200];
    format(text, sizeof text, "%s\nМаршрут к работе\n" RED_HEX "Уволиться",
        pShift[playerid] ? ("Закончить смену") : ("Начать смену"));
    new title[64];
    format(title, sizeof title, "Работа: %s", gJobName[pJob[playerid]]);
    ShowPlayerDialog(playerid, DLG_JOB, DIALOG_STYLE_LIST, title, text, "Выбрать", "Назад");
    return 1;
}

stock JobMenuResponse(playerid, response, listitem)
{
    if (!response) return ShowMainMenu(playerid), 1;
    if (pJob[playerid] == JOB_NONE)
    {
        SetGuideCheckpoint(playerid, CP_GPS, P_JOBCENTER);
        return 1;
    }
    switch (listitem)
    {
        case 0:
        {
            if (pShift[playerid]) JobEndShift(playerid);
            else JobStartShift(playerid);
        }
        case 1:
        {
            new p = P_LOADER_TAKE;
            if (pJob[playerid] == JOB_COURIER) p = P_COURIER_DEPOT;
            else if (pJob[playerid] == JOB_BUS) p = P_BUS_DEPOT;
            SetGuideCheckpoint(playerid, CP_GPS, p);
            Notify(playerid, "Маршрут к месту работы отмечен на карте.");
        }
        case 2: JobQuit(playerid);
    }
    return 1;
}

stock ShowHelp(playerid)
{
    ShowPlayerDialog(playerid, DLG_HELP, DIALOG_STYLE_LIST, "Помощь и обучение",
        "Основы игры\nУровни и опыт\nРаботы\nЗадания\nКоманды\nПравила сервера",
        "Открыть", "Назад");
    return 1;
}

stock HelpResponse(playerid, response, listitem)
{
    if (!response) return ShowMainMenu(playerid), 1;
    new text[900], title[32];
    switch (listitem)
    {
        case 0:
        {
            title = "Основы игры";
            text = "Winter RP — ролевой сервер. Вы играете за жителя зимнего города.\n\n" \
                   "• Открыть меню: кнопка " YELLOW_HEX "MENU" WHITE_HEX " на экране, клавиша " YELLOW_HEX "Y" WHITE_HEX " или " YELLOW_HEX "/menu" WHITE_HEX ".\n" \
                   "• Жёлтые иконки (i) на земле — NPC и важные места. Подойдите к ним.\n" \
                   "• Красный маркер — цель задания или GPS.\n" \
                   "• Красный круг на дороге — точка работы.\n" \
                   "• Чат слышат только игроки рядом (20 м).";
        }
        case 1:
        {
            title = "Уровни и опыт";
            text = "Опыт дают работы и задания.\n\n" \
                   "Для следующего уровня нужно (4 + уровень x 4) опыта.\n" \
                   "С уровнем открываются новые работы:\n" \
                   "• 1 уровень — грузчик\n• 2 уровень — курьер\n• 3 уровень — водитель автобуса";
        }
        case 2:
        {
            title = "Работы";
            text = "Устроиться можно в Центре занятости или у NPC.\n\n" \
                   YELLOW_HEX "Грузчик" WHITE_HEX " — носите ящики со склада. $120 за ящик.\n" \
                   YELLOW_HEX "Курьер" WHITE_HEX " — развозите заказы на фургоне. $280 за доставку.\n" \
                   YELLOW_HEX "Водитель автобуса" WHITE_HEX " — 6 остановок, $90 за каждую.\n\n" \
                   "Начать или закончить смену — в меню «Работа».";
        }
        case 3:
        {
            title = "Задания";
            text = "Задания идут цепочкой и учат основам игры.\n" \
                   "За каждое — деньги и опыт.\n\n" \
                   "Текущее задание: меню > «Задания».\n" \
                   "Кнопка «Маршрут» снова покажет цель на карте.";
        }
        case 4:
        {
            title = "Команды";
            text = "/menu — главное меню\n/gps — навигатор\n/quest — задания\n/job — работа\n" \
                   "/stats — статистика\n/help — помощь\n\n" \
                   GREY_HEX "Админ: /setpoint, /points, /gotop, /tp, /veh, /givemoney, /setlevel, /makeadmin";
        }
        case 5:
        {
            title = "Правила";
            text = "1. Уважайте других игроков.\n" \
                   "2. Запрещены читы и сторонние программы.\n" \
                   "3. Ник — в формате Имя_Фамилия.\n" \
                   "4. Не убивайте игроков без ролевой причины (DM).\n" \
                   "5. Не используйте баги игры.\n\n" \
                   "За нарушения — предупреждение, кик или бан.";
        }
        default: return 1;
    }
    ShowPlayerDialog(playerid, DLG_HELP_PAGE, DIALOG_STYLE_MSGBOX, title, text, "Назад", "Закрыть");
    return 1;
}

stock InteractPoint(playerid, p)
{
    new now = gettime();
    if (now - pLastInteract[playerid] < 3) return 1;
    pLastInteract[playerid] = now;

    new n = NpcByPoint(p);
    if (n != -1) return NpcInteract(playerid, n);

    switch (p)
    {
        case P_JOBCENTER, P_COURIER_DEPOT: JobCenterDialog(playerid);
        case P_HOSPITAL:
        {
            new text[160];
            format(text, sizeof text, "Подлечиться за " GREEN_HEX "$%d" WHITE_HEX "?", HEAL_PRICE);
            ShowPlayerDialog(playerid, DLG_HOSPITAL, DIALOG_STYLE_MSGBOX, "Больница", text, "Да", "Нет");
        }
        case P_POLICE: HelpResponse(playerid, 1, 5);
    }
    return 1;
}

stock HospitalResponse(playerid, response)
{
    if (!response) return 1;
    if (GetPlayerMoney(playerid) < HEAL_PRICE)
    {
        Notify(playerid, RED_HEX "Недостаточно денег.");
        return 1;
    }
    GivePlayerMoney(playerid, -HEAL_PRICE);
    SetPlayerHealth(playerid, 100.0);
    Notify(playerid, "Вы вылечены.");
    return 1;
}
