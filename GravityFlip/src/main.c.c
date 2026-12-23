#include "raylib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define SW   960
#define SH   620
#define FPS  60

#define GRAV_0   0.22f
#define GRAV_1   0.32f
#define GRAV_2   0.45f
#define MOVE_0   3.5f
#define MOVE_1   4.2f
#define MOVE_2   5.0f
#define MAX_FALL 9.0f

#define TILE 40
#define COLS (SW/TILE)
#define ROWS (SH/TILE)

#define MAX_STARS      24
#define MAX_SPIKES     24
#define MAX_PLATFORMS  60
#define MAX_PARTICLES  100
#define MAX_USERS      20
#define MAX_CHAT       30
#define CHAT_LEN       80
#define NAME_LEN       32
#define PASS_LEN       32
#define SAVE_FILE      "gravdata.dat"

#define BG_STAR_N   120
#define BG_OBJ_N    18

#define SPIKE_H   18
#define SPIKE_W   14

#define C_BG       CLITERAL(Color){ 4,  4, 16,255}
#define C_PLAT     CLITERAL(Color){ 55,175,115,255}
#define C_WALL     CLITERAL(Color){ 35,110, 75,255}
#define C_PLAYER   CLITERAL(Color){100,205,255,255}
#define C_PLAYER2  CLITERAL(Color){ 55,135,215,255}
#define C_STAR     CLITERAL(Color){255,218, 48,255}
#define C_SPIKE    CLITERAL(Color){215, 55, 55,255}
#define C_DOOR_OFF CLITERAL(Color){ 80, 80, 80,200}
#define C_DOOR_ON  CLITERAL(Color){ 75,255,175,255}
#define C_PANEL    CLITERAL(Color){ 20, 15, 45,230}
#define C_ACCENT   CLITERAL(Color){ 80,160,255,255}
#define C_GREEN    CLITERAL(Color){ 60,220,130,255}
#define C_RED      CLITERAL(Color){220, 70, 70,255}
#define C_GOLD     CLITERAL(Color){255,200, 40,255}
#define C_LOCKED   CLITERAL(Color){ 80, 80,100,255}

typedef enum {
    S_LOGIN, S_REGISTER, S_HOME, S_THEMESEL, S_COUNTDOWN,
    S_PLAYING, S_DEAD, S_LEVELWIN, S_GAMEOVER,
    S_LEADERBOARD, S_INSTRUCTIONS, S_CHAT, S_THEMEGUIDE
} GState;

#define NUM_THEMES 3

typedef struct {
    char name[NAME_LEN];
    char username[NAME_LEN];
    char password[PASS_LEN];
    int  highScore[NUM_THEMES];
    int  themeDone[NUM_THEMES];
    int  totalDeaths[NUM_THEMES];
    int  savedLevel[NUM_THEMES];
    int  savedScore[NUM_THEMES];
    int  savedDeaths[NUM_THEMES];
} UserRecord;

typedef struct {
    char username[NAME_LEN];
    char msg[CHAT_LEN];
    char timestamp[16];
} ChatMsg;

typedef struct {
    float x,y,w,h,vx,vy;
    bool  gravDown,onGround;
    int   flipCool;
    float trailX[14],trailY[14];
    int   trailHead;
} Player;

typedef struct { float x,y,w,h; bool solid; Color col; } Platform;
typedef struct { float x,y,r;   bool collected; float pulse; } Star;

typedef struct {
    float x,y,size;
    bool  faceUp;
    float hx,hy,hw,hh;
} Spike;

typedef struct { float x,y,w,h; } Door;
typedef struct {
    float x,y,vx,vy,life,maxLife,size;
    Color col;
} Particle;

typedef struct {
    float x,y,vx,vy,size,rot,rotV;
    int   shape;
    Color col;
    float alpha;
} BgObj;

typedef struct {
    float x,y,size,twinkle;
    unsigned char brightness;
} BgStar;

/* ── Unified map-loader context ──────────────────────────────────── */
typedef struct {
    /* arena offset/scale for demo; zero offsets + TILE scale = main game */
    float ox, oy;   /* pixel origin of tile (0,0)  */
    int   tile;     /* tile size in pixels          */
    int   cols, rows;
    /* output arrays (caller-supplied) */
    Platform *plats;  int *platCnt;  int maxPlats;
    Star     *stars;  int *starCnt;  int maxStars;
    Spike    *spikes; int *spikeCnt; int maxSpikes;
    Door     *door;
    Player   *player; /* may be NULL for demo (sets px/py instead) */
    float    *px, *py; /* used when player==NULL */
    float    *trailX; int trailLen; /* trail arrays */
    float    *trailY;
    int      *trailHead;
} LevelCtx;

static BgStar bgStars[BG_STAR_N];
static BgObj  bgObjs[BG_OBJ_N];
static float  bgTime=0;

static const char* maps[NUM_THEMES][3][ROWS] = {
  {
    { "########################",
      "#                      #",
      "#   *         *        #",
      "#                      #",
      "#     PPPPPP    PPPP   #",
      "#                      #",
      "#@        *            #",
      "#PPPP          PPPPPP  #",
      "#                      #",
      "#        *    ^        #",
      "#   PPPPPP             #",
      "#  ^           PPPP    #",
      "#   *                  #",
      "#                  D   #",
      "########################" },
    { "########################",
      "#   *      *           #",
      "#                      #",
      "#PPPP   PPPP   PPPP    #",
      "#             *        #",
      "#   ^      ^           #",
      "# PPPPPPPPPPPPPPPP     #",
      "#@                     #",
      "#  *   ^       ^   *   #",
      "#PPPP   PPP   PPP  PP  #",
      "#                      #",
      "#       *    *         #",
      "#  PP        PPP   PP  #",
      "#       ^          D   #",
      "########################" },
    { "########################",
      "#  v   v   v   v   v   #",
      "#                      #",
      "#PP  PP  PP  PP  PP    #",
      "#  *    *    *    *    #",
      "#    ^    ^    ^       #",
      "#@PPP  PPP  PPP  PP   #",
      "#                      #",
      "#  v    v    v    v    #",
      "#PPP  PPP  PPP  PPP   #",
      "#    *    *    *       #",
      "#  ^   ^   ^   ^       #",
      "#PP  PP  PP  PP  PP   #",
      "#                  D   #",
      "########################" },
  },
  {
    { "########################",
      "# v  v  *  v  v  *    #",
      "#                      #",
      "#PP  PPPP  PPPP  PP    #",
      "#  *    ^    ^    *    #",
      "#    PPPP  PPPP        #",
      "#@  ^    *    *    ^   #",
      "#PPPP  PPPP  PPPP  PP  #",
      "#  *    ^    ^    *    #",
      "#    PP    PP    PP    #",
      "#  ^    *    *    ^    #",
      "#PP  PPPP  PPPP  PP    #",
      "#    v  v    v  v      #",
      "#                  D   #",
      "########################" },
    { "########################",
      "#* v * v * v * v * v  #",
      "#  PP  PP  PP  PP  PP  #",
      "#^    ^    ^    ^    ^ #",
      "#  *    *    *    *    #",
      "#PP  PP  PP  PP  PP    #",
      "#@  ^    ^    ^    ^   #",
      "#    *    *    *    *  #",
      "#  PP  PP  PP  PP  PP  #",
      "#^    ^    ^    ^    ^ #",
      "#  v    v    v    v    #",
      "#PP  PP  PP  PP  PP    #",
      "#    *    *    *    *  #",
      "#   ^    ^    ^    D   #",
      "########################" },
    { "########################",
      "#  v   v   v   v   v  #",
      "#                      #",
      "#PP  PP  PP  PP  PP    #",
      "#  *    *    *    *    #",
      "#    ^    ^    ^    ^  #",
      "#@  PP  PP  PP  PP     #",
      "#                      #",
      "#  v    v    v    v    #",
      "#PP  PP  PP  PP  PP    #",
      "#    *    *    *    *  #",
      "#  ^   ^   ^   ^   ^  #",
      "#PP  PP  PP  PP  PP    #",
      "#                  D   #",
      "########################" },
  },
  {
    { "########################",
      "#v*v*v*v*v*v*v*v*v*v* #",
      "#PP PP PP PP PP PP PP  #",
      "#*^*^*^*^*^*^*^*^*^*^ #",
      "# PP PP PP PP PP PP PP #",
      "#^v^v^v^v^v^v^v^v^v^v #",
      "#@PP PP PP PP PP PP    #",
      "#*v*v*v*v*v*v*v*v*v*v #",
      "#PP PP PP PP PP PP PP  #",
      "#^*^*^*^*^*^*^*^*^*^* #",
      "# PP PP PP PP PP PP PP #",
      "#v^v^v^v^v^v^v^v^v^v^ #",
      "#  PP PP PP PP PP PP   #",
      "#*v*v*v*v*v*v*v*v* D  #",
      "########################" },
    { "########################",
      "#^v^v*^v^v*^v^v*^v^v* #",
      "#PP  PP  PP  PP  PP    #",
      "#*^*v*^*v*^*v*^*v*^*v #",
      "# PP  PP  PP  PP  PP   #",
      "#v*v^v*v^v*v^v*v^v*v^ #",
      "#@PP  PP  PP  PP  PP   #",
      "#^v^*^v^*^v^*^v^*^v^* #",
      "#PP  PP  PP  PP  PP    #",
      "#*v*^*v*^*v*^*v*^*v*^ #",
      "# PP  PP  PP  PP  PP   #",
      "#v^v*v^v*v^v*v^v*v^v* #",
      "#  PP  PP  PP  PP  PP  #",
      "#^v^v*^v^v*^v^v*^  D  #",
      "########################" },
    { "########################",
      "#*^v*^v*^v*^v*^v*^v*^ #",
      "#PP PP PP PP PP PP PP  #",
      "#v*^v*^v*^v*^v*^v*^v* #",
      "# PP PP PP PP PP PP PP #",
      "#^v*^v*^v*^v*^v*^v*^v #",
      "#@PP PP PP PP PP PP    #",
      "#*^v*^v*^v*^v*^v*^v*^ #",
      "#PP PP PP PP PP PP PP  #",
      "#v*^v*^v*^v*^v*^v*^v* #",
      "# PP PP PP PP PP PP PP #",
      "#^v*^v*^v*^v*^v*^v*^v #",
      "#  PP PP PP PP PP PP   #",
      "#v*^v*^v*^v*^v*^v  D  #",
      "########################" },
  },
};

static const char* themeNames[NUM_THEMES] = {
    "LUNAR DRIFT", "SOLAR SURGE", "VOID DESCENT"
};
static const char* themeDesc[NUM_THEMES] = {
    "Low gravity moon vibes\nBeginner-friendly",
    "Solar flares & pressure\nFor experienced pilots",
    "Black hole intensity\nOnly the brave survive"
};
static Color themeColors[NUM_THEMES] = {
    {100,200,255,255},
    {255,160, 50,255},
    {180, 60,255,255},
};

static GState gState;
static int    theme;
static int    currentLevel;
static Player player;
static Platform  platforms[MAX_PLATFORMS];
static Star      stars[MAX_STARS];
static Spike     spikes[MAX_SPIKES];
static Door      door;
static Particle  particles[MAX_PARTICLES];
static int       platCnt,starCnt,spikeCnt;
static int       starsGot,totalStars;
static int       sessionScore,deathCount;
static float     bgScroll;

static float countdownTimer;
static int   countdownVal;

static UserRecord users[MAX_USERS];
static int        userCount   = 0;
static int        loggedInIdx = -1;

static ChatMsg chatLog[MAX_CHAT];
static int     chatCount    = 0;
static char    chatInput[CHAT_LEN] = {0};
static int     chatInputLen = 0;
static bool    chatActive   = false;
static int     chatScroll   = 0;

static char loginUser[NAME_LEN]={0}; static int loginUserLen=0;
static char loginPass[PASS_LEN]={0}; static int loginPassLen=0;
static int  loginField=0;

static char regName[NAME_LEN]={0};  static int regNameLen=0;
static char regUser[NAME_LEN]={0};  static int regUserLen=0;
static char regPass[PASS_LEN]={0};  static int regPassLen=0;
static int  regField=0;

static char  statusMsg[128]={0};
static float statusTimer=0;

static float demoTimer=0;
static float demoPX=200,demoPY=300,demoPVY=0;
static bool  demoGravDown=true;

static int homeSelected=0;

static Sound sndClick,sndStar,sndDie,sndFlip,sndWin;
static bool  soundReady=false;
static float masterVolume=0.7f;
static bool  showVolume=false;

/* ── Demo arena state ────────────────────────────────────────────── */
#define DA_X    490
#define DA_Y     44
#define DA_W    458
#define DA_H    532
#define DA_TILE  26
#define DA_COLS (DA_W/DA_TILE)
#define DA_ROWS (DA_H/DA_TILE)
#define DA_MAX_PLAT  80
#define DA_MAX_STAR  12
#define DA_MAX_SPIKE 16
#define DA_MAX_PART  60

