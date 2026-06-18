#include "game.h"
#include <math.h>

static void DrawCharacter(int idx, int camOff) {
    Fighter* f = &g_f[idx];
    const CharDef* cd = &CHAR_LIST[f->charId];
    if (f->iframes%6>=3) return; // 绘制角色

    if (f->attackTimer > 0) {
        f->attackTimer--;
        f->animTimer++;
        if (f->animTimer >= ANIM_SPEED) {
            f->animTimer = 0;
            f->animFrame = (f->animFrame + 1) % SPRITE_FRAMES;
        }
        f->attackFrame = f->animFrame; // 攻击动画
    } else {
        f->attackFrame = -1;
        if (fabs(f->vx) > 0.5) {
            f->animTimer++;
            if (f->animTimer >= ANIM_SPEED) {
                f->animTimer = 0;
                f->animFrame = (f->animFrame + 1) % SPRITE_FRAMES;
            }
        } else {
            f->animTimer = 0;
            f->animFrame = 0;
        }
    } // 待机/跑动动画

    int cx=(int)f->x-camOff, cy=(int)f->y - (g_survivalMode?(int)g_camY:0), dir=f->facing;
    extern int g_drawingIdx; g_drawingIdx = idx;
    cd->drawChar(cx, cy, dir, f->animFrame);
    if (f->showSkill>0 && f->showSkill<600) {
        int d = f->showSkill;
        int a = (d * 255) / 30; if (a > 255) a = 255;
        COLORREF c = (f->charId==1||f->charId==4) ? RGB(180,220,255) :
                     (f->charId==2||f->charId==5) ? RGB(255,180,220) :
                     RGB(255,220,100);
        setlinecolor(c);
        for (int k = 0; k < 3; k++) {
            float ang = (d * 0.3f + k * 2.1f);
            int rx = (int)(cos(ang) * (30 - d));
            int ry = (int)(sin(ang) * (20 - d/2));
            line(cx, cy, cx + dir * rx, cy + ry - 10);
        }
        if (d > 20) cd->drawSkillFX(cx, cy, dir);
    } // 技能特效
    if (f->showAoe>0) { setlinecolor(RGB(255,80,180)); circle(cx,cy,90); }
}

static void DrawBullets(int camOff) {
    for (int i=0;i<MAX_BULLETS;i++) {
        if (!g_bullets[i].active) continue;
        int bx=(int)g_bullets[i].x-camOff, by=(int)g_bullets[i].y - (g_survivalMode?(int)g_camY:0);
        if (g_survivalMode && g_bullets[i].owner==1) {
            setfillcolor(RGB(255,50,50)); setlinecolor(RGB(255,50,50));
            DrawCircle(bx,by,5); continue;
        }
        Fighter* s = &g_f[g_bullets[i].owner];
        double vx=g_bullets[i].vx, vy=g_bullets[i].vy;
        double len=sqrt(vx*vx+vy*vy); if(len<1)len=1;
        double nx=vx/len, ny=vy/len;
        if (s->charId==1||s->charId==4) {
            setfillcolor(RGB(200,220,255)); setlinecolor(RGB(200,220,255));
            POINT bl[3]={{bx+(int)(nx*28),by+(int)(ny*28)},{bx+(int)(-nx*2-ny*2),by+(int)(-ny*2+nx*2)},{bx+(int)(-nx*2+ny*2),by+(int)(-ny*2-nx*2)}};
            solidpolygon(bl,3);
            setfillcolor(RGB(180,150,80)); setlinecolor(RGB(180,150,80));
            POINT gd[4]={{bx+(int)(-nx*1-ny*5),by+(int)(-ny*1+nx*5)},{bx+(int)(-nx*1+ny*5),by+(int)(-ny*1-nx*5)},{bx+(int)(-nx*3+ny*5),by+(int)(-ny*3-nx*5)},{bx+(int)(-nx*3-ny*5),by+(int)(-ny*3+nx*5)}};
            solidpolygon(gd,4);
            setfillcolor(RGB(60,40,20)); setlinecolor(RGB(60,40,20));
            POINT hd[4]={{bx+(int)(-nx*3-ny*1),by+(int)(-ny*3+nx*1)},{bx+(int)(-nx*3+ny*1),by+(int)(-ny*3-nx*1)},{bx+(int)(-nx*8+ny*1),by+(int)(-ny*8-nx*1)},{bx+(int)(-nx*8-ny*1),by+(int)(-ny*8+nx*1)}};
            solidpolygon(hd,4);
        } else {
            bool fast=fabs(g_bullets[i].vx)>10;
            setfillcolor(fast?RGB(255,255,0):RGB(200,200,200));
            setlinecolor(fast?RGB(255,255,0):RGB(200,200,200));
            int blen=fast?12:8;
            POINT bl[3]={{bx+(int)(nx*blen),by+(int)(ny*blen)},{bx+(int)(-nx*4-ny*4),by+(int)(-ny*4+nx*4)},{bx+(int)(-nx*4+ny*4),by+(int)(-ny*4-nx*4)}};
            solidpolygon(bl,3);
            setfillcolor(RGB(120,80,40)); setlinecolor(RGB(120,80,40));
            POINT hd[4]={{bx+(int)(-nx*4-ny*2),by+(int)(-ny*4+nx*2)},{bx+(int)(-nx*8-ny*2),by+(int)(-ny*8+nx*2)},{bx+(int)(-nx*8+ny*2),by+(int)(-ny*8-nx*2)},{bx+(int)(-nx*4+ny*2),by+(int)(-ny*4-nx*2)}};
            solidpolygon(hd,4);
            setfillcolor(RGB(180,180,180)); setlinecolor(RGB(180,180,180));
            DrawCircle(bx+(int)(-nx*9),by+(int)(-ny*9),2);
            if (fast) { setfillcolor(RGB(255,200,50)); setlinecolor(RGB(255,200,50)); DrawCircle(bx-(int)(nx*4),by-(int)(ny*4),3); }
        }
    }
}

