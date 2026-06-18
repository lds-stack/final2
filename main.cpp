#include "game.h"

// 全局变量：窗口尺寸、角色、平台、子弹等
int g_width = WIN_W, g_height = WIN_H;
Fighter g_f[2];
Platform g_platforms[MAX_PLATFORMS];
Bullet g_bullets[MAX_BULLETS];
PowerBall g_powerBall;
IMAGE g_bg, g_bg_dangai, g_bg_snow;
int g_score[2], g_wins[2];
int g_gameOver, g_matchOver, g_selectTalent, g_selectMap;
int g_roundTimer, g_currentRound;
int g_zoomFrame, g_winner;
int g_charChoice[2], g_mapChoice, g_isPvC, g_selectMode;
int g_hoverChar[2];
int g_charRects[6][4];
int g_mapRects[3][4];
Trap g_traps[MAX_TRAPS];
char g_msg[100];
int g_paused = 0, g_pauseSelect = 0;
int g_survivalMode = 0;
double g_camX = 0, g_camY = 0;
int g_currentFloor = 0, g_gameWon = 0;
Enemy g_enemies[MAX_ENEMIES];
Potion g_potions[MAX_POTIONS];
int g_killScore = 0;
int g_groundKills = 0, g_flyingKills = 0;
int g_topScores[3] = {0,0,0};
int g_survivalWave = 0;
int g_lastPlatformY = 0;
int g_menuTimer = 0;
int g_stars[50][4];

