#include "game.h"
#include <math.h>

IMAGE g_narutoSpr[SPRITE_FRAMES];
IMAGE g_narutoSprF[SPRITE_FRAMES];
IMAGE g_sasukeSpr[SPRITE_FRAMES];
IMAGE g_sasukeSprF[SPRITE_FRAMES];
IMAGE g_sakuraSpr[SPRITE_FRAMES];
IMAGE g_sakuraSprF[SPRITE_FRAMES];
IMAGE g_sasukeAtkSpr[SPRITE_FRAMES];
IMAGE g_sasukeAtkSprF[SPRITE_FRAMES];
IMAGE g_sakuraAtkSpr[SPRITE_FRAMES];
IMAGE g_sakuraAtkSprF[SPRITE_FRAMES];
IMAGE g_narutoAtkSpr[SPRITE_FRAMES];
IMAGE g_narutoAtkSprF[SPRITE_FRAMES];

static int g_keyframes[SPRITE_FRAMES] = {1, 9, 16, 24, 31, 39, 46, 54};  // 关键帧索引

static void MirrorH(IMAGE* dst, IMAGE* src) {  // 水平镜像翻转图片
    int w = src->getwidth(), h = src->getheight();
    Resize(dst, w, h);
    DWORD* sb = GetImageBuffer(src);
    DWORD* db = GetImageBuffer(dst);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            db[y * w + (w - 1 - x)] = sb[y * w + x];
}

static void ResizeAlpha(IMAGE* dst, IMAGE* src, int dw, int dh) {  // 调整图片大小并保持Alpha通道
    DWORD* sb = GetImageBuffer(src);
    int sw = src->getwidth(), sh = src->getheight();
    Resize(dst, dw, dh);
    DWORD* db = GetImageBuffer(dst);
    for (int y = 0; y < dh; y++)
        for (int x = 0; x < dw; x++) {
            int sx = x * sw / dw, sy = y * sh / dh;
            db[y * dw + x] = sb[sy * sw + sx];
        }
}

static void DrawAlpha(int dx, int dy, const IMAGE* src) {  // 绘制带Alpha透明的图片
    DWORD* db = GetImageBuffer();
    int dw = getwidth(), dh = getheight();
    DWORD* sb = GetImageBuffer(src);
    int sw = src->getwidth(), sh = src->getheight();
    for (int y = 0; y < sh; y++) {
        for (int x = 0; x < sw; x++) {
            int px = dx + x, py = dy + y;
            if (px < 0 || px >= dw || py < 0 || py >= dh) continue;
            DWORD sp = sb[y * sw + x];
            BYTE sa = (sp >> 24) & 0xFF;
            if (sa == 0) continue;
            if (sa == 255) {
                db[py * dw + px] = sp;
            } else {
                BYTE sr = (sp >> 16) & 0xFF, sg = (sp >> 8) & 0xFF, sbv = sp & 0xFF;
                DWORD dp = db[py * dw + px];
                BYTE dr = (dp >> 16) & 0xFF, dg = (dp >> 8) & 0xFF, dbv = dp & 0xFF;
                dr = (sr * sa + dr * (255 - sa)) / 255;
                dg = (sg * sa + dg * (255 - sa)) / 255;
                dbv = (sbv * sa + dbv * (255 - sa)) / 255;
                db[py * dw + px] = (0xFF << 24) | (dr << 16) | (dg << 8) | dbv;
            }
        }
    }
}