static void DrawHUD() {
    for (int p=0;p<2;p++) {
        int bx=p==0?50:800;
        COLORREF c=CHAR_LIST[g_f[p].charId].color;
        setfillcolor(c); FillRect(bx,20,bx+g_f[p].hp*2,40);
        char buf[100];
        sprintf(buf,"P%d: %d/%d",p+1,g_f[p].hp,g_f[p].maxHp);
        settextcolor(RGB(255,255,255)); outtextxy(bx,45,buf);
        if (g_f[p].atkDebuff>0) { settextcolor(RGB(200,50,50)); outtextxy(bx,65,"ATK-20%"); }
        if (g_f[p].spdDebuff>0) { settextcolor(RGB(50,50,200)); outtextxy(bx+80,65,"SPD-20%"); }
        if (g_f[p].showSkill>=600) {
            settextcolor(RGB(255,215,0));
            outtextxy(bx,85,"POWER!");
            sprintf(buf,"%d",(g_f[p].showSkill-600)/60);
            outtextxy(bx+50,85,buf);
        }
    }
    settextcolor(RGB(255,255,0)); outtextxy(250,20,g_msg);
    char buf[100];
    sprintf(buf,"Round %d   %d",g_currentRound,g_roundTimer/60);
    setfillcolor(RGB(40,40,60)); FillRect(480,10,720,60);
    setbkmode(TRANSPARENT); settextcolor(RGB(255,255,0));
    outtextxy(490,18,buf);
    setfillcolor(RGB(60,40,40)); FillRect(530,55,670,100);
    settextcolor(RGB(255,255,255));
    sprintf(buf,"%d : %d",g_wins[0],g_wins[1]);
    outtextxy(560,60,buf);
}

