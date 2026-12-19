// ===================== Задания и обучение =====================
// Задания идут цепочкой. Шаги описаны в таблице gSteps — добавлять новые
// задания можно прямо в неё, не трогая остальной код.

enum
{
    QS_TALK,        // поговорить с NPC (arg — NPC)
    QS_GOTO,        // дойти до точки (arg — точка)
    QS_TAKEJOB,     // устроиться на работу (arg — работа, 0 — любая)
    QS_JOBRUNS,     // выполнить рейсы (arg — работа, 0 — любая; count — сколько)
    QS_LEVEL        // достичь уровня (arg — уровень)
}

enum E_QUEST
{
    qName[48],
    qMoney,
    qExp
}

new const gQuests[][E_QUEST] =
{
    { "Первые шаги",          3000, 6 },
    { "Знакомство с городом", 1500, 4 },
    { "Трудяга",              4000, 8 },
    { "Курьерская доставка",  4000, 8 },
    { "На линии",             7000, 12 }
};

enum E_STEP
{
    stQuest,
    stType,
    stArg,
    stCount,
    stText[96],
    stSpeech[420]
}

new const gSteps[][E_STEP] =
{
    // --- 0. Первые шаги (обучение)
    { 0, QS_TALK, NPC_INSTRUCTOR, 1, "Поговорите с инструктором Иваном",
      "Привет, новенький! Добро пожаловать в Winter RP.\n\n" \
      "Я покажу, как тут всё устроено:\n" \
      "• " YELLOW_HEX "MENU" WHITE_HEX " (кнопка на экране, клавиша Y или /menu) — главное меню.\n" \
      "• Красный маркер на карте — куда идти по заданию.\n" \
      "• За задания и работу дают деньги и опыт.\n\n" \
      "Для начала сходи в " YELLOW_HEX "Центр занятости" WHITE_HEX " — я отметил его на карте." },
    { 0, QS_GOTO, P_JOBCENTER, 1, "Дойдите до Центра занятости (маркер на карте)", "" },
    { 0, QS_TAKEJOB, 0, 1, "Устройтесь на работу (для начала — грузчиком)", "" },
    { 0, QS_JOBRUNS, 0, 3, "Выполните 3 рейса на работе", "" },
    { 0, QS_TALK, NPC_INSTRUCTOR, 1, "Вернитесь к инструктору Ивану",
      "Отлично справился! Вижу, работать ты умеешь.\n\n" \
      "Держи премию — " GREEN_HEX "$3000" WHITE_HEX ". Дальше задания будут сложнее,\n" \
      "а с ростом уровня откроются новые работы:\n" \
      "• 2 уровень — курьер\n• 3 уровень — водитель автобуса\n\n" \
      "Удачи в городе!" },

    // --- 1. Знакомство с городом
    { 1, QS_GOTO, P_HOSPITAL, 1, "Найдите больницу", "" },
    { 1, QS_GOTO, P_POLICE, 1, "Загляните в отделение полиции", "" },
    { 1, QS_TALK, NPC_MECHANIC, 1, "Познакомьтесь с механиком Михалычем",
      "Здорово! Ваня говорил, что ты придёшь.\n\n" \
      "Город у нас небольшой, но зимой тут не скучно.\n" \
      "Больница лечит за $150, полиция подскажет правила,\n" \
      "а я всегда помогу советом по технике. Заходи!" },

    // --- 2. Трудяга
    { 2, QS_JOBRUNS, 0, 15, "Выполните 15 рейсов на любой работе", "" },
    { 2, QS_LEVEL, 2, 1, "Достигните 2 уровня", "" },

    // --- 3. Курьерская доставка
    { 3, QS_TAKEJOB, 2, 1, "Устройтесь курьером (Центр занятости)", "" },
    { 3, QS_JOBRUNS, 2, 5, "Доставьте 5 заказов", "" },

    // --- 4. На линии
    { 4, QS_LEVEL, 3, 1, "Достигните 3 уровня", "" },
    { 4, QS_TALK, NPC_BUSDRIVER, 1, "Поговорите с водителем Петром в автопарке",
      "А, ты тот самый курьер! Слышал о тебе.\n\n" \
      "Автобус — дело ответственное: маршрут из шести остановок,\n" \
      "на каждой платим $90. Устраивайся у меня или в Центре занятости." },
    { 4, QS_JOBRUNS, 3, 12, "Проедьте 12 остановок на автобусе", "" }
};

stock QuestActive(playerid)
{
    return pQStep[playerid] >= 0 && pQStep[playerid] < sizeof gSteps;
}

stock QuestIsTalkWith(playerid, npc)
{
    if (!QuestActive(playerid)) return 0;
    new s = pQStep[playerid];
    return gSteps[s][stType] == QS_TALK && gSteps[s][stArg] == npc;
}

stock QuestGetSpeech(playerid, out[], size)
{
    format(out, size, "%s", gSteps[pQStep[playerid]][stSpeech]);
}

// Ставит маркер на карте для текущего шага
stock QuestGuide(playerid)
{
    if (pCpType[playerid] == CP_GPS) return;   // GPS важнее, вернёмся после
    if (!QuestActive(playerid))
    {
        ClearGuideCheckpoint(playerid);
        return;
    }
    new s = pQStep[playerid];
    switch (gSteps[s][stType])
    {
        case QS_TALK: SetGuideCheckpoint(playerid, CP_QUEST, gNpcPoint[gSteps[s][stArg]]);
        case QS_GOTO: SetGuideCheckpoint(playerid, CP_QUEST, gSteps[s][stArg]);
        case QS_TAKEJOB: SetGuideCheckpoint(playerid, CP_QUEST, P_JOBCENTER);
        default: ClearGuideCheckpoint(playerid);
    }
}

