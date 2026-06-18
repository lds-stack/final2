

#ifndef GAME_H
#define GAME_H

#include <graphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#define WIN_W 1200          // 窗口宽度
#define WIN_H 700           // 窗口高度
#define MAX_PLATFORMS 100   // 最大平台数
#define MAX_BULLETS 30      // 最大子弹数
#define MAX_TRAPS 8         // 最大陷阱数
#define PI 3.1415926535     // 圆周率
#define CHAR_COUNT 6        // 可选角色数量
#define ANIM_FRAMES 8       // 动画帧数
#define ANIM_SPEED 6        // 动画播放速度
#define SPRITE_DISP_W 96    // 精灵显示宽度
#define SPRITE_DISP_H 144   // 精灵显示高度
#define SPRITE_FRAMES 8     // 精灵帧数

#define MAX_ENEMIES 20       // 最大敌人数
#define MAX_POTIONS 30       // 最大药水数
#define FLOOR_HEIGHT 90      // 每层高度
#define FLOORS_TOTAL 99      // 总层数
#define MAP_HEIGHT (FLOOR_HEIGHT * FLOORS_TOTAL) // 总地图高度

typedef struct {
    double x, y;        // 坐标
    int hp, maxHp;      // 血量
    int active;         // 是否激活
    int shootCD;        // 射击冷却
    int animFrame;      // 动画帧
    int type;           // 0=地面 1=飞行
    double vy;          // 垂直速度
    int jumpTimer;      // 跳跃计时器
} Enemy;

typedef struct {
    double x, y;    // 药水坐标
    int active;     // 是否激活
} Potion;

#define PHYS_GRAVITY 0.55          // 重力加速度
#define PHYS_TERMINAL_VEL 16.0     // 最大下落速度
#define PHYS_GROUND_FRICTION 0.88  // 地面摩擦力
#define PHYS_AIR_DRAG 0.97         // 空气阻力
#define PHYS_KNOCKBACK_DECAY 0.90  // 击退衰减
#define PHYS_WALL_RESTITUTION 0.25 // 墙壁反弹系数
#define PHYS_INPUT_ACCEL 0.65      // 输入加速度
#define PHYS_MIN_DIST 45           // 最小判定距离

typedef struct { int x, y, w, h; int dir, minX, maxX, speed; int trapStep, trapTimer; } Platform; // 平台: 位置/大小/移动方向范围速度/陷阱状态

typedef struct { double x, y; double vx, vy; int owner; int active; int bounce; int bounced; int hitCount; } Bullet; // 子弹: 位置/速度/所属玩家/反弹/命中计数

typedef struct { int x, y, w, h, type, active, respawnTimer; } Trap; // 陷阱: 位置/大小/类型(0攻-1速-2毒)/重生计时

typedef struct {
    double x, y;
    double vx, vy;
    int hp, maxHp, jumpCount, facing;
    int attackCD, meleeCD, iframes, dashCD, skillCD, defendCD, defending, defendTimer;
    int onPlatform;
    double knockback;
    double mass;
    int jumpPower, moveSpeed, tripleShot, lifesteal;
    int atkDebuff, spdDebuff;
    int showSkill, showAoe;
    int charId;
    int jumpHeld;
    int animFrame;
    int animTimer;
    int attackTimer;
    int attackFrame;
} Fighter;

typedef struct {
    double x, y;
    int active, animFrame, respawn;
} PowerBall; // 能量球: 位置/激活/动画帧/重生计时

typedef struct {
    const char* name;
    COLORREF color;
    int hp, speed, jump;
    int meleeDmg, rangedDmg;
    int dashDmg, dashRange;
    int skillDmg, skillRange;
    double mass;
    const char* desc[4];
    void (*drawChar)(int cx, int cy, int dir, int anim);
    void (*drawSkillFX)(int cx, int cy, int dir);
} CharDef;

