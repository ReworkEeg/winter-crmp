// ===================== Точки на карте =====================
// Все важные места хранятся в базе (таблица points) и меняются в игре
// командой /setpoint <ключ>. По умолчанию они расставлены вокруг спавна.

enum
{
    P_SPAWN,
    P_INSTRUCTOR,
    P_JOBCENTER,
    P_HOSPITAL,
    P_POLICE,
    P_MECHANIC,
    P_LOADER_TAKE,
    P_LOADER_DROP,
    P_COURIER_DEPOT,
    P_COURIER_1,
    P_COURIER_2,
    P_COURIER_3,
    P_COURIER_4,
    P_BUS_DEPOT,
    P_BUS_1,
    P_BUS_2,
    P_BUS_3,
    P_BUS_4,
    P_BUS_5,
    P_BUS_6,
    P_MAX
}

new const gPointKey[P_MAX][] =
{
    "spawn", "instructor", "jobcenter", "hospital", "police", "mechanic",
    "loader_take", "loader_drop",
    "courier_depot", "courier_1", "courier_2", "courier_3", "courier_4",
    "bus_depot", "bus_1", "bus_2", "bus_3", "bus_4", "bus_5", "bus_6"
};

new const gPointName[P_MAX][] =
{
    "Место появления", "Инструктор Иван", "Центр занятости", "Больница", "Полиция", "Автосервис",
    "Склад (погрузка)", "Склад (разгрузка)",
    "Курьерская служба", "Курьер: адрес 1", "Курьер: адрес 2", "Курьер: адрес 3", "Курьер: адрес 4",
    "Автобусный парк", "Остановка 1", "Остановка 2", "Остановка 3", "Остановка 4", "Остановка 5", "Остановка 6"
};

// Смещения от спавна (x, y), если точка ещё не настроена.
new const Float:gPointDefOff[P_MAX][2] =
{
    {0.0, 0.0}, {6.0, 4.0}, {30.0, 10.0}, {-40.0, 20.0}, {-40.0, -25.0}, {60.0, -30.0},
    {80.0, 40.0}, {95.0, 60.0},
    {-70.0, 60.0}, {-150.0, 120.0}, {150.0, 150.0}, {200.0, -120.0}, {-180.0, -160.0},
    {40.0, -70.0}, {120.0, -70.0}, {220.0, 0.0}, {160.0, 120.0}, {0.0, 180.0}, {-140.0, 100.0}, {-120.0, -60.0}
};

// Иконка на радаре (0 — без иконки) и модель пикапа (0 — без пикапа).
new const gPointIcon[P_MAX] =
{
    0, 56, 42, 22, 30, 27,
    51, 0,
    53, 0, 0, 0, 0,
    55, 0, 0, 0, 0, 0, 0
};

new const gPointPickup[P_MAX] =
{
    0, 1239, 1274, 1240, 1247, 1239,
    1239, 0,
    1239, 0, 0, 0, 0,
    1239, 0, 0, 0, 0, 0, 0
};

// Подпись над пикапом
new const gPointLabel[P_MAX][] =
{
    "",
    "Инструктор Иван\n" GREY_HEX "подойдите, чтобы поговорить",
    "Центр занятости\n" GREY_HEX "устройство на работу",
    "Больница\n" GREY_HEX "лечение — $150",
    "Полиция\n" GREY_HEX "справочная",
    "Механик Михалыч\n" GREY_HEX "подойдите, чтобы поговорить",
    "Прораб Сергей\n" GREY_HEX "работа грузчиком",
    "",
    "Курьерская служба\n" GREY_HEX "работа курьером (с 2 уровня)",
    "", "", "", "",
    "Водитель Пётр\n" GREY_HEX "автобусный парк (с 3 уровня)",
    "", "", "", "", "", ""
};

// Точки, которые показываются в GPS
new const gGpsPoints[] =
{
    P_INSTRUCTOR, P_JOBCENTER, P_HOSPITAL, P_POLICE, P_MECHANIC,
    P_LOADER_TAKE, P_COURIER_DEPOT, P_BUS_DEPOT
};

new Float:gPoint[P_MAX][4];
new gPointPickupId[P_MAX] = { -1, ... };
new Text3D:gPointLabelId[P_MAX] = { Text3D:-1, ... };