static void DrawWinner(int cx, int cy, int charId) {
    int wx=cx, wy=cy;
    if (charId==0||charId==3) {
        setfillcolor(RGB(255,200,0)); setlinecolor(RGB(255,200,0));
        DrawCircle(wx,wy-78,24); DrawCircle(wx-44,wy-68,20); DrawCircle(wx+44,wy-68,20);
        DrawCircle(wx-30,wy-86,18); DrawCircle(wx+30,wy-86,18);
        DrawCircle(wx-52,wy-50,16); DrawCircle(wx+52,wy-50,16);
        setfillcolor(RGB(255,215,175)); setlinecolor(RGB(255,215,175));
        DrawCircle(wx,wy,60);
        setfillcolor(RGB(20,50,140)); FillRect(wx-64,wy-34,wx+64,wy-16);
        setfillcolor(RGB(200,200,210)); FillRect(wx-24,wy-32,wx+24,wy-18);
        setfillcolor(RGB(220,50,50)); DrawCircle(wx,wy-25,6);
        setfillcolor(RGB(80,150,255)); setlinecolor(RGB(80,150,255));
        DrawCircle(wx-24,wy+4,10); DrawCircle(wx+24,wy+4,10);
        setfillcolor(RGB(255,255,255)); DrawCircle(wx-22,wy+2,3); DrawCircle(wx+26,wy+2,3);
        setfillcolor(RGB(180,130,100));
        for (int k=0;k<3;k++) { int wy2=wy+8+k*10; FillRect(wx-70,wy2,wx-54,wy2+2); FillRect(wx+54,wy2,wx+70,wy2+2); }
        setfillcolor(RGB(200,100,80)); FillRect(wx-8,wy+34,wx+8,wy+38);
        setfillcolor(RGB(255,140,50)); setlinecolor(RGB(255,140,50));
        FillRect(wx-56,wy+44,wx+56,wy+116); FillRect(wx-64,wy+48,wx-56,wy+80); FillRect(wx+56,wy+48,wx+64,wy+80);
        setfillcolor(RGB(60,60,160)); FillRect(wx-56,wy+44,wx+56,wy+58);
        setfillcolor(RGB(255,100,0)); FillRect(wx-4,wy+70,wx+4,wy+96);
        setfillcolor(RGB(40,40,40)); FillRect(wx-56,wy+88,wx+56,wy+90);
    } else if (charId==1||charId==4) {
        setfillcolor(RGB(30,30,55)); setlinecolor(RGB(30,30,55));
        DrawCircle(wx,wy-76,26); DrawCircle(wx-42,wy-64,22); DrawCircle(wx+42,wy-64,22);
        DrawCircle(wx-28,wy-84,18); DrawCircle(wx+28,wy-84,18);
        DrawCircle(wx-54,wy-46,16); DrawCircle(wx+54,wy-46,16);
        setfillcolor(RGB(245,235,220)); setlinecolor(RGB(245,235,220));
        DrawCircle(wx,wy,58);
        setfillcolor(RGB(20,50,140)); FillRect(wx-64,wy-34,wx+64,wy-16);
        setfillcolor(RGB(200,200,210)); FillRect(wx-24,wy-32,wx+24,wy-18);
        setfillcolor(RGB(40,40,55)); setlinecolor(RGB(40,40,55));
        DrawCircle(wx-24,wy+2,9); DrawCircle(wx+24,wy+2,9);
        setfillcolor(RGB(200,50,50)); DrawCircle(wx-24,wy+2,3); DrawCircle(wx+24,wy+2,3);
        setfillcolor(RGB(240,240,245)); setlinecolor(RGB(240,240,245));
        FillRect(wx-56,wy+44,wx+56,wy+116); FillRect(wx-64,wy+48,wx-56,wy+80); FillRect(wx+56,wy+48,wx+64,wy+80);
        setfillcolor(RGB(40,40,140)); FillRect(wx-56,wy+44,wx+56,wy+60);
        setfillcolor(RGB(60,60,60)); FillRect(wx-56,wy+86,wx+56,wy+88);
    } else {
        setfillcolor(RGB(255,180,200)); setlinecolor(RGB(255,180,200));
        DrawCircle(wx,wy-74,26); DrawCircle(wx-40,wy-64,22); DrawCircle(wx+40,wy-64,22);
        DrawCircle(wx,wy-82,20);
        FillRect(wx-66,wy-56,wx-50,wy-2); FillRect(wx+50,wy-56,wx+66,wy-2);
        setfillcolor(RGB(255,225,210)); setlinecolor(RGB(255,225,210));
        DrawCircle(wx,wy,58);
        setfillcolor(RGB(20,50,140)); FillRect(wx-64,wy-34,wx+64,wy-16);
        setfillcolor(RGB(200,200,210)); FillRect(wx-24,wy-32,wx+24,wy-18);
        setfillcolor(RGB(80,200,120)); setlinecolor(RGB(80,200,120));
        DrawCircle(wx-24,wy+2,10); DrawCircle(wx+24,wy+2,10);
        setfillcolor(RGB(255,255,255)); DrawCircle(wx-22,wy,3); DrawCircle(wx+26,wy,3);
        setfillcolor(RGB(200,100,80)); FillRect(wx-6,wy+34,wx+6,wy+37);
        setfillcolor(RGB(220,50,50)); setlinecolor(RGB(220,50,50));
        FillRect(wx-56,wy+44,wx+56,wy+116); FillRect(wx-64,wy+48,wx-56,wy+76); FillRect(wx+56,wy+48,wx+64,wy+76);
        setfillcolor(RGB(255,255,255)); FillRect(wx-56,wy+44,wx+56,wy+56);
    }
}