stock QuestAnnounceStep(playerid)
{
    if (!QuestActive(playerid)) return;
    new s = pQStep[playerid], msg[160];
    format(msg, sizeof msg, YELLOW_HEX "Задание: " WHITE_HEX "%s", gSteps[s][stText]);
    Notify(playerid, msg);
}

stock QuestEvent(playerid, type, arg)
{
    if (!pLogged[playerid] || !QuestActive(playerid)) return;
    new s = pQStep[playerid];
    if (gSteps[s][stType] != type) return;

    switch (type)
    {
        case QS_TALK, QS_GOTO:
        {
            if (gSteps[s][stArg] != arg) return;
        }
        case QS_TAKEJOB, QS_JOBRUNS:
        {
            if (gSteps[s][stArg] != 0 && gSteps[s][stArg] != arg) return;
        }
        case QS_LEVEL:
        {
            if (pLevel[playerid] < gSteps[s][stArg]) return;
        }
    }

    pQProg[playerid]++;
    if (pQProg[playerid] < gSteps[s][stCount])
    {
        new t[48];
        format(t, sizeof t, "~w~%d/%d", pQProg[playerid], gSteps[s][stCount]);
        GameTextForPlayer(playerid, t, 1500, 4);
        return;
    }
    QuestAdvance(playerid);
}

stock QuestAdvance(playerid)
{
    new s = pQStep[playerid];
    new q = gSteps[s][stQuest];
    new next = s + 1;
    pQProg[playerid] = 0;

    if (next >= sizeof gSteps || gSteps[next][stQuest] != q)
    {
        // Задание выполнено
        GivePlayerMoney(playerid, gQuests[q][qMoney]);
        new msg[160];
        format(msg, sizeof msg, GREEN_HEX "Задание «%s» выполнено! " WHITE_HEX "Награда: $%d и %d опыта.",
            gQuests[q][qName], gQuests[q][qMoney], gQuests[q][qExp]);
        Notify(playerid, msg);
        GameTextForPlayer(playerid, "~b~~h~QUEST COMPLETE", 3000, 1);
        PlayerPlaySound(playerid, 1058, 0.0, 0.0, 0.0);
        GiveExp(playerid, gQuests[q][qExp]);

        if (next >= sizeof gSteps)
        {
            pQStep[playerid] = -1;
            Notify(playerid, "Вы прошли все задания! Новые появятся в следующих обновлениях.");
            ClearGuideCheckpoint(playerid);
            SavePlayer(playerid);
            return;
        }
        format(msg, sizeof msg, YELLOW_HEX "Новое задание: " WHITE_HEX "«%s»", gQuests[gSteps[next][stQuest]][qName]);
        Notify(playerid, msg);
    }

    pQStep[playerid] = next;
    if (pCpType[playerid] == CP_QUEST) ClearGuideCheckpoint(playerid);
    QuestAnnounceStep(playerid);
    QuestGuide(playerid);
    SavePlayer(playerid);

    // Шаг «достичь уровня» может быть уже выполнен
    if (gSteps[next][stType] == QS_LEVEL) QuestEvent(playerid, QS_LEVEL, 0);
}

stock QuestShowDialog(playerid)
{
    if (!QuestActive(playerid))
    {
        ShowPlayerDialog(playerid, DLG_QUEST, DIALOG_STYLE_MSGBOX, "Задания",
            "Все задания выполнены. Следите за обновлениями!", "OK", "");
        return 1;
    }
    new s = pQStep[playerid], q = gSteps[s][stQuest];
    new text[900], line[160], first = s, num = 0, total = 0;
    while (first > 0 && gSteps[first - 1][stQuest] == q) first--;
    for (new i = first; i < sizeof gSteps && gSteps[i][stQuest] == q; i++) total++;

    format(text, sizeof text, ICE_HEX "%s" WHITE_HEX "\n\n", gQuests[q][qName]);
    for (new i = first; i < sizeof gSteps && gSteps[i][stQuest] == q; i++)
    {
        num++;
        if (i < s)       format(line, sizeof line, GREEN_HEX "[+] %s\n", gSteps[i][stText]);
        else if (i == s)
        {
            if (gSteps[i][stCount] > 1)
                format(line, sizeof line, YELLOW_HEX "> %s (%d/%d)\n", gSteps[i][stText], pQProg[playerid], gSteps[i][stCount]);
            else
                format(line, sizeof line, YELLOW_HEX "> %s\n", gSteps[i][stText]);
        }
        else             format(line, sizeof line, GREY_HEX "• %s\n", gSteps[i][stText]);
        strcat(text, line);
    }
    format(line, sizeof line, WHITE_HEX "\nНаграда: " GREEN_HEX "$%d" WHITE_HEX " и %d опыта", gQuests[q][qMoney], gQuests[q][qExp]);
    strcat(text, line);
    ShowPlayerDialog(playerid, DLG_QUEST, DIALOG_STYLE_MSGBOX, "Задания", text, "Маршрут", "Закрыть");
    return 1;
}
