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
//      - Physics and world generation follow the original exe (recovered by
//        disassembly): 40 ms tick, 16 px = 1 m, velocities in px/frame with
//        +/-1 px/frame^2 acceleration, per-state speed targets, region-based
//        spawn tables with distance-scaled density caps.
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

// Tuning - all values recovered from the original exe's disassembly:
// SetTimer period 0x28 = 40 ms (25 Hz); HUD shows meters as y/16, so
// 16 px = 1 m; velocities are integer px/frame; every acceleration is
// +/-1 px/frame per frame (state table at 0x40a308).
#define TICK_MS      40
#define FX           16            // fixed-point scale for positions
#define PIX_PER_M    16
#define YETI_SPEED   17            // px/frame: outruns you, loses to F
#ifndef YETI_AT_M
#define YETI_AT_M    2000          // first yeti appears here (32000 px)
#endif
#define UPHILL_GUARD_PX  700       // climb this far above the start...
#define MAX_OBJ      4096
#define MAX_TRACK    512
#define MAX_DRAW     1024

// Direction fan, matching the original's skier state table:
// 0=stand-L 1=trav-L 2=steep-L 3=slight-L 4=down 5=slight-R 6=steep-R
// 7=trav-R 8=stand-R
#define DIR_DOWN   4
#define DIR_MAX    8

// Course regions, taken from the original exe's spawner (world px):
//   slalom     x [-576,-320]  y [640, 8640]   (ice patches, sparse) = 540 m
//   freestyle  x [-160, 160]  y [640, 16640]  (bumps 30%, ramps 20%) = 1040 m
//   tree slal. x [ 320, 512]  y [640, 16640]  (dense trees) = 1040 m
#define COURSE_TOP     640
#define SLALOM_L     (-576)
#define SLALOM_R     (-320)
#define SLALOM_END    8640
#define FREE_L       (-160)
#define FREE_R         160
#define TREE_L         320
#define TREE_R         512
#define LONG_END     16640
// chairlift (exact, from the init code at 0x404f63): towers at x=-128
// every 2048 px, up-chairs at x=-112 (vy -2), down-chairs at x=-144 (vy +2)
#define LIFT_X       (-128)
#define LIFT_TOP     (-1024)
#define LIFT_BOTTOM  23552
// world walls (invisible boundary objects in the original init)
#define WORLD_XMAX   16060
#define WORLD_YMIN   (-2060)
#define WORLD_YMAX   32060

typedef enum { RG_OPEN, RG_SLALOM, RG_FREE, RG_TREE } Region;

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
    T_MOGULS           // bumpy patch (sprite 27): rattles you, kills speed
} ObjType;

typedef struct {
    ObjType type;
    int     spr, x, y, aux, state, frame, vx;
    int     keep;      // fixed layout - never culled behind the camera
} Obj;

typedef struct { int x, y; } TrackPt;

// P_CRASH = sliding tangled (OUCH pose, velocities decay 1 px/frame),
// P_SIT = stopped, waiting for a key - the original's states 11 and 12
typedef enum { P_SKI, P_AIR, P_CRASH, P_SIT, P_GETUP, P_WALKUP, P_EATEN } PState;