void DrawMapSelect() {
    IMAGE* mapImgs[] = {&g_bg,&g_bg_dangai,&g_bg_snow};
    putimage(0,0,mapImgs[g_mapChoice]);
    DrawGradientV(0,0,g_width,g_height,0xCC000011,0xCC110033);
    for (int i=0;i<50;i++) {
        int px=g_stars[i][0], py=(g_stars[i][1]+g_menuTimer/g_stars[i][3])%700;
        setfillcolor(RGB(255,255,255));
        DrawCircle(px,py,g_stars[i][2]);
    }
    settextstyle(42,0,"Arial"); setbkmode(TRANSPARENT);
    settextcolor(RGB(255,215,0));
    outtextxy(g_width/2-120,30,"SELECT MAP");
    settextstyle(18,0,"Arial");
    settextcolor(RGB(200,200,255));
    outtextxy(g_width/2-180,75,"Choose your battlefield");
    const char* mapNames[] = {"Valley of the End","Dangai","Snowfield"};
    const char* mapDesc[] = {"Classic ninja battlefield","Mysterious dimensional rift","Icy snowfield arena"};
    int th=200, tw=320, tx0=20, ty0=120, gap=50;
    for (int i=0;i<3;i++) {
        int x=tx0+i*(tw+gap), y=ty0;
        int sel = (g_mapChoice==i);
        setfillcolor(0x88000000);
        solidroundrect(x-8,y-8,x+tw+8,y+th+50,12,12);
        putimage(x, y, tw, th, mapImgs[i], 0, 0);
        setlinecolor(sel?RGB(255,215,0):RGB(80,80,100));
        setfillcolor(sel?0x30FFD700:0x00000000);
        int bw=sel?8:3;
        setlinestyle(PS_SOLID, bw);
        roundrect(x-4, y-4, x+tw+4, y+th+4, 8, 8);
        setlinestyle(PS_SOLID, 1);
        settextstyle(22,0,"Arial");
        settextcolor(sel?RGB(255,215,0):RGB(200,200,200));
        outtextxy(x+tw/2-70, y+th+12, mapNames[i]);
        settextstyle(16,0,"Arial");
        settextcolor(RGB(150,150,180));
        outtextxy(x+tw/2-90, y+th+38, mapDesc[i]);
        g_mapRects[i][0]=x-8; g_mapRects[i][1]=y-8; g_mapRects[i][2]=x+tw+8; g_mapRects[i][3]=y+th+50;
    }
    settextstyle(20,0,"Arial"); settextcolor(RGB(180,180,200));
    outtextxy(g_width/2-220,530, "<-  ->  to navigate     Enter to confirm");
}

void DrawTalentScreen() {
    setfillcolor(RGB(20,20,35)); FillRect(0,0,g_width,g_height);
    settextstyle(30,0,"Arial"); setbkmode(TRANSPARENT);
    settextcolor(RGB(255,255,255)); outtextxy(100,30,"SELECT CHARACTER");
    int listW=520, preX=560, preY=60, preW=600, preH=580;
    setfillcolor(RGB(30,30,50)); FillRect(preX,preY,preX+preW,preY+preH);
    int ci = (g_hoverChar[0]>=0)?g_hoverChar[0]:0;
    const CharDef* cd = &CHAR_LIST[ci];
    int cx=preX+300, cy=preY+260, scale=3;
    setfillcolor(RGB(15,15,25)); FillRect(preX+60,preY+30,preX+540,preY+470);
    cd->drawChar(cx, cy, 1, 0);
    settextstyle(36,0,"Arial");
    settextcolor(cd->color); outtextxy(preX+60,preY+490,cd->name);
    settextstyle(18,0,"Arial"); settextcolor(RGB(200,200,200));
    char stat[128]; sprintf(stat,"HP:%d  SPD:%d  JMP:%d  ATK:%d/%d  SKILL:%d",
        cd->hp,cd->speed,cd->jump,cd->meleeDmg,cd->rangedDmg,cd->skillDmg);
    outtextxy(preX+60,preY+530,stat);
    for (int i=0;i<CHAR_COUNT;i++) {
        int col=i%3, row=i/3;
        int x=30+col*170, y=80+row*200;
        const CharDef* ch = &CHAR_LIST[i];
        int chosen = (g_charChoice[0]==i+1||g_charChoice[1]==i+1);
        int hover = (g_hoverChar[0]==i || g_hoverChar[1]==i);
        setlinecolor(chosen?RGB(255,215,0):hover?RGB(100,180,255):RGB(50,50,70));
        setfillcolor(chosen?0x1EFFD700:hover?0x1E64B4FF:RGB(40,40,55));
        FillRect(x,y,x+155,y+185);
        ch->drawChar(x+75, y+80, 1, 0);
        settextstyle(18,0,"Arial");
        settextcolor(ch->color); outtextxy(x+10,y+140,ch->name);
        char buf[20]; sprintf(buf,"%d. %s",i+1,ch->name);
        g_charRects[i][0]=x; g_charRects[i][1]=y; g_charRects[i][2]=x+155; g_charRects[i][3]=y+185;
    }
    settextstyle(22,0,"Arial");
    settextcolor(RGB(0,180,255)); outtextxy(30,680,"P1: 1-6");
    settextcolor(RGB(255,200,0));
    if (g_isPvC) outtextxy(200,680,"CPU: auto select");
    else outtextxy(200,680,"P2: 7-9/4-6");
    settextcolor(RGB(200,200,200)); outtextxy(500,680,"Click to select");
}

