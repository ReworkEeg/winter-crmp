// ===================== NPC =====================
// NPC-боты стоят на своих точках (нужен файл npcmodes/winter_npc.amx и
// исполняемый файл samp-npc из пакета сервера). Разговор с NPC — через
// пикап перед ним, поэтому всё работает, даже если боты не запустились.

enum
{
    NPC_INSTRUCTOR,
    NPC_MECHANIC,
    NPC_FOREMAN,
    NPC_BUSDRIVER,
    NPC_MAX
}

new const gNpcPoint[NPC_MAX] = { P_INSTRUCTOR, P_MECHANIC, P_LOADER_TAKE, P_BUS_DEPOT };
new const gNpcBot[NPC_MAX][] = { "Ivan_Instructor", "Mihalych_Mechanic", "Sergey_Foreman", "Petr_Driver" };
new const gNpcTitle[NPC_MAX][] = { "Инструктор Иван", "Механик Михалыч", "Прораб Сергей", "Водитель Пётр" };
new const gNpcSkin[NPC_MAX] = { 17, 50, 260, 253 };

new const gNpcSpeech[NPC_MAX][] =
{
    "Привет! Я помогаю новичкам освоиться в городе.\n\n" \
    "• Меню сервера — кнопка MENU на экране, клавиша Y или команда /menu.\n" \
    "• Все важные места есть в GPS-навигаторе.\n" \
    "• Деньги и опыт дают работы и задания.\n\n" \
    "Если что-то непонятно — загляни в раздел «Помощь и обучение».",

    "Здорово! Я Михалыч, чиню всё, что ездит.\n\n" \
    "Совет от старика: машину береги, а если сломается на смене —\n" \
    "смена закончится, и придётся начинать заново.",

    "Нужны крепкие руки! Работа грузчика: берёшь ящик на складе\n" \
    "и несёшь к точке разгрузки. Платим $120 за ящик.\n\n" \
    "Хочешь поработать?",

    "Водитель автобуса — работа для опытных (с 3 уровня).\n" \
    "Едешь по маршруту, на каждой остановке — $90.\n\n" \
    "Готов выйти на линию?"
};

new gNpcPlayer[NPC_MAX] = { INVALID_PLAYER_ID, ... };
new pTalkNpc[MAX_PLAYERS];

stock NpcInit()
{
    for (new n = 0; n < NPC_MAX; n++)
    {
        ConnectNPC(gNpcBot[n], "winter_npc");
    }
}

stock NpcByPoint(p)
{
    for (new n = 0; n < NPC_MAX; n++)
    {
        if (gNpcPoint[n] == p) return n;
    }
    return -1;
}

stock PointHasNpc(p)
{
    return NpcByPoint(p) != -1;
}

stock NpcByPlayer(playerid)
{
    new name[MAX_PLAYER_NAME];
    GetPlayerName(playerid, name, sizeof name);
    for (new n = 0; n < NPC_MAX; n++)
    {
        if (!strcmp(name, gNpcBot[n])) return n;
    }
    return -1;
}

stock NpcOnConnect(playerid)
{
    new n = NpcByPlayer(playerid);
    if (n == -1) return 0;
    gNpcPlayer[n] = playerid;
    NpcSetSpawn(playerid, n);
    return 1;
}

stock NpcOnDisconnect(playerid)
{
    for (new n = 0; n < NPC_MAX; n++)
    {
        if (gNpcPlayer[n] == playerid) gNpcPlayer[n] = INVALID_PLAYER_ID;
    }
}

stock NpcSetSpawn(playerid, n)
{
    new p = gNpcPoint[n];
    SetSpawnInfo(playerid, NO_TEAM, gNpcSkin[n], gPoint[p][0], gPoint[p][1], gPoint[p][2], gPoint[p][3], 0, 0, 0, 0, 0, 0);
}

stock NpcOnSpawn(playerid)
{
    new n = NpcByPlayer(playerid);
    if (n == -1) return 0;
    new p = gNpcPoint[n];
    SetPlayerSkin(playerid, gNpcSkin[n]);
    SetPlayerPos(playerid, gPoint[p][0], gPoint[p][1], gPoint[p][2]);
    SetPlayerFacingAngle(playerid, gPoint[p][3]);
    SetPlayerColor(playerid, COLOR_NPC);
    return 1;
}

stock NpcPointMoved(p)
{
    new n = NpcByPoint(p);
    if (n == -1 || gNpcPlayer[n] == INVALID_PLAYER_ID) return;
    NpcSetSpawn(gNpcPlayer[n], n);
    SetPlayerPos(gNpcPlayer[n], gPoint[p][0], gPoint[p][1], gPoint[p][2]);
    SetPlayerFacingAngle(gNpcPlayer[n], gPoint[p][3]);
}

stock NpcInteract(playerid, n)
{
    pTalkNpc[playerid] = n;

    // Если по заданию нужно поговорить именно с этим NPC — показываем реплику задания
    if (QuestIsTalkWith(playerid, n))
    {
        new speech[600];
        QuestGetSpeech(playerid, speech, sizeof speech);
        ShowPlayerDialog(playerid, DLG_NPC_QUEST, DIALOG_STYLE_MSGBOX, gNpcTitle[n], speech, "Далее", "");
        return 1;
    }

    switch (n)
    {
        case NPC_INSTRUCTOR:
            ShowPlayerDialog(playerid, DLG_NPC_TALK, DIALOG_STYLE_MSGBOX, gNpcTitle[n], gNpcSpeech[n], "Помощь", "Закрыть");
        case NPC_FOREMAN, NPC_BUSDRIVER:
            ShowPlayerDialog(playerid, DLG_NPC_TALK, DIALOG_STYLE_MSGBOX, gNpcTitle[n], gNpcSpeech[n], "Да", "Нет");
        default:
            ShowPlayerDialog(playerid, DLG_NPC_TALK, DIALOG_STYLE_MSGBOX, gNpcTitle[n], gNpcSpeech[n], "Закрыть", "");
    }
    return 1;
}

stock NpcTalkResponse(playerid, response)
{
    if (!response) return 1;
    switch (pTalkNpc[playerid])
    {
        case NPC_INSTRUCTOR: ShowHelp(playerid);
        case NPC_FOREMAN: JobTake(playerid, JOB_LOADER);
        case NPC_BUSDRIVER: JobTake(playerid, JOB_BUS);
    }
    return 1;
}