typedef struct {
    int    x, y;        // world pos * FX
    int    vx, vy;      // velocity, px/frame (original units)
    int    dir;         // 0..DIR_MAX
    PState state;
    int    timer;       // state timer
    int    z, vz;       // air height * FX
    int    airPose;     // SPR_STAR for bump pops, SPR_AIR for ramps
    int    flipping;    // 0 = no, else flip anim counter
    int    flips;
    int    airTicks;
    long   style;
    int    fast;        // F held
    int    invuln;      // post-crash grace ticks (blinking)
    int    unused0;     // (kept for layout stability)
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

// per-state rows from the original's table at 0x40a308: vy cap, and the
// carve ratio - the sideways-speed target is (mul * vy) / 2
static const int dirVyMax[9]  = { 0,  0,  6, 12, 16, 12,  6, 0, 0 };
static const int dirVxMul[9]  = { 0,  8,  4,  1,  0,  1,  4, 8, 0 };
static const int dirSign[9]   = {-1, -1, -1, -1,  0,  1,  1, 1, 1 };
static const int dirVyFast[9] = { 0,  0, 20, 22, 24, 22, 20, 0, 0 };
// state->sprite straight from the original's table at 0x40a1ac:
// moving traverse shows 4/7; standing shows sprite 10 facing left and
// sprite 11 facing right (state 9 -> 10, state 10 -> 11)
static const int dirSpr[9] = {
    SPR_GLIDE_R, SPR_STAND_L, SPR_TRAV_L, SPR_DIAG_L, SPR_DOWN,
    SPR_DIAG_R, SPR_TRAV_R, SPR_STAND_R, SPR_GLIDE_L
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
static int      g_viewW = 640, g_viewH = 480;
static int      g_mouseMode;        // skier follows the pointer (original style)
static unsigned g_seed;
static char     g_banner[128];      // transient message line
static int      g_bannerT;

static HighScore g_hs[3][5];        // top-5 tables, persisted to scores.txt
static char     g_userName[24];
static char     g_scorePath[600];
static int      g_hsShow;           // 0 hidden, 1..3 = course+1 (H key)
static int      g_hsTimer;          // course-finish table display
static int      g_results;          // game frozen on results, key resumes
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
static int  objSprite(Obj *o);          // spawn budget weighs sprite areas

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
// Modeled on the original exe's spawner: one object at a time appears just
// off-screen, its type chosen by which region the spot falls in, and the
// total object count is capped in proportion to how far you have descended
// (so the mountain top is sparse and the slope fills in as you go).

static Region regionAt(int x, int y)
{
    if (y < COURSE_TOP) return RG_OPEN;
    if (x >= SLALOM_L && x <= SLALOM_R && y <= SLALOM_END) return RG_SLALOM;
    if (x >= FREE_L   && x <= FREE_R   && y <= LONG_END)   return RG_FREE;
    if (x >= TREE_L   && x <= TREE_R   && y <= LONG_END)   return RG_TREE;
    return RG_OPEN;
}

static void spawnTree(int x, int y)     // original mix: rnd(8)
{
    int r = rndn(8);
    if (r == 0)      addStatic(SPR_TREE_DEAD, x, y);
    else if (r == 1) addStatic(SPR_TREE_BIG, x, y);
    else if (rndn(20) == 0) {           // a few trees blink (christmas!)
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_TREE_BLINK; o->x = x; o->y = y;
    }
    else             addStatic(SPR_TREE, x, y);
}

static void spawnRock(int x, int y)     // original mix: rnd(4)
{
    addStatic(rndn(4) == 0 ? SPR_STUMP : SPR_ROCK, x, y);
}

static void spawnBump(int x, int y)     // original mix: rnd(3)
{
    addTyped(rndn(3) == 0 ? T_BUMP_L : T_BUMP_S, x, y, 0);
}

static void spawnNpc(int which, int x, int y)
{
    Obj *o = newObj(); memset(o, 0, sizeof *o);
    switch (which) {
    case 0:                             // other skiers (the common one)
        o->type = T_NOVICE;
        o->vx = (rndn(2) ? 1 : -1) * FX;
        break;
    case 1:                             // snowboarder
        o->type = T_BOARDER;
        o->vx = (rndn(2) ? 1 : -1) * FX;
        break;
    default:                            // dog trots across the slope
        o->type = T_DOG;
        o->vx = (rndn(2) ? 1 : -1) * (2 + rndn(2)) * FX;
        break;
    }
    o->x = x; o->y = y;
}

// The original's budget: every object weighs its sprite's pixel area
// (w*h, sprite record field +0xe), and the sum of weights inside the
// view rect expanded by 120 px must stay under (expW*expH)>>K, with
// K = 5 open slope, 4 courses, 6 slalom strip.
static int objWeight(Obj *o)
{
    if (o->type == T_STARTLINE || o->type == T_FINISHLINE) return 0;
    int spr = objSprite(o);
    if (spr <= 0 || spr >= SPR_MAX) return 0;
    return g_texW[spr] * g_texH[spr];
}

static int weightInView(int camX, int camY)
{
    int sum = 0;
    for (int i = 0; i < g_nobj; i++) {
        Obj *o = &g_obj[i];
        if (o->type == T_NONE || o->keep) continue;   // furniture is free
        if (o->x < camX - 120 || o->x > camX + g_viewW + 120) continue;
        if (o->y < camY - 120 || o->y > camY + g_viewH + 120) continue;
        sum += objWeight(o);
    }
    return sum;
}

// one spawn attempt at (x,y); type odds per region are the original's tables
static void spawnAt(int x, int y)
{
    if (x > -192 && x < -64) return;            // keep the lift line clear
    if (x < -WORLD_XMAX || x > WORLD_XMAX) return;
    if (y < WORLD_YMIN || y > WORLD_YMAX) return;

    int camX = P.x / FX - g_viewW / 2;
    int camY = P.y / FX - g_viewH / 3;
    int area = (g_viewW + 240) * (g_viewH + 240);
    int used = weightInView(camX, camY);

    switch (regionAt(x, y)) {
    case RG_SLALOM:                             // ice patches only, sparse
        if (used > (area >> 6)) return;
        addTyped(T_MOGULS, x, y, 0);
        break;
    case RG_FREE: {                             // rnd(100) table
        if (used > (area >> 4)) return;
        int r = rndn(100);
        if      (r <  2) spawnNpc(0, x, y);
        else if (r < 20) spawnTree(x, y);
        else if (r < 50) spawnBump(x, y);
        else if (r < 60) addTyped(T_MOGULS, x, y, 0);
        else if (r < 80) spawnRock(x, y);
        else             addTyped(T_RAMP, x, y, 0);
        break; }
    case RG_TREE:                               // dense trees, rare dog
        if (used > (area >> 4)) return;
        if (rndn(64) == 0) spawnNpc(2, x, y);
        else               spawnTree(x, y);
        break;
    default: {                                  // open slope, rnd(1000) table
        if (used > (area >> 5)) return;
        int r = rndn(1000);
        if      (r <  50) spawnNpc(0, x, y);
        else if (r < 500) spawnTree(x, y);
        else if (r < 700) spawnBump(x, y);
        else if (r < 750) addTyped(T_MOGULS, x, y, 0);
        else if (r < 950) spawnRock(x, y);
        else if (r < 970) addTyped(T_RAMP, x, y, 0);
        else if (r < 990) spawnNpc(1, x, y);
        else if (r < 995) addStatic(SPR_SNOWMAN, x, y);
        else              addStatic(SPR_MUSHROOM, x, y);
        break; }
    }
}

// The original spawns one object per 60 px of camera travel, on the edge
// being moved toward, 60 px outside the view; everything drifting more
// than 120 px outside the view is culled (and its weight freed).
static int g_prevCamX, g_prevCamY, g_accX, g_accY;

static void worldTick(void)
{
    int camX = P.x / FX - g_viewW / 2;
    int camY = P.y / FX - g_viewH / 3;

    // cull outside the expanded view rect
    int w = 0;
    for (int i = 0; i < g_nobj; i++) {
        Obj *o = &g_obj[i];
        if (o->type == T_NONE) continue;
        if (!o->keep &&
            (o->x < camX - 180 || o->x > camX + g_viewW + 180 ||
             o->y < camY - 180 || o->y > camY + g_viewH + 180))
            continue;
        if (w != i) g_obj[w] = *o;
        w++;
    }
    g_nobj = w;

    g_accX += camX - g_prevCamX;
    g_accY += camY - g_prevCamY;
    g_prevCamX = camX; g_prevCamY = camY;

    while (g_accY > 60)  { g_accY -= 60;
        spawnAt(camX - 120 + rndn(g_viewW + 240), camY + g_viewH + 60); }
    while (g_accY < -60) { g_accY += 60;
        spawnAt(camX - 120 + rndn(g_viewW + 240), camY - 60); }
    while (g_accX > 60)  { g_accX -= 60;
        spawnAt(camX + g_viewW + 60, camY - 120 + rndn(g_viewH + 240)); }
    while (g_accX < -60) { g_accX += 60;
        spawnAt(camX - 60, camY - 120 + rndn(g_viewH + 240)); }

    // and once in a blue moon, the kid on the sled zooms in from above
    if (rndn(666) == 0) {
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_SLED;
        o->x = camX + rndn(g_viewW);
        o->y = camY - 60;
    }
}

//--------------------------- Fixed layout -----------------------------------

static void addFixed(int spr, int x, int y)
{
    Obj *o = newObj();
    memset(o, 0, sizeof *o);
    o->type = T_STATIC; o->spr = spr; o->x = x; o->y = y; o->keep = 1;
}

// The fixed layout below is copied from the original's init routine at
// 0x404b50: every coordinate is the binary's own constant.
static void layoutCourses(void)
{
    int y, i;
    int viewL = P.x / FX - g_viewW / 2, viewT = P.y / FX - g_viewH / 3;
    int viewR = viewL + g_viewW, viewB = viewT + g_viewH;

    // welcome furniture is placed relative to the initial view
    addFixed(SPR_LOGO,        viewL + 165, viewT + 150);
    addFixed(SPR_VERSION,     viewL + 250, viewT + 160);
    addFixed(SPR_SIGN_NUMPAD, -90,         viewT + 165);
    addFixed(SPR_SIGN_KEYS,     8,         viewT + 165);

    // course signs: view-relative with the original's clamps
    {
        int sy = viewB - 60; if (sy > 520) sy = 520;
        int sx = viewL + 60; if (sx < -320) sx = -320;
        addFixed(SPR_SIGN_SLALOM, sx, sy);
        addFixed(SPR_SIGN_FREE, 0, sy);
        sx = viewR - 60; if (sx > 320) sx = 320;
        addFixed(SPR_SIGN_TREE, sx, sy);
    }

    // start banners at the strip edges, y = 640; finish pairs at the ends
    static const int cl[3]  = { SLALOM_L, TREE_L, FREE_L };
    static const int cr[3]  = { SLALOM_R, TREE_R, FREE_R };
    static const int end[3] = { SLALOM_END, LONG_END, LONG_END };
    for (i = 0; i < 3; i++) {
        addFixed(SPR_START_L, cl[i], COURSE_TOP);
        addFixed(SPR_START_R, cr[i], COURSE_TOP);
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_STARTLINE; o->x = (cl[i] + cr[i]) / 2; o->y = COURSE_TOP;
        o->aux = i; o->keep = 1;
        addFixed(SPR_FINISH_L, cl[i], end[i]);
        addFixed(SPR_FINISH_R, cr[i], end[i]);
        o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_FINISHLINE; o->x = (cl[i] + cr[i]) / 2; o->y = end[i];
        o->aux = i; o->keep = 1;
    }

    // slalom gates: single flags you weave between - red < at x=-496,
    // blue > at x=-400, alternating every 320 px from y=960
    for (y = 960, i = 1; y < SLALOM_END; y += 320, i = !i) {
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_GATE;
        o->x = i ? -496 : -400;
        o->y = y;
        o->aux = i;             // 1 = pass left of it, 0 = pass right
        o->keep = 1;
    }

    // tree slalom gates: alternating flags at x=400/432 every 400 px,
    // plus one random tree per segment down the middle
    for (y = 1040, i = 1; y < LONG_END; y += 400, i = !i) {
        addFixed(i ? SPR_ARROW_L : SPR_ARROW_R, i ? 432 : 400, y);
        spawnTree(400 + rndn(32), y + rndn(400));
        g_obj[g_nobj - 1].keep = 1;
    }

    // chairlift towers
    for (y = LIFT_TOP, i = 0; y <= LIFT_BOTTOM; y += 2048, i++) {
        Obj *o = newObj(); memset(o, 0, sizeof *o);
        o->type = T_TOWER; o->x = LIFT_X; o->y = y; o->keep = 1;
    }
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
    g_hsShow = 0; g_hsTimer = 0; g_hsRank = -1; g_results = 0;
    g_seed = SDL_GetTicks() | 1;
    // the original's skier starts at (0,0) standing, facing fully left
    P.x = 0; P.y = 0; P.dir = 0; P.state = P_SKI;
    Y.nextAtM = YETI_AT_M;
    g_prevCamX = -g_viewW / 2; g_prevCamY = -g_viewH / 3;
    g_accX = 0; g_accY = 0;
    layoutCourses();
    // like the original, the slope starts clean - the world streams in
    // from the screen edges as soon as you move
}

//---------------------------- Collision ------------------------------------

// the original's crash (state 11): halve vy, then slide tangled while
// both velocities decay 1 px/frame; when stopped, sit and wait for a key
static void startCrash(void)
{
    if (P.state == P_CRASH || P.state == P_SIT || P.state == P_GETUP) return;
    P.state = P_CRASH;
    P.vy /= 2;
    P.z = 0; P.vz = 0; P.flipping = 0;
    if (P.style > 0) P.style -= P.style / 8;   // crashing costs style
}

static void launch(int power, int pose)
{
    P.state = P_AIR;
    P.z = 1; P.vz = power;
    P.airPose = pose;
    P.airTicks = 0; P.flips = 0; P.flipping = 0;
}

// full sprite-rect intersection, like the original's collision routine:
// player box is his sprite (16x32 at the feet), object box is its sprite
static int hitTest(Obj *o)
{
    int spr = objSprite(o);
    if (spr <= 0 || spr >= SPR_MAX) return 0;
    int px = P.x / FX, py = P.y / FX;
    int ow = g_texW[spr] / 2, oh = g_texH[spr];
    return px + 8 > o->x - ow && px - 8 < o->x + ow &&
           py > o->y - oh && py - 32 < o->y;
}

// player vs object, called only when on the ground
static void hitObject(Obj *o)
{
    if (!hitTest(o)) return;

    switch (o->type) {
    case T_STATIC:
        switch (o->spr) {
        case SPR_TREE: case SPR_TREE_BIG:
            startCrash();
            break;
        case SPR_TREE_DEAD:
            // fast hit on a dead tree sets it on fire (easter egg kept)
            if (P.vy >= 14) { o->type = T_FIRE; o->frame = 0; }
            startCrash();
            break;
        case SPR_ROCK: case SPR_STUMP: case SPR_SNOWMAN:
            startCrash();
            break;
        case SPR_YSNOW:
            P.vy /= 2;                          // slush drags, like original
            break;
        case SPR_MUSHROOM:
            if (o->state == 0) {
                o->state = 1; P.style += 50; say("Magic mushroom! +50 style");
            }
            break;
        default: break;
        }
        break;
    case T_TREE_BLINK:
    case T_FIRE:
    case T_TOWER:
        startCrash();
        break;
    case T_MOGULS:
        // the bumpy patch: each touch halves your speed with a rattling
        // little spread-eagle hop - crossing one costs most of your pace
        if (P.vy > 4) {
            P.vy /= 2;
            launch(2 * FX, SPR_STAR);
        }
        break;
    case T_BUMP_S:
        if (P.vy > 3) { P.vy -= 2; launch(2 * FX, SPR_STAR); }
        break;
    case T_BUMP_L:
    case T_RAMP:
        // launch height proportional to speed, speed kept through the air
        if (P.vy > 0) {
            launch(P.vy * FX / 3, o->type == T_RAMP ? SPR_AIR : SPR_STAR);
            if (o->type == T_RAMP) P.style += 5;
        }
        break;
    case T_DOG:
        if (o->state == 0) {
            o->state = 1; o->frame = 0;             // dog sits, WOOF
            addStatic(SPR_YSNOW, o->x + 10, o->y + 4);
            startCrash();
        }
        break;
    case T_NOVICE:
    case T_BOARDER:
    case T_SLED:
        if (o->state == 0) {
            o->state = 1;
            startCrash();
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

    static const int courseHalfW[3] = {
        (SLALOM_R - SLALOM_L) / 2, (TREE_R - TREE_L) / 2, (FREE_R - FREE_L) / 2
    };

    switch (o->type) {
    case T_STARTLINE:
        c = o->aux;
        if (abs(P.x / FX - o->x) <= courseHalfW[c] && g_course[c].active == 0) {
            g_course[c].active = 1;
            g_course[c].startTick = g_tick;
            g_course[c].missed = 0;
            g_course[c].styleStart = P.style;
            say("%s: GO!", g_courseName[c]);
        }
        break;
    case T_FINISHLINE:
        c = o->aux;
        if (abs(P.x / FX - o->x) <= courseHalfW[c] && g_course[c].active == 1) {
            g_course[c].active = 2;
            g_course[c].endTick = g_tick;
            int ms = (g_course[c].endTick - g_course[c].startTick) * TICK_MS
                     + g_course[c].missed * 5000;
            int val = (c == 2) ? (int)(P.style - g_course[c].styleStart) : ms;
            g_hsRank = hsInsert(c, val);
            g_hsCourse = c;
            g_hsTimer = 150;
            g_results = 1;                   // freeze on results, key resumes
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
        // single flag: aux=1 pass to its left (red <), aux=0 to its right
        if (g_course[0].active == 1 && o->state == 0) {
            int px = P.x / FX;
            o->state = (o->aux ? px < o->x : px > o->x) ? 1 : 2;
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
        // slide tangled: velocities decay by 1 px/frame (original state 11)
        P.x += P.vx * FX;
        P.y += P.vy * FX;
        if (P.vx > 0) P.vx--; else if (P.vx < 0) P.vx++;
        if (P.vy > 0) P.vy--; else if (P.vy < 0) P.vy++;
        if (!P.vx && !P.vy) P.state = P_SIT;
        break;
    case P_SIT:
        break;                          // waiting for a key to get up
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
        P.vx = 0; P.vy = 0;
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
        P.x += P.vx * FX;               // carry momentum through the air
        P.y += P.vy * FX;
        if (P.z <= 0) {
            P.z = 0;
            int landedMidFlip = (P.flipping > 3 && P.flipping < 7);
            long gained = P.airTicks / 2 + P.flips * 25;
            if (landedMidFlip) startCrash();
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

        // mouse steering: the skier heads toward the pointer, like the
        // original - active after any mouse input, until a key is pressed
        if (g_mouseMode) {
            int mx, my;
            SDL_GetMouseState(&mx, &my);
            int dx = mx - g_viewW / 2;
            int dy = my - g_viewH / 3;
            int adx = abs(dx);
            if (dy < -16)                 P.dir = (dx < 0) ? 0 : DIR_MAX;
            else if (adx < 14 || adx * 3 < dy)  P.dir = DIR_DOWN;
            else if (dy > 16 && adx < dy)       P.dir = (dx < 0) ? 3 : 5;
            else if (dy > 16 && adx < dy * 3)   P.dir = (dx < 0) ? 2 : 6;
            else                          P.dir = (dx < 0) ? 1 : 7;
        }

        // the original's integration, transcribed from 0x403430:
        // vy climbs +1/frame to the state cap, brakes -2/frame above it;
        // the sideways target is (mul*vy)/2 along the facing - reached at
        // +1/frame, shed at -2/frame. When vy is gone the target is zero
        // and the slide bleeds off.
        {
            int vyt = P.fast ? dirVyFast[P.dir] : dirVyMax[P.dir];
            if (P.vy > vyt) { P.vy -= 2; if (P.vy < vyt) P.vy = vyt; }
            else if (P.vy < vyt) P.vy++;

            int s = dirSign[P.dir];
            if (s == 0) s = (P.vx < 0) ? -1 : 1;
            int mag = s * P.vx;
            int tgt = dirVxMul[P.dir] * (P.vy > 0 ? P.vy : 0) / 2;
            if (mag > tgt) { mag -= 2; if (mag < tgt) mag = tgt; }
            else if (mag < tgt) mag++;
            P.vx = s * mag;
        }

        P.x += P.vx * FX;
        P.y += P.vy * FX;

        // ski tracks
        if (P.vx || P.vy) {
            g_track[g_trackHead].x = P.x / FX;
            g_track[g_trackHead].y = P.y / FX;
            g_trackHead = (g_trackHead + 1) % MAX_TRACK;
        }
        break; }
    }

    // world walls, straight from the original's boundary objects
    if (P.x < -WORLD_XMAX * FX) P.x = -WORLD_XMAX * FX;
    if (P.x >  WORLD_XMAX * FX) P.x =  WORLD_XMAX * FX;
    if (P.y < WORLD_YMIN * FX) P.y = WORLD_YMIN * FX;
    if (P.y > WORLD_YMAX * FX) P.y = WORLD_YMAX * FX;

    // collisions + line crossings; grace only burns while moving, so
    // standing on the obstacle you crashed into never strands you
    if (P.invuln > 0 && (P.vx || P.vy || P.state == P_AIR)) P.invuln--;
    int newPy = P.y / FX;
    if (P.state == P_SKI) {
        int px = P.x / FX;
        for (int i = 0; i < g_nobj; i++) {
            Obj *o = &g_obj[i];
            if (o->type == T_NONE) continue;
            if (o->type == T_STARTLINE || o->type == T_FINISHLINE || o->type == T_GATE) {
                courseCross(o, oldPy, newPy);
                continue;
            }
            // scan window covers the tallest sprite plus one frame of travel
            if (o->y < newPy - 40 || o->y > newPy + 96) continue;
            if (abs(o->x - px) > 80) continue;
            if (P.invuln > 0 || (!P.vx && !P.vy)) continue; // grace / standing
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
        // the OUCH decal is transient, like the original's
        if (o->type == T_STATIC && o->spr == SPR_OUCH && ++o->frame > 40) {
            o->type = T_NONE;
            continue;
        }
        switch (o->type) {
        case T_DOG:
            if (o->state) { o->frame++; break; }       // sitting, woofing
            o->x += o->vx / FX;
            o->frame++;
            if (abs(o->x) > WORLD_XMAX) o->type = T_NONE;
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
        int spd = ((len > 300 * FX) ? 22 : YETI_SPEED) * FX;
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
    worldTick();
}

//------------------------------- Input --------------------------------------

static void keyDown(SDL_Keycode k)
{
    if (k == SDLK_F2) { gameReset(); return; }
    if (g_results) { g_results = 0; g_hsTimer = 0; return; }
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
    if (P.state == P_SIT) { P.state = P_GETUP; P.timer = 14; return; }
    if (P.state == P_CRASH || P.state == P_GETUP) { P.pendingKey = k; return; }
    if (P.state != P_SKI && P.state != P_WALKUP) return;
    g_mouseMode = 0;                         // keyboard takes over

    // standing still: arrows sidestep, so you can scoot along the slope
    if ((P.dir == 0 || P.dir == DIR_MAX) && !P.vx && !P.vy) {
        if (k == SDLK_LEFT || k == SDLK_KP_4)  { P.x -= 8 * FX; P.dir = 0; return; }
        if (k == SDLK_RIGHT || k == SDLK_KP_6) { P.x += 8 * FX; P.dir = DIR_MAX; return; }
    }

    switch (k) {
    case SDLK_LEFT:  case SDLK_KP_4: if (P.dir > 0) P.dir--; break;
    case SDLK_RIGHT: case SDLK_KP_6: if (P.dir < DIR_MAX) P.dir++; break;
    case SDLK_DOWN:  case SDLK_KP_2: P.dir = DIR_DOWN; break;
    case SDLK_UP:    case SDLK_KP_8: P.state = P_WALKUP; break;
    case SDLK_KP_1: P.dir = 2; break;     // steep left
    case SDLK_KP_3: P.dir = 6; break;     // steep right
    case SDLK_KP_7: P.dir = 0; break;     // stop left
    case SDLK_KP_9: P.dir = DIR_MAX; break;
    case SDLK_KP_5: P.dir = (P.dir < DIR_DOWN) ? 0 : DIR_MAX; break; // hockey stop
    default: break;
    }
    if (P.state == P_WALKUP && k != SDLK_UP && k != SDLK_KP_8) P.state = P_SKI;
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

static int playerSprite(void)
{
    switch (P.state) {
    case P_CRASH:  return SPR_OUCH;                 // sliding tangled
    case P_SIT:    return SPR_CRASH;                // sitting, skis crossed
    case P_GETUP:  return (P.timer / 4) & 1 ? SPR_GETUP1 : SPR_GETUP2;
    case P_WALKUP: return (g_tick / 3) & 1 ? SPR_SKATE1 : SPR_SKATE2;
    case P_EATEN:  return 0;                        // the yeti draws us
    case P_AIR:
        if (P.flipping) {
            static const int f[3] = { SPR_FLIP1, SPR_FLIP2, SPR_FLIP3 };
            return f[((P.flipping - 1) / 3) % 3];
        }
        return P.airPose ? P.airPose : SPR_AIR;
    default:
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
    case T_MOGULS:     return SPR_ICE;
    case T_GATE:       return o->aux ? SPR_ARROW_L : SPR_ARROW_R;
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
        int spr = objSprite(o);
        if (isDecal(spr)) {
            drawSprite(spr, o->x - camX, o->y - camY);
            continue;
        }
        pushDraw(spr, o->x - camX, o->y - camY, o->y);
    }

    // chairlift chairs: two columns like the original - x=-112 going up
    // at 2 px/frame, x=-144 coming down at 2 px/frame, seeded every 2048
    {
        static const int chair[3] = { SPR_CHAIR_DUO, SPR_CHAIR_EMPTY, SPR_CHAIR_ONE };
        int phase = (g_tick * 2) % 2048;
        for (int k = 0; ; k++) {
            int base = LIFT_TOP + k * 2048;
            if (base > LIFT_BOTTOM) break;
            int upY = base - phase, dnY = base + phase;
            if (upY >= LIFT_TOP && upY >= camY - 80 && upY <= camY + H + 80)
                pushDraw(chair[k % 3], -112 - camX, upY - camY, upY);
            if (dnY <= LIFT_BOTTOM && dnY >= camY - 80 && dnY <= camY + H + 80)
                pushDraw(chair[(k + 1) % 3], -144 - camX, dnY - camY, dnY);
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
        int spd = P.vy > abs(P.vx) ? P.vy : abs(P.vx);
        drawTextRGB(W - 208, 41, 0, 0, 0, "Speed: %dm/s%s", spd * 25 / PIX_PER_M, P.fast ? " F!" : "");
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

    // the original sizes its window to the screen: width = min(screen w/h),
    // height = screen height, centered
    int winW = 640, winH = 480;
    SDL_Rect usable;
    if (SDL_GetDisplayUsableBounds(0, &usable) == 0) {
        winH = usable.h;
        winW = usable.w < usable.h ? usable.w : usable.h;
    }
    g_win = SDL_CreateWindow("SkiFree SDL",
                             SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             winW, winH, SDL_WINDOW_RESIZABLE);
    g_ren = SDL_CreateRenderer(g_win, -1,
                               SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(g_win, -1, 0);
    if (!g_win || !g_ren) {
        fprintf(stderr, "SDL window/renderer: %s\n", SDL_GetError());
        return 1;
    }

    if (!loadSprites()) return 1;
    g_keys = SDL_GetKeyboardState(NULL);
    SDL_GetRendererOutputSize(g_ren, &g_viewW, &g_viewH);
    scoresInit();
    gameReset();

    Uint32 prev = SDL_GetTicks();
    int acc = 0, running = 1, seenMotion = 0;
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
            case SDL_MOUSEMOTION:
                // the first motion event after the window appears is
                // synthetic (cursor already parked there) - require real
                // movement before the skier starts chasing the pointer
                if (g_started && seenMotion &&
                    (e.motion.xrel || e.motion.yrel))
                    g_mouseMode = 1;
                seenMotion = 1;
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT && !g_paused &&
                    P.state != P_EATEN) {
                    g_mouseMode = 1;
                    g_started = 1;
                }
                break;
            }
        }

        Uint32 now = SDL_GetTicks();
        acc += (int)(now - prev);
        prev = now;
        if (acc > 250) acc = 250;               // don't spiral after a stall
        while (acc >= TICK_MS) {
            if (!g_paused && !g_results) gameTick();
            acc -= TICK_MS;
        }

        int W, H;
        SDL_GetRendererOutputSize(g_ren, &W, &H);
        g_viewW = W; g_viewH = H;
        paint(W, H);
        SDL_RenderPresent(g_ren);
        SDL_Delay(1);
    }

    SDL_DestroyRenderer(g_ren);
    SDL_DestroyWindow(g_win);
    SDL_Quit();
    return 0;
}
