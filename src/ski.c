//=============================================================================='
//                                                                              '
//                   MODULE : SkiFree game - C rewrite (SDL2)                   '
//          ORIGINAL AUTHOR : Chris Pirih (SkiFree, ski32.exe v1.04)            '
//                 COMPILER : Ansi C (C99)                                      '
//             DEPENDENCIES : SDL2                                              '
//              STD.LIBRARY : stdio, stdlib, string, math                       '
//                 PLATFORM : Cross-platform (Windows, Linux)                   '
//                  VERSION : 1.0 r0                                            '
//                     DATE : 14-Aug-2026                                       '
//                                                                              '
//              Revisions:                                                      '
//                  - v1.0: Initial release                                     '
//                                                                              '
//=============================================================================='
//
//  Description:
//
//      From-scratch reimplementation of Chris Pirih's classic SkiFree in
//      portable C99 + SDL2, for Windows and Linux. Sprites are the
//      original artwork (c) Chris Pirih, loaded at runtime from the
//      assets/ directory.
//
//      Controls:
//          Left/Right      turn (again to turn harder / stop sideways)
//          Down            point straight downhill
//          Up (hold)       walk back uphill
//          NumPad 1-9      direct heading (as the in-game sign says)
//          F (hold)        fast mode - the famous yeti escape
//          Left/Right      (airborne) do flips for style points
//          Mouse click     steer toward the clicked side
//          H               high-score tables, F2 restart, F3 pause
//
//---------------------------------------------------------------------------
//
//  NOTES:
//      - Text uses a proportional atlas (assets/font.bmp + font.txt, shipped
//        with the project); a small built-in pixel font is the fallback.
//        The atlas is white-on-black and its brightness becomes per-pixel
//        alpha so antialiased edges blend cleanly when tinted.
//      - High scores go to the per-user pref dir via SDL_GetPrefPath
//        (ski/skifree/scores.txt).
//      - Build: make (Linux: libsdl2-dev; MSYS2: mingw-w64-x86_64-SDL2).
//

#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//---------------------------------------------------------------------------
//------------------------ Constants and macros -----------------------------
//---------------------------------------------------------------------------

// Sprite resource IDs (same numbering as the original ski32.exe)
enum {
    SPR_DOWN        = 1,   // front view - descending toward camera
    SPR_DIAG_L      = 2,   // skier poses: mirror pairs 2/5, 3/6,
    SPR_TRAV_L      = 3,   // 4/7, 9/8, 11/10 - left set is
    SPR_STAND_L     = 4,   // {2,3,4,9,11}, right is {5,6,7,8,10}
    SPR_DIAG_R      = 5,
    SPR_TRAV_R      = 6,
    SPR_STAND_R     = 7,
    SPR_BRAKE_R     = 8,   // pole-plant poses (unused in table)
    SPR_BRAKE_L     = 9,
    SPR_GLIDE_R     = 10,
    SPR_GLIDE_L     = 11,
    SPR_OUCH        = 12,  // "OUCH!" broken-ski decal
    SPR_CRASH       = 13,  // sitting, tangled
    SPR_STAR        = 14,  // spread-eagle (unused)
    SPR_GETUP1      = 15,
    SPR_GETUP2      = 16,
    SPR_AIR         = 17,  // airborne off a jump, poles out wide
    SPR_FLIP1       = 18,
    SPR_FLIP2       = 19,
    SPR_FLIP3       = 20,
    SPR_SKATE1      = 21,
    SPR_SKATE2      = 22,
    SPR_ARROW_L     = 23,  // slalom direction boards
    SPR_ARROW_R     = 24,
    SPR_GATE_OK     = 25,  // green / red gate poles
    SPR_GATE_BAD    = 26,
    SPR_ICE         = 27,  // bumpy snow texture patch
    SPR_NOVICE1     = 28,  // slow skiers
    SPR_NOVICE2     = 29,
    SPR_NOVICE_HIT  = 30,
    SPR_SLED        = 31,
    SPR_SLED_HIT    = 32,
    SPR_DOG1        = 33,
    SPR_DOG2        = 34,
    SPR_DOG_SIT1    = 35,  // "WOOF!"
    SPR_DOG_SIT2    = 36,
    SPR_BOARD1      = 37,  // snowboarder
    SPR_BOARD2      = 38,
    SPR_BOARD_T1    = 39,
    SPR_BOARD_T2    = 40,
    SPR_BOARD_T3    = 41,
    SPR_BOARD_T4    = 42,
    SPR_BOARD_T5    = 43,
    SPR_BOARD_HIT   = 44,
    SPR_ROCK        = 45,
    SPR_STUMP       = 46,
    SPR_BUMP_S      = 47,
    SPR_BUMP_L      = 48,
    SPR_TREE        = 49,  // small conifer
    SPR_TREE_DEAD   = 50,
    SPR_TREE_BIG    = 51,
    SPR_RAMP        = 52,  // rainbow-edge jump ramp
    SPR_LOGO        = 53,
    SPR_VERSION     = 54,
    SPR_SIGN_NUMPAD = 55,
    SPR_SIGN_KEYS   = 56,
    SPR_START_L     = 57,
    SPR_START_R     = 58,
    SPR_FINISH_L    = 59,
    SPR_FINISH_R    = 60,
    SPR_SIGN_SLALOM = 61,
    SPR_SIGN_TREE   = 62,
    SPR_SIGN_FREE   = 63,
    SPR_TOWER       = 64,  // chairlift
    SPR_CHAIR_DUO   = 65,
    SPR_CHAIR_ONE   = 66,
    SPR_CHAIR_EMPTY = 67,
    SPR_YETI_JUMP1  = 68,  // yeti
    SPR_YETI_JUMP2  = 69,
    SPR_YETI_RUN1   = 70,
    SPR_YETI_RUN2   = 71,
    SPR_YETI_RUN3   = 72,
    SPR_YETI_RUN4   = 73,
    SPR_YETI_AWAY1  = 74,
    SPR_YETI_AWAY2  = 75,
    SPR_YETI_EAT1   = 76,
    SPR_YETI_EAT2   = 77,
    SPR_YETI_EAT3   = 78,
    SPR_YETI_EAT4   = 79,
    SPR_YETI_TEETH  = 80,
    SPR_SNOWMAN     = 81,
    SPR_YSNOW       = 82,  // yellow snow
    SPR_FIRE1       = 83,
    SPR_FIRE2       = 84,
    SPR_FIRE3       = 85,
    SPR_MUSHROOM    = 86,
    SPR_TREE_X1     = 87,  // blinking christmas trees
    SPR_TREE_X2     = 88,
    SPR_TREE_X3     = 89,
    SPR_MAX         = 90
};

// Tuning (identical to ski.c)
#define TICK_MS      40            // 25 Hz
#define FX           16            // fixed-point scale
#define PIX_PER_M    8             // world scale: 8 px = 1 m
#define VMAX         (11*FX)       // top speed, px/tick
#define VMAX_FAST    (18*FX)       // top speed in fast mode
#define ACCEL        (7*FX/8)
#define YETI_SPEED   ((int)(13.2*FX)) // faster than VMAX, slower than F
#ifndef YETI_AT_M
#define YETI_AT_M    2000          // first yeti appears here
#endif
#define UPHILL_GUARD_PX  700       // climb this far above the start...
#define GEN_BAND     256           // world generated in bands this tall
#define WORLD_HALF_W 2600
#define MAX_OBJ      4096
#define MAX_TRACK    512
#define MAX_DRAW     1024

// Direction fan: 0=stand-L 1=trav-L 2=diag-L 3=down 4=diag-R 5=trav-R 6=stand-R
#define DIR_DOWN   3
#define DIR_MAX    6

// Course layout (world x): slalom [-1500,-500]  tree [-400,400]  free [420,1100]
#define COURSE_TOP   400
#define COURSE_LEN   (700*PIX_PER_M)      // 700 m of racing
#define LIFT_X       1250

