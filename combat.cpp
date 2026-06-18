#include "game.h"
#include <math.h>

void SpawnBullet(int owner, int isMelee, int vyOff) {
    // 生成子弹/飞行道具
    Fighter* f = &g_f[owner];
    f->attackTimer = 20;
    f->animFrame = 0;
    // 寻找空闲子弹槽
    for (int i=0;i<MAX_BULLETS;i++) {
        if (!g_bullets[i].active) {
            // 设置子弹属性：位置、速度、所属、反弹次数
            g_bullets[i].x = f->x + f->facing * 30;
            g_bullets[i].y = f->y + vyOff;
            g_bullets[i].vx = f->facing * (isMelee ? 8 : 12);
            g_bullets[i].vy = vyOff * 0.5;
            g_bullets[i].owner = owner;
            g_bullets[i].active = 1;
            g_bullets[i].bounce = 1;
            g_bullets[i].bounced = 0;
            g_bullets[i].hitCount = 0;
            if (isMelee) f->meleeCD = 25;
            else f->attackCD = 40;  // 设置攻击冷却
            break;
        }
    }
}

static int TryParry(Fighter* defender, Fighter* attacker) {
    // 格挡判定：完美格挡触发反击
    if (defender->defending && defender->defendTimer > 114) {
        // 完美格挡反击：击退攻击者并造成25点伤害
        defender->x = attacker->x + attacker->facing * 80;
        defender->facing = -attacker->facing;
        attacker->hp -= 25;
        attacker->knockback = defender->facing * (25.0 / attacker->mass);
        attacker->iframes = 20;
        defender->defending = 0;
        PlayHit();
        return 1;
    }
    return 0;
}

void UpdateBullets() {
    // 更新所有子弹逻辑：移动、碰撞、反弹
    for (int i=0;i<MAX_BULLETS;i++) {
        if (!g_bullets[i].active) continue;
        Fighter* s = &g_f[g_bullets[i].owner];
        Fighter* t = &g_f[1 - g_bullets[i].owner];
        g_bullets[i].x += g_bullets[i].vx;
        if (g_bullets[i].x<0||g_bullets[i].x>g_width) {
            // 佐助(1号)子弹可反弹，其他角色子弹出界消失
            if (g_f[g_bullets[i].owner].charId==1&&g_bullets[i].bounce>0) {
                g_bullets[i].vx = -g_bullets[i].vx;
                g_bullets[i].x = g_bullets[i].x<0 ? 0 : g_width;
                g_bullets[i].bounce--;
                g_bullets[i].bounced = 1;
            } else { g_bullets[i].active=0; continue; }
        }
        // 计算伤害和碰撞半径（佐助/须佐能乎子弹范围更大）
        int dmg = CHAR_LIST[s->charId].rangedDmg * (s->atkDebuff>0 ? 80 : 100) / 100;
        int radius = 40;
        if (s->charId==1||s->charId==4) radius=65;
        double dx=g_bullets[i].x-t->x, dy=g_bullets[i].y-t->y;
        if (sqrt(dx*dx+dy*dy)<radius && t->iframes<=0) {
            if (TryParry(t,s)) { g_bullets[i].active=0; continue; }
            // 计算最终伤害（防御时减半）并应用
            int d = t->defending ? dmg/2 : dmg;
            t->hp -= d; PlayHit();
            if (s->lifesteal && s->hp<s->maxHp) { s->hp+=2; if(s->hp>s->maxHp)s->hp=s->maxHp; }
            t->knockback = (g_bullets[i].vx>0 ? 5.0 : -5.0) / t->mass;
            t->iframes = 20;
            g_bullets[i].hitCount++;
            if (g_bullets[i].hitCount>=3) { g_bullets[i].active=0; continue; }
        }
        // 子弹与子弹对撞消除
        for (int j=0;j<MAX_BULLETS;j++) {
            if (i!=j && g_bullets[j].active && g_bullets[i].owner!=g_bullets[j].owner) {
                double bdx=g_bullets[i].x-g_bullets[j].x, bdy=g_bullets[i].y-g_bullets[j].y;
                if (sqrt(bdx*bdx+bdy*bdy)<15) { g_bullets[i].active=0; g_bullets[j].active=0; }
            }
        }
    }
}