static const char* daMaps[3][DA_ROWS] = {
  { "#################",
    "#               #",
    "#  *     *      #",
    "#               #",
    "#  PPPP   PPP   #",
    "#               #",
    "#@              #",
    "# PPPP          #",
    "#        *      #",
    "#    PPP   ^    #",
    "#               #",
    "#  *        *   #",
    "#     PPPP      #",
    "#  ^            #",
    "#               #",
    "# PPP    PPP    #",
    "#               #",
    "#  *    *   *   #",
    "#           D   #",
    "#################" },
  { "#################",
    "# v  v  *  v  v #",
    "#               #",
    "# PP  PPP  PPP  #",
    "#  *   ^    ^   #",
    "#  PPP  PPP     #",
    "#@   ^  *   ^   #",
    "# PPP  PPP  PPP #",
    "#  *   ^    ^   #",
    "#   PP   PP     #",
    "#  ^  *   *  ^  #",
    "# PP  PPP  PPP  #",
    "#   v    v    v #",
    "#               #",
    "# PPP   PPP     #",
    "#  ^  *  ^  *   #",
    "#               #",
    "# PP  PP  PP    #",
    "#            D  #",
    "#################" },
  { "#################",
    "#v*v*v*v*v*v*v* #",
    "#PP PP PP PP PP #",
    "#*^*^*^*^*^*^*^ #",
    "# PP PP PP PP P #",
    "#^v^v^v^v^v^v^v #",
    "#@PP PP PP PP   #",
    "#*v*v*v*v*v*v*v #",
    "#PP PP PP PP PP #",
    "#^*^*^*^*^*^*^* #",
    "# PP PP PP PP P #",
    "#v^v^v^v^v^v^v^ #",
    "#  PP PP PP PP  #",
    "#*v*v*v*v*v*v*  #",
    "# PP PP PP PP   #",
    "#^*^*^*^*^*^*^  #",
    "#  PP PP PP     #",
    "#v*v*v*v*v*v    #",
    "#            D  #",
    "#################" }
};