void DrawGame() {
    setfillcolor(RGB(25,25,45)); FillRect(0,0,g_width,g_height);
    IMAGE* mapImgs[] = {&g_bg,&g_bg_dangai,&g_bg_snow};
    putimage(0,0,mapImgs[g_mapChoice]);
    if (g_mapChoice==0) {
        setfillcolor(RGB(60,55,45));
        FillRect(0,655,1200,680);
        setfillcolor(RGB(120,160,200));
        for (int fy=40;fy<650;fy+=60) DrawCircle(600,fy,12-(fy%120)*0.04);
        setfillcolor(RGB(80,70,50));
        DrawCircle(60,620,40); DrawCircle(1140,620,40);
        DrawCircle(100,500,25); DrawCircle(1100,500,25);
    } else if (g_mapChoice==1) {
        setfillcolor(RGB(40,35,30));
        FillRect(0,655,1200,680);
        setfillcolor(RGB(10,5,30));
        FillRect(280,0,1200,660);
        setfillcolor(RGB(80,60,40));
        FillRect(260,0,280,660);
        setfillcolor(RGB(60,40,20));
        FillRect(240,0,260,660);
        setfillcolor(RGB(120,100,255));
        for (int sy=0;sy<660;sy+=40) DrawCircle(300+(sy%80),sy,3);
    } else {
        setfillcolor(RGB(60,60,80));
        FillRect(0,655,1200,680);
        setfillcolor(RGB(70,90,110));
        for (int sx=50;sx<1200;sx+=200) {
            for (int sy=640;sy>600;sy-=5) DrawCircle(sx+(sy%25),sy,15);
        }
        setfillcolor(RGB(80,100,130));
        DrawCircle(150,580,30); DrawCircle(1050,580,30);
        DrawCircle(350,500,20); DrawCircle(850,500,20);
    }
    for (int i=0;i<MAX_PLATFORMS;i++) {
        if (g_platforms[i].w>0) {
            COLORREF platColor;
            if (g_mapChoice==0) platColor = (i%2==0)?RGB(110,85,55):RGB(130,100,65);
            else if (g_mapChoice==1) platColor = (i%2==0)?RGB(80,55,40):RGB(100,65,45);
            else platColor = (i%2==0)?RGB(140,150,165):RGB(160,170,185);
            setfillcolor(platColor);
            setlinecolor(platColor);
            FillRect(g_platforms[i].x,g_platforms[i].y,g_platforms[i].x+g_platforms[i].w,g_platforms[i].y+g_platforms[i].h);
            setfillcolor(RGB(255,255,255));
            FillRect(g_platforms[i].x,g_platforms[i].y,g_platforms[i].x+g_platforms[i].w,g_platforms[i].y+3);
        }
    }
    if (g_mapChoice==1) {
        for (int fy=100;fy<660;fy+=60) {
            setfillcolor(0x78FF3232);
            FillRect(270,fy,285,fy+30);
            FillRect(275,fy,280,fy+30);
        }
    } else if (g_mapChoice==2) {
        setfillcolor(0x50C8E6FF);
        for (int fx=0;fx<1200;fx+=80+(g_roundTimer/10)%40) {
            FillRect(fx,648,fx+3,652);
            FillRect(fx+35,650,fx+38,654);
        }
    }
    if (g_powerBall.active) {
        int r=20+(g_powerBall.animFrame/10)%2*5;
        setfillcolor(RGB(255,215,0)); setlinecolor(RGB(255,215,0));
        DrawCircle((int)g_powerBall.x,(int)g_powerBall.y,r);
        setfillcolor(RGB(255,255,100)); DrawCircle((int)g_powerBall.x,(int)g_powerBall.y,10);
    }
    DrawBullets(0);
    for (int i=0;i<MAX_TRAPS;i++) {
        if (!g_traps[i].active) continue;
        int t=g_traps[i].type;
        setfillcolor(t==0?RGB(200,50,50):t==1?RGB(50,50,200):RGB(0,200,0));
        setlinecolor(RGB(255,255,255));
        int px=g_traps[i].x, py=g_traps[i].y, sz=30;
        for (int r=sz;r>0;r-=6) DrawCircle(px,py,r);
        setfillcolor(RGB(255,255,255)); settextstyle(20,0,"Arial");
        char tc[2]={t==0?'A':t==1?'S':'H',0};
        outtextxy(px-6,py-10,tc);
    }
    DrawCharacter(0,0);
    DrawCharacter(1,0);
    DrawHUD();
}