// Built-in fallback font geometry
#define FONT_SCALE 2
#define FONT_ADV   (6 * FONT_SCALE)

//---------------------------------------------------------------------------
//------------------------ Structures and types -----------------------------
//---------------------------------------------------------------------------

typedef enum {
    T_NONE = 0,
    T_STATIC,          // any static sprite: trees, rocks, signs...
    T_TREE_BLINK,      // animated christmas tree 87..89
    T_FIRE,            // burning tree 83..85
    T_BUMP_S, T_BUMP_L,
    T_RAMP,
    T_GATE,            // slalom gate: two poles, aux = half-width
    T_STARTLINE,       // aux: course id; timing trigger
    T_FINISHLINE,
    T_TOWER,
    T_DOG,             // moving critters
    T_NOVICE,
    T_BOARDER,
    T_SLED,            // kid on a sled
    T_SLICK,           // ice: fast, no steering (drawn as ellipse)
    T_CRUD             // chewed-up snow: slows you (sprite 27)
} ObjType;

typedef struct {
    ObjType type;
    int     spr, x, y, aux, state, frame, vx;
} Obj;

typedef struct { int x, y; } TrackPt;

typedef enum { P_SKI, P_AIR, P_CRASH, P_GETUP, P_WALKUP, P_EATEN } PState;

typedef struct {
    int    x, y;        // world pos * FX
    int    v;           // scalar speed * FX
    int    dir;         // 0..DIR_MAX
    PState state;
    int    timer;       // state timer
    int    z, vz;       // air height * FX
    int    flipping;    // 0 = no, else flip anim counter
    int    flips;
    int    airTicks;
    long   style;
    int    fast;        // F held
    int    invuln;      // post-crash grace ticks (blinking)
    int    onIce;       // sliding on a slick patch - steering locked
    SDL_Keycode pendingKey; // key pressed during crash, applied on standup
} Player;

typedef enum { Y_NONE, Y_CHASE, Y_EAT, Y_CELEB, Y_TEETH, Y_LEAVE } YState;

typedef struct {
    YState state;
    int    x, y;        // world pos * FX
    int    timer, frame;
    int    nextAtM;     // next spawn distance in meters
    int    upCool;      // cooldown for the top-of-mountain guard
} Yeti;

typedef struct {
    int active;         // 0 idle, 1 running, 2 done
    int startTick, endTick;
    int missed;         // slalom gates missed
    long styleStart;
} Course;

typedef struct { char name[24]; int val; } HighScore;

typedef struct { int y, spr, x, by; } DrawItem;

typedef struct { int x, w; } GlyphMetric;

//---------------------------------------------------------------------------
//------------------- Local variables and structures ------------------------
//---------------------------------------------------------------------------

static const int dirVX[7] = { 0, -245, -160, 0,  160, 245, 0 };
static const int dirVY[7] = { 0,   75,  200, 256, 200,  75, 0 };
static const int dirSpr[7] = {
    SPR_STAND_L, SPR_TRAV_L, SPR_DIAG_L, SPR_DOWN,
    SPR_DIAG_R, SPR_TRAV_R, SPR_STAND_R
};

static Obj      g_obj[MAX_OBJ];
static int      g_nobj;
static TrackPt  g_track[MAX_TRACK];
static int      g_trackHead;

static Player   P;
static Yeti     Y;
static Course   g_course[3];        // 0 slalom, 1 tree slalom, 2 freestyle
static const char *g_courseName[3] = { "Slalom", "Tree Slalom", "Freestyle" };

static int      g_tick;
static int      g_paused;
static int      g_started;          // stand still until first input
static int      g_genY;             // world generated down to here
static unsigned g_seed;
static char     g_banner[128];      // transient message line
static int      g_bannerT;

static HighScore g_hs[3][5];        // top-5 tables, persisted to scores.txt
static char     g_userName[24];
static char     g_scorePath[600];
static int      g_hsShow;           // 0 hidden, 1..3 = course+1 (H key)
static int      g_hsTimer;          // auto-show after a course finish
static int      g_hsCourse;         // which table the finish concerned
static int      g_hsRank = -1;      // row you just claimed, -1 if none

static SDL_Window   *g_win;
static SDL_Renderer *g_ren;
static SDL_Texture  *g_tex[SPR_MAX];
static int           g_texW[SPR_MAX], g_texH[SPR_MAX];
static const Uint8  *g_keys;

static DrawItem g_draw[MAX_DRAW];
static int      g_ndraw;

// proportional atlas font (assets/font.bmp + font.txt), if present
static SDL_Texture *g_fontTex;
static int          g_fontH;
static GlyphMetric  g_fmet[128];