void LoadSprites() {  // 加载所有角色的精灵图
    char path[260];
    IMAGE temp;
    for (int i = 0; i < SPRITE_FRAMES; i++) {
        sprintf(path, "assets/fighter/naruto/run_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_narutoSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_narutoSprF[i], &g_narutoSpr[i]);  // 加载鸣人跑步精灵

        sprintf(path, "assets/fighter/sasuke/walk_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_sasukeSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_sasukeSprF[i], &g_sasukeSpr[i]);  // 加载佐助行走精灵

        sprintf(path, "assets/fighter/sasuke/attack_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_sasukeAtkSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_sasukeAtkSprF[i], &g_sasukeAtkSpr[i]);  // 加载佐助攻击精灵

        sprintf(path, "assets/fighter/sakura/run_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_sakuraSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_sakuraSprF[i], &g_sakuraSpr[i]);  // 加载小樱跑步精灵

        sprintf(path, "assets/fighter/sakura/attack_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_sakuraAtkSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_sakuraAtkSprF[i], &g_sakuraAtkSpr[i]);  // 加载小樱攻击精灵

        sprintf(path, "assets/fighter/naruto/attack_%d.png", g_keyframes[i]);
        loadimage(&temp, path);
        ResizeAlpha(&g_narutoAtkSpr[i], &temp, SPRITE_DISP_W, SPRITE_DISP_H);
        MirrorH(&g_narutoAtkSprF[i], &g_narutoAtkSpr[i]);  // 加载鸣人攻击精灵
    }
}

int g_drawingIdx = 0;

void DrawNaruto(int cx, int cy, int dir, int anim) {  // 绘制鸣人角色（含攻击/普通动画）
    if (g_f[g_drawingIdx].attackTimer > 0) {
        IMAGE* spr = (dir > 0) ? g_narutoAtkSpr : g_narutoAtkSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    } else {
        IMAGE* spr = (dir > 0) ? g_narutoSpr : g_narutoSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    }
}

void DrawSasuke(int cx, int cy, int dir, int anim) {  // 绘制佐助角色（含攻击/普通动画）
    if (g_f[g_drawingIdx].attackTimer > 0) {
        IMAGE* spr = (dir > 0) ? g_sasukeAtkSpr : g_sasukeAtkSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    } else {
        IMAGE* spr = (dir > 0) ? g_sasukeSpr : g_sasukeSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    }
}

void DrawSakura(int cx, int cy, int dir, int anim) {  // 绘制小樱角色（含攻击/普通动画）
    if (g_f[g_drawingIdx].attackTimer > 0) {
        IMAGE* spr = (dir > 0) ? g_sakuraAtkSpr : g_sakuraAtkSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    } else {
        IMAGE* spr = (dir > 0) ? g_sakuraSpr : g_sakuraSprF;
        DrawAlpha(cx - SPRITE_DISP_W / 2, cy - SPRITE_DISP_H, &spr[anim]);
    }
}

static void DrawSkillRasengan(int cx, int cy, int dir) {  // 绘制螺旋丸：金色螺旋光晕+橙色核心
    setfillcolor(RGB(255,215,0)); setlinecolor(RGB(255,215,0));
    DrawCircle(cx+dir*35, cy, 14);
    setfillcolor(RGB(255,180,50));
    for (int k=0;k<6;k++) {
        float a=k*PI/3;
        DrawCircle(cx+dir*(int)(45*cos(a)), cy+(int)(35*sin(a))-8, 4);
    }
    setfillcolor(RGB(255,100,0)); DrawCircle(cx+dir*50, cy-5, 6);
}

static void DrawSkillChidori(int cx, int cy, int dir) {  // 绘制千鸟：闪电状长条+蓝色尖端+刀柄
    setfillcolor(RGB(200,220,255)); setlinecolor(RGB(200,220,255));
    FillRect(cx+dir*20, cy-3, cx+dir*85, cy+3);
    POINT tip[3]={{cx+dir*90,cy},{cx+dir*82,cy-7},{cx+dir*82,cy+7}};
    solidpolygon(tip,3);
    setfillcolor(RGB(180,150,80)); FillRect(cx+dir*14, cy-7, cx+dir*20, cy+7);
    setfillcolor(RGB(60,40,20)); FillRect(cx+dir*8, cy-2, cx+dir*14, cy+2);
    setfillcolor(RGB(180,200,255));
    for (int k=0;k<3;k++) DrawCircle(cx+dir*(30+k*20), cy, 2);
}

static void DrawSkillCherry(int cx, int cy, int dir) {  // 绘制樱花：粉色花瓣圆环+花心
    setfillcolor(RGB(255,150,200)); setlinecolor(RGB(255,150,200));
    DrawCircle(cx+dir*35, cy, 18);
    setfillcolor(RGB(255,200,220)); DrawCircle(cx+dir*35, cy, 10);
    setfillcolor(RGB(255,100,200));
    for (int k=0;k<8;k++) {
        float a=k*PI/4;
        DrawCircle(cx+dir*(int)(25*cos(a)), cy+(int)(22*sin(a)), 3);
    }
}

const CharDef CHAR_LIST[] = {  // 角色属性定义列表
    { "Naruto", RGB(0,180,255), 150, 8, 15, 10, 6, 15, 100, 30, 80, 1.0,
      {"HP150 ATK10/6 RNG+10", "Rasengan: 30dmg", "Passive: regen 5hp/10s", ""},
      DrawNaruto, DrawSkillRasengan },  // HP150 攻击10/6 射程+10 螺旋丸30伤害 被动回血
    { "Sasuke", RGB(255,200,0), 150, 10, 15, 9, 10, 15, 100, 25, 90, 0.85,
      {"HP150 ATK9/10 SPD+2", "Chidori: 25dmg pierce", "Bounce bullets", ""},
      DrawSasuke, DrawSkillChidori },  // HP150 攻击9/10 速度+2 千鸟25穿透 弹射
    { "Sakura", RGB(200,50,200), 140, 8, 15, 8, 8, 15, 60, 15, 90, 0.9,
      {"HP140 Balanced", "Cherry Blossom: 15hp", "Lifesteal +2", "Heal ult"},
      DrawSakura, DrawSkillCherry },  // HP140 均衡型 樱花回血15 吸血+2 治疗大招
    { "Sennin", RGB(255,100,0), 170, 10, 15, 12, 8, 18, 120, 35, 90, 1.15,
      {"HP170 SPD10 JMP14", "Sage Rasengan: 35dmg", "Frog Jump", "AOE shockwave"},
      DrawNaruto, DrawSkillRasengan },  // HP170 速度10 跳跃14 仙术螺旋丸35 AOE冲击波
    { "Susanoo", RGB(80,80,255), 160, 10, 15, 8, 12, 20, 130, 40, 100, 1.25,
      {"HP160 RNG12", "Susanoo Arrow: 40dmg", "Armor pierce", "Wide range"},
      DrawSasuke, DrawSkillChidori },  // HP160 射程12 须佐箭40 穿甲 广范围
    { "Byakugo", RGB(255,60,120), 200, 8, 15, 14, 6, 20, 70, 25, 100, 1.35,
      {"HP200 ATK14 Tank", "Byakugo Heal: +40hp", "Auto-regen", "Durable"},
      DrawSakura, DrawSkillCherry },  // HP200 攻击14 坦克 百豪治疗+40 自动回血
};