void UpdatePowerBall() {
    // 更新能量球：重生、拾取、增益效果
    if (g_powerBall.respawn>0) {
        g_powerBall.respawn--;
        if (g_powerBall.respawn<=0) {
            g_powerBall.active=1;
            g_powerBall.x=200+rand()%(g_width-400);
            g_powerBall.y=200+rand()%300;
        }
    }
    if (g_powerBall.active) {
        g_powerBall.animFrame++;
        // 检测玩家拾取能量球
        for (int p=0;p<2;p++) {
            double dx=g_powerBall.x-g_f[p].x, dy=g_powerBall.y-g_f[p].y;
            if (sqrt(dx*dx+dy*dy)<40) {
                // 拾取能量球：提升跳跃、速度、三连射，持续600帧
                g_powerBall.active=0;
                g_powerBall.respawn=1800;
                g_f[p].jumpPower=20;
                g_f[p].moveSpeed=12;
                g_f[p].tripleShot=1;
                g_f[p].showSkill=600;
            }
        }
    }
    // 能量球增益倒计时，结束后恢复原有属性
    for (int p=0;p<2;p++) {
        if (g_f[p].showSkill>0&&g_f[p].showSkill<600) {
            g_f[p].showSkill--;
            if (g_f[p].showSkill<=0) {
                g_f[p].showSkill=0;
                g_f[p].jumpPower = CHAR_LIST[g_f[p].charId].jump;
                g_f[p].moveSpeed = CHAR_LIST[g_f[p].charId].speed;
                g_f[p].tripleShot=0;
            }
        }
    }
}

void DoMelee(int idx, int enemyIdx) {
    // 近战攻击
    Fighter* f = &g_f[idx];
    Fighter* e = &g_f[enemyIdx];
    const CharDef* cd = &CHAR_LIST[f->charId];
    f->meleeCD = 40;
    f->attackTimer = 24;
    f->animFrame = 0;
    // 近战反弹敌人飞行道具
    for (int i=0;i<MAX_BULLETS;i++) {
        if (g_bullets[i].active && g_bullets[i].owner==enemyIdx) {
            double dx=g_bullets[i].x-f->x, dy=g_bullets[i].y-f->y;
            if (sqrt(dx*dx+dy*dy)<70) { g_bullets[i].vx=-g_bullets[i].vx; g_bullets[i].owner=idx; }
        }
    }
    double dx=f->x-e->x, dy=f->y-e->y;
    int range=cd->meleeDmg>8 ? 70 : 60;
    int dmg=cd->meleeDmg * (f->atkDebuff>0 ? 80 : 100) / 100;
    int facingOK=(f->facing>0&&e->x>f->x)||(f->facing<0&&e->x<f->x);
    // 判定命中：距离、朝向、无敌帧检查，计算伤害
    if (sqrt(dx*dx+dy*dy)<range && facingOK && e->iframes<=0) {
        if (TryParry(e,f)) { f->showSkill = 15; return; }
        int d = e->defending ? dmg/2 : dmg;
        e->hp -= d; PlayHit();
        if (f->lifesteal&&f->hp<f->maxHp) { f->hp+=2; if(f->hp>f->maxHp)f->hp=f->maxHp; }
        e->knockback = f->facing * (15.0 / e->mass);
        e->iframes = 20;
    }
    f->showSkill = 15;
}

void DoDash(int idx, int enemyIdx) {
    // 冲刺攻击
    Fighter* f = &g_f[idx];
    Fighter* e = &g_f[enemyIdx];
    f->x += f->facing*100;
    if (f->x<20) f->x=20;
    if (f->x>g_width-20) f->x=g_width-20;
    f->dashCD = 40;
    f->iframes = 10;  // 冲刺过程中拥有无敌帧
    f->attackTimer = 16;
    f->animFrame = 0;
    if (f->showSkill>0) {
        double dx=f->x-e->x, dy=f->y-e->y;
        if (sqrt(dx*dx+dy*dy)<60&&e->iframes<=0) {
            if (TryParry(e,f)) return;
            int dmg = 15 * (f->atkDebuff>0 ? 80 : 100) / 100;
            e->hp-=dmg;
            e->knockback = f->facing * (20.0 / e->mass);
            e->iframes=20;
        }
    }
}

