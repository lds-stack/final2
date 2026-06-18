#include "game.h"

void InitPlatforms(int map) {
    // 初始化平台
    for (int i=0;i<MAX_PLATFORMS;i++) g_platforms[i]={0,0,0,0,0,0,0,0};
    if (map==0) {
        g_platforms[0]={0,650,1200,60,0,0,0,0};
        g_platforms[1]={60,600,160,20,0,0,0,0};
        g_platforms[2]={980,600,160,20,0,0,0,0};
        g_platforms[3]={30,550,140,20,0,0,0,0};
        g_platforms[4]={1030,550,140,20,0,0,0,0};
        g_platforms[5]={60,500,120,15,0,0,0,0};
        g_platforms[6]={1020,500,120,15,0,0,0,0};
        g_platforms[7]={100,450,100,15,0,0,0,0};
        g_platforms[8]={1000,450,100,15,0,0,0,0};
        g_platforms[9]={400,590,400,20,0,0,0,0};
        g_platforms[10]={350,520,500,20,0,0,0,0};
        g_platforms[11]={420,440,360,20,0,0,0,0};
        g_platforms[12]={300,360,180,15,-1,200,600,3};
        g_platforms[13]={720,360,180,15,1,600,1000,3};
        g_platforms[14]={450,280,300,15,0,0,0,0};
        g_platforms[15]={500,200,200,15,0,0,0,0};
    // map 0 布局
    } else if (map==1) {
        g_platforms[0]={0,650,1200,60,0,0,0,0};
        g_platforms[1]={0,590,220,20,0,0,0,0};
        g_platforms[2]={0,540,200,20,0,0,0,0};
        g_platforms[3]={0,490,180,20,0,0,0,0};
        g_platforms[4]={0,440,160,15,0,0,0,0};
        g_platforms[5]={0,390,140,15,0,0,0,0};
        g_platforms[6]={0,340,120,15,0,0,0,0};
        g_platforms[7]={500,580,200,20,0,0,0,0};
        g_platforms[8]={700,520,180,20,-1,600,900,3};
        g_platforms[9]={850,460,200,20,-1,750,1050,3};
        g_platforms[10]={950,400,150,15,0,0,0,0};
        g_platforms[11]={800,340,160,15,1,700,1050,2};
        g_platforms[12]={900,280,120,15,0,0,0,0};
        g_platforms[13]={1000,210,100,15,0,0,0,0};
    // map 1 布局
    } else {
        g_platforms[0]={0,650,1200,60,0,0,0,0};
        g_platforms[1]={250,600,200,20,0,0,0,0};
        g_platforms[2]={750,600,200,20,0,0,0,0};
        g_platforms[3]={500,550,200,20,0,0,0,0};
        g_platforms[4]={100,500,160,20,0,0,0,0};
        g_platforms[5]={940,500,160,20,0,0,0,0};
        g_platforms[6]={350,480,200,20,0,0,0,0};
        g_platforms[7]={650,480,200,20,0,0,0,0};
        g_platforms[8]={500,430,200,20,0,0,0,0};
        g_platforms[9]={200,380,160,15,0,0,0,0};
        g_platforms[10]={840,380,160,15,0,0,0,0};
        g_platforms[11]={500,320,200,15,0,0,0,0};
        g_platforms[12]={300,260,120,15,0,0,0,0};
        g_platforms[13]={780,260,120,15,0,0,0,0};
        g_platforms[14]={500,190,200,15,0,0,0,0};
    // map 2 布局
    }
}

void InitTraps(int map) {
    // 初始化陷阱
    for (int i=0;i<MAX_TRAPS;i++) g_traps[i]={0,0,0,0,0,0,0};
    if (map==0) {
        g_traps[0]={220,365,30,30,0,1,0};
        g_traps[1]={450,250,30,30,2,1,0};
        g_traps[2]={750,130,30,30,1,1,0};
    // map 0 陷阱布局
    } else if (map==1) {
        g_traps[0]={700,460,30,30,2,1,0};
        g_traps[1]={900,340,30,30,1,1,0};
        g_traps[2]={1000,100,30,30,0,1,0};
    // map 1 陷阱布局
    } else {
        g_traps[0]={450,250,30,30,2,1,0};
        g_traps[1]={100,200,30,30,1,1,0};
        g_traps[2]={950,200,30,30,0,1,0};
    // map 2 陷阱布局
    }
}

void InitFighter(Fighter* f, int id, int side) {
    // 初始化角色属性
    const CharDef* cd = &CHAR_LIST[id];
    f->charId = id;
    // --- 基础位置 ---
    f->x = side==0 ? 150 : 1050;
    f->y = 550;
    f->vx = 0; f->vy = 0;
    // --- 生命值 ---
    f->hp = cd->hp;
    f->maxHp = cd->hp;
    // --- 动作状态 ---
    f->jumpCount = 0;
    f->facing = side==0 ? 1 : -1;
    // --- 冷却状态 ---
    f->attackCD = 0; f->meleeCD = 0; f->iframes = 0; f->dashCD = 0; f->skillCD = 0; f->defendCD = 0; f->defending = 0;
    f->showSkill = 0; f->showAoe = 0;
    f->onPlatform = 0; f->knockback = 0;
    // --- 物理属性 ---
    f->mass = cd->mass;
    f->jumpPower = cd->jump;
    f->moveSpeed = cd->speed;
    // --- 增益状态 ---
    f->tripleShot = 0; f->lifesteal = 0;
    f->atkDebuff = 0; f->spdDebuff = 0;
    f->defendTimer = 0;
    f->jumpHeld = 0;
    // --- 动画相关 ---
    f->animFrame = 0;
    f->animTimer = 0;
    f->attackTimer = 0;
    f->attackFrame = 0;
}

