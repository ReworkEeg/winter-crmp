// ===================== Интерфейс (HUD) =====================
// Стандартные шрифты GTA не содержат кириллицу, поэтому надписи на HUD —
// латиницей. Всё остальное (диалоги, чат, подписи) — на русском.

new Text:gTdLogo;
new Text:gTdMenu;
new PlayerText:pTdInfo[MAX_PLAYERS];

stock HudInit()
{
    gTdLogo = TextDrawCreate(608.0, 6.0, "~b~~h~WINTER ~w~RP");
    TextDrawAlignment(gTdLogo, 3);
    TextDrawFont(gTdLogo, 3);
    TextDrawLetterSize(gTdLogo, 0.42, 1.6);
    TextDrawSetOutline(gTdLogo, 1);
    TextDrawSetProportional(gTdLogo, 1);
    TextDrawColor(gTdLogo, -1);
    TextDrawBackgroundColor(gTdLogo, 0x000000AA);

    gTdMenu = TextDrawCreate(586.0, 420.0, "MENU");
    TextDrawAlignment(gTdMenu, 2);
    TextDrawFont(gTdMenu, 2);
    TextDrawLetterSize(gTdMenu, 0.30, 1.3);
    TextDrawColor(gTdMenu, 0x0B1A2EFF);
    TextDrawSetOutline(gTdMenu, 0);
    TextDrawSetProportional(gTdMenu, 1);
    TextDrawUseBox(gTdMenu, 1);
    TextDrawBoxColor(gTdMenu, 0x9FD8FFDD);
    TextDrawTextSize(gTdMenu, 18.0, 60.0);
    TextDrawSetSelectable(gTdMenu, 1);
}

stock HudCreateForPlayer(playerid)
{
    pTdInfo[playerid] = CreatePlayerTextDraw(playerid, 608.0, 100.0, " ");
    PlayerTextDrawAlignment(playerid, pTdInfo[playerid], 3);
    PlayerTextDrawFont(playerid, pTdInfo[playerid], 1);
    PlayerTextDrawLetterSize(playerid, pTdInfo[playerid], 0.28, 1.2);
    PlayerTextDrawSetOutline(playerid, pTdInfo[playerid], 1);
    PlayerTextDrawSetProportional(playerid, pTdInfo[playerid], 1);
    PlayerTextDrawColor(playerid, pTdInfo[playerid], -1);
    PlayerTextDrawBackgroundColor(playerid, pTdInfo[playerid], 0x000000AA);
}

stock HudShow(playerid)
{
    TextDrawShowForPlayer(playerid, gTdLogo);
    TextDrawShowForPlayer(playerid, gTdMenu);
    HudUpdate(playerid);
    PlayerTextDrawShow(playerid, pTdInfo[playerid]);
}

stock HudUpdate(playerid)
{
    if (!pLogged[playerid]) return;
    new s[128];
    if (pShift[playerid])
    {
        format(s, sizeof s, "LVL %d  ~b~~h~EXP %d/%d~n~~y~SHIFT +$%d",
            pLevel[playerid], pExp[playerid], ExpForLevel(pLevel[playerid]), pShiftEarned[playerid]);
    }
    else
    {
        format(s, sizeof s, "LVL %d  ~b~~h~EXP %d/%d",
            pLevel[playerid], pExp[playerid], ExpForLevel(pLevel[playerid]));
    }
    PlayerTextDrawSetString(playerid, pTdInfo[playerid], s);
}