void DoSkill(int idx, int enemyIdx) {
    // 释放技能
    Fighter* f = &g_f[idx];
    Fighter* e = &g_f[enemyIdx];
    const CharDef* cd = &CHAR_LIST[f->charId];
    f->skillCD = 300;
    f->showSkill = 30;
    f->attackTimer = 30;
    f->animFrame = 0;
    int dmg = cd->skillDmg * (f->atkDebuff>0 ? 80 : 100) / 100;
    int rng = cd->skillRange;
    f->x += f->facing*120;
    if (f->x<20) f->x=20;
    if (f->x>g_width-20) f->x=g_width-20;
    double dx=f->x-e->x, dy=f->y-e->y;
    if (sqrt(dx*dx+dy*dy)<rng && e->iframes<=0) {
        if (TryParry(e,f)) return;
        int d = e->defending ? dmg/2 : dmg;
        e->hp -= d; PlayHit();
        e->knockback = f->facing * (25.0 / e->mass);
        e->iframes = 30;
        // 小樱(5号)技能：回复1/3缺失生命
        if (f->charId==5) {
            int heal = (f->maxHp-f->hp)/3;
            if (heal>0) { f->hp+=heal; if(f->hp>f->maxHp) f->hp=f->maxHp; }
        }
        // 仙人(3号)技能：击飞敌人
        if (f->charId==3) e->vy = -8;
        // 须佐能乎(4号)技能：无视无敌帧
        if (f->charId==4) e->iframes = 0;
    }
}

void HandleInput(int idx, int enemyIdx) {
    // 处理玩家输入：移动、跳跃、防御、攻击、技能、冲刺
    Fighter* f = &g_f[idx];
    int kLeft, kRight, kUp, kDown, kJ, kK, kL, kU;
    // 玩家0使用键盘(ASWD+JKLU)，玩家1使用方向键+小键盘
    if (idx==0) {
        kLeft='A'; kRight='D'; kUp='W'; kDown='S'; kJ='J'; kK='K'; kL='L'; kU='U';
    } else {
        kLeft=VK_LEFT; kRight=VK_RIGHT; kUp=VK_UP; kDown=VK_DOWN;
        kJ=VK_NUMPAD1; kK=VK_NUMPAD2; kL=VK_NUMPAD3; kU=VK_NUMPAD4;
    }
    // 水平移动：根据按键设置目标速度（受减速debuff影响）
    double targetVx = 0;
    if (GetAsyncKeyState(kLeft)<0)  { targetVx = -f->moveSpeed*(f->spdDebuff>0?80:100)/100; f->facing=-1; }
    if (GetAsyncKeyState(kRight)<0) { targetVx = f->moveSpeed*(f->spdDebuff>0?80:100)/100; f->facing=1; }
    f->vx += (targetVx - f->vx) * PHYS_INPUT_ACCEL;
    // 跳跃（二段跳）
    if (GetAsyncKeyState(kUp)<0 && f->jumpCount<2) { f->vy=-f->jumpPower; f->jumpCount++; f->jumpHeld=8; }
    // 防御：按S/↓进入防御姿态
    if (GetAsyncKeyState(kDown)<0) {
        if (GetAsyncKeyState(kL)<0 && f->onPlatform) { f->y+=30; f->onPlatform=0; }
        else if (f->defendCD<=0&&!f->defending) { f->defending=1; f->defendTimer=120; }
    }
    if (f->defending) {
        f->showSkill=5;
        f->defendTimer--;
        if (f->defendTimer<=0) { f->defending=0; f->defendCD=120; }  // 防御超时自动解除
    }
    if (f->defendCD>0) f->defendCD--;
    // 近战攻击(J)
    if (GetAsyncKeyState(kJ)<0 && f->meleeCD==0) DoMelee(idx, enemyIdx);
    if (f->showSkill>0&&f->showSkill<600) f->showSkill--;
    // 冲刺(L)
    if (GetAsyncKeyState(kL)<0 && f->dashCD==0) DoDash(idx, enemyIdx);
    if (f->dashCD>0) f->dashCD--;
    // 射击(K)：有三连射buff则一次射三发
    if (GetAsyncKeyState(kK)<0 && f->attackCD==0) {
        if (f->tripleShot) { SpawnBullet(idx,0,0); SpawnBullet(idx,0,-8); SpawnBullet(idx,0,8); }
        else SpawnBullet(idx,0,0);
    }
    // 技能(U)
    if (GetAsyncKeyState(kU)<0 && f->skillCD==0) DoSkill(idx, enemyIdx);
}