// 主游戏循环
static void GameLoop() {
    BeginBatchDraw();
    DWORD lastTick = GetTickCount();
    while (1) {
        // ESC 按键处理：游戏中暂停，菜单中返回
        if (GetAsyncKeyState(VK_ESCAPE)<0) {
            PlayClick();
            int inGame = (!g_gameOver && !g_matchOver && !g_selectMap && !g_selectMode && !g_selectTalent) || g_survivalMode;
            if (inGame) {
                g_paused = !g_paused;
            } else {
                mciSendStringA("close battlemusic",NULL,0,NULL);
                mciSendStringA("close winmusic",NULL,0,NULL);
                InitGame();
            }
            Sleep(200);
        }
        // 暂停菜单逻辑
        if (g_paused) {
            if (GetAsyncKeyState(VK_LEFT)<0) { g_pauseSelect=0; PlayClick(); Sleep(200); }
            if (GetAsyncKeyState(VK_RIGHT)<0) { g_pauseSelect=1; PlayClick(); Sleep(200); }
            if (GetAsyncKeyState(VK_SPACE)<0) {
                PlayClick();
                if (g_pauseSelect==0) { g_paused=0; }
                else {
                    g_paused=0;
                    mciSendStringA("close battlemusic",NULL,0,NULL);
                    mciSendStringA("close winmusic",NULL,0,NULL);
                    InitGame();
                }
                Sleep(200);
            }
        }
        // 地图选择界面
        if (g_selectMap) {
            if (GetAsyncKeyState(VK_LEFT)<0) { g_mapChoice=(g_mapChoice+2)%3; PlayClick(); Sleep(200); }
            if (GetAsyncKeyState(VK_RIGHT)<0) { g_mapChoice=(g_mapChoice+1)%3; PlayClick(); Sleep(200); }
            if (GetAsyncKeyState(VK_RETURN)<0) {
                g_selectMap=0; g_selectMode=1; PlayClick(); Sleep(200);
            }
            if (MouseHit()) {
                MOUSEMSG msg = GetMouseMsg();
                if (msg.uMsg==WM_LBUTTONDOWN) {
                    for (int i=0;i<3;i++) {
                        if (msg.x>=g_mapRects[i][0] && msg.x<=g_mapRects[i][2] &&
                            msg.y>=g_mapRects[i][1] && msg.y<=g_mapRects[i][3]) {
                            g_mapChoice=i; g_selectMap=0; g_selectMode=1; PlayClick();
                        }
                    }
                }
            }
        // 模式选择界面（PvP / PvC / 生存模式）
        } else if (g_selectMode) {
            if (GetAsyncKeyState(VK_LEFT)<0||GetAsyncKeyState(VK_RIGHT)<0) {
                int key = GetAsyncKeyState(VK_LEFT)<0 ? -1 : 1;
                if (g_survivalMode) {
                    g_survivalMode = 0;
                    g_isPvC = (key == -1) ? 1 : 0;
                } else if (g_isPvC) {
                    if (key == -1) { g_isPvC = 0; }
                    else { g_survivalMode = 1; g_isPvC = 0; }
                } else {
                    if (key == -1) { g_survivalMode = 1; }
                    else { g_isPvC = 1; }
                }
                PlayClick(); Sleep(200);
            }
            if (GetAsyncKeyState(VK_RETURN)<0) {
                if (g_survivalMode) { g_selectMode=0; InitSurvival(); }
                else { g_selectMode=0; g_selectTalent=1; }
                PlayClick(); Sleep(200);
            }
            if (MouseHit()) {
                MOUSEMSG msg = GetMouseMsg();
                if (msg.uMsg==WM_LBUTTONDOWN) {
                    if (msg.x>=g_width/2-250 && msg.x<=g_width/2-30 &&
                        msg.y>=300 && msg.y<=380) { g_isPvC=0; g_survivalMode=0; g_selectMode=0; g_selectTalent=1; PlayClick(); }
                    if (msg.x>=g_width/2+0 && msg.x<=g_width/2+200 &&
                        msg.y>=300 && msg.y<=380) { g_isPvC=1; g_survivalMode=0; g_selectMode=0; g_selectTalent=1; PlayClick(); }
                    if (msg.x>=g_width/2-110 && msg.x<=g_width/2+110 &&
                        msg.y>=400 && msg.y<=470) { g_survivalMode=1; g_isPvC=0; g_selectMode=0; InitSurvival(); PlayClick(); }
                }
            }
        // 角色/天赋选择界面
        } else if (g_selectTalent) {
            g_hoverChar[0]=-1; g_hoverChar[1]=-1;
            if (MouseHit()) {
                MOUSEMSG msg = GetMouseMsg();
                for (int i=0;i<CHAR_COUNT;i++) {
                    if (msg.x>=g_charRects[i][0] && msg.x<=g_charRects[i][2] &&
                        msg.y>=g_charRects[i][1] && msg.y<=g_charRects[i][3]) {
                        g_hoverChar[0]=i; g_hoverChar[1]=i;
                        if (msg.uMsg==WM_LBUTTONDOWN) {
                            if (g_charChoice[0]==0) { g_charChoice[0]=i+1; g_f[0].charId=i; PlayClick(); }
                            else if (g_charChoice[1]==0 && !g_isPvC) { g_charChoice[1]=i+1; g_f[1].charId=i; PlayClick(); }
                        }
                    }
                }
            }
            int keys1[]={'1','2','3','4','5','6'};
            int keys2[]={VK_NUMPAD7,VK_NUMPAD8,VK_NUMPAD9,VK_NUMPAD4,VK_NUMPAD5,VK_NUMPAD6};
            for (int i=0;i<CHAR_COUNT;i++) {
                if (g_charChoice[0]==0&&GetAsyncKeyState(keys1[i])<0) {
                    g_charChoice[0]=i+1;
                    g_f[0].charId = i; PlayClick();
                }
                if (!g_isPvC && g_charChoice[1]==0&&GetAsyncKeyState(keys2[i])<0) {
                    g_charChoice[1]=i+1;
                    g_f[1].charId = i; PlayClick();
                }
            }
            if (g_charChoice[0]>0 && g_isPvC && g_charChoice[1]==0) {
                int aiChar = rand() % CHAR_COUNT;
                g_charChoice[1] = aiChar + 1;
                g_f[1].charId = aiChar;
            }
            if (g_charChoice[0]>0&&g_charChoice[1]>0) {
                g_selectTalent=0;
                InitFighter(&g_f[0],g_f[0].charId,0);
                InitFighter(&g_f[1],g_f[1].charId,1);
                mciSendStringA("open \"bgm/naruto.mp3\" alias battlemusic",NULL,0,NULL);
                mciSendStringA("play battlemusic repeat",NULL,0,NULL);
                mciSendStringA("setaudio battlemusic volume to 500",NULL,0,NULL);
            }
        // 生存模式游戏逻辑
        } else if (g_survivalMode) {
            if (!g_paused && !g_gameOver && !g_gameWon) {
                HandleInputSurvival(0);
                UpdateFighter(0,0);
                if (g_f[0].x<20) g_f[0].x=20;
                if (g_f[0].x>WIN_W-20) g_f[0].x=WIN_W-20;
                if (g_f[0].onPlatform) {
                    int fallY = (int)g_f[0].y - g_lastPlatformY;
                    if (fallY > FLOOR_HEIGHT * 10) {
                        int floors = fallY / FLOOR_HEIGHT;
                        g_f[0].hp -= 50 + (floors - 10) * 10;
                    }
                    g_lastPlatformY = (int)g_f[0].y;
                }
                UpdatePlatforms();
                UpdateEnemies();
                UpdatePotions();
                UpdateSurvivalBullets();
                UpdateTrapPlatforms();
                g_camY=g_f[0].y-g_height/2;
                if (g_camY<0) g_camY=0;
                if (g_camY>MAP_HEIGHT-g_height) g_camY=MAP_HEIGHT-g_height;
                g_currentFloor = FLOORS_TOTAL - (int)g_f[0].y / FLOOR_HEIGHT;
                if (g_currentFloor<1) g_currentFloor=1;
                if (g_currentFloor>=FLOORS_TOTAL) {
                    g_gameWon=1;
                    mciSendStringA("close battlemusic",NULL,0,NULL);
                    int sc = CalculateSurvivalScore();
                    for (int r=0;r<3;r++) { if (sc>g_topScores[r]) { for (int s=2;s>r;s--) g_topScores[s]=g_topScores[s-1]; g_topScores[r]=sc; break; } }
                    SaveHighScores();
                }
                DWORD now=GetTickCount();
                int elapsed=(int)((now-lastTick)/16);
                lastTick+=elapsed*16;
                if (elapsed>5) elapsed=5;
                while (elapsed-->0) {}
                if (g_f[0].hp<=0) {
                    g_gameOver=1; g_zoomFrame=0;
                    mciSendStringA("close battlemusic",NULL,0,NULL);
                    int sc = CalculateSurvivalScore();
                    for (int r=0;r<3;r++) { if (sc>g_topScores[r]) { for (int s=2;s>r;s--) g_topScores[s]=g_topScores[s-1]; g_topScores[r]=sc; break; } }
                    SaveHighScores();
                }
                if (g_f[0].y>MAP_HEIGHT+200) {
                    g_gameOver=1; g_zoomFrame=0;
                    mciSendStringA("close battlemusic",NULL,0,NULL);
                    int sc = CalculateSurvivalScore();
                    for (int r=0;r<3;r++) { if (sc>g_topScores[r]) { for (int s=2;s>r;s--) g_topScores[s]=g_topScores[s-1]; g_topScores[r]=sc; break; } }
                    SaveHighScores();
                }
            } else if (g_paused) { lastTick=GetTickCount(); }
            if ((g_gameOver||g_gameWon) && GetAsyncKeyState('R')<0) {
                g_gameOver=0; g_gameWon=0; g_survivalMode=0;
                mciSendStringA("close battlemusic",NULL,0,NULL);
                InitGame();
            }
        // 普通对战模式（PvP / PvC）
        } else if (!g_gameOver&&!g_matchOver) {
            if (!g_paused) {
                HandleInput(0,1);
                if (g_isPvC) AIControl(); else HandleInput(1,0);
                UpdatePlatforms();
                UpdatePowerBall();
                UpdateFighter(0,1);
                UpdateFighter(1,0);
                PushFighters();
                UpdateBullets();
                UpdateTraps();
                DWORD now=GetTickCount();
                int elapsed=(int)((now-lastTick)/16);
                lastTick+=elapsed*16;
                if (elapsed>5) elapsed=5;
                while (elapsed-->0) {
                    g_roundTimer--;
                    CheckPassiveRegen();
                }
                if (g_roundTimer<=0||g_f[0].hp<=0||g_f[1].hp<=0) {
                    if (!g_gameOver) {
                        g_gameOver=1; g_zoomFrame=0;
                        if (g_f[0].hp>0&&g_f[1].hp<=0) { g_wins[0]++; g_winner=1; }
                        else if (g_f[1].hp>0&&g_f[0].hp<=0) { g_wins[1]++; g_winner=2; }
                        else if (g_f[0].hp>g_f[1].hp) { g_wins[0]++; g_winner=1; }
                        else if (g_f[1].hp>g_f[0].hp) { g_wins[1]++; g_winner=2; }
                        mciSendStringA("close battlemusic",NULL,0,NULL);
                        mciSendStringA("close winmusic",NULL,0,NULL);
                        mciSendStringA("open \"bgm/win.mp3\" alias winmusic",NULL,0,NULL);
                        mciSendStringA("play winmusic",NULL,0,NULL);
                    }
                }
            } else {
                lastTick = GetTickCount();
            }
        }
        // 游戏结束/比赛结束逻辑
        if (g_gameOver && !g_survivalMode) {
            g_zoomFrame++;
            if (g_wins[0]>=2||g_wins[1]>=2) {
                g_matchOver=1;
            } else if (GetAsyncKeyState('R')<0) {
                mciSendStringA("close winmusic",NULL,0,NULL);
                mciSendStringA("close battlemusic",NULL,0,NULL);
                mciSendStringA("open \"bgm/naruto.mp3\" alias battlemusic",NULL,0,NULL);
                mciSendStringA("play battlemusic repeat",NULL,0,NULL);
                mciSendStringA("setaudio battlemusic volume to 500",NULL,0,NULL);
                g_currentRound++;
                lastTick=GetTickCount();
                InitFighter(&g_f[0],g_f[0].charId,0);
                InitFighter(&g_f[1],g_f[1].charId,1);
                g_roundTimer=3600;
                g_gameOver=0;
            }
        }
        if (!g_survivalMode && GetAsyncKeyState('R')<0&&g_matchOver) {
            mciSendStringA("close winmusic",NULL,0,NULL);
            mciSendStringA("close battlemusic",NULL,0,NULL);
            InitGame();
        }
        {
            RECT rc; GetClientRect(GetHWnd(),&rc);
            if (rc.right!=g_width||rc.bottom!=g_height) { g_width=rc.right; g_height=rc.bottom; }
        }
        g_menuTimer++;
        // 绘制画面：根据当前状态绘制对应界面
        cleardevice();
        if (g_selectMap) DrawMapSelect();
        else if (g_selectMode) DrawModeSelect();
        else if (g_selectTalent) DrawTalentScreen();
        else if (g_survivalMode) {
            DrawSurvivalGame();
            if (g_gameOver || g_gameWon) DrawSurvivalGameOver();
            if (g_paused) {
                setfillcolor(0x80000000);
                FillRect(0,0,g_width,g_height);
                settextstyle(48,0,"Arial");
                setbkmode(TRANSPARENT);
                settextcolor(RGB(255,255,255));
                outtextxy(g_width/2-100,g_height/2-100,"PAUSED");
                int bw=200,bh=55,by=g_height/2;
                int bx1=g_width/2-20-bw, bx2=g_width/2+20;
                setfillcolor(g_pauseSelect==0?RGB(0,120,200):RGB(50,50,70));
                setlinecolor(g_pauseSelect==0?RGB(0,180,255):RGB(100,100,120));
                FillRect(bx1,by,bx1+bw,by+bh); rectangle(bx1,by,bx1+bw,by+bh);
                settextstyle(24,0,"Arial");
                settextcolor(g_pauseSelect==0?RGB(255,255,255):RGB(150,150,150));
                outtextxy(bx1+40,by+14,"Continue");
                setfillcolor(g_pauseSelect==1?RGB(200,50,50):RGB(50,50,70));
                setlinecolor(g_pauseSelect==1?RGB(255,80,80):RGB(100,100,120));
                FillRect(bx2,by,bx2+bw,by+bh); rectangle(bx2,by,bx2+bw,by+bh);
                settextcolor(g_pauseSelect==1?RGB(255,255,255):RGB(150,150,150));
                outtextxy(bx2+18,by+14,"Quit to Menu");
                settextstyle(18,0,"Arial");
                settextcolor(RGB(200,200,200));
                outtextxy(g_width/2-170,by+70,"Use ← → to select, Space to confirm");
            }
        }
        else if (g_gameOver) { DrawGame(); DrawGameOver(); }
        else {
            DrawGame();
            if (g_paused) {
                setfillcolor(0x80000000);
                FillRect(0,0,g_width,g_height);
                settextstyle(48,0,"Arial");
                setbkmode(TRANSPARENT);
                settextcolor(RGB(255,255,255));
                outtextxy(g_width/2-100,g_height/2-100,"PAUSED");
                int bw=200,bh=55,by=g_height/2;
                int bx1=g_width/2-20-bw, bx2=g_width/2+20;
                setfillcolor(g_pauseSelect==0?RGB(0,120,200):RGB(50,50,70));
                setlinecolor(g_pauseSelect==0?RGB(0,180,255):RGB(100,100,120));
                FillRect(bx1,by,bx1+bw,by+bh); rectangle(bx1,by,bx1+bw,by+bh);
                settextstyle(24,0,"Arial");
                settextcolor(g_pauseSelect==0?RGB(255,255,255):RGB(150,150,150));
                outtextxy(bx1+40,by+14,"Continue");
                setfillcolor(g_pauseSelect==1?RGB(200,50,50):RGB(50,50,70));
                setlinecolor(g_pauseSelect==1?RGB(255,80,80):RGB(100,100,120));
                FillRect(bx2,by,bx2+bw,by+bh); rectangle(bx2,by,bx2+bw,by+bh);
                settextcolor(g_pauseSelect==1?RGB(255,255,255):RGB(150,150,150));
                outtextxy(bx2+18,by+14,"Quit to Menu");
                settextstyle(18,0,"Arial");
                settextcolor(RGB(200,200,200));
                outtextxy(g_width/2-170,by+70,"Use ← → to select, Space to confirm");
            }
        }
        FlushBatchDraw();
        Sleep(16);
    }
    EndBatchDraw();
}