void DrawGameOver() {
    int winnerId = g_f[g_winner-1].charId;
    int cx=g_width/2, cy=g_height/2-20;
    double zp=fmin(1.0,g_zoomFrame/12.0);
    double sz=0.2+0.8*zp;
    setfillcolor(RGB(5,5,15)); FillRect(0,0,g_width,g_height);
    for (int r=280;r>0;r-=15) {
        int b=(int)(20-(280-r)*0.06); if(b<0)b=0;
        setfillcolor(RGB(b/3,b/3,b));
        DrawCircle(cx,cy-10,(int)(r*sz));
    }
    DrawWinner(cx,cy-10,winnerId);
    settextstyle(56,0,"Arial"); setbkmode(TRANSPARENT);
    settextcolor(RGB(255,215,0));
    char buf[100];
    if (g_matchOver) outtextxy(cx-120,cy+130,"CHAMPION!");
    else { sprintf(buf,"ROUND %d",g_currentRound); outtextxy(cx-90,cy+130,buf); }
    settextstyle(36,0,"Arial"); settextcolor(RGB(0,180,255));
    if (g_winner==1) outtextxy(cx-70,cy+170,"Player 1 Wins!");
    else outtextxy(cx-70,cy+170,g_isPvC?"Computer Wins!":"Player 2 Wins!");
    settextstyle(24,0,"Arial"); settextcolor(RGB(180,180,180));
    if (g_matchOver) outtextxy(cx-80,cy+210,"Press R to restart");
    else outtextxy(cx-100,cy+210,"Press R for next round");
}

static void DrawMenuParticles() {
    for (int i=0;i<30;i++) {
        int px=(g_stars[i][0]+g_menuTimer/2)%1300-50;
        int py=(g_stars[i][1]*3+g_menuTimer*2/g_stars[i][3])%800-50;
        setfillcolor(RGB(100,150,255)); DrawCircle(px,py,1+(g_stars[i][2]%2));
    }
}

void DrawModeSelect() {
    setfillcolor(RGB(20,20,35)); FillRect(0,0,g_width,g_height);
    DrawMenuParticles();
    setbkmode(TRANSPARENT);
    settextstyle(42,0,"Arial");
    settextcolor(RGB(255,215,0)); outtextxy(g_width/2-120,40,"SELECT MODE");
    settextstyle(18,0,"Arial");
    settextcolor(RGB(200,200,255)); outtextxy(g_width/2-150,85,"Choose your game mode");
    settextstyle(24,0,"Arial");
    int bw=220,bh=70,by=260,rr=14;
    int bx1=g_width/2-260, bx2=g_width/2+40, bx3=g_width/2-110;
    int sel=g_survivalMode?2:(g_isPvC?1:0);
    for (int i=0;i<3;i++) {
        int cx,cy; char txt[20]; COLORREF col, col2;
        if (i==0) { cx=bx1; cy=by; strcpy(txt,"PvP"); col=RGB(0,140,220); col2=RGB(0,180,255); }
        else if (i==1) { cx=bx2; cy=by; strcpy(txt,"PvC"); col=RGB(200,50,50); col2=RGB(255,80,80); }
        else { cx=bx3; cy=by+100; strcpy(txt,"Survival"); col=RGB(50,180,50); col2=RGB(80,255,80); }
        int active=(sel==i);
        setfillcolor(0x40000000);
        solidroundrect(cx+3,cy+3,cx+bw+3,cy+bh+3,rr,rr);
        if (active) {
            for (int g=0;g<3;g++) {
                int a=180-g*50;
                setfillcolor(RGB(GetRValue(col)*a/255,GetGValue(col)*a/255,GetBValue(col)*a/255));
                solidroundrect(cx-2-g,cy-2-g,cx+bw+2+g,cy+bh+2+g,rr+2+g,rr+2+g);
            }
        }
        setfillcolor(active?col:RGB(40,40,55));
        solidroundrect(cx,cy,cx+bw,cy+bh,rr,rr);
        setlinecolor(active?col2:RGB(80,80,100));
        roundrect(cx,cy,cx+bw,cy+bh,rr,rr);
        settextcolor(active?RGB(255,255,255):RGB(150,150,150));
        settextstyle(28,0,"Arial");
        outtextxy(cx+bw/2-40,cy+18,txt);
    }
    settextstyle(20,0,"Arial"); settextcolor(RGB(180,180,200));
    outtextxy(g_width/2-210,450, "<-  ->  to navigate     Enter to confirm");
}