void UpdateTraps() {
    // 更新陷阱效果：攻击削弱、减速、伤害
    for (int p=0;p<2;p++) {
        if (g_f[p].atkDebuff>0) g_f[p].atkDebuff--;
        if (g_f[p].spdDebuff>0) g_f[p].spdDebuff--;
        int fx=(int)g_f[p].x, fy=(int)g_f[p].y;
        for (int t=0;t<MAX_TRAPS;t++) {
            if (!g_traps[t].active) continue;
            int tx=g_traps[t].x, ty=g_traps[t].y;
            if (fx>tx-40 && fx<tx+40 && fy>ty-40 && fy<ty+40) {
                // 应用减益效果：0=攻击减半10秒，1=减速15秒，2=直接伤害+重生计时
                if (g_traps[t].type==0) { g_f[p].atkDebuff=600; g_traps[t].active=0; }
                else if (g_traps[t].type==1) { g_f[p].spdDebuff=900; g_traps[t].active=0; }
                else if (g_traps[t].type==2) { g_f[p].hp-=10; g_traps[t].active=0; g_traps[t].respawnTimer=300; }
                PlayHit();
            }
        }
    }
    // 陷阱重生倒计时
    for (int t=0;t<MAX_TRAPS;t++) {
        if (g_traps[t].respawnTimer>0) { g_traps[t].respawnTimer--; if(g_traps[t].respawnTimer==0) g_traps[t].active=1; }
    }
}

void CheckPassiveRegen() {
    // 被动回血：每10秒(600帧)触发一次
    if (g_roundTimer%600==0&&g_roundTimer>0) {
        for (int p=0;p<2;p++) {
            // 鸣人(0号)/仙人(3号)：每10秒回复5点生命
            if ((g_f[p].charId==0||g_f[p].charId==3)&&g_f[p].hp<g_f[p].maxHp) {
                g_f[p].hp+=5; if(g_f[p].hp>g_f[p].maxHp) g_f[p].hp=g_f[p].maxHp;
            }
            // 百豪(5号)：每10秒回复3点生命
            if (g_f[p].charId==5&&g_f[p].hp<g_f[p].maxHp) {
                g_f[p].hp+=3; if(g_f[p].hp>g_f[p].maxHp) g_f[p].hp=g_f[p].maxHp;
            }
        }
    }
}