void InitGame() {
    // 初始化游戏状态
    g_selectMap = 1; g_mapChoice = 0;
    g_selectMode = 0;
    g_selectTalent = 0;
    g_isPvC = 0;
    g_survivalMode = 0;
    g_charChoice[0] = 0; g_charChoice[1] = 0;
    g_hoverChar[0] = 0; g_hoverChar[1] = 0;
    g_score[0] = 0; g_score[1] = 0;
    g_wins[0] = 0; g_wins[1] = 0;
    g_gameOver = 0; g_matchOver = 0;
    g_roundTimer = 3600;
    g_currentRound = 1;
    g_zoomFrame = 0; g_winner = 0;
    sprintf(g_msg, "P1: WASD+J/K/L/U  P2: Arrows+Num1/2/3/4");
    InitPlatforms(g_mapChoice);
    InitTraps(g_mapChoice);
    for (int i=0;i<MAX_BULLETS;i++) g_bullets[i].active=0;
    g_powerBall.x=600; g_powerBall.y=250;
    g_powerBall.active=1; g_powerBall.animFrame=0; g_powerBall.respawn=0;
}

void InitSurvivalPlatforms() {
    // 初始化生存模式平台
    for (int i=0;i<MAX_PLATFORMS;i++) g_platforms[i]={0,0,0,0,0,0,0,0};
    g_platforms[0]={0,MAP_HEIGHT-FLOOR_HEIGHT,WIN_W,30,0,0,0,0};
    int lastCx=WIN_W/2, lastPw=WIN_W;
    for (int f=1;f<FLOORS_TOTAL;f++) {
        int py=MAP_HEIGHT-(f+1)*FLOOR_HEIGHT;
        int pw=30+rand()%91;
        int range=250;
        int minPx=lastCx-range-pw/2; if (minPx<0) minPx=0;
        int maxPx=lastCx+range-pw/2; if (maxPx>WIN_W-pw) maxPx=WIN_W-pw;
        int px=minPx+rand()%(maxPx-minPx+1);
        g_platforms[f]={px,py,pw,30,0,0,0,0};
        lastCx=px+pw/2; lastPw=pw;
    }
    // 平台随机生成完毕
    for (int f=3;f<FLOORS_TOTAL;f++) {
        if (rand()%4==0) g_platforms[f].trapStep=1;
    }
    for (int p=0;p<MAX_POTIONS;p++) g_potions[p].active=0;
    int potsPlaced=0;
    for (int f=1;f<FLOORS_TOTAL&&potsPlaced<MAX_POTIONS;f++) {
        if (rand()%3==0) {
            g_potions[potsPlaced].x=g_platforms[f].x+g_platforms[f].w/2-10;
            g_potions[potsPlaced].y=g_platforms[f].y-30;
            g_potions[potsPlaced].active=1;
            potsPlaced++;
        }
    }
    // 药水放置完成
}

void InitSurvival() {
    // 初始化生存模式
    g_survivalMode=1; g_killScore=0; g_groundKills=0; g_flyingKills=0; g_survivalWave=0;
    g_camX=0; g_camY=0; g_gameOver=0; g_gameWon=0; g_matchOver=0; g_paused=0;
    g_currentFloor=1;
    g_lastPlatformY=MAP_HEIGHT;
    InitFighter(&g_f[0],0,0);
    g_f[0].x=WIN_W/2-20; g_f[0].y=MAP_HEIGHT-FLOOR_HEIGHT;
    g_f[0].hp=200; g_f[0].maxHp=200;
    LoadHighScores();
    InitSurvivalPlatforms();
    for (int i=0;i<MAX_BULLETS;i++) g_bullets[i].active=0;
    for (int i=0;i<MAX_ENEMIES;i++) g_enemies[i].active=0;
    mciSendStringA("open \"bgm/naruto.mp3\" alias battlemusic",NULL,0,NULL);
    mciSendStringA("play battlemusic repeat",NULL,0,NULL);
    mciSendStringA("setaudio battlemusic volume to 500",NULL,0,NULL);
}

void LoadHighScores() {
    // 加载最高分
    FILE* fp = fopen("survival_hs.dat","rb");
    if (fp) {
        fread(g_topScores,sizeof(int),3,fp);
        fclose(fp);
    } else {
        g_topScores[0]=g_topScores[1]=g_topScores[2]=0;
    }
}

void SaveHighScores() {
    // 保存最高分
    FILE* fp = fopen("survival_hs.dat","wb");
    if (fp) {
        fwrite(g_topScores,sizeof(int),3,fp);
        fclose(fp);
    }
}

int CalculateSurvivalScore() {
    // 计算生存模式得分
    return g_currentFloor * 10 + g_groundKills * 1 + g_flyingKills * 3;
}

void UpdateTrapPlatforms() {
    // 更新陷阱平台状态
    for (int i=0;i<MAX_PLATFORMS;i++) {
        if (g_platforms[i].trapStep>=3) {
            g_platforms[i].trapTimer--;
            if (g_platforms[i].trapTimer<=0) {
                g_platforms[i].trapStep=1;
                g_platforms[i].trapTimer=0;
            }
        }
    }
}