static int    daTheme     = 0;
static bool   daActive    = false;
static bool   daInitDone  = false;
static int    daPlatCnt, daStarCnt, daSpikeCnt;
static Platform daPlats [DA_MAX_PLAT];
static Star     daStars [DA_MAX_STAR];
static Spike    daSpikes[DA_MAX_SPIKE];
static Particle daParts [DA_MAX_PART];
static Door     daDoor;
static int     daStarsGot, daTotalStars;
static int     daDeaths, daScore;
static bool    daWon;
static float   daPX,daPY,daPVX,daPVY;
static bool    daPGravDown;
static int     daPFlipCool;
static float   daTrX[10], daTrY[10]; static int daTrHead;
static float   daFlashTimer=0;
static float   daWinTimer=0;

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   HELPERS
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static inline bool  RectHit(float ax,float ay,float aw,float ah,
                             float bx,float by,float bw,float bh){
    return ax<bx+bw&&ax+aw>bx&&ay<by+bh&&ay+ah>by;
}
static inline float Cf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static inline bool  BtnHit(float bx,float by,float bw,float bh){
    Vector2 mp=GetMousePosition();
    return IsMouseButtonPressed(MOUSE_LEFT_BUTTON)&&
           mp.x>=bx&&mp.x<=bx+bw&&mp.y>=by&&mp.y<=by+bh;
}
/* Centred text helper — eliminates 40+ repeated SW/2-MeasureText/2 patterns */
static inline void DrawCT(const char* t,int cx,int y,int fs,Color c){
    DrawText(t,cx-MeasureText(t,fs)/2,y,fs,c);
}
static void SetStatus(const char* m){ strncpy(statusMsg,m,127); statusTimer=3.0f; }
static void GetTime12(char* buf){
    time_t t=time(NULL); struct tm* tm=localtime(&t);
    sprintf(buf,"%02d:%02d",tm->tm_hour,tm->tm_min);
}
static int FindUser(const char* u){
    for(int i=0;i<userCount;i++)
        if(strcmp(users[i].username,u)==0) return i;
    return -1;
}
static float ThemeGrav(int t){return t==0?GRAV_0:t==1?GRAV_1:GRAV_2;}
static float ThemeSpeed(int t){return t==0?MOVE_0:t==1?MOVE_1:MOVE_2;}
static bool ThemeUnlocked(int t){
    if(t==0) return true;
    if(t==1) return (loggedInIdx>=0 && users[loggedInIdx].themeDone[0]);
    if(t==2) return (loggedInIdx>=0 && users[loggedInIdx].themeDone[1]);
    return false;
}
static void SaveRunProgress(void){
    if(loggedInIdx<0) return;
    UserRecord* u=&users[loggedInIdx];
    u->savedLevel[theme]=currentLevel; u->savedScore[theme]=sessionScore;
    u->savedDeaths[theme]=deathCount;
}
static void ClearRunProgress(void){
    if(loggedInIdx<0) return;
    UserRecord* u=&users[loggedInIdx];
    u->savedLevel[theme]=u->savedScore[theme]=u->savedDeaths[theme]=0;
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   BACKGROUND
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static void InitBgObjects(void){
    for(int i=0;i<BG_STAR_N;i++){
        bgStars[i].x=(float)GetRandomValue(0,SW);
        bgStars[i].y=(float)GetRandomValue(0,SH);
        bgStars[i].size=(float)GetRandomValue(1,3)*0.5f;
        bgStars[i].twinkle=(float)GetRandomValue(0,628)/100.0f;
        bgStars[i].brightness=(unsigned char)GetRandomValue(120,255);
    }
    Color objCols[6]={
        {80,120,200,180},{120,60,200,160},{60,200,160,150},
        {200,180,60,140},{180,60,120,160},{100,160,255,130}
    };
    for(int i=0;i<BG_OBJ_N;i++){
        bgObjs[i].x=(float)GetRandomValue(-100,SW+100);
        bgObjs[i].y=(float)GetRandomValue(-100,SH+100);
        bgObjs[i].vx=(float)(GetRandomValue(-30,30))/100.0f;
        bgObjs[i].vy=(float)(GetRandomValue(-20,20))/100.0f - 0.08f;
        bgObjs[i].size=(float)GetRandomValue(8,32);
        bgObjs[i].rot=0;
        bgObjs[i].rotV=(float)(GetRandomValue(-20,20))/400.0f;
        bgObjs[i].shape=GetRandomValue(0,4);
        bgObjs[i].col=objCols[GetRandomValue(0,5)];
        bgObjs[i].alpha=(float)GetRandomValue(40,160)/255.0f;
    }
}
static void UpdateBgObjects(float dt){
    bgTime+=dt;
    for(int i=0;i<BG_STAR_N;i++) bgStars[i].twinkle+=dt*2.0f;
    for(int i=0;i<BG_OBJ_N;i++){
        bgObjs[i].x+=bgObjs[i].vx; bgObjs[i].y+=bgObjs[i].vy;
        bgObjs[i].rot+=bgObjs[i].rotV;
        if(bgObjs[i].y<-120) bgObjs[i].y=(float)(SH+60);
        if(bgObjs[i].y>SH+120) bgObjs[i].y=-60;
        if(bgObjs[i].x<-120) bgObjs[i].x=(float)(SW+60);
        if(bgObjs[i].x>SW+120) bgObjs[i].x=-60;
    }
}
static void DrawBgObject(int i){
    BgObj* o=&bgObjs[i];
    Color c=o->col; c.a=(unsigned char)(o->alpha*180);
    float s=o->size,cx=o->x,cy=o->y;
    #define RX(dx,dy) (cx+(dx)*cosf(o->rot)-(dy)*sinf(o->rot))
    #define RY(dx,dy) (cy+(dx)*sinf(o->rot)+(dy)*cosf(o->rot))
    switch(o->shape){
        case 0: DrawCircle((int)cx,(int)cy,(int)(s*0.7f),c);
                { Color gc=c; gc.a/=3; DrawCircle((int)cx,(int)cy,(int)s,gc); } break;
        case 1: DrawRing((Vector2){cx,cy},s*0.55f,s*0.8f,0,360,24,c); break;
        case 2: DrawLineEx((Vector2){RX(-s,0),RY(-s,0)},(Vector2){RX(s,0),RY(s,0)},2,c);
                DrawLineEx((Vector2){RX(0,-s),RY(0,-s)},(Vector2){RX(0,s),RY(0,s)},2,c); break;
        case 3: DrawPoly((Vector2){cx,cy},4,s*0.75f,o->rot*RAD2DEG,c); break;
        case 4: DrawPoly((Vector2){cx,cy},6,s*0.7f,o->rot*RAD2DEG,c); break;
    }
    #undef RX
    #undef RY
}
static void DrawSpaceBg(void){
    ClearBackground(C_BG);
    for(int i=0;i<BG_STAR_N;i++){
        float tw=0.5f+0.5f*sinf(bgStars[i].twinkle);
        unsigned char br=(unsigned char)(bgStars[i].brightness*tw);
        Color sc={br,br,(unsigned char)(br>20?br-20:0),255};
        if(bgStars[i].size>1.2f){
            Color gc=sc; gc.a=80;
            DrawLineEx((Vector2){bgStars[i].x-3,bgStars[i].y},
                       (Vector2){bgStars[i].x+3,bgStars[i].y},1,gc);
            DrawLineEx((Vector2){bgStars[i].x,bgStars[i].y-3},
                       (Vector2){bgStars[i].x,bgStars[i].y+3},1,gc);
        }
        DrawCircle((int)bgStars[i].x,(int)bgStars[i].y,(int)bgStars[i].size,sc);
    }
    for(int i=0;i<BG_OBJ_N;i++) DrawBgObject(i);
    DrawCircleGradient((Vector2){SW/4.0f,SH*3/4.0f},220.0f,
                       CLITERAL(Color){20,10,50,60},CLITERAL(Color){0,0,0,0});
    DrawCircleGradient((Vector2){SW*3/4.0f,SH/4.0f},200.0f,
                       CLITERAL(Color){10,30,50,55},CLITERAL(Color){0,0,0,0});
    DrawCircleGradient((Vector2){SW/2.0f,SH/2.0f},280.0f,
                       CLITERAL(Color){8,8,30,40},CLITERAL(Color){0,0,0,0});
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   AUDIO
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static Sound MakeToneWave(float freq,float dur,float vol,int waveType){
    int sr=44100; int n=(int)(sr*dur);
    short* s=(short*)malloc(n*sizeof(short));
    for(int i=0;i<n;i++){
        float t=(float)i/sr;
        float att=0.06f,rel=0.25f,e;
        if(i<att*sr) e=(float)i/(att*sr);
        else if(i>(n-rel*sr)) e=(float)(n-i)/(rel*sr);
        else e=1.0f;
        float v=0;
        switch(waveType){
            case 0: v=0.50f*sinf(2*PI*freq*t)+0.25f*sinf(4*PI*freq*t)
                     +0.15f*sinf(6*PI*freq*t)+0.07f*sinf(8*PI*freq*t)
                     +0.03f*sinf(10*PI*freq*t); break;
            case 1: v=sinf(2*PI*freq*t)*(0.8f+0.2f*sinf(2*PI*5.5f*t)); break;
            case 2: { float ph=fmodf(freq*t,1.0f); v=ph<0.5f?4*ph-1:3-4*ph; } break;
            case 3: { float d=expf(-3.0f*t/dur);
                      v=sinf(2*PI*freq*t)*d+0.3f*sinf(4*PI*freq*t)*d*0.7f; } break;
        }
        s[i]=(short)(v*e*vol*32767*0.85f);
    }
    Wave w={0}; w.frameCount=n; w.sampleRate=sr; w.sampleSize=16; w.channels=1; w.data=s;
    Sound snd=LoadSoundFromWave(w); free(s); return snd;
}
static Sound MakeTone(float freq,float dur,float vol){
    return MakeToneWave(freq,dur,vol,0);
}
static void InitSounds(void){
    InitAudioDevice();
    sndClick=MakeTone(440,0.08f,0.4f);
    sndStar =MakeTone(880,0.15f,0.5f);
    sndDie  =MakeToneWave(180,0.35f,0.6f,2);
    sndFlip =MakeToneWave(660,0.12f,0.4f,3);
    sndWin  =MakeToneWave(1046,0.5f,0.6f,3);
    soundReady=true;
}
static void PlaySFX(Sound s){
    if(!soundReady) return;
    SetSoundVolume(s,masterVolume); PlaySound(s);
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   SAVE / LOAD
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static void SaveData(void){
    FILE* f=fopen(SAVE_FILE,"wb"); if(!f) return;
    fwrite(&userCount,sizeof(int),1,f);
    fwrite(users,sizeof(UserRecord),userCount,f);
    fwrite(&chatCount,sizeof(int),1,f);
    fwrite(chatLog,sizeof(ChatMsg),chatCount,f);
    fclose(f);
}
static void LoadData(void){
    FILE* f=fopen(SAVE_FILE,"rb");
    if(!f){userCount=0;chatCount=0;return;}
    fread(&userCount,sizeof(int),1,f); if(userCount>MAX_USERS)userCount=MAX_USERS;
    fread(users,sizeof(UserRecord),userCount,f);
    fread(&chatCount,sizeof(int),1,f); if(chatCount>MAX_CHAT)chatCount=MAX_CHAT;
    fread(chatLog,sizeof(ChatMsg),chatCount,f);
    fclose(f);
}
static void UpdateLeaderboard(void){
    if(loggedInIdx<0) return;
    UserRecord* u=&users[loggedInIdx];
    int penalty=deathCount*50;
    int netScore=sessionScore-penalty; if(netScore<0)netScore=0;
    if(netScore>u->highScore[theme]) u->highScore[theme]=netScore;
    u->totalDeaths[theme]+=deathCount;
    SaveData();
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   UNIFIED PARTICLE SYSTEM
   Both main game and demo arena share one pool.
   Spawn with SpawnPart(); arena offset not needed — particles use
   absolute screen coords in both cases.
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static void SpawnPart(float x,float y,Color c,int n){
    for(int i=0;i<n;i++)
        for(int j=0;j<MAX_PARTICLES;j++)
            if(particles[j].life<=0){
                particles[j]=(Particle){x,y,
                    GetRandomValue(-80,80)/35.0f,
                    GetRandomValue(-80,80)/35.0f,
                    (float)GetRandomValue(22,55),0,
                    (float)GetRandomValue(3,7),c};
                particles[j].maxLife=particles[j].life; break;
            }
}
static void DaSpawnPart(float x,float y,Color c,int n){
    /* Re-uses the main pool; arena positions are absolute screen coords */
    SpawnPart(x,y,c,n);
}
static void UpdatePart(void){
    for(int i=0;i<MAX_PARTICLES;i++)
        if(particles[i].life>0){
            particles[i].x+=particles[i].vx; particles[i].y+=particles[i].vy;
            particles[i].vy+=0.06f; particles[i].life-=1;
        }
}
static void DrawPart(void){
    for(int i=0;i<MAX_PARTICLES;i++)
        if(particles[i].life>0){
            float a=particles[i].life/particles[i].maxLife;
            Color c=particles[i].col; c.a=(unsigned char)(a*210);
            DrawCircleV((Vector2){particles[i].x,particles[i].y},particles[i].size*a,c);
        }
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   UNIFIED LEVEL LOADER
   Parses a char** map with tile size/origin from ctx.
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static void ParseMap(const char** map, LevelCtx* c){
    *c->platCnt=*c->starCnt=*c->spikeCnt=0;
    bool found=false;
    int T=c->tile;
    for(int row=0;row<c->rows;row++){
        int len=(int)strlen(map[row]);
        for(int col=0;col<len&&col<c->cols;col++){
            char ch=map[row][col];
            float px=c->ox+(float)(col*T), py=c->oy+(float)(row*T);
            if(ch=='#'||ch=='P'){
                if(*c->platCnt<c->maxPlats)
                    c->plats[(*c->platCnt)++]=(Platform){px,py,(float)T,(float)T,
                                                         true,ch=='#'?C_WALL:C_PLAT};
            } else if(ch=='@'&&!found){
                if(c->player){
                    *c->player=(Player){px+4,py+4,(float)T-8,(float)T-8,0,0,true,false,0};
                    for(int t=0;t<c->trailLen;t++){c->player->trailX[t]=px;c->player->trailY[t]=py;}
                    c->player->trailHead=0;
                } else {
                    *c->px=px+3; *c->py=py+3;
                    if(c->trailX) for(int t=0;t<c->trailLen;t++){c->trailX[t]=px;c->trailY[t]=py;}
                    if(c->trailHead) *c->trailHead=0;
                }
                found=true;
            } else if(ch=='*'&&*c->starCnt<c->maxStars){
                c->stars[(*c->starCnt)++]=(Star){px+T/2.0f,py+T/2.0f,
                    c->player?10.0f:7.0f,false,0};
            } else if((ch=='^'||ch=='v')&&*c->spikeCnt<c->maxSpikes){
                Spike sp;
                sp.faceUp=(ch=='^'); sp.x=px; sp.y=py; sp.size=(float)(c->player?SPIKE_H:12);
                float cx2=px+T/2.0f;
                float hbW=c->player?10.0f:7.0f;
                if(sp.faceUp){
                    float base=py+T, tip=base-sp.size;
                    sp.hx=cx2-hbW/2; sp.hy=tip; sp.hw=hbW; sp.hh=sp.size;
                } else {
                    float base=py;
                    sp.hx=cx2-hbW/2; sp.hy=base; sp.hw=hbW; sp.hh=sp.size;
                }
                c->spikes[(*c->spikeCnt)++]=sp;
            } else if(ch=='D'){
                *c->door=(Door){px+3,py+3,(float)T-6,(float)T-6};
            }
        }
    }
    if(!found){
        if(c->player) *c->player=(Player){c->ox+80,c->oy+c->rows*T/2.0f-16,(float)T-8,(float)T-8,0,0,true,false,0};
        else{ *c->px=c->ox+30; *c->py=c->oy+c->rows*T/2.0f; }
    }
}

static void LoadLevel(int lvl){
    memset(particles,0,sizeof(particles));
    LevelCtx ctx={
        .ox=0,.oy=0,.tile=TILE,.cols=COLS,.rows=ROWS,
        .plats=platforms,.platCnt=&platCnt,.maxPlats=MAX_PLATFORMS,
        .stars=stars,    .starCnt=&starCnt,.maxStars=MAX_STARS,
        .spikes=spikes,  .spikeCnt=&spikeCnt,.maxSpikes=MAX_SPIKES,
        .door=&door, .player=&player,
        .trailX=player.trailX,.trailY=player.trailY,
        .trailLen=14,.trailHead=&player.trailHead
    };
    ParseMap((const char**)maps[theme][lvl],&ctx);
    starsGot=0; totalStars=starCnt;
}

static void DaLoadArena(int th){
    daTheme=th;
    daDeaths=0; daScore=0; daWon=false;
    daFlashTimer=0; daWinTimer=0;
    memset(daParts,0,sizeof(daParts));
    /* daParts is now just a view into the unified pool — zeroing is enough */
    LevelCtx ctx={
        .ox=DA_X,.oy=DA_Y,.tile=DA_TILE,.cols=DA_COLS,.rows=DA_ROWS,
        .plats=daPlats,.platCnt=&daPlatCnt,.maxPlats=DA_MAX_PLAT,
        .stars=daStars,.starCnt=&daStarCnt,.maxStars=DA_MAX_STAR,
        .spikes=daSpikes,.spikeCnt=&daSpikeCnt,.maxSpikes=DA_MAX_SPIKE,
        .door=&daDoor, .player=NULL,
        .px=&daPX,.py=&daPY,
        .trailX=daTrX,.trailY=daTrY,.trailLen=10,.trailHead=&daTrHead
    };
    ParseMap((const char**)daMaps[th],&ctx);
    daPVX=0; daPVY=0; daPGravDown=true; daPFlipCool=0;
    daStarsGot=0; daTotalStars=daStarCnt;
    daInitDone=true; daActive=false;
}

static void DaRespawn(void){
    for(int row=0;row<DA_ROWS;row++){
        int len=(int)strlen(daMaps[daTheme][row]);
        for(int col=0;col<len&&col<DA_COLS;col++){
            if(daMaps[daTheme][row][col]=='@'){
                daPX=DA_X+(float)(col*DA_TILE)+3;
                daPY=DA_Y+(float)(row*DA_TILE)+3;
                daPVX=0; daPVY=0;
                daPGravDown=true; daPFlipCool=0;
                for(int i=0;i<daStarCnt;i++) daStars[i].collected=false;
                daStarsGot=0; daWon=false; daFlashTimer=0;
                return;
            }
        }
    }
}

static void StartCountdown(void){
    countdownTimer=1.0f; countdownVal=3; gState=S_COUNTDOWN;
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   SHARED DRAW PRIMITIVES
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static bool DrawBtn(float x,float y,float w,float h,const char* txt,Color bg,Color border,int fs){
    bool hot=BtnHit(x,y,w,h);
    DrawRectangleRounded((Rectangle){x,y,w,h},0.2f,6,bg);
    DrawRectangleRoundedLines((Rectangle){x,y,w,h},0.2f,6,border);
    DrawCT(txt,(int)(x+w/2),(int)(y+h/2-fs/2),fs,WHITE);
    return hot;
}
static void DrawInputBox(const char* label,const char* val,int x,int y,int w,bool active,bool pw){
    Color bc=active?C_ACCENT:CLITERAL(Color){80,80,120,255};
    DrawRectangle(x,y,w,38,CLITERAL(Color){25,20,55,255});
    DrawRectangleLinesEx((Rectangle){(float)x,(float)y,(float)w,38},2,bc);
    DrawText(label,x,y-22,16,CLITERAL(Color){160,160,200,255});
    char disp[NAME_LEN+2];
    if(pw){int n=(int)strlen(val);for(int i=0;i<n;i++)disp[i]='*';disp[n]=active?'|':'\0';if(active)disp[n+1]='\0';else disp[n]='\0';}
    else{strcpy(disp,val);if(active){int n=(int)strlen(disp);disp[n]='|';disp[n+1]='\0';}}
    DrawText(disp,x+8,y+10,18,WHITE);
}
static void HandleText(char* buf,int* len,int maxLen){
    int k=GetCharPressed();
    while(k>0){
        if(k>=32&&k<=125&&*len<maxLen-1){buf[(*len)++]=(char)k;buf[*len]='\0';}
        k=GetCharPressed();
    }
    if(IsKeyPressed(KEY_BACKSPACE)&&*len>0){buf[--(*len)]='\0';}
}
static void DrawLevelDots(int cx,int y,int completedUpTo){
    int spacing=40, startX=cx-spacing;
    for(int i=0;i<3;i++){
        float dx=(float)(startX+i*spacing);
        bool done=(i<=completedUpTo);
        char lb[4]; sprintf(lb,"%d",i+1);
        if(done){
            DrawCircle((int)dx,y,13,C_GOLD);
            DrawCircle((int)dx,y,9,CLITERAL(Color){255,230,80,255});
            DrawText(lb,(int)dx-4,y-7,14,CLITERAL(Color){80,50,0,255});
        } else {
            DrawCircleLines((int)dx,y,13,CLITERAL(Color){150,150,100,200});
            DrawText(lb,(int)dx-4,y-7,14,CLITERAL(Color){150,150,150,200});
        }
    }
    DrawCT("Level Progress",cx,y+20,14,CLITERAL(Color){180,180,180,200});
}

/* Draw a player given x,y,w,h,gravDown and trail arrays */
static void DrawPlayerAt(float px,float py,float pw,float ph,bool gravDown,
                         float* trailX,float* trailY,int trailLen,float trailAlphaMax){
    for(int t=0;t<trailLen;t++){
        float a=(float)t/(float)trailLen;
        Color tc=CLITERAL(Color){80,160,255,(unsigned char)(a*trailAlphaMax)};
        DrawRectangle((int)trailX[t]+3,(int)trailY[t]+3,(int)pw-6,(int)ph-6,tc);
    }
    DrawRectangleRounded((Rectangle){px,py,pw,ph},0.3f,6,C_PLAYER);
    DrawRectangleRounded((Rectangle){px+4,py+4,pw-8,ph-8},0.2f,4,C_PLAYER2);
    float ey=gravDown?py+6:py+ph-14;
    DrawCircle((int)px+8,(int)ey+4,3,WHITE);
    DrawCircle((int)px+(int)pw-8,(int)ey+4,3,WHITE);
    DrawCircle((int)px+9,(int)ey+4,1,CLITERAL(Color){20,20,60,255});
    DrawCircle((int)px+(int)pw-7,(int)ey+4,1,CLITERAL(Color){20,20,60,255});
    float cx2=px+pw/2, cy2=py+ph/2;
    Color ac=gravDown?CLITERAL(Color){100,255,150,180}:CLITERAL(Color){255,150,100,180};
    if(gravDown) DrawTriangle((Vector2){cx2,cy2+10},(Vector2){cx2-5,cy2+3},(Vector2){cx2+5,cy2+3},ac);
    else         DrawTriangle((Vector2){cx2,cy2-10},(Vector2){cx2+5,cy2-3},(Vector2){cx2-5,cy2-3},ac);
}
static void DrawPlayer(void){
    DrawPlayerAt(player.x,player.y,player.w,player.h,player.gravDown,
                 player.trailX,player.trailY,14,50.0f);
}

/* Draw spikes from an array with a given tile size */
static void DrawSpikes(Spike* sp,int cnt,int tileSize,int spikeH,int spikeW){
    for(int i=0;i<cnt;i++){
        float cx2=sp[i].x+tileSize/2.0f, hw=spikeW/2.0f;
        if(sp[i].faceUp){
            float base=sp[i].y+tileSize, tip=base-spikeH;
            DrawTriangle((Vector2){cx2,tip},(Vector2){cx2-hw,base},(Vector2){cx2+hw,base},C_SPIKE);
            DrawCircle((int)cx2,(int)tip+2,2,CLITERAL(Color){255,180,180,180});
        } else {
            float base=sp[i].y, tip=base+spikeH;
            DrawTriangle((Vector2){cx2-hw,base},(Vector2){cx2+hw,base},(Vector2){cx2,tip},C_SPIKE);
            DrawCircle((int)cx2,(int)tip-2,2,CLITERAL(Color){255,180,180,180});
        }
    }
}

static void DrawHUD(void){
    DrawRectangle(0,0,SW,38,CLITERAL(Color){0,0,0,160});
    char buf[128];
    if(loggedInIdx>=0) sprintf(buf,"%s [%s]",users[loggedInIdx].username,themeNames[theme]);
    else sprintf(buf,"[%s]",themeNames[theme]);
    DrawText(buf,10,9,17,themeColors[theme]);
    sprintf(buf,"STARS %d/%d  LVL %d/3",starsGot,totalStars,currentLevel+1);
    DrawCT(buf,SW/2,9,17,C_STAR);
    sprintf(buf,"SCORE %d",sessionScore);
    DrawText(buf,SW-MeasureText(buf,17)-65,9,17,C_GREEN);
    DrawRectangleRounded((Rectangle){(float)(SW-58),4,52,30},0.3f,4,CLITERAL(Color){30,30,70,200});
    DrawText("[VOL]",SW-56,10,14,CLITERAL(Color){180,200,255,220});
    DrawCT("SPACE/UP=Flip  LEFT/RIGHT=Move",SW/2,SH-20,14,CLITERAL(Color){150,150,150,130});
    if(statusTimer>0){ statusTimer-=GetFrameTime();
        DrawCT(statusMsg,SW/2,46,19,C_GOLD); }
}

static void DrawVolumeOverlay(void){
    int px=SW/2-170,py=SH/2-120;
    DrawRectangleRounded((Rectangle){(float)px,(float)py,340,240},0.15f,6,C_PANEL);
    DrawRectangleRoundedLines((Rectangle){(float)px,(float)py,340,240},0.15f,6,C_ACCENT);
    DrawCT("VOLUME CONTROL",px+170,py+14,22,WHITE);
    int sx=px+20,sy=py+112,sw=300,sh=20;
    DrawRectangle(sx,sy,sw,sh,CLITERAL(Color){40,40,80,255});
    DrawRectangle(sx,sy,(int)(sw*masterVolume),sh,C_ACCENT);
    DrawRectangleLinesEx((Rectangle){(float)sx,(float)sy,(float)sw,(float)sh},2,
                         CLITERAL(Color){100,130,200,255});
    int kx=sx+(int)(sw*masterVolume);
    DrawCircle(kx,sy+sh/2,13,WHITE); DrawCircle(kx,sy+sh/2,10,C_ACCENT);
    if(IsMouseButtonDown(MOUSE_LEFT_BUTTON)){
        Vector2 mp=GetMousePosition();
        if(mp.x>=sx&&mp.x<=sx+sw&&mp.y>=sy-12&&mp.y<=sy+sh+12)
            masterVolume=Cf((mp.x-sx)/(float)sw,0,1);
    }
    if(IsKeyDown(KEY_LEFT)&&showVolume)  masterVolume=Cf(masterVolume-0.01f,0,1);
    if(IsKeyDown(KEY_RIGHT)&&showVolume) masterVolume=Cf(masterVolume+0.01f,0,1);
    char vp[16]; sprintf(vp,"%.0f%%",masterVolume*100);
    DrawCT(vp,px+170,py+142,18,C_GOLD);
    DrawCT("LEFT/RIGHT arrow to fine-tune",px+170,py+166,12,CLITERAL(Color){140,140,180,200});
    if(DrawBtn(px+105,py+192,130,30,"CLOSE",CLITERAL(Color){50,50,90,255},C_ACCENT,16)){
        showVolume=false; PlaySFX(sndClick);
    }
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   SCREENS
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
static void DrawLogin(void){
    DrawSpaceBg();
    DrawCT("GRAVITY FLIP",SW/2,48,52,C_ACCENT);
    DrawCT("PLATFORMER",SW/2,104,30,C_GREEN);
    int bx=SW/2-180,by=178;
    DrawRectangleRounded((Rectangle){(float)(bx-20),(float)(by-20),400,260},0.1f,6,
                         CLITERAL(Color){10,8,28,210});
    DrawText("LOGIN",bx+140,by-4,22,WHITE);
    Vector2 mp=GetMousePosition();
    if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
        if(mp.x>=bx&&mp.x<=bx+360&&mp.y>=by+28 &&mp.y<=by+68)  loginField=0;
        if(mp.x>=bx&&mp.x<=bx+360&&mp.y>=by+108&&mp.y<=by+148) loginField=1;
    }
    DrawInputBox("Username",loginUser,bx,by+28, 360,loginField==0,false);
    DrawInputBox("Password",loginPass,bx,by+108,360,loginField==1,true);
    bool loginClick=DrawBtn(bx+80,by+168,200,40,"LOGIN",
                            CLITERAL(Color){60,120,220,255},C_ACCENT,20);
    if(loginClick||IsKeyPressed(KEY_ENTER)){
        int idx=FindUser(loginUser);
        if(strlen(loginUser)==0||strlen(loginPass)==0){ SetStatus("Fill in both fields!"); }
        else if(idx<0){ SetStatus("Username not found!"); }
        else if(strcmp(users[idx].password,loginPass)!=0){ SetStatus("Wrong password!"); }
        else{
            loggedInIdx=idx; sessionScore=0; deathCount=0;
            PlaySFX(sndWin); gState=S_HOME; homeSelected=0;
        }
    }
    bool regClick=DrawBtn(bx+80,by+218,200,36,"NEW? REGISTER",
                          CLITERAL(Color){30,70,30,255},C_GREEN,16);
    if(regClick){ gState=S_REGISTER; regField=0; PlaySFX(sndClick); }
    if(IsKeyPressed(KEY_TAB)){ loginField=(loginField+1)%2; PlaySFX(sndClick); }
    if(loginField==0) HandleText(loginUser,&loginUserLen,NAME_LEN);
    else              HandleText(loginPass,&loginPassLen,PASS_LEN);
    if(statusTimer>0){ statusTimer-=GetFrameTime();
        DrawCT(statusMsg,SW/2,by+265,17,C_RED); }
    DrawCT("TAB = switch field   ENTER = login",SW/2,SH-24,14,CLITERAL(Color){110,110,130,200});
}

static void DrawRegister(void){
    DrawSpaceBg();
    DrawCT("CREATE ACCOUNT",SW/2,50,40,C_GREEN);
    int bx=SW/2-180,by=130;
    DrawRectangleRounded((Rectangle){(float)(bx-20),(float)(by-20),400,300},0.1f,6,
                         CLITERAL(Color){10,8,28,210});
    Vector2 mp=GetMousePosition();
    if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
        if(mp.x>=bx&&mp.x<=bx+360&&mp.y>=by+8  &&mp.y<=by+48)  regField=0;
        if(mp.x>=bx&&mp.x<=bx+360&&mp.y>=by+88 &&mp.y<=by+128) regField=1;
        if(mp.x>=bx&&mp.x<=bx+360&&mp.y>=by+168&&mp.y<=by+208) regField=2;
    }
    DrawInputBox("Display Name",regName,bx,by+8,  360,regField==0,false);
    DrawInputBox("Username",    regUser,bx,by+88, 360,regField==1,false);
    DrawInputBox("Password",    regPass,bx,by+168,360,regField==2,true);
    bool regOk=DrawBtn(bx+80,by+228,200,40,"REGISTER",
                       CLITERAL(Color){40,140,60,255},C_GREEN,20);
    if(regOk||IsKeyPressed(KEY_ENTER)){
        if(regNameLen<2||regUserLen<2||regPassLen<2){ SetStatus("All fields need 2+ characters!"); }
        else if(FindUser(regUser)>=0){ SetStatus("Username already taken!"); }
        else if(userCount>=MAX_USERS){ SetStatus("User limit reached!"); }
        else {
            UserRecord nr={0};
            strncpy(nr.name,regName,NAME_LEN-1);
            strncpy(nr.username,regUser,NAME_LEN-1);
            strncpy(nr.password,regPass,PASS_LEN-1);
            users[userCount++]=nr; SaveData(); PlaySFX(sndWin);
            SetStatus("Account created! Please login."); gState=S_LOGIN;
        }
    }
    bool backClick=DrawBtn(bx+80,by+278,200,36,"BACK TO LOGIN",
                           CLITERAL(Color){40,40,90,255},C_ACCENT,16);
    if(backClick){ gState=S_LOGIN; PlaySFX(sndClick); }
    if(IsKeyPressed(KEY_TAB)){ regField=(regField+1)%3; PlaySFX(sndClick); }
    if(regField==0) HandleText(regName,&regNameLen,NAME_LEN);
    else if(regField==1) HandleText(regUser,&regUserLen,NAME_LEN);
    else                 HandleText(regPass,&regPassLen,PASS_LEN);
    if(statusTimer>0){ statusTimer-=GetFrameTime();
        Color sc=strstr(statusMsg,"created")?C_GREEN:C_RED;
        DrawCT(statusMsg,SW/2,by+322,16,sc); }
    DrawCT("TAB = next field   ENTER = register",SW/2,SH-24,14,CLITERAL(Color){110,110,130,200});
}

static void DrawHome(void){
    DrawSpaceBg();
    DrawCT("GRAVITY FLIP",SW/2,42,58,C_ACCENT);
    DrawCT("PLATFORMER",SW/2,104,32,C_GREEN);
    if(loggedInIdx>=0){
        char wb[64]; sprintf(wb,"Welcome, %s!",users[loggedInIdx].name);
        DrawCT(wb,SW/2,148,20,C_GOLD);
    }
    static const char* opts[]={"1.  START GAME","2.  THEME GUIDE",
                                "3.  LEADERBOARD","4.  HOW TO PLAY",
                                "5.  CHAT","6.  LOGOUT"};
    int startY=178;
    for(int i=0;i<6;i++){
        bool sel=(homeSelected==i);
        Color bg =sel?CLITERAL(Color){50,100,200,220}:CLITERAL(Color){25,20,55,200};
        Color brd=sel?C_ACCENT:CLITERAL(Color){60,60,100,180};
        bool clicked=DrawBtn(SW/2-200,startY+i*56,400,46,opts[i],bg,brd,20);
        if(clicked) homeSelected=i;
    }
    if(IsKeyPressed(KEY_UP)){homeSelected=(homeSelected+5)%6;PlaySFX(sndClick);}
    if(IsKeyPressed(KEY_DOWN)){homeSelected=(homeSelected+1)%6;PlaySFX(sndClick);}
    bool activate=IsKeyPressed(KEY_ENTER);
    {
        Vector2 mp=GetMousePosition();
        if(IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
            for(int i=0;i<6;i++){
                float by2=startY+i*56;
                if(mp.x>=SW/2-200&&mp.x<=SW/2+200&&mp.y>=by2&&mp.y<=by2+46){
                    if(homeSelected==i) activate=true;
                    homeSelected=i;
                }
            }
        }
    }
    if(activate){
        PlaySFX(sndClick);
        if(homeSelected==0){ gState=S_THEMESEL; theme=0; }
        else if(homeSelected==1) gState=S_THEMEGUIDE;
        else if(homeSelected==2) gState=S_LEADERBOARD;
        else if(homeSelected==3){ gState=S_INSTRUCTIONS; demoTimer=0; }
        else if(homeSelected==4) gState=S_CHAT;
        else {
            loggedInIdx=-1;
            memset(loginUser,0,NAME_LEN);loginUserLen=0;
            memset(loginPass,0,PASS_LEN);loginPassLen=0;
            loginField=0; gState=S_LOGIN;
        }
    }
    char vb[20]; sprintf(vb,"VOL %.0f%%",masterVolume*100);
    if(DrawBtn(SW-140,SH-34,130,26,vb,CLITERAL(Color){30,30,70,200},C_ACCENT,13))
        showVolume=!showVolume;
    DrawCT("UP/DOWN = navigate   ENTER or CLICK = select",SW/2,SH-24,14,CLITERAL(Color){110,110,130,200});
}

/* ── Demo Arena update / draw (merged into main engine) ─────────── */
static void UpdateDemoArena(float dt){
    if(!daActive||daWon) return;
    float spd=ThemeSpeed(daTheme), grv=ThemeGrav(daTheme);
    float pw=DA_TILE-6.0f, ph=DA_TILE-6.0f;
    daPVX=0;
    if(IsKeyDown(KEY_LEFT))  daPVX=-spd;
    if(IsKeyDown(KEY_RIGHT)) daPVX= spd;
    if(daPFlipCool>0) daPFlipCool--;
    if((IsKeyPressed(KEY_SPACE)||IsKeyPressed(KEY_UP))&&daPFlipCool==0){
        daPGravDown=!daPGravDown;
        daPVY*=-0.25f; daPFlipCool=14;
        SpawnPart(daPX+pw/2,daPY+ph/2,CLITERAL(Color){150,230,255,255},8);
        PlaySFX(sndFlip);
    }
    float g=daPGravDown?grv:-grv;
    daPVY+=g; daPVY=Cf(daPVY,-MAX_FALL,MAX_FALL);
    daPX+=daPVX;
    if(daPX<(float)DA_X) daPX=(float)DA_X;
    if(daPX+pw>(float)(DA_X+DA_W)) daPX=(float)(DA_X+DA_W)-pw;
    for(int i=0;i<daPlatCnt;i++){
        if(!daPlats[i].solid) continue;
        if(RectHit(daPX,daPY,pw,ph,daPlats[i].x,daPlats[i].y,daPlats[i].w,daPlats[i].h)){
            if(daPVX>0) daPX=daPlats[i].x-pw;
            else        daPX=daPlats[i].x+daPlats[i].w;
            daPVX=0;
        }
    }
    daPY+=daPVY;
    for(int i=0;i<daPlatCnt;i++){
        if(!daPlats[i].solid) continue;
        if(RectHit(daPX,daPY,pw,ph,daPlats[i].x,daPlats[i].y,daPlats[i].w,daPlats[i].h)){
            if(daPVY>0) daPY=daPlats[i].y-ph;
            else        daPY=daPlats[i].y+daPlats[i].h;
            daPVY=0;
        }
    }
    daTrX[daTrHead]=daPX; daTrY[daTrHead]=daPY;
    daTrHead=(daTrHead+1)%10;
    for(int i=0;i<daStarCnt;i++){
        if(daStars[i].collected) continue;
        daStars[i].pulse+=0.08f;
        float cx2=daPX+pw/2,cy2=daPY+ph/2;
        float dx=cx2-daStars[i].x,dy=cy2-daStars[i].y;
        if(dx*dx+dy*dy<(daStars[i].r+10)*(daStars[i].r+10)){
            daStars[i].collected=true; daStarsGot++;
            int bonus=50*(1+daTheme); daScore+=bonus;
            SpawnPart(daStars[i].x,daStars[i].y,C_STAR,10);
            PlaySFX(sndStar);
        }
    }
    bool died=false;
    for(int i=0;i<daSpikeCnt&&!died;i++)
        if(RectHit(daPX+2,daPY+2,pw-4,ph-4,
                   daSpikes[i].hx,daSpikes[i].hy,daSpikes[i].hw,daSpikes[i].hh))
            died=true;
    if(!died&&(daPY<(float)(DA_Y-DA_TILE)||daPY>(float)(DA_Y+DA_H+DA_TILE))) died=true;
    if(died){
        daDeaths++;
        SpawnPart(daPX+pw/2,daPY+ph/2,C_RED,16);
        PlaySFX(sndDie); daFlashTimer=0.5f; DaRespawn();
    }
    if(!died&&daStarsGot==daTotalStars)
        if(RectHit(daPX,daPY,pw,ph,daDoor.x,daDoor.y,daDoor.w,daDoor.h)){
            daScore+=200*(1+daTheme); daWon=true; daWinTimer=0;
            SpawnPart(daDoor.x+daDoor.w/2,daDoor.y+daDoor.h/2,C_DOOR_ON,20);
            PlaySFX(sndWin);
        }
    if(daFlashTimer>0) daFlashTimer-=dt;
    if(daWon)          daWinTimer+=dt;
    UpdatePart(); /* shared particle update covers demo particles too */
}

static void DrawDemoArena(void){
    Color tcol=themeColors[daTheme];
    float pw=DA_TILE-6.0f, ph=DA_TILE-6.0f;
    DrawRectangleRounded((Rectangle){DA_X-4,DA_Y-4,DA_W+8,DA_H+8},0.03f,4,CLITERAL(Color){12,10,30,240});
    DrawRectangleRoundedLines((Rectangle){DA_X-4,DA_Y-4,DA_W+8,DA_H+8},0.03f,4,tcol);
    BeginScissorMode(DA_X,DA_Y,DA_W,DA_H);
    DrawRectangle(DA_X,DA_Y,DA_W,DA_H,CLITERAL(Color){6,4,18,255});
    for(int x=DA_X;x<DA_X+DA_W;x+=DA_TILE)
        DrawLine(x,DA_Y,x,DA_Y+DA_H,CLITERAL(Color){255,255,255,5});
    for(int y=DA_Y;y<DA_Y+DA_H;y+=DA_TILE)
        DrawLine(DA_X,y,DA_X+DA_W,y,CLITERAL(Color){255,255,255,5});
    for(int i=0;i<daPlatCnt;i++){
        DrawRectangleRec((Rectangle){daPlats[i].x,daPlats[i].y,daPlats[i].w,daPlats[i].h},daPlats[i].col);
        DrawRectangle((int)daPlats[i].x,(int)daPlats[i].y,(int)daPlats[i].w,2,CLITERAL(Color){255,255,255,35});
    }
    for(int i=0;i<daStarCnt;i++){
        if(daStars[i].collected) continue;
        float r=daStars[i].r*(1.0f+0.15f*sinf(daStars[i].pulse));
        DrawCircle((int)daStars[i].x,(int)daStars[i].y,(int)(r+5),CLITERAL(Color){255,220,50,28});
        DrawCircle((int)daStars[i].x,(int)daStars[i].y,(int)r,C_STAR);
    }
    DrawSpikes(daSpikes,daSpikeCnt,DA_TILE,12,14);
    Color dc=(daStarsGot==daTotalStars)?C_DOOR_ON:C_DOOR_OFF;
    DrawRectangleRounded((Rectangle){daDoor.x,daDoor.y,daDoor.w,daDoor.h},0.2f,4,dc);
    if(daStarsGot==daTotalStars){
        DrawRectangleRoundedLines((Rectangle){daDoor.x-2,daDoor.y-2,daDoor.w+4,daDoor.h+4},0.3f,4,
                                  CLITERAL(Color){100,255,200,120});
        DrawCT("EXIT",(int)daDoor.x+(int)daDoor.w/2,(int)daDoor.y+(int)daDoor.h/2-5,10,WHITE);
    } else {
        char db2[8]; sprintf(db2,"%d*",daTotalStars-daStarsGot);
        DrawCT(db2,(int)daDoor.x+(int)daDoor.w/2,(int)daDoor.y+(int)daDoor.h/2-4,10,
               CLITERAL(Color){155,155,155,170});
    }
    DrawPart(); /* shared particle draw */
    if(daActive||daWon){
        DrawPlayerAt(daPX,daPY,pw,ph,daPGravDown,daTrX,daTrY,10,40.0f);
    }
    if(daFlashTimer>0){
        unsigned char fa=(unsigned char)(daFlashTimer*380); if(fa>150)fa=150;
        DrawRectangle(DA_X,DA_Y,DA_W,DA_H,CLITERAL(Color){200,20,20,fa});
    }
    if(daWon){
        DrawRectangle(DA_X,DA_Y,DA_W,DA_H,CLITERAL(Color){10,50,20,170});
        float pulse2=0.5f+0.5f*sinf(daWinTimer*5);
        Color wc=C_GOLD; wc.a=(unsigned char)(180+pulse2*70);
        DrawCT("YOU WON!",DA_X+DA_W/2,DA_Y+DA_H/2-54,26,wc);
        char sc[32]; sprintf(sc,"Score: %d",daScore);
        DrawCT(sc,DA_X+DA_W/2,DA_Y+DA_H/2-16,18,WHITE);
        char dc2[32]; sprintf(dc2,"Deaths: %d",daDeaths);
        DrawCT(dc2,DA_X+DA_W/2,DA_Y+DA_H/2+10,16,C_RED);
        DrawCT("[ SPACE ] to play again",DA_X+DA_W/2,DA_Y+DA_H/2+44,13,CLITERAL(Color){180,220,180,220});
        if(IsKeyPressed(KEY_SPACE)){ DaLoadArena(daTheme); daActive=true; }
    }
    EndScissorMode();
    DrawRectangle(DA_X,DA_Y-30,DA_W,26,CLITERAL(Color){0,0,0,160});
    char hudBuf[48];
    sprintf(hudBuf,"STARS %d/%d",daStarsGot,daTotalStars);
    DrawText(hudBuf,DA_X+6,DA_Y-24,13,C_STAR);
    sprintf(hudBuf,"SCORE %d",daScore);
    DrawCT(hudBuf,DA_X+DA_W/2,DA_Y-24,13,C_GREEN);
    sprintf(hudBuf,"DEATHS %d",daDeaths);
    DrawText(hudBuf,DA_X+DA_W-MeasureText(hudBuf,13)-6,DA_Y-24,13,C_RED);
    if(!daActive&&!daWon){
        DrawRectangle(DA_X,DA_Y,DA_W,DA_H,CLITERAL(Color){0,0,0,155});
        int bnw=MeasureText(themeNames[daTheme],26)+28;
        DrawRectangleRounded((Rectangle){(float)(DA_X+DA_W/2-bnw/2),(float)(DA_Y+DA_H/2-96),(float)bnw,40},
                             0.2f,6,CLITERAL(Color){14,10,38,245});
        DrawRectangleRoundedLines((Rectangle){(float)(DA_X+DA_W/2-bnw/2),(float)(DA_Y+DA_H/2-96),(float)bnw,40},
                                  0.2f,6,tcol);
        DrawCT(themeNames[daTheme],DA_X+DA_W/2,DA_Y+DA_H/2-88,26,tcol);
        char phBuf[64];
        sprintf(phBuf,"Gravity %.2f   |   Speed %.1f",ThemeGrav(daTheme),ThemeSpeed(daTheme));
        DrawCT(phBuf,DA_X+DA_W/2,DA_Y+DA_H/2-38,13,CLITERAL(Color){180,180,210,220});
        bool playClk=DrawBtn(DA_X+DA_W/2-80,DA_Y+DA_H/2-10,160,44,
            "PLAY DEMO",CLITERAL(Color){25,85,25,255},C_GREEN,18);
        if(playClk){ daActive=true; PlaySFX(sndClick); }
        DrawCT("LEFT/RIGHT = move   SPACE = flip gravity",DA_X+DA_W/2,DA_Y+DA_H/2+50,12,
               CLITERAL(Color){145,145,175,200});
    }
    if(daActive&&!daWon){
        const char* gi=daPGravDown?"v GRAV":"^ GRAV";
        Color gc2=daPGravDown?CLITERAL(Color){100,255,150,210}:CLITERAL(Color){255,150,100,210};
        DrawText(gi,DA_X+DA_W-MeasureText(gi,13)-8,DA_Y+DA_H-20,13,gc2);
    }
}

static void DrawThemeGuide(void){
    DrawSpaceBg();
    DrawText("THEME GUIDE",56,16,34,C_ACCENT);
    DrawText("& INTERACTIVE DEMO",56,54,19,CLITERAL(Color){130,155,215,220});
    static const char* diffLabel[NUM_THEMES]={"BEGINNER","INTERMEDIATE","EXPERT"};
    static const int   diffStars[NUM_THEMES]={1,3,5};
    static Color diffColor[NUM_THEMES]={{60,220,130,255},{255,160,50,255},{220,70,70,255}};
    static const char* tipLines[NUM_THEMES][3]={
        {"Gravity LOW  (0.22)  |  Speed SLOW (3.5)",
         "Hazards: sparse spikes, wide platforms",
         "Perfect for first-time players"},
        {"Gravity MED  (0.32)  |  Speed MED  (4.2)",
         "Hazards: mixed floor & ceiling spikes",
         "For players who finished Lunar Drift"},
        {"Gravity HIGH (0.45)  |  Speed FAST (5.0)",
         "Hazards: dense spike fields everywhere",
         "Masters of the previous two themes only"}
    };
    int cardX=10,cardW=464,cardH=142,gap=8,startY=88;
    for(int i=0;i<NUM_THEMES;i++){
        float cy=(float)(startY+i*(cardH+gap));
        bool unlocked=ThemeUnlocked(i), selected=(i==daTheme);
        Color tcol=themeColors[i];
        DrawRectangleRounded((Rectangle){(float)cardX,cy,(float)cardW,(float)cardH},0.1f,6,
            selected?CLITERAL(Color){24,18,62,248}:CLITERAL(Color){16,12,40,220});
        DrawRectangleRoundedLines((Rectangle){(float)cardX,cy,(float)cardW,(float)cardH},0.12f,6,
            selected?tcol:CLITERAL(Color){50,50,80,200});
        if(selected)
            DrawRectangleRounded((Rectangle){(float)cardX,cy,5,(float)cardH},0.5f,4,tcol);
        DrawText(themeNames[i],(int)(cardX+14),(int)(cy+10),20,tcol);
        DrawText(diffLabel[i],(int)(cardX+210),(int)(cy+12),15,diffColor[i]);
        for(int s=0;s<5;s++){
            Color sc=(s<diffStars[i])?diffColor[i]:CLITERAL(Color){40,40,55,255};
            DrawRectangle(cardX+342+s*16,(int)(cy+13),12,12,sc);
        }
        if(!unlocked){
            DrawText("DEMO ONLY  (main game locked)",(int)(cardX+cardW-250),(int)(cy+12),12,
                     CLITERAL(Color){180,140,60,220});
        } else if(loggedInIdx>=0&&users[loggedInIdx].themeDone[i]){
            DrawText("DONE",(int)(cardX+cardW-50),(int)(cy+12),14,C_GREEN);
        }
        DrawLine(cardX+8,(int)(cy+36),cardX+cardW-8,(int)(cy+36),CLITERAL(Color){55,55,90,170});
        for(int t=0;t<3;t++)
            DrawText(tipLines[i][t],(int)(cardX+14),(int)(cy+44+t*24),13,CLITERAL(Color){155,170,200,230});
        if(unlocked&&loggedInIdx>=0){
            int done=-1;
            if(users[loggedInIdx].themeDone[i]) done=2;
            else if(users[loggedInIdx].savedLevel[i]>0) done=users[loggedInIdx].savedLevel[i]-1;
            DrawLevelDots(cardX+cardW-52,(int)(cy+cardH/2+4),done);
        }
        bool tryClk=DrawBtn((float)(cardX+cardW-114),(float)(cy+cardH-38),100,28,"TRY IT",
            selected?CLITERAL(Color){28,76,28,255}:CLITERAL(Color){22,22,52,220},
            selected?C_GREEN:C_ACCENT,14);
        if(tryClk){ PlaySFX(sndClick); DaLoadArena(i); }
    }
    if(!daInitDone) DaLoadArena(0);
    float dt=GetFrameTime();
    UpdateDemoArena(dt);
    DrawDemoArena();
    DrawText("Click  TRY IT  on a card to switch themes",cardX,SH-32,13,CLITERAL(Color){110,120,155,200});
    bool backClk=DrawBtn(SW/2-288,(float)(SH-44),136,36,"BACK",CLITERAL(Color){40,40,80,255},C_ACCENT,16);
    if(backClk||IsKeyPressed(KEY_ESCAPE)){ daInitDone=false; gState=S_HOME; PlaySFX(sndClick); }
}

static void DrawThemeSelect(void){
    DrawSpaceBg();
    DrawCT("CHOOSE YOUR GRAVITY",SW/2,50,40,WHITE);
    DrawCT("Complete a theme to unlock the next one",SW/2,100,17,CLITERAL(Color){160,160,180,255});
    for(int i=0;i<NUM_THEMES;i++){
        float bx=(float)(SW/2-360+(i*250)),by=158.0f;
        bool sel=(theme==i), unlocked=ThemeUnlocked(i);
        Color tcol=unlocked?themeColors[i]:C_LOCKED;
        DrawRectangleRounded((Rectangle){bx,by,220,280},0.12f,6,
            sel?CLITERAL(Color){30,30,80,240}:CLITERAL(Color){20,18,50,200});
        DrawRectangleRoundedLines((Rectangle){bx,by,220,280},0.12f,6,
            sel?tcol:CLITERAL(Color){60,60,80,255});
        DrawCT(themeNames[i],(int)(bx+110),(int)by+16,22,tcol);
        if(!unlocked){
            DrawCT("LOCKED",(int)(bx+110),(int)by+70,20,C_LOCKED);
            DrawCT("Finish prev theme",(int)(bx+110),(int)by+100,13,CLITERAL(Color){120,120,130,255});
        } else {
            if(loggedInIdx>=0){
                char bs[32]; sprintf(bs,"Best: %d",users[loggedInIdx].highScore[i]);
                DrawCT(bs,(int)(bx+110),(int)by+110,15,CLITERAL(Color){180,180,180,255});
            }
            if(loggedInIdx>=0&&users[loggedInIdx].themeDone[i])
                DrawCT("COMPLETED!",(int)(bx+110),(int)by+136,14,C_GREEN);
            int done=-1;
            if(loggedInIdx>=0){
                if(users[loggedInIdx].themeDone[i]) done=2;
                else if(users[loggedInIdx].savedLevel[i]>0)
                    done=users[loggedInIdx].savedLevel[i]-1;
            }
            DrawLevelDots((int)(bx+110),(int)by+220,done);
            if(loggedInIdx>=0&&!users[loggedInIdx].themeDone[i]&&users[loggedInIdx].savedLevel[i]>0){
                char rb[28]; sprintf(rb,"Resume: Lvl %d",users[loggedInIdx].savedLevel[i]+1);
                int rw=MeasureText(rb,12);
                DrawRectangle((int)(bx+110-rw/2-4),(int)by+244,rw+8,18,CLITERAL(Color){60,50,0,200});
                DrawText(rb,(int)(bx+110-rw/2),(int)by+246,12,C_GOLD);
            }
        }
        DrawCT(themeDesc[i],(int)(bx+110),(int)by+168,13,CLITERAL(Color){160,160,160,200});
        if(unlocked&&BtnHit(bx,by,220,280)){ theme=i; PlaySFX(sndClick); }
    }
    if(IsKeyPressed(KEY_LEFT)){
        do{ theme=(theme+NUM_THEMES-1)%NUM_THEMES; } while(!ThemeUnlocked(theme)&&theme!=0);
        PlaySFX(sndClick);
    }
    if(IsKeyPressed(KEY_RIGHT)){
        int orig=theme;
        do{ theme=(theme+1)%NUM_THEMES; } while(!ThemeUnlocked(theme)&&theme!=orig);
        PlaySFX(sndClick);
    }
    bool canStart=ThemeUnlocked(theme);
    Color sbg=canStart?CLITERAL(Color){50,120,220,255}:CLITERAL(Color){40,40,60,255};
    bool startClk=DrawBtn(SW/2-100,460,200,48,"START",sbg,canStart?C_ACCENT:C_LOCKED,24);
    if((startClk||IsKeyPressed(KEY_ENTER))&&canStart){
        PlaySFX(sndClick);
        if(loggedInIdx>=0&&!users[loggedInIdx].themeDone[theme]&&users[loggedInIdx].savedLevel[theme]>0){
            currentLevel=users[loggedInIdx].savedLevel[theme];
            sessionScore=users[loggedInIdx].savedScore[theme];
            deathCount  =users[loggedInIdx].savedDeaths[theme];
        } else { currentLevel=0; sessionScore=0; deathCount=0; }
        LoadLevel(currentLevel); StartCountdown();
    }
    bool backClk=DrawBtn(SW/2-60,522,120,38,"BACK",CLITERAL(Color){40,40,80,255},C_ACCENT,18);
    if(backClk){ gState=S_HOME; PlaySFX(sndClick); }
    DrawCT("LEFT/RIGHT = select   ENTER = start   CLICK = select/start",SW/2,SH-18,13,CLITERAL(Color){110,110,130,200});
}

static void DrawCountdown(void){
    DrawSpaceBg();
    for(int x=0;x<SW;x+=TILE) DrawLine(x,0,x,SH,CLITERAL(Color){255,255,255,5});
    for(int y=0;y<SH;y+=TILE) DrawLine(0,y,SW,y,CLITERAL(Color){255,255,255,5});
    for(int i=0;i<platCnt;i++)
        DrawRectangleRec((Rectangle){platforms[i].x,platforms[i].y,platforms[i].w,platforms[i].h},platforms[i].col);
    DrawRectangle(0,0,SW,SH,CLITERAL(Color){0,0,0,120});
    char lb[40]; sprintf(lb,"LEVEL %d — %s",currentLevel+1,themeNames[theme]);
    DrawCT(lb,SW/2,SH/2-110,36,themeColors[theme]);
    DrawLevelDots(SW/2,SH/2+120,currentLevel-1);
    if(countdownVal>0){
        char nb[4]; sprintf(nb,"%d",countdownVal);
        int fs=(int)(90+(1.0f-countdownTimer)*30);
        DrawCT(nb,SW/2,SH/2-30,fs,CLITERAL(Color){100,255,180,(unsigned char)(countdownTimer*255)});
    } else {
        DrawCT("GO!",SW/2,SH/2-30,90,C_GREEN);
    }
    DrawCT("Get ready...",SW/2,SH/2+80,20,CLITERAL(Color){200,200,200,200});
    DrawHUD();
}

static void DrawLeaderboard(void){
    DrawSpaceBg();
    DrawCT("LEADERBOARD",SW/2,28,46,C_GOLD);
    int order[MAX_USERS];
    for(int i=0;i<userCount;i++) order[i]=i;
    for(int i=0;i<userCount-1;i++)
        for(int j=0;j<userCount-1-i;j++){
            int sa=users[order[j]].highScore[0]+users[order[j]].highScore[1]+users[order[j]].highScore[2];
            int sb=users[order[j+1]].highScore[0]+users[order[j+1]].highScore[1]+users[order[j+1]].highScore[2];
            if(sb>sa){int tmp=order[j];order[j]=order[j+1];order[j+1]=tmp;}
        }
    const char* dn[3]={"LUNAR","SOLAR","VOID"};
    Color dc[3]={themeColors[0],themeColors[1],themeColors[2]};
    DrawText("RANK",  55,96,15,CLITERAL(Color){160,160,160,255});
    DrawText("PLAYER",150,96,15,CLITERAL(Color){160,160,160,255});
    for(int d=0;d<3;d++) DrawText(dn[d],390+d*110,96,15,dc[d]);
    DrawText("NET",   720,96,15,WHITE);
    DrawText("DEATHS",820,96,15,C_RED);
    DrawLine(38,114,SW-38,114,CLITERAL(Color){70,70,110,255});
    DrawText("Score = stars + level bonus  -  50pts per death",38,118,12,CLITERAL(Color){130,130,160,200});
    DrawLine(38,132,SW-38,132,CLITERAL(Color){50,50,80,180});
    for(int i=0;i<userCount&&i<10;i++){
        UserRecord* u=&users[order[i]];
        int y=138+i*36;
        bool me=(order[i]==loggedInIdx);
        if(me) DrawRectangle(38,y-3,SW-76,30,CLITERAL(Color){40,60,120,120});
        Color rc=(i==0)?C_GOLD:(i==1)?CLITERAL(Color){180,180,180,255}:
                 (i==2)?CLITERAL(Color){180,100,40,255}:WHITE;
        char rb[8]; sprintf(rb,"#%d",i+1);
        DrawText(rb,65,y,16,rc);
        DrawText(u->username,150,y,16,me?C_ACCENT:WHITE);
        int tot=0;
        for(int d=0;d<3;d++){
            char sb[16]; sprintf(sb,"%d",u->highScore[d]);
            DrawText(sb,390+d*110,y,16,dc[d]); tot+=u->highScore[d];
        }
        char tb[16]; sprintf(tb,"%d",tot);
        DrawText(tb,720,y,16,C_GOLD);
        int dtot=u->totalDeaths[0]+u->totalDeaths[1]+u->totalDeaths[2];
        char db[16]; sprintf(db,"%d",dtot);
        Color dclr=(dtot==0)?C_GREEN:(dtot<10)?CLITERAL(Color){255,180,80,255}:C_RED;
        DrawText(db,820,y,16,dclr);
    }
    bool backClk=DrawBtn(SW/2-70,(float)(SH-54),140,38,"BACK",CLITERAL(Color){40,40,80,255},C_ACCENT,18);
    if(backClk){ gState=S_HOME; PlaySFX(sndClick); }
}

static void DrawInstructions(void){
    DrawSpaceBg();
    DrawCT("HOW TO PLAY",SW/2,20,44,C_ACCENT);
    int lx=36,ly=80;
    DrawText("CONTROLS:",lx,ly,21,C_GOLD);
    DrawText("LEFT/RIGHT Arrow = Move",lx,ly+28,16,WHITE);
    DrawText("SPACE or UP Arrow = Flip gravity",lx,ly+50,16,WHITE);
    DrawText("OBJECTIVE:",lx,ly+94,21,C_GOLD);
    DrawText("1. Collect ALL yellow stars in the level",lx,ly+118,15,WHITE);
    DrawText("2. Reach the glowing green EXIT door",lx,ly+138,15,WHITE);
    DrawText("3. Complete 3 levels to finish a theme!",lx,ly+158,15,WHITE);
    DrawText("HAZARDS — things that kill you:",lx,ly+186,21,CLITERAL(Color){180,210,255,255});
    DrawRectangle(lx-4,ly+210,340,132,CLITERAL(Color){15,20,45,200});
    DrawRectangleLinesEx((Rectangle){(float)(lx-4),(float)(ly+210),340,132},2,CLITERAL(Color){80,120,200,200});
    DrawText("^  Floor spikes   (tip points UP)",      lx+4,ly+216,15,CLITERAL(Color){200,210,240,255});
    DrawText("v  Ceiling spikes (tip points DOWN)",    lx+4,ly+236,15,CLITERAL(Color){200,210,240,255});
    DrawText("   Both are bright RED — watch carefully",lx+4,ly+256,13,CLITERAL(Color){255,180,180,220});
    DrawText("!  Falling off the BOTTOM of the screen",lx+4,ly+276,15,CLITERAL(Color){200,210,240,255});
    DrawText("!  Floating off the TOP of the screen",  lx+4,ly+296,15,CLITERAL(Color){200,210,240,255});
    DrawText("!  Each death deducts 50 pts from score",lx+4,ly+316,14,CLITERAL(Color){255,160,100,220});
    DrawText("PROGRESS:",lx,ly+356,21,C_GOLD);
    DrawText("Level progress is AUTO-SAVED.",lx,ly+380,15,C_GREEN);
    DrawText("Log out and back in — you resume where",lx,ly+400,14,CLITERAL(Color){180,220,180,255});
    DrawText("you left off. Score and deaths are kept!",lx,ly+418,14,CLITERAL(Color){180,220,180,255});
    DrawText("THEMES:",lx,ly+450,21,C_GOLD);
    static const char* diffs[3]={"Beginner — slow gravity","Intermediate — medium gravity","Expert — high gravity, fast"};
    for(int i=0;i<3;i++){
        char lb[80]; sprintf(lb,"%s  |  %s",themeNames[i],diffs[i]);
        DrawText(lb,lx,ly+476+i*22,13,themeColors[i]);
    }
    int dx=530,dy=80,dw=390,dh=420;
    DrawRectangle(dx,dy,dw,dh,CLITERAL(Color){8,6,22,220});
    DrawRectangleLinesEx((Rectangle){(float)dx,(float)dy,(float)dw,(float)dh},2,C_ACCENT);
    DrawCT("LIVE DEMO",dx+dw/2,dy+6,15,C_ACCENT);
    DrawRectangle(dx,dy+dh-28,dw,28,C_WALL);
    DrawRectangle(dx,dy,dw,28,C_WALL);
    DrawRectangle(dx+40,dy+dh-108,80,16,C_PLAT);
    DrawRectangle(dx+160,dy+dh-200,80,16,C_PLAT);
    demoTimer+=GetFrameTime();
    float sp=1.0f+0.2f*sinf(demoTimer*3);
    DrawCircle(dx+200,dy+dh-230,(int)(9*sp),C_STAR);
    {
        float fcx=dx+290, fbaseY=dy+dh-28, ftipY=fbaseY-SPIKE_H;
        DrawTriangle((Vector2){fcx,ftipY},(Vector2){fcx-7,fbaseY},(Vector2){fcx+7,fbaseY},C_SPIKE);
        DrawCircle((int)fcx,(int)ftipY+2,2,CLITERAL(Color){255,180,180,200});
        DrawText("^ floor spike",dx+250,dy+dh-60,11,C_RED);
    }
    {
        float ccx=dx+290, cbaseY=dy+28, ctipY=cbaseY+SPIKE_H;
        DrawTriangle((Vector2){ccx-7,cbaseY},(Vector2){ccx+7,cbaseY},(Vector2){ccx,ctipY},C_SPIKE);
        DrawCircle((int)ccx,(int)ctipY-2,2,CLITERAL(Color){255,180,180,200});
        DrawText("v ceiling spike",dx+248,dy+50,11,C_RED);
    }
    int step=(int)(demoTimer/0.8f)%6;
    float tgx[]={(float)(dx+60),(float)(dx+90),(float)(dx+170),(float)(dx+230),(float)(dx+270),(float)(dx+310)};
    bool gd[]={true,true,true,false,false,true};
    demoGravDown=gd[step];
    demoPVY+=demoGravDown?0.25f:-0.25f; demoPVY=Cf(demoPVY,-6,6);
    demoPY+=demoPVY; demoPX+=(tgx[step]-demoPX)*0.08f;
    float fl=(float)(dy+dh-28-26),ce=(float)(dy+28);
    if(demoGravDown&&demoPY>=fl){demoPY=fl;demoPVY=0;}
    if(!demoGravDown&&demoPY<=ce){demoPY=ce;demoPVY=0;}
    DrawRectangleRounded((Rectangle){demoPX,demoPY,26,26},0.3f,4,C_PLAYER);
    float ey=demoGravDown?demoPY+4:demoPY+16;
    DrawCircle((int)demoPX+7,(int)ey,3,WHITE);
    DrawCircle((int)demoPX+19,(int)ey,3,WHITE);
    if(step==3) DrawText("SPACE!",dx+dw/2-30,dy+dh/2,17,C_GOLD);
    DrawRectangleRounded((Rectangle){(float)(dx+dw-50),(float)(dy+dh-76),34,48},0.2f,4,C_DOOR_ON);
    DrawText("EXIT",(int)(dx+dw-48),(int)(dy+dh-64),12,WHITE);
    bool backClk=DrawBtn(SW/2-70,(float)(SH-50),140,36,"BACK",CLITERAL(Color){40,40,80,255},C_ACCENT,18);
    if(backClk){ gState=S_HOME; PlaySFX(sndClick); }
}

static void DrawChat(void){
    DrawSpaceBg();
    DrawCT("COMMUNITY CHAT",SW/2,14,34,C_ACCENT);
    int cx=28,cy=58,cw=SW-56,ch=SH-160;
    DrawRectangle(cx,cy,cw,ch,CLITERAL(Color){10,8,24,200});
    DrawRectangleLinesEx((Rectangle){(float)cx,(float)cy,(float)cw,(float)ch},2,CLITERAL(Color){55,55,95,255});
    BeginScissorMode(cx+2,cy+2,cw-4,ch-4);
    int vis=(ch-8)/23;
    int start=chatCount-vis-chatScroll; if(start<0)start=0;
    for(int i=start;i<chatCount&&i<start+vis;i++){
        int y=cy+6+(i-start)*23;
        bool mine=(loggedInIdx>=0&&strcmp(chatLog[i].username,users[loggedInIdx].username)==0);
        char fullline[CHAT_LEN+NAME_LEN+20];
        sprintf(fullline,"[%s] %s: %s",chatLog[i].timestamp,chatLog[i].username,chatLog[i].msg);
        DrawText(fullline,cx+6,y,15,mine?CLITERAL(Color){200,220,255,255}:CLITERAL(Color){180,220,180,255});
    }
    EndScissorMode();
    int ix=28,iy=SH-86,iw=SW-152,ih=38;
    if(BtnHit(ix,iy,iw,ih)) chatActive=true;
    DrawRectangle(ix,iy,iw,ih,CLITERAL(Color){18,14,40,200});
    DrawRectangleLinesEx((Rectangle){(float)ix,(float)iy,(float)iw,(float)ih},2,
                         chatActive?C_ACCENT:CLITERAL(Color){55,55,95,255});
    char disp[CHAT_LEN+2]; strcpy(disp,chatInput);
    if(chatActive){int n=(int)strlen(disp);disp[n]='|';disp[n+1]='\0';}
    DrawText(disp,ix+6,iy+10,17,WHITE);
    bool sendClk=DrawBtn(SW-118,iy,88,38,"SEND",C_ACCENT,C_ACCENT,17);
    if((sendClk||(chatActive&&IsKeyPressed(KEY_ENTER)))&&chatInputLen>0&&loggedInIdx>=0){
        ChatMsg cm={0};
        strncpy(cm.username,users[loggedInIdx].username,NAME_LEN-1);
        strncpy(cm.msg,chatInput,CHAT_LEN-1);
        GetTime12(cm.timestamp);
        if(chatCount<MAX_CHAT) chatLog[chatCount++]=cm;
        else{ memmove(chatLog,chatLog+1,(MAX_CHAT-1)*sizeof(ChatMsg)); chatLog[MAX_CHAT-1]=cm; }
        memset(chatInput,0,CHAT_LEN); chatInputLen=0;
        SaveData(); PlaySFX(sndClick);
    }
    bool backClk=DrawBtn(28,SH-38,110,30,"BACK",CLITERAL(Color){40,40,80,255},C_ACCENT,15);
    if(backClk){ gState=S_HOME; chatActive=false; PlaySFX(sndClick); }
    bool upClk  =DrawBtn(SW-50,cy+4,   40,30," UP",CLITERAL(Color){40,40,70,255},C_ACCENT,13);
    bool downClk=DrawBtn(SW-50,cy+ch-36,40,30,"DWN",CLITERAL(Color){40,40,70,255},C_ACCENT,13);
    if(upClk&&chatScroll<chatCount) chatScroll++;
    if(downClk&&chatScroll>0)       chatScroll--;
    if(chatActive) HandleText(chatInput,&chatInputLen,CHAT_LEN-1);
    char oc[32]; sprintf(oc,"Users: %d",userCount);
    DrawText(oc,SW-90,14,14,CLITERAL(Color){140,200,140,200});
    DrawCT("CLICK input to type  |  UP/DWN buttons to scroll",SW/2,SH-14,13,CLITERAL(Color){100,100,120,200});
}

static void DrawDead(void){
    DrawRectangle(0,0,SW,SH,CLITERAL(Color){80,10,10,185});
    DrawCT("YOU DIED",SW/2,160,64,C_RED);
    DrawCT("Cause: spike or fell out of bounds",SW/2,230,18,CLITERAL(Color){255,160,160,220});
    char buf[80];
    sprintf(buf,"Deaths this run: %d  (-%d pts penalty)",deathCount,deathCount*50);
    DrawCT(buf,SW/2,262,17,CLITERAL(Color){255,180,100,255});
    sprintf(buf,"Score so far: %d",sessionScore);
    DrawCT(buf,SW/2,294,22,C_GOLD);
    DrawCT("Progress is saved — score & level kept.",SW/2,330,15,C_GREEN);
    bool retryClk=DrawBtn(SW/2-110,370,200,48,"RETRY",CLITERAL(Color){100,30,30,255},C_RED,22);
    if(retryClk||IsKeyPressed(KEY_ENTER)){
        PlaySFX(sndClick); LoadLevel(currentLevel); StartCountdown();
    }
    bool menuClk=DrawBtn(SW/2-110,432,200,44,"MAIN MENU",CLITERAL(Color){30,30,80,255},C_ACCENT,20);
    if(menuClk){ UpdateLeaderboard(); gState=S_HOME; PlaySFX(sndClick); }
}

static void DrawLevelWin(void){
    DrawRectangle(0,0,SW,SH,CLITERAL(Color){10,50,20,185});
    DrawCT("YOU WON!!",SW/2,80,70,C_GOLD);
    float pulse=0.5f+0.5f*sinf((float)GetTime()*4);
    Color gc=C_GOLD; gc.a=(unsigned char)(80+pulse*120);
    DrawCT("YOU WON!!",SW/2,78,74,gc);
    char buf[80];
    sprintf(buf,"Level %d Complete!",currentLevel+1); DrawCT(buf,SW/2,164,36,C_DOOR_ON);
    sprintf(buf,"Stars: %d / %d",starsGot,totalStars);DrawCT(buf,SW/2,216,26,C_STAR);
    sprintf(buf,"Score: %d",sessionScore);             DrawCT(buf,SW/2,250,24,WHITE);
    if(deathCount>0){
        sprintf(buf,"Deaths: %d  (-%d pts applied to final)",deathCount,deathCount*50);
        DrawCT(buf,SW/2,278,14,CLITERAL(Color){255,160,100,220});
    }
    DrawLevelDots(SW/2,302,currentLevel);
    if(currentLevel<2){
        DrawCT("Next level ready!",SW/2,346,22,C_GREEN);
        bool nxtClk=DrawBtn(SW/2-110,380,200,48,"NEXT LEVEL",CLITERAL(Color){20,80,30,255},C_GREEN,21);
        if(nxtClk||IsKeyPressed(KEY_ENTER)){
            PlaySFX(sndClick); currentLevel++; SaveRunProgress(); SaveData();
            LoadLevel(currentLevel); StartCountdown();
        }
        bool replayClk=DrawBtn(SW/2-340,380,200,48,"REPLAY LVL",CLITERAL(Color){60,40,0,255},C_GOLD,19);
        if(replayClk){ PlaySFX(sndClick); LoadLevel(currentLevel); StartCountdown(); }
        if(currentLevel>0){
            bool prevClk=DrawBtn(SW/2+140,380,200,48,"PREV LEVEL",CLITERAL(Color){40,30,80,255},C_ACCENT,19);
            if(prevClk){ PlaySFX(sndClick); currentLevel--; SaveRunProgress(); SaveData(); LoadLevel(currentLevel); StartCountdown(); }
        }
    } else {
        DrawCT("ALL 3 LEVELS DONE!",SW/2,346,26,C_GOLD);
        bool nxtClk=DrawBtn(SW/2-110,380,200,48,"FINISH",CLITERAL(Color){80,60,0,255},C_GOLD,22);
        if(nxtClk||IsKeyPressed(KEY_ENTER)){ PlaySFX(sndWin); gState=S_GAMEOVER; }
        bool replayClk=DrawBtn(SW/2-340,380,200,48,"REPLAY LVL",CLITERAL(Color){60,40,0,255},C_GOLD,19);
        if(replayClk){ PlaySFX(sndClick); LoadLevel(currentLevel); StartCountdown(); }
        bool prevClk=DrawBtn(SW/2+140,380,200,48,"PREV LEVEL",CLITERAL(Color){40,30,80,255},C_ACCENT,19);
        if(prevClk){ PlaySFX(sndClick); currentLevel--; SaveRunProgress(); SaveData(); LoadLevel(currentLevel); StartCountdown(); }
    }
    bool menuClk=DrawBtn(SW/2-80,444,160,38,"MAIN MENU",CLITERAL(Color){30,30,80,255},C_ACCENT,16);
    if(menuClk){ UpdateLeaderboard(); gState=S_HOME; PlaySFX(sndClick); }
}

static void DrawGameOver(void){
    DrawSpaceBg();
    DrawCT("CONGRATULATIONS!",SW/2,100,50,C_GOLD);
    char buf[80];
    sprintf(buf,"Theme: %s",themeNames[theme]); DrawCT(buf,SW/2,172,26,themeColors[theme]);
    sprintf(buf,"Raw Score: %d",sessionScore);  DrawCT(buf,SW/2,210,24,CLITERAL(Color){180,180,180,255});
    int penalty=deathCount*50;
    int netScore=sessionScore-penalty; if(netScore<0)netScore=0;
    sprintf(buf,"Death Penalty: -%d  (%d deaths x 50)",penalty,deathCount);
    DrawCT(buf,SW/2,240,16,CLITERAL(Color){255,150,100,220});
    sprintf(buf,"NET SCORE: %d",netScore); DrawCT(buf,SW/2,266,34,C_GOLD);
    sprintf(buf,"Deaths: %d",deathCount);  DrawCT(buf,SW/2,308,20,C_RED);
    if(loggedInIdx>=0&&sessionScore>=users[loggedInIdx].highScore[theme])
        DrawCT("NEW HIGH SCORE!",SW/2,300,30,C_GOLD);
    DrawLevelDots(SW/2,345,2);
    if(loggedInIdx>=0&&!users[loggedInIdx].themeDone[theme]){
        users[loggedInIdx].themeDone[theme]=1;
        ClearRunProgress(); SaveData();
        if(theme<NUM_THEMES-1){
            char ub[64]; sprintf(ub,"%s UNLOCKED!",themeNames[theme+1]);
            DrawCT(ub,SW/2,378,24,themeColors[theme+1]);
        }
    }
    bool menuClk=DrawBtn(SW/2-110,420,200,50,"MAIN MENU",CLITERAL(Color){40,40,80,255},C_ACCENT,22);
    if(menuClk||IsKeyPressed(KEY_ENTER)){ PlaySFX(sndClick); gState=S_HOME; homeSelected=0; }
}

static void DrawWorld(void){
    DrawSpaceBg();
    for(int x=0;x<SW;x+=TILE) DrawLine(x,0,x,SH,CLITERAL(Color){255,255,255,6});
    for(int y=0;y<SH;y+=TILE) DrawLine(0,y,SW,y,CLITERAL(Color){255,255,255,6});
    for(int i=0;i<platCnt;i++){
        DrawRectangleRec((Rectangle){platforms[i].x,platforms[i].y,platforms[i].w,platforms[i].h},platforms[i].col);
        DrawRectangle((int)platforms[i].x,(int)platforms[i].y,(int)platforms[i].w,3,CLITERAL(Color){255,255,255,45});
    }
    for(int i=0;i<starCnt;i++){
        if(stars[i].collected) continue;
        float p=1.0f+0.18f*sinf(stars[i].pulse);
        float r=stars[i].r*p;
        DrawCircle((int)stars[i].x,(int)stars[i].y,(int)(r+7),CLITERAL(Color){255,220,50,30});
        DrawCircle((int)stars[i].x,(int)stars[i].y,(int)(r+3),CLITERAL(Color){255,220,50,65});
        DrawCircle((int)stars[i].x,(int)stars[i].y,(int)r,C_STAR);
        DrawLine((int)stars[i].x,(int)stars[i].y-15,(int)stars[i].x,(int)stars[i].y+15,CLITERAL(Color){255,255,180,80});
        DrawLine((int)stars[i].x-15,(int)stars[i].y,(int)stars[i].x+15,(int)stars[i].y,CLITERAL(Color){255,255,180,80});
    }
    DrawSpikes(spikes,spikeCnt,TILE,SPIKE_H,SPIKE_W);
    Color dc=(starsGot==totalStars)?C_DOOR_ON:C_DOOR_OFF;
    DrawRectangleRounded((Rectangle){door.x,door.y,door.w,door.h},0.2f,6,dc);
    if(starsGot==totalStars){
        DrawRectangleRoundedLines((Rectangle){door.x-3,door.y-3,door.w+6,door.h+6},0.3f,6,
                                  CLITERAL(Color){100,255,200,120});
        DrawCT("EXIT",(int)door.x+(int)door.w/2,(int)door.y+(int)door.h/2-6,13,WHITE);
    } else {
        char db2[8]; sprintf(db2,"%d*",totalStars-starsGot);
        DrawCT(db2,(int)door.x+(int)door.w/2,(int)door.y+(int)door.h/2-5,12,CLITERAL(Color){170,170,170,190});
    }
    DrawPart(); DrawPlayer(); DrawHUD();
    if(BtnHit(SW-58,4,52,30)){ showVolume=!showVolume; PlaySFX(sndClick); }
}

/* ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
   MAIN LOOP
━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━ */
int main(void){
    InitWindow(SW,SH,"Gravity Flip Platformer");
    SetTargetFPS(FPS);
    InitSounds(); LoadData(); InitBgObjects();
    gState=S_LOGIN; theme=0; bgScroll=0;
    homeSelected=0; loginField=0; regField=0; showVolume=false;
    while(!WindowShouldClose()){
        float dt=GetFrameTime();
        bgScroll+=0.4f;
        UpdateBgObjects(dt);
        if(gState==S_COUNTDOWN){
            countdownTimer-=dt;
            if(countdownTimer<=0){
                if(countdownVal>0){ countdownVal--; countdownTimer=1.0f; PlaySFX(sndClick); }
                else gState=S_PLAYING;
            }
        } else if(gState==S_PLAYING){
            float speed=ThemeSpeed(theme), grav=ThemeGrav(theme);
            player.vx=0;
            if(IsKeyDown(KEY_LEFT))  player.vx=-speed;
            if(IsKeyDown(KEY_RIGHT)) player.vx= speed;
            if(player.flipCool>0) player.flipCool--;
            if((IsKeyPressed(KEY_SPACE)||IsKeyPressed(KEY_UP))&&player.flipCool==0){
                player.gravDown=!player.gravDown;
                player.vy*=-0.25f; player.flipCool=14;
                SpawnPart(player.x+player.w/2,player.y+player.h/2,CLITERAL(Color){150,230,255,255},10);
                PlaySFX(sndFlip);
            }
            float g=player.gravDown?grav:-grav;
            player.vy+=g; player.vy=Cf(player.vy,-MAX_FALL,MAX_FALL);
            player.x+=player.vx;
            if(player.x<0) player.x=0;
            if(player.x+player.w>SW) player.x=SW-player.w;
            for(int i=0;i<platCnt;i++){
                if(!platforms[i].solid) continue;
                if(RectHit(player.x,player.y,player.w,player.h,
                           platforms[i].x,platforms[i].y,platforms[i].w,platforms[i].h)){
                    if(player.vx>0) player.x=platforms[i].x-player.w;
                    else            player.x=platforms[i].x+platforms[i].w;
                    player.vx=0;
                }
            }
            player.onGround=false;
            player.y+=player.vy;
            for(int i=0;i<platCnt;i++){
                if(!platforms[i].solid) continue;
                if(RectHit(player.x,player.y,player.w,player.h,
                           platforms[i].x,platforms[i].y,platforms[i].w,platforms[i].h)){
                    if(player.vy>0){player.y=platforms[i].y-player.h;
                                    if(player.gravDown)player.onGround=true;}
                    else           {player.y=platforms[i].y+platforms[i].h;
                                    if(!player.gravDown)player.onGround=true;}
                    player.vy=0;
                }
            }
            player.trailX[player.trailHead]=player.x;
            player.trailY[player.trailHead]=player.y;
            player.trailHead=(player.trailHead+1)%14;
            for(int i=0;i<starCnt;i++){
                if(stars[i].collected) continue;
                stars[i].pulse+=0.07f;
                float cx2=player.x+player.w/2, cy2=player.y+player.h/2;
                float dx=cx2-stars[i].x, dy=cy2-stars[i].y;
                if(dx*dx+dy*dy<(stars[i].r+14)*(stars[i].r+14)){
                    stars[i].collected=true; starsGot++;
                    int bonus=100*(1+theme); sessionScore+=bonus;
                    SpawnPart(stars[i].x,stars[i].y,C_STAR,14);
                    PlaySFX(sndStar);
                    char sm[24]; sprintf(sm,"+%d",bonus); SetStatus(sm);
                }
            }
            bool died=false;
            for(int i=0;i<spikeCnt&&!died;i++)
                if(RectHit(player.x+3,player.y+3,player.w-6,player.h-6,
                           spikes[i].hx,spikes[i].hy,spikes[i].hw,spikes[i].hh))
                    died=true;
            if(died){
                deathCount++; SaveRunProgress(); SaveData();
                SpawnPart(player.x+player.w/2,player.y+player.h/2,C_RED,20);
                PlaySFX(sndDie); gState=S_DEAD;
            }
            if(!died&&starsGot==totalStars){
                if(RectHit(player.x,player.y,player.w,player.h,door.x,door.y,door.w,door.h)){
                    int bonus=500*(currentLevel+1)*(1+theme); sessionScore+=bonus;
                    SpawnPart(door.x+door.w/2,door.y+door.h/2,C_DOOR_ON,20);
                    PlaySFX(sndWin); UpdateLeaderboard(); gState=S_LEVELWIN;
                }
            }
            if(!died&&(player.y<-TILE||player.y>SH+TILE)){
                deathCount++; SaveRunProgress(); SaveData();
                PlaySFX(sndDie); gState=S_DEAD;
            }
            UpdatePart();
            if(BtnHit(SW-58,4,52,30)){ showVolume=!showVolume; PlaySFX(sndClick); }
        } else if(gState==S_DEAD||gState==S_LEVELWIN){
            UpdatePart();
        }
        BeginDrawing();
        switch(gState){
            case S_LOGIN:        DrawLogin();        break;
            case S_REGISTER:     DrawRegister();     break;
            case S_HOME:         DrawHome();         break;
            case S_THEMESEL:     DrawThemeSelect();  break;
            case S_THEMEGUIDE:   DrawThemeGuide();   break;
            case S_COUNTDOWN:    DrawCountdown();    break;
            case S_LEADERBOARD:  DrawLeaderboard();  break;
            case S_INSTRUCTIONS: DrawInstructions(); break;
            case S_CHAT:         DrawChat();         break;
            case S_GAMEOVER:     DrawGameOver();     break;
            case S_PLAYING:
            case S_DEAD:
            case S_LEVELWIN:
                DrawWorld();
                if(gState==S_DEAD)     DrawDead();
                if(gState==S_LEVELWIN) DrawLevelWin();
                break;
        }
        if(showVolume&&gState!=S_LOGIN&&gState!=S_REGISTER)
            DrawVolumeOverlay();
        EndDrawing();
    }
    if(soundReady){
        UnloadSound(sndClick); UnloadSound(sndStar);
        UnloadSound(sndDie);   UnloadSound(sndFlip); UnloadSound(sndWin);
        CloseAudioDevice();
    }
    SaveData();
    CloseWindow();
    return 0;
}