void UpdateEnemies() {
    // 更新敌人：生成、移动、射击、碰撞、死亡
    static int spawnTimer = 0;
    spawnTimer--;
    if (spawnTimer <= 0) {
        int activeCount = 0;
        for (int a = 0; a < MAX_ENEMIES; a++) if (g_enemies[a].active) activeCount++;
        int maxActive = 3 + g_currentFloor / 20;
        if (maxActive > 8) maxActive = 8;
        int rate = 200 - g_currentFloor * 2;
        if (rate < 40) rate = 40;
        spawnTimer = rate;
        if (activeCount < maxActive) {
            for (int i = 0; i < MAX_ENEMIES; i++) {
                if (!g_enemies[i].active) {
                    int flyCount = 0; for (int f=0;f<MAX_ENEMIES;f++) if (g_enemies[f].active && g_enemies[f].type==1) flyCount++;
                    int type = (flyCount>=2) ? 0 : ((rand() % 100 < 30) ? 1 : 0);
                    int pf;
                    if (type == 0) {
                        pf = g_currentFloor - 1 - rand() % 2;
                        if (pf < 1) pf = 1;
                    } else {
                        pf = g_currentFloor + 1 + rand() % 3;
                        if (pf >= FLOORS_TOTAL) pf = FLOORS_TOTAL - 1;
                    }
                    int py = MAP_HEIGHT - (pf + 1) * FLOOR_HEIGHT;
                    g_enemies[i].active = 1;
                    g_enemies[i].type = type;
                    int hp = 15 + g_currentFloor * 2;
                    if (hp > 200) hp = 200;
                    if (type == 1) hp = hp / 2;
                    g_enemies[i].hp = hp;
                    g_enemies[i].maxHp = hp;
                    int px = g_platforms[pf].x + 30 + rand() % (g_platforms[pf].w - 60);
                    if (px < 20) px = 20;
                    g_enemies[i].x = px;
                    g_enemies[i].y = py - 30;
                    g_enemies[i].shootCD = 60 + rand() % 120;
                    g_enemies[i].animFrame = 0;
                    g_enemies[i].vy = 0;
                    g_enemies[i].jumpTimer = (type==0 && rand()%2==0) ? (60 + rand() % 180) : -1;
                    break;
                }
            }
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++) {
        if (!g_enemies[i].active) continue;
        double dx = g_f[0].x - g_enemies[i].x;
        double dy = g_f[0].y - g_enemies[i].y;
        double dist = sqrt(dx * dx + dy * dy);
        if (g_enemies[i].type == 0) {
            double spd = 1.2 + g_currentFloor * 0.04;
            if (spd > 3.0) spd = 3.0;
            if (dx > 0) g_enemies[i].x += spd;
            else g_enemies[i].x -= spd;
            int targetFloor = (MAP_HEIGHT - (int)g_f[0].y) / FLOOR_HEIGHT;
            int enemyFloor = (MAP_HEIGHT - (int)g_enemies[i].y) / FLOOR_HEIGHT;
            if (enemyFloor > targetFloor) {
                if (g_enemies[i].vy < 0) {
                    g_enemies[i].vy += 0.5;
                    g_enemies[i].y += g_enemies[i].vy;
                }
                g_enemies[i].y -= spd;
                if (g_enemies[i].vy >= 0) {
                    g_enemies[i].vy = 0;
                    if (g_enemies[i].jumpTimer > 0) {
                        g_enemies[i].jumpTimer--;
                    } else if (g_enemies[i].jumpTimer == 0 && rand() % 90 == 0) {
                        g_enemies[i].vy = -10 - (rand() % 3);
                        g_enemies[i].jumpTimer = 30 + rand() % 60;
                    }
                }
            } else {
                g_enemies[i].vy = 0;
            }
        } else {
            double spd = 1.0 + g_currentFloor * 0.04;
            if (spd > 3.5) spd = 3.5;
            if (dx > 50) g_enemies[i].x += spd;
            else if (dx < -50) g_enemies[i].x -= spd;
            double hoverY = g_f[0].y - 100 - (rand() % 60);
            double dyToHover = hoverY - g_enemies[i].y;
            g_enemies[i].y += (dyToHover > 0 ? 1 : -1) * spd * 0.5;
            if (g_enemies[i].y > g_f[0].y - 30) g_enemies[i].y -= spd;
        }
        g_enemies[i].shootCD--;
        if (g_enemies[i].shootCD <= 0 && dist < 500) {
            g_enemies[i].shootCD = (g_enemies[i].type == 0) ? 90 + rand() % 120 : 50 + rand() % 80;
            for (int b = 0; b < MAX_BULLETS; b++) {
                if (!g_bullets[b].active) {
                    g_bullets[b].x = g_enemies[i].x;
                    g_bullets[b].y = g_enemies[i].y + 15;
                    double bdx = g_f[0].x - g_enemies[i].x;
                    double bdy = g_f[0].y - g_enemies[i].y;
                    double bd = sqrt(bdx * bdx + bdy * bdy);
                    if (bd > 0) {
                        double bspd = (g_enemies[i].type == 0) ? 4.0 : 5.5;
                        g_bullets[b].vx = (bdx / bd) * bspd;
                        g_bullets[b].vy = (bdy / bd) * bspd;
                    } else {
                        g_bullets[b].vx = 0; g_bullets[b].vy = 3;
                    }
                    g_bullets[b].owner = 1;
                    g_bullets[b].active = 1;
                    g_bullets[b].bounce = 0;
                    g_bullets[b].bounced = 0;
                    g_bullets[b].hitCount = 0;
                    break;
                }
            }
        }
        g_enemies[i].animFrame++;
        if (dist < 40 && g_f[0].iframes <= 0) {
            int dmg = (g_enemies[i].type == 0) ? (3 + g_currentFloor / 5) : (2 + g_currentFloor / 8);
            if (dmg > 15) dmg = 15;
            g_f[0].hp -= dmg;
            g_f[0].iframes = 20;
            double kbDir = (g_enemies[i].x < g_f[0].x) ? 1.0 : -1.0;
            g_f[0].knockback = kbDir * (8.0 / g_f[0].mass);
            PlayHit();
        }
        if (g_enemies[i].hp <= 0) {
            g_enemies[i].active = 0;
            if (g_enemies[i].type == 0) g_groundKills++;
            else g_flyingKills++;
        }
    }
}

void UpdatePotions() {
    for (int i = 0; i < MAX_POTIONS; i++) {
        if (!g_potions[i].active) continue;
        double dx = g_f[0].x - g_potions[i].x;
        double dy = g_f[0].y - g_potions[i].y;
        if (sqrt(dx * dx + dy * dy) < 40) {
            g_f[0].hp += 20;
            if (g_f[0].hp > g_f[0].maxHp) g_f[0].hp = g_f[0].maxHp;
            g_potions[i].active = 0;
        }
    }
}

void HandleInputSurvival(int idx) {
    Fighter* f=&g_f[idx];
    double targetVx=0;
    if (GetAsyncKeyState('A')<0) { targetVx=-f->moveSpeed*(f->spdDebuff>0?80:100)/100; f->facing=-1; }
    if (GetAsyncKeyState('D')<0) { targetVx=f->moveSpeed*(f->spdDebuff>0?80:100)/100; f->facing=1; }
    f->vx+=(targetVx-f->vx)*PHYS_INPUT_ACCEL;
    if (GetAsyncKeyState('W')<0 && f->jumpCount<2) { f->vy=-f->jumpPower; f->jumpCount++; f->jumpHeld=8; }
    if (GetAsyncKeyState('S')<0) {
        if (GetAsyncKeyState('L')<0 && f->onPlatform) { f->y+=30; f->onPlatform=0; }
        else if (f->defendCD<=0&&!f->defending) { f->defending=1; f->defendTimer=120; }
    }
    if (f->defending) { f->showSkill=5; f->defendTimer--; if (f->defendTimer<=0) { f->defending=0; f->defendCD=120; } }
    if (f->defendCD>0) f->defendCD--;
    if (f->meleeCD>0) f->meleeCD--;
    if (f->dashCD>0) f->dashCD--;
    if (f->attackCD>0) f->attackCD--;
    if (f->skillCD>0) f->skillCD--;
    if (f->showSkill>0&&f->showSkill<600) f->showSkill--;
    
    if (GetAsyncKeyState('J')<0 && f->meleeCD==0) {
        f->meleeCD=40; f->attackTimer=24; f->animFrame=0;
        for (int i=0;i<MAX_ENEMIES;i++) {
            if (!g_enemies[i].active) continue;
            double dx=f->x-g_enemies[i].x, dy=f->y-g_enemies[i].y;
            if (sqrt(dx*dx+dy*dy)<70) {
                int dmg=10*(f->atkDebuff>0?80:100)/100;
                g_enemies[i].hp-=dmg; PlayHit();
                if (g_enemies[i].hp<=0) {
                    g_enemies[i].active=0;
                    if (g_enemies[i].type==0) g_groundKills++; else g_flyingKills++;
                }
            }
        }
        f->showSkill=15;
    }
    if (GetAsyncKeyState('L')<0 && f->dashCD==0) {
        f->x+=f->facing*100;
        if (f->x<20) f->x=20;
        f->dashCD=40; f->iframes=10; f->attackTimer=16; f->animFrame=0;
    }
    if (GetAsyncKeyState('K')<0 && f->attackCD==0) {
        if (f->tripleShot) {
            for (int t=-1;t<=1;t++) {
                for (int b=0;b<MAX_BULLETS;b++) {
                    if (!g_bullets[b].active) {
                        g_bullets[b].x=f->x+f->facing*30;
                    g_bullets[b].y=f->y-30;
                        g_bullets[b].vx=f->facing*12;
                        g_bullets[b].vy=(double)t*4;
                        g_bullets[b].owner=0;
                        g_bullets[b].active=1;
                        g_bullets[b].bounce=0;
                        g_bullets[b].bounced=0;
                        g_bullets[b].hitCount=0;
                        break;
                    }
                }
            }
        } else {
            for (int b=0;b<MAX_BULLETS;b++) {
                if (!g_bullets[b].active) {
                    g_bullets[b].x=f->x+f->facing*30;
                    g_bullets[b].y=f->y-30;
                    g_bullets[b].vx=f->facing*12;
                    g_bullets[b].vy=0;
                    g_bullets[b].owner=0;
                    g_bullets[b].active=1;
                    g_bullets[b].bounce=0;
                    g_bullets[b].bounced=0;
                    g_bullets[b].hitCount=0;
                    break;
                }
            }
        }
        f->attackCD=40;
    }
    if (GetAsyncKeyState('U')<0 && f->skillCD==0) {
        f->skillCD=300; f->showSkill=30; f->attackTimer=30; f->animFrame=0;
        for (int i=0;i<MAX_ENEMIES;i++) {
            if (!g_enemies[i].active) continue;
            double dx=f->x-g_enemies[i].x, dy=f->y-g_enemies[i].y;
            if (sqrt(dx*dx+dy*dy)<100) {
                int dmg=25*(f->atkDebuff>0?80:100)/100;
                g_enemies[i].hp-=dmg; PlayHit();
                if (g_enemies[i].hp<=0) {
                    g_enemies[i].active=0;
                    if (g_enemies[i].type==0) g_groundKills++; else g_flyingKills++;
                }
            }
        }
    }
}

void UpdateSurvivalBullets() {
    for (int i=0;i<MAX_BULLETS;i++) {
        if (!g_bullets[i].active) continue;
        g_bullets[i].x+=g_bullets[i].vx;
        g_bullets[i].y+=g_bullets[i].vy;
        if (g_bullets[i].x<-100||g_bullets[i].x>WIN_W+200||g_bullets[i].y<g_camY-100||g_bullets[i].y>g_camY+g_height+200) {
            g_bullets[i].active=0; continue;
        }
        if (g_bullets[i].owner==0) {
            for (int e=0;e<MAX_ENEMIES;e++) {
                if (!g_enemies[e].active) continue;
                double dx=g_bullets[i].x-g_enemies[e].x;
                double dy=g_bullets[i].y-g_enemies[e].y;
                if (sqrt(dx*dx+dy*dy)<35) {
                    g_enemies[e].hp-=10; PlayHit();
                    if (g_enemies[e].hp<=0) {
                        g_enemies[e].active=0;
                        if (g_enemies[e].type==0) g_groundKills++; else g_flyingKills++;
                    }
                    g_bullets[i].active=0; break;
                }
            }
        } else {
            Fighter* f=&g_f[0];
            double dx=g_bullets[i].x-f->x, dy=g_bullets[i].y-f->y;
            if (sqrt(dx*dx+dy*dy)<30 && f->iframes<=0) {
                f->hp-=5; f->iframes=20; g_bullets[i].active=0; PlayHit();
            }
        }
        for (int j=i+1;j<MAX_BULLETS;j++) {
            if (!g_bullets[j].active) continue;
            if (g_bullets[i].owner==g_bullets[j].owner) continue;
            double dx=g_bullets[i].x-g_bullets[j].x, dy=g_bullets[i].y-g_bullets[j].y;
            if (sqrt(dx*dx+dy*dy)<15) { g_bullets[i].active=0; g_bullets[j].active=0; }
        }
    }
}