void DrawSurvivalGame() {
    int camY = (int)g_camY;
    setfillcolor(RGB(200,220,255));
    FillRect(0,0,g_width,g_height);
    setfillcolor(RGB(255,0,0));
    FillRect(0,g_height-40,200,g_height);
    int firstVis=(MAP_HEIGHT-camY-g_height-100)/FLOOR_HEIGHT;
    if (firstVis<0) firstVis=0;
    int lastVis=(MAP_HEIGHT-camY+100)/FLOOR_HEIGHT;
    if (lastVis>FLOORS_TOTAL-1) lastVis=FLOORS_TOTAL-1;
    for (int f=firstVis;f<=lastVis;f++) {
        if (g_platforms[f].w>0 && g_platforms[f].trapStep<3) {
            int sx=g_platforms[f].x, sy=g_platforms[f].y-camY, sw=g_platforms[f].w, sh=g_platforms[f].h;
            int isTrap=g_platforms[f].trapStep>0;
            int isWarn=g_platforms[f].trapStep==2;
            COLORREF body, light, dark;
            if (isWarn) {
                body=RGB(200,80,80); light=RGB(240,120,120); dark=RGB(160,40,40);
            } else if (isTrap) {
                body=RGB(200,160,80); light=RGB(240,200,120); dark=RGB(160,120,40);
            } else {
                body=RGB(100,180,100); light=RGB(140,220,140); dark=RGB(60,140,60);
            }
            setfillcolor(body);
            FillRect(sx,sy,sx+sw,sy+sh);
            setfillcolor(light);
            FillRect(sx,sy,sx+sw,sy+6);
            setfillcolor(dark);
            FillRect(sx,sy+sh-4,sx+sw,sy+sh);
            FillRect(sx+sw-4,sy,sx+sw,sy+sh);
            settextcolor(isWarn?RGB(255,200,0):RGB(255,255,255));
            char fl[16];
            sprintf(fl,"F%d",f);
            settextstyle(18,0,"Arial");
            outtextxy(sx+12,sy+14,fl);
        }
    }
    for (int i=0;i<MAX_POTIONS;i++) {
        if (!g_potions[i].active) continue;
        int px=(int)g_potions[i].x, py=(int)g_potions[i].y-camY;
        setfillcolor(RGB(0,200,80));
        setlinecolor(RGB(0,255,120));
        ellipse(px-12,py-16,px+12,py+4);
        setfillcolor(RGB(0,255,120));
        FillRect(px-6,py-6,px+6,py+4);
        settextstyle(16,0,"Arial");
        setbkmode(TRANSPARENT);
        settextcolor(RGB(255,255,255));
        outtextxy(px-4,py-14,"+20");
    }
    for (int i=0;i<MAX_ENEMIES;i++) {
        if (!g_enemies[i].active) continue;
        int ex=(int)g_enemies[i].x, ey=(int)g_enemies[i].y-camY;
        int bob=(int)(sin(g_enemies[i].animFrame*0.15)*3);
        if (g_enemies[i].type==0) {
            COLORREF ec=RGB(200,50,50); setfillcolor(ec); setlinecolor(ec);
            ellipse(ex-16,ey-14+bob,ex+16,ey+8+bob);
            DrawCircle(ex,ey-18+bob,12);
            setfillcolor(RGB(255,200,100));
            DrawCircle(ex-5,ey-20+bob,3); DrawCircle(ex+5,ey-20+bob,3);
            setfillcolor(RGB(255,0,0));
            POINT lw[3]={{ex-16,ey-4+bob},{ex-26,ey-18+bob},{ex-12,ey-12+bob}};
            solidpolygon(lw,3);
            POINT rw[3]={{ex+16,ey-4+bob},{ex+26,ey-18+bob},{ex+12,ey-12+bob}};
            solidpolygon(rw,3);
        } else {
            COLORREF ec=RGB(150,50,200); setfillcolor(ec); setlinecolor(ec);
            ellipse(ex-18,ey-10+bob,ex+18,ey+10+bob);
            setfillcolor(RGB(100,30,150));
            POINT lw[3]={{ex-18,ey-4+bob},{ex-32,ey-16+bob},{ex-18,ey-12+bob}};
            solidpolygon(lw,3);
            POINT rw[3]={{ex+18,ey-4+bob},{ex+32,ey-16+bob},{ex+18,ey-12+bob}};
            solidpolygon(rw,3);
            setfillcolor(RGB(200,150,255));
            DrawCircle(ex,ey-12+bob,10);
            setfillcolor(RGB(255,50,50));
            DrawCircle(ex-3,ey-14+bob,2); DrawCircle(ex+3,ey-14+bob,2);
            setfillcolor(RGB(255,255,100));
            POINT hb[3]={{ex-4,ey-8+bob},{ex+4,ey-8+bob},{ex,ey-4+bob}};
            solidpolygon(hb,3);
            setfillcolor(RGB(255,100,100));
            POINT w1[3]={{ex-14,ey-2+bob},{ex-24,ey+6+bob},{ex-14,ey+4+bob}};
            solidpolygon(w1,3);
            POINT w2[3]={{ex+14,ey-2+bob},{ex+24,ey+6+bob},{ex+14,ey+4+bob}};
            solidpolygon(w2,3);
        }
        int hpW=(g_enemies[i].hp*30)/g_enemies[i].maxHp;
        setfillcolor(RGB(200,0,0));
        FillRect(ex-15,ey-30+bob,ex-15+hpW,ey-26+bob);
    }
    DrawCharacter(0,0);
    DrawBullets(0);
    setbkmode(TRANSPARENT);
    setfillcolor(0xB4000000);
    FillRect(0,0,200,130);
    settextstyle(18,0,"Arial");
    settextcolor(RGB(255,255,255));
    char buf[100];
    sprintf(buf,"HP: %d/%d",g_f[0].hp,g_f[0].maxHp);
    outtextxy(10,10,buf);
    settextcolor(RGB(255,215,0));
    sprintf(buf,"Floor: %d/%d",g_currentFloor,FLOORS_TOTAL);
    outtextxy(10,35,buf);
    int total = CalculateSurvivalScore();
    settextcolor(RGB(0,255,200));
    sprintf(buf,"Score: %d",total);
    outtextxy(10,60,buf);
    settextcolor(RGB(200,120,120));
    sprintf(buf,"Ground: %d  Fly: %d",g_groundKills,g_flyingKills);
    outtextxy(10,80,buf);
    settextcolor(RGB(150,150,150));
    outtextxy(10,105,"WASD move  J attack  K shoot  L dash  U skill");
}