extern int g_width, g_height;
extern Fighter g_f[2];
extern Platform g_platforms[MAX_PLATFORMS];
extern Bullet g_bullets[MAX_BULLETS];
extern PowerBall g_powerBall;
extern IMAGE g_bg, g_bg_dangai, g_bg_snow;
extern IMAGE g_sasukeAtkSpr[SPRITE_FRAMES];
extern IMAGE g_sasukeAtkSprF[SPRITE_FRAMES];
extern int g_score[2], g_wins[2];
extern int g_gameOver, g_matchOver, g_selectTalent, g_selectMap;
extern int g_roundTimer, g_currentRound;
extern int g_zoomFrame, g_winner;
extern int g_charChoice[2], g_mapChoice, g_isPvC, g_selectMode;
extern int g_hoverChar[2];
extern int g_charRects[6][4];
extern int g_mapRects[3][4];
extern Trap g_traps[MAX_TRAPS];
extern char g_msg[100];
extern int g_paused;
extern int g_pauseSelect;
extern int g_survivalMode;
extern double g_camX, g_camY;
extern int g_currentFloor, g_gameWon;
extern Enemy g_enemies[MAX_ENEMIES];
extern Potion g_potions[MAX_POTIONS];
extern int g_killScore;
extern int g_groundKills, g_flyingKills;
extern int g_topScores[3];
extern int g_survivalWave;
extern int g_lastPlatformY;
extern const CharDef CHAR_LIST[];

extern int g_menuTimer;
extern int g_stars[50][4];

extern IMAGE g_narutoSpr[SPRITE_FRAMES];
extern IMAGE g_narutoSprF[SPRITE_FRAMES];
extern IMAGE g_sasukeSpr[SPRITE_FRAMES];
extern IMAGE g_sasukeSprF[SPRITE_FRAMES];
extern IMAGE g_sakuraSpr[SPRITE_FRAMES];
extern IMAGE g_sakuraSprF[SPRITE_FRAMES];
extern IMAGE g_sakuraAtkSpr[SPRITE_FRAMES];
extern IMAGE g_sakuraAtkSprF[SPRITE_FRAMES];
extern IMAGE g_narutoAtkSpr[SPRITE_FRAMES];
extern IMAGE g_narutoAtkSprF[SPRITE_FRAMES];

void LoadSprites(void);

static inline void FillRect(int x1, int y1, int x2, int y2) { solidrectangle(x1, y1, x2, y2); }
static inline void DrawCircle(int cx, int cy, int r) { solidcircle(cx, cy, r); }

void PlayHit(void);
void PlayClick(void);

void InitPlatforms(int map);
void InitTraps(int map);
void InitFighter(Fighter* f, int id, int side);
void InitGame(void);

void UpdateFighter(int idx, int enemyIdx);
void PushFighters(void);
void UpdatePlatforms(void);

void UpdateBullets(void);
void UpdatePowerBall(void);
void DoMelee(int idx, int enemyIdx);
void DoDash(int idx, int enemyIdx);
void DoSkill(int idx, int enemyIdx);
void HandleInput(int idx, int enemyIdx);
void UpdateTraps(void);
void CheckPassiveRegen(void);

void DrawMapSelect(void);
void DrawModeSelect(void);
void DrawTalentScreen(void);
void DrawGame(void);
void DrawGameOver(void);

void DrawNaruto(int cx, int cy, int dir, int anim);
void DrawSasuke(int cx, int cy, int dir, int anim);
void DrawSakura(int cx, int cy, int dir, int anim);
void DrawSkillRasengan(int cx, int cy, int dir);
void DrawSkillChidori(int cx, int cy, int dir);
void DrawSkillCherry(int cx, int cy, int dir);
void SpawnBullet(int owner, int isMelee, int vyOff);
void AIControl(void);
void InitSurvival(void);
void InitSurvivalPlatforms(void);
void LoadHighScores(void);
void SaveHighScores(void);
int CalculateSurvivalScore(void);
void UpdateEnemies(void);
void UpdatePotions(void);
void HandleInputSurvival(int idx);
void UpdateSurvivalBullets(void);
void DrawSurvivalGame(void);
void DrawSurvivalGameOver(void);
void UpdateTrapPlatforms(void);

#endif
