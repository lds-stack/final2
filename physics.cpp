#include "game.h"
#include <math.h>

static int OnPlatform(Fighter* f) { // 检测角色是否站在平台上
    int hw = SPRITE_DISP_W / 2 - 8;
    for (int i=0;i<MAX_PLATFORMS;i++) {
        Platform* p = &g_platforms[i];
        if (p->w>0 && p->trapStep<3 && f->x+hw>p->x && f->x-hw<p->x+p->w &&
            f->y>=p->y && f->y<=p->y+10 && f->vy >= 0) { // 碰撞检测通过 - 角色落在平台上
            f->y = p->y;
            f->vy = 0;
            f->jumpCount = 0;
            f->onPlatform = 1;
            if (p->speed>0) f->x += p->dir * p->speed; // 移动平台处理
            if (p->trapStep>0) {
                p->trapStep++;
                if (p->trapStep>=3) p->trapTimer=90; // 陷阱平台触发
            }
            return 1;
        }
    }
    return 0;
}

void UpdateFighter(int idx, int enemyIdx) { // 更新角色物理状态
    Fighter* f = &g_f[idx];
    Fighter* e = &g_f[enemyIdx];
    if (f->iframes>0) f->iframes--;
    if (f->attackCD>0) f->attackCD--;
    if (f->meleeCD>0) f->meleeCD--;
    if (f->skillCD>0) f->skillCD--;
    if (f->showAoe>0) f->showAoe--; // 冷却更新

    if (f->jumpHeld > 0 && f->vy < 0) {
        f->vy *= 0.96;
        f->jumpHeld--;
    } // 跳跃按住处理

    f->vy += PHYS_GRAVITY;
    if (f->vy > PHYS_TERMINAL_VEL) f->vy = PHYS_TERMINAL_VEL; // 重力处理

    if (f->onPlatform) {
        f->knockback *= PHYS_KNOCKBACK_DECAY;
    } else {
        f->knockback *= PHYS_AIR_DRAG;
    }
    if (fabs(f->knockback) < 0.3) f->knockback = 0; // 击退衰减

    f->x += f->vx + f->knockback;
    f->y += f->vy; // 位置更新

    if (f->x < 20) { f->x = 20; f->vx = 0; f->knockback = -f->knockback * PHYS_WALL_RESTITUTION; }
    if (f->x > WIN_W-20) { f->x = WIN_W-20; f->vx = 0; f->knockback = -f->knockback * PHYS_WALL_RESTITUTION; } // 墙壁碰撞处理

    f->onPlatform = 0;
    OnPlatform(f);

    if (!g_survivalMode && f->y > 680) {
        f->y = 680;
        f->vy = 0;
        f->knockback *= PHYS_GROUND_FRICTION;
        f->jumpCount = 0;
        f->onPlatform = 1;
    }
}

void PushFighters() { // 角色互推 - 待实现
}

void UpdatePlatforms() { // 更新移动平台位置
    for (int i=1;i<MAX_PLATFORMS;i++) {
        Platform* p = &g_platforms[i];
        if (p->speed>0) {
            p->x += p->dir * p->speed;
            if (p->x<=p->minX || p->x+p->w>=p->maxX) p->dir*=-1; // 边界检测
        }
    }
}
