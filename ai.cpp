#include "game.h"
#include <math.h>
#include <stdlib.h>

// AI控制逻辑：控制P2(电脑)的行为
void AIControl() {
    Fighter* me = &g_f[1];      // AI控制的角色
    Fighter* enemy = &g_f[0];   // 玩家角色

    double dx = enemy->x - me->x;   // 计算与敌人的X距离
    double dy = enemy->y - me->y;   // 计算与敌人的Y距离
    double dist = sqrt(dx*dx + dy*dy);  // 与敌人的直线距离

    if (dx > 0) me->facing = 1;     // 面朝敌人
    else me->facing = -1;

    double targetVx = 0;    // 目标水平速度
    int wantJump = 0;       // 是否想跳跃

    double pbDx = g_powerBall.x - me->x;    // 与能量球的X距离
    double pbDy = g_powerBall.y - me->y;    // 与能量球的Y距离
    double pbDist = sqrt(pbDx*pbDx + pbDy*pbDy);    // 与能量球的直线距离
    int chaseBall = (g_powerBall.active && pbDist < 350 && pbDist > 20);    // 是否追逐能量球

    if (chaseBall) {    // 追逐能量球
        if (pbDx > 0) targetVx = me->moveSpeed;
        else targetVx = -me->moveSpeed;
        if (pbDy < -30 && me->jumpCount < 2) wantJump = 1;  // 能量球在上方时跳跃
    } else if (dist < 70) {     // 近身战斗
        if (me->skillCD == 0 && dist < CHAR_LIST[me->charId].skillRange) {
            DoSkill(1, 0);  // 释放技能
        } else if (me->meleeCD == 0) {
            DoMelee(1, 0);  // 近战攻击
        } else if (me->dashCD == 0 && (enemy->attackTimer > 0 || me->hp < me->maxHp / 3)) {
            DoDash(1, 0);   // 冲刺躲避或反击
        } else if (me->defendCD <= 0 && !me->defending) {
            me->defending = 1;      // 防御
            me->defendTimer = 120;
        }
        int retreat = (enemy->facing == me->facing) ? -1 : 1;
        targetVx = retreat * me->moveSpeed * 0.5;   // 后撤
    } else if (dist < 300) {    // 中距离战斗
        if (me->attackCD == 0) {
            if (me->tripleShot) { SpawnBullet(1,0,0); SpawnBullet(1,0,-8); SpawnBullet(1,0,8); }  // 三发散射
            else SpawnBullet(1,0,0);    // 单发射击
        }
        if (me->skillCD == 0 && dist < CHAR_LIST[me->charId].skillRange) {
            DoSkill(1, 0);
        } else if (me->dashCD == 0 && dist > 120 && (rand() % 120) == 0) {
            DoDash(1, 0);   // 概率冲刺接近
        }
        if (dx > 0) targetVx = me->moveSpeed;
        else targetVx = -me->moveSpeed;
    } else {    // 远距离接近
        if (dx > 0) targetVx = me->moveSpeed;
        else targetVx = -me->moveSpeed;
        if (me->onPlatform && enemy->y < me->y - 60 && me->jumpCount < 2) wantJump = 1;    // 敌人在上方时跳跃
        if (me->attackCD == 0 && dist < 500) {
            if (me->tripleShot) { SpawnBullet(1,0,0); SpawnBullet(1,0,-8); SpawnBullet(1,0,8); }
            else SpawnBullet(1,0,0);
        }
    }

    me->vx += (targetVx - me->vx) * PHYS_INPUT_ACCEL;  // 平滑移动
    if (wantJump) {
        me->vy = -me->jumpPower;    // 执行跳跃
        me->jumpCount++;
        me->jumpHeld = 8;
    }

    if (me->defending) {    // 防御状态更新
        me->showSkill = 5;
        me->defendTimer--;
        if (me->defendTimer <= 0) { me->defending = 0; me->defendCD = 120; }
    }
    if (me->defendCD > 0) me->defendCD--;
    if (me->showSkill > 0 && me->showSkill < 600) me->showSkill--;
    if (me->dashCD > 0) me->dashCD--;
}