void DrawSurvivalGameOver() {
    setfillcolor(RGB(0,0,0)); FillRect(0,0,g_width,g_height);
    setbkmode(TRANSPARENT);
    settextcolor(RGB(255,255,255));
    settextstyle(56,0,"Arial");
    if (g_gameWon) {
        settextcolor(RGB(255,215,0));
        outtextxy(g_width/2-200,g_height/2-140,"YOU WIN!");
        settextstyle(24,0,"Arial");
        settextcolor(RGB(200,255,200));
        outtextxy(g_width/2-120,g_height/2-80,"Floor 99 Cleared!");
    } else {
        settextcolor(RGB(255,50,50));
        outtextxy(g_width/2-140,g_height/2-140,"GAME OVER");
    }
    int total = CalculateSurvivalScore();
    settextstyle(22,0,"Arial"); settextcolor(RGB(255,255,255));
    char buf[200];
    sprintf(buf,"Score: %d  (Floor:%dx10 + Ground:%dx1 + Flying:%dx3)",
        total, g_currentFloor, g_groundKills, g_flyingKills);
    outtextxy(g_width/2-280,g_height/2-40,buf);
    settextstyle(20,0,"Arial"); settextcolor(RGB(255,215,0));
    outtextxy(g_width/2-100,g_height/2, "--- HIGH SCORES ---");
    settextcolor(RGB(200,200,255));
    for (int i=0;i<3;i++) {
        sprintf(buf,"#%d  %d",i+1,g_topScores[i]);
        outtextxy(g_width/2-50,g_height/2+30+i*30,buf);
    }
    settextstyle(20,0,"Arial"); settextcolor(RGB(200,200,200));
    outtextxy(g_width/2-90,g_height/2+130,"Press R to restart");
}