// tiny built-in 5x7 fallback font (uppercase + digits + punctuation)
static const unsigned char g_font[][7] = {
    /* ' '*/ {0,0,0,0,0,0,0},
    /* ! */ {0x04,0x04,0x04,0x04,0x04,0x00,0x04},
    /* ' */ {0x04,0x04,0x08,0x00,0x00,0x00,0x00},
    /* ( */ {0x02,0x04,0x08,0x08,0x08,0x04,0x02},
    /* ) */ {0x08,0x04,0x02,0x02,0x02,0x04,0x08},
    /* + */ {0x00,0x04,0x04,0x1F,0x04,0x04,0x00},
    /* , */ {0x00,0x00,0x00,0x00,0x00,0x04,0x08},
    /* - */ {0x00,0x00,0x00,0x1F,0x00,0x00,0x00},
    /* . */ {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C},
    /* / */ {0x01,0x01,0x02,0x04,0x08,0x10,0x10},
    /* 0 */ {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
    /* 1 */ {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
    /* 2 */ {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F},
    /* 3 */ {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E},
    /* 4 */ {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
    /* 5 */ {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
    /* 6 */ {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},
    /* 7 */ {0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
    /* 8 */ {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
    /* 9 */ {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C},
    /* : */ {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00},
    /* < */ {0x02,0x04,0x08,0x10,0x08,0x04,0x02},
    /* = */ {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00},
    /* > */ {0x08,0x04,0x02,0x01,0x02,0x04,0x08},
    /* ? */ {0x0E,0x11,0x01,0x02,0x04,0x00,0x04},
    /* A */ {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
    /* B */ {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
    /* C */ {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
    /* D */ {0x1E,0x11,0x11,0x11,0x11,0x11,0x1E},
    /* E */ {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
    /* F */ {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
    /* G */ {0x0E,0x11,0x10,0x17,0x11,0x11,0x0E},
    /* H */ {0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
    /* I */ {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
    /* J */ {0x07,0x02,0x02,0x02,0x02,0x12,0x0C},
    /* K */ {0x11,0x12,0x14,0x18,0x14,0x12,0x11},
    /* L */ {0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
    /* M */ {0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
    /* N */ {0x11,0x19,0x15,0x13,0x11,0x11,0x11},
    /* O */ {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
    /* P */ {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
    /* Q */ {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
    /* R */ {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
    /* S */ {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
    /* T */ {0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
    /* U */ {0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
    /* V */ {0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
    /* W */ {0x11,0x11,0x11,0x15,0x15,0x15,0x0A},
    /* X */ {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
    /* Y */ {0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
    /* Z */ {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F},
};

//---------------------------------------------------------------------------
//--------------------- Local functions prototypes --------------------------
//---------------------------------------------------------------------------

static void keyDown(SDL_Keycode k);     // getup replays a buffered key

//---------------------------------------------------------------------------
//-------------------------- Local functions --------------------------------
//---------------------------------------------------------------------------

static unsigned rnd(void) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 16) & 0x7FFF; }
static int rndn(int n) { return (int)(rnd() % (unsigned)n); }

static Obj *newObj(void)
{
    if (g_nobj < MAX_OBJ) return &g_obj[g_nobj++];
    // recycle: overwrite the object farthest above the player
    int best = 0, bestY = g_obj[0].y;
    for (int i = 1; i < g_nobj; i++)
        if (g_obj[i].y < bestY) { bestY = g_obj[i].y; best = i; }
    return &g_obj[best];
}

static void addStatic(int spr, int x, int y)
{
    Obj *o = newObj();
    memset(o, 0, sizeof *o);
    o->type = T_STATIC; o->spr = spr; o->x = x; o->y = y;
}

static void addTyped(ObjType t, int x, int y, int aux)
{
    Obj *o = newObj();
    memset(o, 0, sizeof *o);
    o->type = t; o->x = x; o->y = y; o->aux = aux;
}

static void say(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt);
    vsnprintf(g_banner, sizeof g_banner, fmt, ap);
    va_end(ap);
    g_bannerT = 60;
}

static void fmtTime(char *out, size_t n, int ms)
{
    snprintf(out, n, "%2u:%02u:%02u.%02u",
             ms / 3600000, (ms / 60000) % 60, (ms / 1000) % 60, (ms / 10) % 100);
}

//-------------------------- World generation -------------------------------

static int inCourseStrip(int x)
{
    return (x > -1500 && x < -500) || (x > -400 && x < 400) || (x > 420 && x < 1100);
}

static void layoutCourses(void)
{
    int y, i;

    // welcome area
    addStatic(SPR_LOGO,       150,  60);
    addStatic(SPR_VERSION,    160,  95);
    addStatic(SPR_SIGN_NUMPAD, -420, 110);
    addStatic(SPR_SIGN_KEYS,   480, 110);
    addStatic(SPR_SIGN_SLALOM, -1000, 190);
    addStatic(SPR_SIGN_TREE,   -100, 190);
    addStatic(SPR_SIGN_FREE,    750, 190);
    addStatic(SPR_SNOWMAN,     -650, 60);

    // start / finish lines with banners
    static const int cx[3] = { -1000, 0, 750 };
    for (i = 0; i < 3; i++) {
        addStatic(SPR_START_L, cx[i] - 60, COURSE_TOP);
        addStatic(SPR_START_R, cx[i] + 60, COURSE_TOP);
        addTyped(T_STARTLINE, cx[i], COURSE_TOP, i);
        addStatic(SPR_FINISH_L, cx[i] - 60, COURSE_TOP + COURSE_LEN);
        addStatic(SPR_FINISH_R, cx[i] + 60, COURSE_TOP + COURSE_LEN);
        addTyped(T_FINISHLINE, cx[i], COURSE_TOP + COURSE_LEN, i);
    }

    // slalom: alternating gates
    for (y = COURSE_TOP + 200, i = 0; y < COURSE_TOP + COURSE_LEN - 100; y += 190, i++) {
        int gx = -1000 + ((i & 1) ? 160 : -160) + rndn(60) - 30;
        addTyped(T_GATE, gx, y, 28);
        addStatic((i & 1) ? SPR_ARROW_L : SPR_ARROW_R, gx + ((i & 1) ? -90 : 90), y - 40);
    }

    // tree slalom: gates made of pin trees
    for (y = COURSE_TOP + 200, i = 0; y < COURSE_TOP + COURSE_LEN - 100; y += 170, i++) {
        int gx = ((i & 1) ? 140 : -140) + rndn(80) - 40;
        addStatic(SPR_TREE, gx - 34, y);
        addStatic(SPR_TREE, gx + 34, y);
        if (i % 3 == 2) addStatic(SPR_TREE_BIG, gx + ((i & 1) ? -160 : 160), y + 40);
    }

    // freestyle: mogul field with ramps
    for (y = COURSE_TOP + 160; y < COURSE_TOP + COURSE_LEN - 100; y += 56) {
        int n = 3 + rndn(3);
        for (i = 0; i < n; i++) {
            int gx = 520 + rndn(480);
            int r = rndn(10);
            if (r < 5)      addTyped(T_BUMP_L, gx, y + rndn(30), 0);
            else if (r < 8) addTyped(T_BUMP_S, gx, y + rndn(30), 0);
            else            addTyped(T_RAMP,  gx, y + rndn(30), 0);
        }
    }

    // chairlift: towers all the way down, moving chairs drawn procedurally
    for (y = 100; y < COURSE_TOP + COURSE_LEN + 4000; y += 350)
        addTyped(T_TOWER, LIFT_X, y, 0);
}

// random open-slope content for one horizontal band [y0, y0+GEN_BAND)
static void genBand(int y0)
{
    int n = 6 + rndn(6);
    while (n--) {
        int x = rndn(WORLD_HALF_W * 2) - WORLD_HALF_W;
        int y = y0 + rndn(GEN_BAND);
        if (y < COURSE_TOP + COURSE_LEN + 60 && inCourseStrip(x)) continue;
        if (abs(x - LIFT_X) < 40) continue;
        int r = rndn(100);
        if      (r < 26) addStatic(SPR_TREE, x, y);
        else if (r < 34) addStatic(SPR_TREE_BIG, x, y);
        else if (r < 44) addStatic(SPR_TREE_DEAD, x, y);
        else if (r < 52) addStatic(SPR_ROCK, x, y);
        else if (r < 58) addStatic(SPR_STUMP, x, y);
        else if (r < 70) addTyped(T_BUMP_S, x, y, 0);
        else if (r < 80) addTyped(T_BUMP_L, x, y, 0);
        else if (r < 86) addTyped(T_RAMP, x, y, 0);
        else if (r < 89) addTyped(T_SLICK, x, y, 0);
        else if (r < 92) addTyped(T_CRUD, x, y, 0);
        else if (r < 95) { Obj *o = newObj(); memset(o, 0, sizeof *o);
                           o->type = T_TREE_BLINK; o->x = x; o->y = y; }
        else if (r < 97) addStatic(SPR_MUSHROOM, x, y);
        else             addStatic(SPR_SNOWMAN, x, y);
    }
    // critters wander in occasionally
    if (rndn(100) < 34) {
        int fromLeft = rndn(2);
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        int r = rndn(100);
        o->type = (r < 28) ? T_DOG : (r < 55) ? T_NOVICE : (r < 80) ? T_BOARDER : T_SLED;
        o->x = fromLeft ? -WORLD_HALF_W : WORLD_HALF_W;
        o->y = y0 + rndn(GEN_BAND);
        o->vx = (fromLeft ? 1 : -1) * (2 + rndn(2)) * FX;
        if (o->type != T_DOG) { o->x = rndn(WORLD_HALF_W*2) - WORLD_HALF_W; o->vx = (rndn(2)?1:-1)*FX; }
    }
}

static void ensureWorld(int downToY)
{
    while (g_genY < downToY) { genBand(g_genY); g_genY += GEN_BAND; }
}

//------------------ High scores (text file in pref dir) ---------------------

static void scoresInit(void)
{
    const char *u = getenv("USERNAME");
    if (!u || !u[0]) u = getenv("USER");
    if (!u || !u[0]) u = "You";
    snprintf(g_userName, sizeof g_userName, "%s", u);

    char *pref = SDL_GetPrefPath("ski", "skifree");
    snprintf(g_scorePath, sizeof g_scorePath, "%sscores.txt", pref ? pref : "");
    if (pref) SDL_free(pref);

    FILE *f = fopen(g_scorePath, "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof line, f)) {
        int c, i, val, off;
        if (sscanf(line, "%d %d %d %n", &c, &i, &val, &off) == 3 &&
            c >= 0 && c < 3 && i >= 0 && i < 5) {
            g_hs[c][i].val = val;
            snprintf(g_hs[c][i].name, sizeof g_hs[c][i].name, "%s", line + off);
            g_hs[c][i].name[strcspn(g_hs[c][i].name, "\r\n")] = 0;
        }
    }
    fclose(f);
}

static void hsSave(void)
{
    FILE *f = fopen(g_scorePath, "w");
    if (!f) return;
    for (int c = 0; c < 3; c++)
        for (int i = 0; i < 5; i++)
            if (g_hs[c][i].val)
                fprintf(f, "%d %d %d %s\n", c, i, g_hs[c][i].val, g_hs[c][i].name);
    fclose(f);
}

// returns the rank you earned (0-based) or -1 if you missed the table
static int hsInsert(int c, int val)
{
    for (int i = 0; i < 5; i++) {
        int cur = g_hs[c][i].val;
        int better = (c == 2) ? (val > cur)              // freestyle: points
                              : (cur == 0 || val < cur); // races: time
        if (better) {
            for (int j = 4; j > i; j--) g_hs[c][j] = g_hs[c][j - 1];
            snprintf(g_hs[c][i].name, sizeof g_hs[c][i].name, "%s", g_userName);
            g_hs[c][i].val = val;
            hsSave();
            return i;
        }
    }
    return -1;
}

//----------------------------- Game control --------------------------------

static void gameReset(void)
{
    memset(&P, 0, sizeof P);
    memset(&Y, 0, sizeof Y);
    memset(g_course, 0, sizeof g_course);
    memset(g_track, 0, sizeof g_track);
    g_trackHead = 0;
    g_nobj = 0;
    g_tick = 0;
    g_paused = 0;
    g_started = 0;
    g_banner[0] = 0; g_bannerT = 0;
    g_hsShow = 0; g_hsTimer = 0; g_hsRank = -1;
    g_seed = SDL_GetTicks() | 1;
    P.x = 0; P.y = 0; P.dir = DIR_DOWN; P.state = P_SKI;
    Y.nextAtM = YETI_AT_M;
    g_genY = -600;
    layoutCourses();
    ensureWorld(1200);
}

//---------------------------- Collision ------------------------------------

static void startCrash(int hard)
{
    if (P.state == P_CRASH || P.state == P_GETUP) return;
    if (hard) addStatic(SPR_OUCH, P.x / FX + 20, P.y / FX - 10);
    P.state = P_CRASH;
    P.timer = hard ? 34 : 22;
    P.v = 0; P.z = 0; P.vz = 0; P.flipping = 0;
    if (P.style > 0) P.style -= P.style / 8;   // crashing costs style
}

static void launch(int power)
{
    P.state = P_AIR;
    P.z = 1; P.vz = power;
    P.airTicks = 0; P.flips = 0; P.flipping = 0;
}

// player vs object, called only when on the ground
static void hitObject(Obj *o)
{
    int px = P.x / FX, py = P.y / FX;
    int dx = px - o->x, dy = py - o->y;

    switch (o->type) {
    case T_STATIC:
        switch (o->spr) {
        case SPR_TREE: case SPR_TREE_BIG:
            if (abs(dx) < 12 && dy > -6 && dy < 6)
                startCrash(P.v > VMAX - FX);
            break;
        case SPR_TREE_DEAD:
            if (abs(dx) < 10 && dy > -6 && dy < 6) {
                // fast hit on a dead tree sets it on fire (easter egg kept)
                if (P.v >= VMAX - FX) { o->type = T_FIRE; o->frame = 0; }
                startCrash(1);
            }
            break;
        case SPR_ROCK: case SPR_STUMP: case SPR_SNOWMAN:
            if (abs(dx) < 12 && dy > -5 && dy < 7) startCrash(0);
            break;
        case SPR_MUSHROOM:
            if (abs(dx) < 8 && abs(dy) < 6 && o->state == 0) {
                o->state = 1; P.style += 50; say("Magic mushroom! +50 style");
            }
            break;
        default: break;
        }
        break;
    case T_TREE_BLINK:
        if (abs(dx) < 12 && dy > -6 && dy < 6) startCrash(0);
        break;
    case T_FIRE:
        if (abs(dx) < 12 && dy > -6 && dy < 6) startCrash(1);
        break;
    case T_TOWER:
        if (abs(dx) < 10 && dy > -6 && dy < 6) startCrash(1);
        break;
    case T_BUMP_S:
        if (abs(dx) < 10 && abs(dy) < 5 && P.v > 2*FX) launch(3*FX/2);
        break;
    case T_BUMP_L:
        if (abs(dx) < 14 && abs(dy) < 6 && P.v > 2*FX) launch(5*FX/2);
        break;
    case T_RAMP:
        if (abs(dx) < 16 && abs(dy) < 6 && P.v > 2*FX) {
            launch(3*FX + P.v / 3);
            P.style += 5;
        }
        break;
    case T_DOG:
        if (abs(dx) < 10 && abs(dy) < 6 && o->state == 0) {
            o->state = 1; o->frame = 0;             // dog sits, WOOF
            addStatic(SPR_YSNOW, o->x + 10, o->y + 4);
            startCrash(0);
        }
        break;
    case T_NOVICE:
    case T_BOARDER:
    case T_SLED:
        if (abs(dx) < 10 && abs(dy) < 6 && o->state == 0) {
            o->state = 1;
            startCrash(0);
        }
        break;
    case T_GATE:
        // handled by line crossing in tickPlayer()
        break;
    default: break;
    }
}

//--------------------------- Course timing ----------------------------------

static void courseCross(Obj *o, int oldPy, int newPy)
{
    int c;
    if (oldPy >= o->y || newPy < o->y) return;   // must cross the line downward

    switch (o->type) {
    case T_STARTLINE:
        c = o->aux;
        if (abs(P.x / FX - o->x) < 110 && g_course[c].active == 0) {
            g_course[c].active = 1;
            g_course[c].startTick = g_tick;
            g_course[c].missed = 0;
            g_course[c].styleStart = P.style;
            say("%s: GO!", g_courseName[c]);
        }
        break;
    case T_FINISHLINE:
        c = o->aux;
        if (g_course[c].active == 1) {
            g_course[c].active = 2;
            g_course[c].endTick = g_tick;
            int ms = (g_course[c].endTick - g_course[c].startTick) * TICK_MS
                     + g_course[c].missed * 5000;
            int val = (c == 2) ? (int)(P.style - g_course[c].styleStart) : ms;
            g_hsRank = hsInsert(c, val);
            g_hsCourse = c;
            g_hsTimer = 150;                 // show the table for ~6 s
            if (c == 2)
                say(g_hsRank == 0 ? "Freestyle: %d points - NEW RECORD!"
                                  : "Freestyle: %d points", val);
            else {
                char t[32]; fmtTime(t, sizeof t, ms);
                say("%s:%s (%d gates missed)%s", g_courseName[c], t,
                    g_course[c].missed, g_hsRank == 0 ? " - NEW RECORD!" : "");
            }
        }
        break;
    case T_GATE:
        if (g_course[0].active == 1 && o->state == 0) {
            o->state = (abs(P.x / FX - o->x) <= o->aux) ? 1 : 2;
            if (o->state == 2) { g_course[0].missed++; say("Missed gate! +5s"); }
        }
        break;
    default: break;
    }
}

//--------------------------- Simulation tick --------------------------------

static void tickPlayer(void)
{
    int oldPy = P.y / FX;

    switch (P.state) {
    case P_CRASH:
        if (--P.timer <= 0) { P.state = P_GETUP; P.timer = 14; }
        break;
    case P_GETUP:
        if (--P.timer <= 0) {
            P.state = P_SKI;
            P.dir = (P.dir < DIR_DOWN) ? 0 : DIR_MAX;
            P.invuln = 30;              // grace so we can leave the obstacle
            if (P.pendingKey) {         // replay key mashed while down
                SDL_Keycode k = P.pendingKey;
                P.pendingKey = 0;
                keyDown(k);
            }
        }
        break;
    case P_EATEN:
        break;
    case P_WALKUP:
        P.y -= 3 * FX / 2;
        P.v = 0;
        if (!g_keys[SDL_SCANCODE_UP] && !g_keys[SDL_SCANCODE_KP_8])
            P.state = P_SKI;
        break;
    case P_AIR: {
        P.airTicks++;
        P.z += P.vz; P.vz -= FX / 3;
        if (P.flipping > 0) {
            P.flipping++;
            if (P.flipping >= 9) { P.flipping = 1; P.flips++; }
        }
        P.x += (P.v * dirVX[P.dir]) / 256;
        P.y += (P.v * dirVY[P.dir]) / 256;
        if (P.z <= 0) {
            P.z = 0;
            int landedMidFlip = (P.flipping > 3 && P.flipping < 7);
            long gained = P.airTicks / 2 + P.flips * 25;
            if (landedMidFlip) startCrash(0);
            else {
                P.style += gained;
                if (P.flips > 0) say("%d flip%s! +%ld style", P.flips, P.flips > 1 ? "s" : "", gained);
                P.state = P_SKI;
            }
        }
        break; }
    case P_SKI: {
        if (!g_started) break;                        // waiting at the top
        // fast mode
        P.fast = g_keys[SDL_SCANCODE_F] ? 1 : 0;
        int vmax = P.fast ? VMAX_FAST : VMAX;

        // what's under the skis?
        int onCrud = 0;
        P.onIce = 0;
        {
            int px0 = P.x / FX, py0 = P.y / FX;
            for (int i = 0; i < g_nobj; i++) {
                Obj *o = &g_obj[i];
                if (o->type == T_SLICK) {
                    if (abs(px0 - o->x) < 50 && abs(py0 - (o->y - 15)) < 16) P.onIce = 1;
                } else if (o->type == T_CRUD) {
                    if (abs(px0 - o->x) < 32 && py0 > o->y - 31 && py0 < o->y + 2) onCrud = 1;
                }
            }
        }

        // acceleration depends on how downhill we point
        int a = (dirVY[P.dir] * ACCEL) / 256 - FX / 8;
        if (P.fast) a = a * 2 + FX / 8;
        P.v += a;
        if (!P.onIce && (P.dir == 0 || P.dir == DIR_MAX)) P.v -= FX; // dug-in edges
        if (P.onIce) P.v += FX / 2;                   // ice: pure slide
        if (P.v < 0) P.v = 0;
        if (P.v > vmax) P.v = vmax;
        if (P.onIce && P.v < 3 * FX && dirVY[P.dir] > 100) P.v = 3 * FX;
        if (onCrud && P.v > 4 * FX) {                 // chewed-up snow drags
            P.v -= 2 * FX;
            if (P.v < 4 * FX) P.v = 4 * FX;
        }

        P.x += (P.v * dirVX[P.dir]) / 256;
        P.y += (P.v * dirVY[P.dir]) / 256;

        // ski tracks
        if (P.v > 0) {
            g_track[g_trackHead].x = P.x / FX;
            g_track[g_trackHead].y = P.y / FX;
            g_trackHead = (g_trackHead + 1) % MAX_TRACK;
        }
        break; }
    }

    if (P.x < -WORLD_HALF_W * FX) P.x = -WORLD_HALF_W * FX;
    if (P.x >  WORLD_HALF_W * FX) P.x =  WORLD_HALF_W * FX;
    if (P.y < -800 * FX) P.y = -800 * FX;

    // collisions + line crossings; grace only burns while moving, so
    // standing on the obstacle you crashed into never strands you
    if (P.invuln > 0 && (P.v > 0 || P.state == P_AIR)) P.invuln--;
    int newPy = P.y / FX;
    if (P.state == P_SKI) {
        int px = P.x / FX;
        for (int i = 0; i < g_nobj; i++) {
            Obj *o = &g_obj[i];
            if (o->type == T_NONE) continue;
            if (o->y < newPy - 40 || o->y > newPy + 40) {
                // still check line triggers which can be crossed quickly
                if ((o->type == T_STARTLINE || o->type == T_FINISHLINE || o->type == T_GATE))
                    courseCross(o, oldPy, newPy);
                continue;
            }
            if (o->type == T_STARTLINE || o->type == T_FINISHLINE || o->type == T_GATE) {
                courseCross(o, oldPy, newPy);
                continue;
            }
            if (abs(o->x - px) > 60) continue;
            if (P.invuln > 0 || P.v == 0) continue;  // grace period / standing
            hitObject(o);
            if (P.state != P_SKI) break;
        }
    } else if (P.state == P_AIR) {
        for (int i = 0; i < g_nobj; i++) {
            Obj *o = &g_obj[i];
            if (o->type == T_STARTLINE || o->type == T_FINISHLINE || o->type == T_GATE)
                courseCross(o, oldPy, newPy);
        }
    }
}

static void tickCritters(void)
{
    for (int i = 0; i < g_nobj; i++) {
        Obj *o = &g_obj[i];
        switch (o->type) {
        case T_DOG:
            if (o->state) { o->frame++; break; }       // sitting, woofing
            o->x += o->vx / FX;
            o->frame++;
            if (abs(o->x) > WORLD_HALF_W + 100) o->type = T_NONE;
            break;
        case T_NOVICE:
            if (o->state) break;                        // crashed
            o->y += 2;
            o->frame++;
            if (o->frame % 40 == 0) o->vx = -o->vx;
            o->x += o->vx / FX;
            // novices hit trees
            for (int j = 0; j < g_nobj; j++) {
                Obj *t = &g_obj[j];
                if (t->type == T_STATIC &&
                    (t->spr == SPR_TREE || t->spr == SPR_TREE_BIG || t->spr == SPR_TREE_DEAD) &&
                    abs(t->x - o->x) < 10 && abs(t->y - o->y) < 6) { o->state = 1; break; }
            }
            break;
        case T_BOARDER:
            if (o->state) break;
            o->y += 4;
            o->frame++;
            o->x += (int)(28.0 * sin(o->frame * 0.15));
            if (o->frame % 90 == 0 && rndn(3) == 0) o->aux = 12; // trick burst
            if (o->aux > 0) o->aux--;
            break;
        case T_SLED:
            if (o->state) break;
            o->y += 3;
            o->frame++;
            o->x += (o->frame & 8) ? 1 : -1;    // wobbly little sled
            break;
        case T_FIRE:
        case T_TREE_BLINK:
            o->frame++;
            break;
        default: break;
        }
    }
}

static void tickYeti(void)
{
    int px = P.x / FX, py = P.y / FX;

    if (Y.upCool > 0) Y.upCool--;
    if (Y.state == Y_NONE) {
        int downTrigger = py / PIX_PER_M >= Y.nextAtM;
        int upTrigger   = py < -UPHILL_GUARD_PX && Y.upCool == 0; // summit guard
        if ((downTrigger || upTrigger) && P.state != P_EATEN) {
            Y.state = Y_CHASE;
            Y.x = (px + ((rndn(2)) ? 260 : -260)) * FX;
            Y.y = (py - 170) * FX;
            Y.timer = 0;
            say("uh oh...");
        }
        return;
    }

    Y.frame++;
    switch (Y.state) {
    case Y_CHASE: {
        int dx = P.x - Y.x, dy = P.y - Y.y;
        double len = sqrt((double)dx * dx + (double)dy * dy);
        if (len < 1) len = 1;
        // rubber-band: sprint when far so he arrives on screen, then stalk
        int spd = (len > 300 * FX) ? VMAX_FAST - FX / 2 : YETI_SPEED;
        Y.x += (int)(dx / len * spd);
        Y.y += (int)(dy / len * spd);
        Y.timer++;
        if (len < 12 * FX && P.state != P_EATEN && P.state != P_AIR) {
            Y.state = Y_EAT; Y.timer = 0;
            P.state = P_EATEN;
            Y.x = P.x; Y.y = P.y;
        }
        // give up if hopelessly outrun
        if (len > 1600 * FX) {
            Y.state = Y_LEAVE; Y.timer = 0;
            Y.nextAtM = py / PIX_PER_M + YETI_AT_M;
            Y.upCool = 750;             // summit guard naps for ~30 s
            say("You outran the yeti!  (until %dm...)", Y.nextAtM);
        }
        break; }
    case Y_EAT:
        if (++Y.timer >= 4 * 8) { Y.state = Y_CELEB; Y.timer = 0; }
        break;
    case Y_CELEB:
        if (++Y.timer >= 24) { Y.state = Y_TEETH; Y.timer = 0; }
        break;
    case Y_TEETH:
        // picks teeth forever; F2 to restart
        break;
    case Y_LEAVE:
        Y.y -= 6 * FX;
        if (++Y.timer > 80) Y.state = Y_NONE;
        break;
    default: break;
    }
}

static void gameTick(void)
{
    g_tick++;
    if (g_bannerT > 0) g_bannerT--;
    if (g_hsTimer > 0) g_hsTimer--;
    tickPlayer();
    tickCritters();
    tickYeti();
    ensureWorld(P.y / FX + 1400);
}

//------------------------------- Input --------------------------------------

static void keyDown(SDL_Keycode k)
{
    if (k == SDLK_F2) { gameReset(); return; }
    if (k == SDLK_F3) { g_paused = !g_paused; return; }
    if (k == SDLK_h)  { g_hsShow = (g_hsShow + 1) % 4; g_hsTimer = 0; return; }
    if (g_paused || P.state == P_EATEN) return;
    g_started = 1;

    if (P.state == P_AIR) {
        if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_KP_4 || k == SDLK_KP_6) {
            if (!P.flipping) P.flipping = 1;
        }
        return;
    }
    if (P.state == P_CRASH || P.state == P_GETUP) { P.pendingKey = k; return; }
    if (P.state != P_SKI && P.state != P_WALKUP) return;
    if (P.onIce) return;                     // no edge grip on the slick

    switch (k) {
    case SDLK_LEFT:  case SDLK_KP_4: if (P.dir > 0) P.dir--; break;
    case SDLK_RIGHT: case SDLK_KP_6: if (P.dir < DIR_MAX) P.dir++; break;
    case SDLK_DOWN:  case SDLK_KP_2: P.dir = DIR_DOWN; break;
    case SDLK_UP:    case SDLK_KP_8: P.state = P_WALKUP; break;
    case SDLK_KP_1: P.dir = 2; break;     // diagonal left
    case SDLK_KP_3: P.dir = 4; break;     // diagonal right
    case SDLK_KP_7: P.dir = 0; break;     // stop left
    case SDLK_KP_9: P.dir = DIR_MAX; break;
    case SDLK_KP_5: P.dir = (P.dir < DIR_DOWN) ? 0 : DIR_MAX; break; // hockey stop
    default: break;
    }
    if (P.state == P_WALKUP && k != SDLK_UP && k != SDLK_KP_8) P.state = P_SKI;
}

static void mouseSteer(int mx, int W)
{
    if (P.state != P_SKI || P.onIce) return;
    g_started = 1;
    int third = W / 3;
    if (mx < third) { if (P.dir > 0) P.dir--; }
    else if (mx > 2 * third) { if (P.dir < DIR_MAX) P.dir++; }
    else P.dir = DIR_DOWN;
}

//------------------------------- Text ---------------------------------------

static int glyphIndex(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    switch (c) {
    case ' ': return 0;  case '!': return 1;  case '\'': return 2;
    case '(': return 3;  case ')': return 4;  case '+': return 5;
    case ',': return 6;  case '-': return 7;  case '.': return 8;
    case '/': return 9;  case ':': return 20; case '<': return 21;
    case '=': return 22; case '>': return 23; case '?': return 24;
    default:
        if (c >= '0' && c <= '9') return 10 + (c - '0');
        if (c >= 'A' && c <= 'Z') return 25 + (c - 'A');
        return 24; // '?'
    }
}

static void drawTextRGB(int x, int y, int r, int g, int b, const char *fmt, ...)
{
    char buf[160];
    va_list ap; va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);

    if (g_fontTex) {
        SDL_SetTextureColorMod(g_fontTex, (Uint8)r, (Uint8)g, (Uint8)b);
        for (const char *p = buf; *p; p++) {
            unsigned char c = (unsigned char)*p;
            if (c > 126 || g_fmet[c].w == 0) c = '?';
            SDL_Rect src = { g_fmet[c].x, 0, g_fmet[c].w, g_fontH };
            SDL_Rect dst = { x, y, g_fmet[c].w, g_fontH };
            SDL_RenderCopy(g_ren, g_fontTex, &src, &dst);
            x += g_fmet[c].w;
        }
        return;
    }

    SDL_SetRenderDrawColor(g_ren, (Uint8)r, (Uint8)g, (Uint8)b, 255);
    for (const char *p = buf; *p; p++, x += FONT_ADV) {
        const unsigned char *gl = g_font[glyphIndex(*p)];
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (gl[row] & (1 << (4 - col))) {
                    SDL_Rect px = { x + col * FONT_SCALE, y + row * FONT_SCALE,
                                    FONT_SCALE, FONT_SCALE };
                    SDL_RenderFillRect(g_ren, &px);
                }
    }
}

static int textWidth(const char *s)
{
    if (!g_fontTex) return (int)strlen(s) * FONT_ADV;
    int w = 0;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c > 126 || g_fmet[c].w == 0) c = '?';
        w += g_fmet[c].w;
    }
    return w;
}

static void loadFont(const char *dir)
{
    char path[600];
    snprintf(path, sizeof path, "%sfont.txt", dir);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[64];
    while (fgets(line, sizeof line, f)) {
        int c, x, w;
        if (sscanf(line, "height %d", &g_fontH) == 1) continue;
        if (sscanf(line, "%d %d %d", &c, &x, &w) == 3 && c >= 0 && c < 128) {
            g_fmet[c].x = x; g_fmet[c].w = w;
        }
    }
    fclose(f);

    snprintf(path, sizeof path, "%sfont.bmp", dir);
    SDL_Surface *s = SDL_LoadBMP(path);
    if (!s || g_fontH <= 0) { if (s) SDL_FreeSurface(s); return; }

    // white-on-black atlas -> white with alpha = brightness, so the
    // antialiased glyph edges blend instead of leaving dark halos
    SDL_Surface *rgba = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0);
    SDL_FreeSurface(s);
    if (!rgba) return;
    SDL_LockSurface(rgba);
    for (int y = 0; y < rgba->h; y++) {
        Uint32 *row = (Uint32 *)((Uint8 *)rgba->pixels + y * rgba->pitch);
        for (int x = 0; x < rgba->w; x++) {
            Uint8 r, g, b, a;
            SDL_GetRGBA(row[x], rgba->format, &r, &g, &b, &a);
            row[x] = SDL_MapRGBA(rgba->format, 255, 255, 255, r);
        }
    }
    SDL_UnlockSurface(rgba);
    g_fontTex = SDL_CreateTextureFromSurface(g_ren, rgba);
    SDL_FreeSurface(rgba);
    if (g_fontTex) SDL_SetTextureBlendMode(g_fontTex, SDL_BLENDMODE_BLEND);
}

//------------------------------ Rendering -----------------------------------

static void drawSprite(int id, int cx, int by)   // center-x, bottom-y
{
    if (id <= 0 || id >= SPR_MAX || !g_tex[id]) return;
    SDL_Rect dst = { cx - g_texW[id] / 2, by - g_texH[id], g_texW[id], g_texH[id] };
    SDL_RenderCopy(g_ren, g_tex[id], NULL, &dst);
}

static void fillEllipse(int cx, int cy, int rx, int ry,
                        int fr, int fg, int fb, int lr, int lg, int lb)
{
    for (int dy = -ry; dy <= ry; dy++) {
        double t = 1.0 - (double)dy * dy / ((double)ry * ry);
        if (t < 0) continue;
        int half = (int)(rx * sqrt(t));
        int edge = (dy == -ry || dy == ry);
        SDL_SetRenderDrawColor(g_ren, (Uint8)(edge?lr:fr), (Uint8)(edge?lg:fg), (Uint8)(edge?lb:fb), 255);
        SDL_RenderDrawLine(g_ren, cx - half, cy + dy, cx + half, cy + dy);
        if (!edge) {
            SDL_SetRenderDrawColor(g_ren, (Uint8)lr, (Uint8)lg, (Uint8)lb, 255);
            SDL_RenderDrawPoint(g_ren, cx - half, cy + dy);
            SDL_RenderDrawPoint(g_ren, cx + half, cy + dy);
        }
    }
}

static int playerSprite(void)
{
    switch (P.state) {
    case P_CRASH:  return SPR_CRASH;
    case P_GETUP:  return (P.timer / 4) & 1 ? SPR_GETUP1 : SPR_GETUP2;
    case P_WALKUP: return (g_tick / 3) & 1 ? SPR_SKATE1 : SPR_SKATE2;
    case P_EATEN:  return 0;                        // the yeti draws us
    case P_AIR:
        if (P.flipping) {
            static const int f[3] = { SPR_FLIP1, SPR_FLIP2, SPR_FLIP3 };
            return f[((P.flipping - 1) / 3) % 3];
        }
        return SPR_AIR;
    default:
        // leaning traverse looks wrong when barely moving - glide instead
        if (P.dir == 1 && P.v < 3 * FX) return SPR_GLIDE_L;
        if (P.dir == 5 && P.v < 3 * FX) return SPR_GLIDE_R;
        return dirSpr[P.dir];
    }
}

static int yetiSprite(void)
{
    switch (Y.state) {
    case Y_CHASE: { static const int f[4] = { SPR_YETI_RUN1, SPR_YETI_RUN2, SPR_YETI_RUN3, SPR_YETI_RUN4 };
                    return f[(Y.frame / 3) % 4]; }
    case Y_EAT:   { static const int f[4] = { SPR_YETI_EAT1, SPR_YETI_EAT2, SPR_YETI_EAT3, SPR_YETI_EAT4 };
                    int i = Y.timer / 8; if (i > 3) i = 3; return f[i]; }
    case Y_CELEB: return (Y.timer / 4) & 1 ? SPR_YETI_JUMP1 : SPR_YETI_JUMP2;
    case Y_TEETH: return SPR_YETI_TEETH;
    case Y_LEAVE: return (Y.frame / 3) & 1 ? SPR_YETI_AWAY1 : SPR_YETI_AWAY2;
    default: return 0;
    }
}

static void pushDraw(int spr, int x, int by, int sortY)
{
    if (g_ndraw >= MAX_DRAW || !spr) return;
    g_draw[g_ndraw].spr = spr; g_draw[g_ndraw].x = x;
    g_draw[g_ndraw].by = by;  g_draw[g_ndraw].y = sortY;
    g_ndraw++;
}

static int cmpDraw(const void *a, const void *b)
{
    return ((const DrawItem *)a)->y - ((const DrawItem *)b)->y;
}

// flat ground markings: always under skiers, never occlude anyone
static int isDecal(int spr)
{
    return spr == SPR_ICE || spr == SPR_BUMP_S || spr == SPR_BUMP_L ||
           spr == SPR_RAMP || spr == SPR_YSNOW || spr == SPR_OUCH;
}

static int objSprite(Obj *o)
{
    switch (o->type) {
    case T_STATIC:     return o->spr;
    case T_TREE_BLINK: { static const int f[3] = { SPR_TREE_X1, SPR_TREE_X2, SPR_TREE_X3 };
                         return f[(o->frame / 5) % 3]; }
    case T_FIRE:       { static const int f[3] = { SPR_FIRE1, SPR_FIRE2, SPR_FIRE3 };
                         return f[(o->frame / 4) % 3]; }
    case T_BUMP_S:     return SPR_BUMP_S;
    case T_BUMP_L:     return SPR_BUMP_L;
    case T_RAMP:       return SPR_RAMP;
    case T_TOWER:      return SPR_TOWER;
    case T_DOG:
        if (o->state)  return (o->frame / 5) & 1 ? SPR_DOG_SIT1 : SPR_DOG_SIT2;
        return (o->frame / 4) & 1 ? SPR_DOG1 : SPR_DOG2;
    case T_NOVICE:
        if (o->state)  return SPR_NOVICE_HIT;
        return (o->frame / 6) & 1 ? SPR_NOVICE1 : SPR_NOVICE2;
    case T_BOARDER:
        if (o->state)  return SPR_BOARD_HIT;
        if (o->aux)    { static const int f[5] = { SPR_BOARD_T1, SPR_BOARD_T2, SPR_BOARD_T3, SPR_BOARD_T4, SPR_BOARD_T5 };
                         return f[(o->aux / 3) % 5]; }
        return (o->frame / 5) & 1 ? SPR_BOARD1 : SPR_BOARD2;
    case T_SLED:       return o->state ? SPR_SLED_HIT : SPR_SLED;
    case T_CRUD:       return SPR_ICE;
    default: return 0;
    }
}

static void paint(int W, int H)
{
    int camX = P.x / FX - W / 2;
    int camY = P.y / FX - H / 3;
    int px = P.x / FX, py = P.y / FX;

    SDL_SetRenderDrawColor(g_ren, 255, 255, 255, 255);
    SDL_RenderClear(g_ren);

    // ski tracks
    SDL_SetRenderDrawColor(g_ren, 192, 192, 192, 255);
    for (int i = 0; i < MAX_TRACK; i++) {
        if (!g_track[i].x && !g_track[i].y) continue;
        int sx = g_track[i].x - camX, sy = g_track[i].y - camY;
        if (sx < -10 || sx > W + 10 || sy < -10 || sy > H + 10) continue;
        SDL_RenderDrawPoint(g_ren, sx - 3, sy);
        SDL_RenderDrawPoint(g_ren, sx + 3, sy);
    }

    // collect visible objects; flat decals + slicks draw immediately (underlay)
    g_ndraw = 0;
    for (int i = 0; i < g_nobj; i++) {
        Obj *o = &g_obj[i];
        if (o->type == T_NONE || o->type == T_STARTLINE || o->type == T_FINISHLINE) continue;
        if (o->y < camY - 80 || o->y > camY + H + 80) continue;
        if (o->x < camX - 120 || o->x > camX + W + 120) continue;
        if (o->type == T_SLICK) {         // slick patch: pale ellipse
            fillEllipse(o->x - camX, o->y - camY - 15, 50, 15,
                        214, 226, 244, 176, 194, 222);
            continue;
        }
        int spr = objSprite(o);
        if (isDecal(spr)) {
            drawSprite(spr, o->x - camX, o->y - camY);
            continue;
        }
        if (o->type == T_GATE) {
            int poleL = o->x - o->aux, poleR = o->x + o->aux;
            int ok = (o->state != 2);
            pushDraw(ok ? SPR_GATE_OK : SPR_GATE_BAD, poleL - camX, o->y - camY, o->y);
            pushDraw(ok ? SPR_GATE_OK : SPR_GATE_BAD, poleR - camX, o->y - camY, o->y);
            continue;
        }
        pushDraw(spr, o->x - camX, o->y - camY, o->y);
    }

    // chairlift chairs (procedural: continuous loop moving uphill)
    {
        int phase = (g_tick * 3) % 260;
        for (int cy = camY - ((camY + phase) % 260) - 260; cy < camY + H + 260; cy += 260) {
            int k = (cy / 260) % 3; if (k < 0) k += 3;
            static const int chair[3] = { SPR_CHAIR_DUO, SPR_CHAIR_EMPTY, SPR_CHAIR_ONE };
            pushDraw(chair[k], LIFT_X - camX - 10, cy - camY + 40, cy + 40);
        }
    }

    // player: above everything while airborne; blink during crash grace
    if (P.state != P_EATEN && !(P.invuln > 0 && (g_tick & 2)))
        pushDraw(playerSprite(), px - camX, py - camY - P.z / FX,
                 P.state == P_AIR ? py + 100000 : py);

    // yeti always on top - nothing upstages the yeti
    if (Y.state != Y_NONE)
        pushDraw(yetiSprite(), Y.x / FX - camX, Y.y / FX - camY, Y.y / FX + 200000);

    qsort(g_draw, g_ndraw, sizeof(DrawItem), cmpDraw);
    for (int i = 0; i < g_ndraw; i++)
        drawSprite(g_draw[i].spr, g_draw[i].x, g_draw[i].by);

    // status panel (top-right, like the original)
    {
        char t[32];
        SDL_Rect box = { W - 214, 0, 214, 76 };
        SDL_SetRenderDrawColor(g_ren, 255, 255, 255, 255);
        SDL_RenderFillRect(g_ren, &box);
        SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
        SDL_RenderDrawRect(g_ren, &box);

        int runMs = g_tick * TICK_MS;
        for (int c = 0; c < 3; c++)
            if (g_course[c].active == 1) runMs = (g_tick - g_course[c].startTick) * TICK_MS;
        fmtTime(t, sizeof t, runMs);
        drawTextRGB(W - 208,  5, 0, 0, 0, "Time:  %s", t);
        drawTextRGB(W - 208, 23, 0, 0, 0, "Dist:  %dm", py / PIX_PER_M > 0 ? py / PIX_PER_M : 0);
        drawTextRGB(W - 208, 41, 0, 0, 0, "Speed: %dm/s%s", (P.v / FX) * 25 / PIX_PER_M, P.fast ? " F!" : "");
        drawTextRGB(W - 208, 59, 0, 0, 0, "Style: %ld", P.style);
    }

    // transient banner + pause / game-over text
    if (g_bannerT > 0 && g_banner[0])
        drawTextRGB(8, 5, 200, 0, 0, "%s", g_banner);
    if (g_paused) {
        const char *msg = "Ski Paused ... Press F3 to continue";
        drawTextRGB((W - textWidth(msg)) / 2, H / 2 - 40, 0, 0, 160, "%s", msg);
    }
    if (P.state == P_EATEN && Y.state == Y_TEETH) {
        const char *msg = "The yeti got you!  Press F2 to try again";
        drawTextRGB((W - textWidth(msg)) / 2, H / 2 + 50, 200, 0, 0, "%s", msg);
    }

    // high-score table (H cycles courses; auto-shown after a finish)
    if (g_hsShow || g_hsTimer > 0) {
        int c = g_hsShow ? g_hsShow - 1 : g_hsCourse;
        int bw = 380, bh = 158;
        SDL_Rect box = { (W - bw) / 2, H / 2 - bh - 20, bw, bh };
        SDL_SetRenderDrawColor(g_ren, 255, 255, 255, 255);
        SDL_RenderFillRect(g_ren, &box);
        SDL_SetRenderDrawColor(g_ren, 0, 0, 0, 255);
        SDL_RenderDrawRect(g_ren, &box);
        drawTextRGB(box.x + 12, box.y + 8, 0, 0, 160, "High Scores - %s", g_courseName[c]);
        int missed = 1;
        for (int i = 0; i < 5; i++) {
            char valstr[32];
            if (g_hs[c][i].val == 0) snprintf(valstr, sizeof valstr, "-");
            else if (c == 2) snprintf(valstr, sizeof valstr, "%d pts", g_hs[c][i].val);
            else fmtTime(valstr, sizeof valstr, g_hs[c][i].val);
            drawTextRGB(box.x + 12, box.y + 32 + i * 20, 0, 0, 0, "%d. %s",
                        i + 1, g_hs[c][i].val ? g_hs[c][i].name : "");
            drawTextRGB(box.x + 178, box.y + 32 + i * 20, 0, 0, 0, "%s", valstr);
            if (c == g_hsCourse && i == g_hsRank && g_hsTimer > 0) {
                missed = 0;
                drawTextRGB(box.x + 290, box.y + 32 + i * 20, 200, 0, 0, "<-- that's you!");
            }
        }
        if (c == g_hsCourse && g_hsTimer > 0 && missed)
            drawTextRGB(box.x + 12, box.y + 134, 200, 0, 0, "<-- try again!");
    }
}

//--------------------------- Asset loading -----------------------------------

static int loadSprites(void)
{
    const char *prefixes[4];
    int nprefix = 0;
    char basePrefix[512] = "", baseUp[512] = "";

    prefixes[nprefix++] = "assets/";
    prefixes[nprefix++] = "../assets/";
    char *base = SDL_GetBasePath();
    if (base) {
        snprintf(basePrefix, sizeof basePrefix, "%sassets/", base);
        snprintf(baseUp, sizeof baseUp, "%s../assets/", base);
        SDL_free(base);
        prefixes[nprefix++] = basePrefix;
        prefixes[nprefix++] = baseUp;
    }

    const char *dir = NULL;
    for (int i = 0; i < nprefix; i++) {
        char probe[600];
        snprintf(probe, sizeof probe, "%sbmp_1.bmp", prefixes[i]);
        SDL_Surface *s = SDL_LoadBMP(probe);
        if (s) { SDL_FreeSurface(s); dir = prefixes[i]; break; }
    }
    if (!dir) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "assets/ not found");
        return 0;
    }

    for (int i = 1; i < SPR_MAX; i++) {
        char path[600];
        snprintf(path, sizeof path, "%sbmp_%d.bmp", dir, i);
        SDL_Surface *s = SDL_LoadBMP(path);
        if (!s) continue;
        SDL_SetColorKey(s, SDL_TRUE, SDL_MapRGB(s->format, 255, 255, 255));
        g_tex[i] = SDL_CreateTextureFromSurface(g_ren, s);
        g_texW[i] = s->w; g_texH[i] = s->h;
        SDL_FreeSurface(s);
    }
    loadFont(dir);
    return g_tex[1] != NULL;
}

//---------------------------------------------------------------------------
//----------------------------- Public API ----------------------------------
//---------------------------------------------------------------------------

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    g_win = SDL_CreateWindow("SkiFree SDL",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             640, 480, SDL_WINDOW_RESIZABLE);
    g_ren = SDL_CreateRenderer(g_win, -1,
                               SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, 0);
    if (!g_win || !g_ren) {
        fprintf(stderr, "SDL window/renderer: %s\n", SDL_GetError());
        return 1;
    }

    if (!loadSprites()) return 1;
    g_keys = SDL_GetKeyboardState(NULL);
    scoresInit();
    gameReset();

    Uint32 prev = SDL_GetTicks();
    int acc = 0, running = 1;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_QUIT:
                running = 0;
                break;
            case SDL_KEYDOWN:
                keyDown(e.key.keysym.sym);
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    int W, H;
                    SDL_GetRendererOutputSize(g_ren, &W, &H);
                    mouseSteer(e.button.x, W);
                }
                break;
            }
        }

        Uint32 now = SDL_GetTicks();
        acc += (int)(now - prev);
        prev = now;
        if (acc > 250) acc = 250;               // don't spiral after a stall
        while (acc >= TICK_MS) {
            if (!g_paused) gameTick();
            acc -= TICK_MS;
        }

        int W, H;
        SDL_GetRendererOutputSize(g_ren, &W, &H);
        paint(W, H);
        SDL_RenderPresent(g_ren);
        SDL_Delay(1);
    }

    SDL_DestroyRenderer(g_ren);
    SDL_DestroyWindow(g_win);
    SDL_Quit();
    return 0;
}