stock PointsInit()
{
    DbExec("CREATE TABLE IF NOT EXISTS points (key TEXT PRIMARY KEY, x REAL, y REAL, z REAL, a REAL)");

    new q[128], buf[24];
    for (new p = 0; p < P_MAX; p++)
    {
        format(q, sizeof q, "SELECT x, y, z, a FROM points WHERE key='%s'", gPointKey[p]);
        new DBResult:r = db_query(gDB, q);
        if (r && db_num_rows(r) > 0)
        {
            for (new i = 0; i < 4; i++)
            {
                db_get_field(r, i, buf, sizeof buf);
                gPoint[p][i] = floatstr(buf);
            }
        }
        else
        {
            // Значения по умолчанию — относительно настроенного спавна
            new Float:sx = (p == P_SPAWN) ? DEF_SPAWN_X : gPoint[P_SPAWN][0];
            new Float:sy = (p == P_SPAWN) ? DEF_SPAWN_Y : gPoint[P_SPAWN][1];
            new Float:sz = (p == P_SPAWN) ? DEF_SPAWN_Z : gPoint[P_SPAWN][2];
            gPoint[p][0] = sx + gPointDefOff[p][0];
            gPoint[p][1] = sy + gPointDefOff[p][1];
            gPoint[p][2] = sz;
            gPoint[p][3] = DEF_SPAWN_A;
        }
        if (r) db_free_result(r);
    }

    for (new p = 0; p < P_MAX; p++) PointCreateObjects(p);
}

stock PointCreateObjects(p)
{
    if (gPointPickupId[p] != -1)
    {
        DestroyPickup(gPointPickupId[p]);
        gPointPickupId[p] = -1;
    }
    if (gPointLabelId[p] != Text3D:-1)
    {
        Delete3DTextLabel(gPointLabelId[p]);
        gPointLabelId[p] = Text3D:-1;
    }
    // У точек с NPC пикап ставится чуть впереди NPC, чтобы игрок не застревал в нём
    new Float:x = gPoint[p][0], Float:y = gPoint[p][1];
    if (PointHasNpc(p))
    {
        x += 1.5 * floatsin(-gPoint[p][3], degrees);
        y += 1.5 * floatcos(-gPoint[p][3], degrees);
    }
    if (gPointPickup[p])
    {
        gPointPickupId[p] = CreatePickup(gPointPickup[p], 1, x, y, gPoint[p][2], 0);
    }
    if (gPointLabel[p][0])
    {
        gPointLabelId[p] = Create3DTextLabel(gPointLabel[p], COLOR_NPC, gPoint[p][0], gPoint[p][1], gPoint[p][2] + 1.2, 15.0, 0, 1);
    }
}

stock PointSet(p, Float:x, Float:y, Float:z, Float:a)
{
    gPoint[p][0] = x;
    gPoint[p][1] = y;
    gPoint[p][2] = z;
    gPoint[p][3] = a;

    new q[200];
    format(q, sizeof q, "INSERT OR REPLACE INTO points (key, x, y, z, a) VALUES ('%s', %f, %f, %f, %f)",
        gPointKey[p], x, y, z, a);
    DbExec(q);
    PointCreateObjects(p);
    NpcPointMoved(p);
    for (new i = 0; i < MAX_PLAYERS; i++)
    {
        if (IsPlayerConnected(i) && !IsPlayerNPC(i)) PointsShowIcons(i);
    }
}

stock PointByKey(const key[])
{
    for (new p = 0; p < P_MAX; p++)
    {
        if (!strcmp(key, gPointKey[p], true)) return p;
    }
    return -1;
}

stock PointByPickup(pickupid)
{
    for (new p = 0; p < P_MAX; p++)
    {
        if (gPointPickupId[p] == pickupid) return p;
    }
    return -1;
}

stock PointsShowIcons(playerid)
{
    new icon = 0;
    for (new p = 0; p < P_MAX && icon < 32; p++)
    {
        if (!gPointIcon[p]) continue;
        SetPlayerMapIcon(playerid, icon++, gPoint[p][0], gPoint[p][1], gPoint[p][2], gPointIcon[p], 0, 0);
    }
}
