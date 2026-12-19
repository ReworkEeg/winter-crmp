// ===================== Настройки Winter RP =====================

#define SERVER_NAME     "Winter RP"
#define MODE_VERSION    "Winter RP 0.2"

// Точка спавна по умолчанию. Карта CRMP отличается от San Andreas:
// встань в нужное место и введи /setpoint spawn (админ) — координаты
// сохранятся в базе, а все остальные точки можно расставить так же.
#define DEF_SPAWN_X     (1958.33)
#define DEF_SPAWN_Y     (1343.12)
#define DEF_SPAWN_Z     (15.36)
#define DEF_SPAWN_A     (270.0)

#define DEFAULT_SKIN    (60)
#define START_MONEY     (5000)
#define HEAL_PRICE      (150)
#define MOSCOW_UTC      (3)       // смещение часового пояса для игрового времени

#define MAX_LOGIN_TRIES (3)
#define PASS_MIN        (6)
#define PASS_MAX        (32)

// Диалоги
#define DLG_REGISTER    (1001)
#define DLG_LOGIN       (1002)
#define DLG_INFO        (1003)
#define DLG_MENU        (1010)
#define DLG_STATS       (1011)
#define DLG_QUEST       (1012)
#define DLG_GPS         (1013)
#define DLG_JOB         (1014)
#define DLG_HELP        (1015)
#define DLG_HELP_PAGE   (1016)
#define DLG_JOBCENTER   (1020)
#define DLG_NPC_TALK    (1030)
#define DLG_NPC_QUEST   (1031)
#define DLG_HOSPITAL    (1040)
#define DLG_WELCOME     (1050)

// Цвета
#define COLOR_WHITE     (0xFFFFFFFF)
#define COLOR_GREY      (0xAFAFAFFF)
#define COLOR_ICE       (0x9FD8FFFF)
#define COLOR_RED       (0xFF5555FF)
#define COLOR_GREEN     (0x66DD66FF)
#define COLOR_YELLOW    (0xFFDD55FF)
#define COLOR_NPC       (0xFFE08AFF)

#define ICE_HEX         "{9FD8FF}"
#define WHITE_HEX       "{FFFFFF}"
#define GREY_HEX        "{AFAFAF}"
#define GREEN_HEX       "{66DD66}"
#define YELLOW_HEX      "{FFDD55}"
#define RED_HEX         "{FF5555}"

#if !defined KEY_YES
    #define KEY_YES     (65536)
#endif