// 程序入口
int main() {
    srand((unsigned)time(NULL));
    {
        char exePath[260];
        GetModuleFileNameA(NULL,exePath,260);
        char* ls=strrchr(exePath,'\\');
        if(ls){*ls=0;SetCurrentDirectoryA(exePath);}
    }
    initgraph(g_width,g_height); // 初始化图形窗口
    loadimage(&g_bg,"map/bg.png",1200,700,true);
    loadimage(&g_bg_dangai,"map/dangai.png",1200,700,true);
    loadimage(&g_bg_snow,"map/snowfield.png",1200,700,true);
    {
        HWND hwnd=GetHWnd();
        SetWindowLong(hwnd,GWL_STYLE,GetWindowLong(hwnd,GWL_STYLE)|WS_THICKFRAME|WS_MAXIMIZEBOX);
        SetWindowPos(hwnd,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_FRAMECHANGED);
    }
    LoadSprites(); // 加载精灵图
    for (int i = 0; i < 50; i++) {
        g_stars[i][0] = rand() % 1200;
        g_stars[i][1] = rand() % 700;
        g_stars[i][2] = (rand() % 3) + 1;
        g_stars[i][3] = (rand() % 60) + 20;
    }
    InitGame();
    GameLoop(); // 进入游戏主循环
    closegraph();
    return 0;
}
