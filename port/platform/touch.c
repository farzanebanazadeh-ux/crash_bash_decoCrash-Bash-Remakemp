/* On-screen buttons for a touch screen (touch.h): a d-pad on the left, the four face buttons on the right, the shoulder buttons in the
 * top corners, and Select and Start, sized by the screen's shorter side, up to a phone's, and kept clear of a notch (the window's safe
 * area). They're drawn thin and faint over the picture, and fainter still once nothing's touched them for a while, so they keep out of
 * the game's way; what a finger can press is bigger than what's drawn. Each finger holds what it's on, and slides: round the d-pad, or
 * from one face button to the next. Or they're apart from the picture, in a part of the screen of their own (buttons_apart, below). */
#include <math.h>
#include <SDL3/SDL.h>
#include "platform.h"
#include "settings.h"
#include "touch.h"

/* Mobile Studio: personal, local-only touch profiles. One row per control.
 * Java's editor writes the file atomically. Game logic still sees ordinary pad bits. */
#include <stdio.h>
#include <string.h>
#define MOBILE_PROFILES 33
#define MOBILE_BUTTONS 11
typedef struct { float x,y,r; unsigned rgb; int shape,bit,icon,on; } MobileButton;
typedef struct { MobileButton b[MOBILE_BUTTONS]; int valid; float alpha; } MobileProfile;
static MobileProfile Mobile[MOBILE_PROFILES];
static int MobileMode=-1, MobileMenu;
static int StickOwner=-1;
static float StickX,StickY;
static int StickProfile=-1;
static void stick_reset(void){StickOwner=-1;StickX=StickY=0;}
static Uint64 MobileRead;
static MobileProfile MobileDefault[MOBILE_PROFILES];
static int MobileDefaultsReady;
void touch_set_mode(int mode) { if(MobileMode!=mode) stick_reset(); MobileMode=mode; }
void touch_set_menu(int on) { if(MobileMenu!=on) stick_reset(); MobileMenu=on; }
static void mobile_read(void) {
#ifdef SDL_PLATFORM_ANDROID
    char path[1024], line[256];
    const char *dir;
    FILE *f;
    Uint64 now=SDL_GetTicks();
    if (MobileRead && now-MobileRead<500) return;
    MobileRead=now;
    dir=SDL_GetAndroidInternalStoragePath();
    if (!dir) return;
    SDL_snprintf(path,sizeof(path),"%s/mobile-controls.txt",dir);
    f=fopen(path,"r");
    if (!f) { memset(Mobile,0,sizeof(Mobile)); return; }
    memset(Mobile,0,sizeof(Mobile));
    while (fgets(line,sizeof(line),f)) {
        int p,i,shape,bit,icon,on;
        float x,y,r,alpha;
        unsigned rgb;
        if (sscanf(line,"p %d %f",&p,&alpha)==2 && p>=0 && p<MOBILE_PROFILES && alpha>=0.15f && alpha<=1) {
            Mobile[p].valid=1; Mobile[p].alpha=alpha;
        } else if (sscanf(line,"b %d %d %f %f %f %x %d %d %d %d",&p,&i,&x,&y,&r,&rgb,&shape,&bit,&icon,&on)==10 &&
                   p>=0 && p<MOBILE_PROFILES && i>=0 && i<MOBILE_BUTTONS &&
                   x>=0 && x<=1 && y>=0 && y<=1 && r>=0.025f && r<=0.20f &&
                   shape>=0 && shape<=2 && icon>=0 && icon<=18 && bit>=0 && bit<=0xffff) {
            Mobile[p].b[i]=(MobileButton){x,y,r,rgb&0xffffff,shape,bit,icon,on!=0};
        }
    }
    fclose(f);
#endif
}
/* The action icon is independent of the binding: players can change both.
 * Defaults retain every original button; no move is disabled on any challenge.
 * Mode numbers are the LevelNames[] order in game/main/main.c. */
static void mobile_defaults(void) {
    static const float X[]={.12f,.85f,.91f,.85f,.79f,.07f,.07f,.93f,.93f,.42f,.58f};
    static const float Y[]={.73f,.61f,.73f,.85f,.73f,.13f,.24f,.13f,.24f,.93f,.93f};
    static const int Bits[]={0,PAD_TRIANGLE,PAD_CIRCLE,PAD_CROSS,PAD_SQUARE,PAD_L1,PAD_L2,PAD_R1,PAD_R2,PAD_SELECT,PAD_START};
    int i,m;
    if(MobileDefaultsReady) return;
    MobileDefaultsReady=1;
    for(m=0;m<MOBILE_PROFILES;m++) {
        MobileProfile *p=&MobileDefault[m]; int mode=m-1;
        p->alpha=.78f;p->valid=1;
        for(i=0;i<MOBILE_BUTTONS;i++) {
            MobileButton *q=&p->b[i];
            *q=(MobileButton){X[i],Y[i],i==0?.14f:i<5?.064f:.041f,0x93e2ff,0,Bits[i],0,1};
            if(i==10)q->icon=7;
        }
        if(mode>=0 && mode<32){
            for(i=1;i<10;i++)p->b[i].on=0;
            p->b[1].icon=18;p->b[9].icon=0;
            p->b[1].on=1;p->b[1].r=.036f;p->b[1].x=.94f;p->b[1].y=.20f;
            p->b[9].on=1;p->b[9].r=.035f;p->b[9].x=.06f;p->b[9].y=.10f;
            p->b[4].on=1;p->b[4].x=.91f;p->b[4].y=.74f;p->b[4].r=.083f;
            p->b[2].x=.90f;p->b[2].y=.49f;p->b[2].r=.068f;
            p->b[3].x=.79f;p->b[3].y=.85f;p->b[3].r=.068f;
            p->b[10].x=.94f;p->b[10].y=.075f;p->b[10].r=.037f;
            if(mode<=4){p->b[2].on=p->b[3].on=1;}
            else if(mode<=9){p->b[2].on=p->b[5].on=p->b[7].on=1;p->b[5].x=.77f;p->b[5].y=.48f;p->b[7].x=.77f;p->b[7].y=.23f;p->b[5].r=p->b[7].r=.058f;if(mode==5)p->b[3].on=1;}
            else if(mode>=14&&mode<=17){p->b[5].on=1;p->b[5].x=.80f;p->b[5].y=.51f;p->b[5].r=.068f;if(mode==15)p->b[3].on=1;}
            else if(mode==21)p->b[2].on=1;
            else if(mode>=23&&mode<=26){p->b[2].on=p->b[7].on=1;if(mode==25)p->b[3].on=1;}
            else if(mode==27)p->b[3].on=1;
            else if(mode==30)p->b[2].on=1;
            else if(mode==22||mode==31){for(i=1;i<11;i++)p->b[i].on=1;p->b[4].x=.79f;p->b[4].y=.73f;p->b[4].r=.064f;p->b[2].x=.91f;p->b[2].y=.73f;p->b[2].r=.064f;p->b[1].x=.85f;p->b[1].y=.61f;}
        }
        if(mode>=0 && mode<=4){p->b[2].icon=4;p->b[3].icon=1;p->b[4].icon=2;}
        else if(mode>=5 && mode<=9){p->b[2].icon=8;p->b[4].icon=3;p->b[5].icon=10;p->b[7].icon=11;if(mode==5){p->b[3].icon=9;p->b[7].icon=5;}}
        else if(mode>=10 && mode<=13)p->b[4].icon=3;
        else if(mode>=14 && mode<=17){p->b[4].icon=12;p->b[5].icon=5;p->b[7].icon=5;if(mode==15)p->b[3].icon=13;}
        else if(mode>=18 && mode<=21){p->b[4].icon=5;if(mode==21)p->b[2].icon=8;}
        else if(mode>=23 && mode<=26){p->b[4].icon=5;p->b[2].icon=3;p->b[7].icon=14;p->b[7].r=.065f;p->b[7].x=.90f;p->b[7].y=.43f;if(mode==25)p->b[3].icon=1;}
        else if(mode==27){p->b[4].icon=2;p->b[3].icon=1;}
        else if(mode==28)p->b[4].icon=5;
        else if(mode==29)p->b[4].icon=15;
        else if(mode==30){p->b[4].icon=16;p->b[2].icon=17;}
        else if(mode==22||mode==31){p->b[4].icon=3;}
        for(i=1;i<MOBILE_BUTTONS;i++){static const unsigned palette[]={0xC2DAEA,0x64C9FF,0xFFB067,0xFFD66B,0x8BDDB5,0xA7E97F,0xFF8A96,0xDCE7F4,0xE2A2FF,0x71D6EA,0xBBD8F0,0xBBD8F0,0xFFCE8B,0xA8AFFF,0x8BE7A7,0xFFB267,0xFFBD6C,0xCBA8FF,0xDCE7F4};p->b[i].rgb=palette[p->b[i].icon];}
    }
}
static const MobileProfile *mobile_profile(int w,int h) {
    mobile_read();
    /* Keep stock menu controls and portrait controls as a safe fallback. */
    if (MobileMenu || settings()->launcher || w<h || MobileMode<0) return NULL;
    mobile_defaults();
    if(MobileMode>=32) return Mobile[0].valid ? &Mobile[0] : &MobileDefault[0];
    if (Mobile[MobileMode+1].valid) return &Mobile[MobileMode+1];
    mobile_defaults();
    if(Mobile[0].valid) { static MobileProfile merged; int i; merged=Mobile[0]; for(i=0;i<MOBILE_BUTTONS;i++) if(merged.b[i].icon==0 && merged.b[i].bit==MobileDefault[MobileMode+1].b[i].bit) merged.b[i].icon=MobileDefault[MobileMode+1].b[i].icon; return &merged; }
    return &MobileDefault[MobileMode+1];
}
/* The Android cheats panel sends an explicit offline-only command.
 * Do not change any shared game state when playing online. */
int touch_cheats_poll(int online,int *enabled,unsigned *flags){
#ifdef SDL_PLATFORM_ANDROID
    static Uint64 last=0;
    static int oldonline=-1,oldenabled=-1;
    static unsigned oldflags=~0u;
    char path[1024],tmp[1024],status[1024];
    const char *dir=SDL_GetAndroidInternalStoragePath();FILE *f;int changed=0,e;unsigned m;
    Uint64 now=SDL_GetTicks();
    if(!dir||(last&&now-last<250))return 0;
    last=now;
    SDL_snprintf(path,sizeof(path),"%s/mobile-cheat-command.txt",dir);
    f=fopen(path,"r");
    if(f){int ok=fscanf(f,"%d %x",&e,&m)==2;fclose(f);remove(path);
        if(ok&&!online){*enabled=e!=0;*flags=*enabled?(m&0x3ff7u):0;changed=1;}}
    if(changed||online!=oldonline||*enabled!=oldenabled||*flags!=oldflags){
        SDL_snprintf(status,sizeof(status),"%s/mobile-cheat-status.txt",dir);
        SDL_snprintf(tmp,sizeof(tmp),"%s/mobile-cheat-status.tmp",dir);
        f=fopen(tmp,"w");if(f){fprintf(f,"%d %d %x\n",online,*enabled,*flags);if(fclose(f)==0)rename(tmp,status);}
        oldonline=online;oldenabled=*enabled;oldflags=*flags;
    }
    return changed;
#else
    (void)online;(void)enabled;(void)flags;return 0;
#endif
}

static int mobile_hit(const MobileProfile *p,int w,int h,float x,float y) {
    int i, best=-1;
    float dmin=2, u=(float)SDL_min(w,h);
    for(i=1;i<MOBILE_BUTTONS;i++) {
        const MobileButton *b=&p->b[i];
        float dx,dy,d;
        if(!b->on || b->r<=0) continue;
        dx=(x-b->x*w)/(b->r*u);dy=(y-b->y*h)/(b->r*u);d=dx*dx+dy*dy;
        if(b->on && (b->shape==1 ? SDL_max(SDL_fabsf(dx),SDL_fabsf(dy))<=1.12f : d<=1.25f) && d<dmin) {best=i;dmin=d;}
    }
    if(best<0) return 0;
    return p->b[best].bit;
}

#define MAX_FINGERS 10
/* Fainter after this long untouched, over FADE_MS */
#define IDLE_MS 4000
#define FADE_MS 600
#define IDLE_SHARE 0.45f

typedef struct {
    SDL_FingerID id;
    int down;
    int stick;
    float x, y; /* 0 to 1 across the window */
} Finger;

static Finger Fingers[MAX_FINGERS];
/* A finger that starts in the joystick belongs to it until lifted, even
 * beyond the ring. Other fingers can operate actions at the same time. */
static void mobile_stick(const MobileProfile *p,int w,int h) {
    float x,y,r,d;
    const MobileButton *q=&p->b[0];
    StickX=StickY=0;
    if(StickOwner<0||StickOwner>=MAX_FINGERS||!Fingers[StickOwner].down||!q->on||q->r<=0){StickOwner=-1;return;}
    r=q->r*SDL_min(w,h);
    x=(Fingers[StickOwner].x*w-q->x*w)/r;
    y=(Fingers[StickOwner].y*h-q->y*h)/r;
    d=sqrtf(x*x+y*y);
    if(d<=.12f) return;
    if(d>0){float mag=SDL_min(1.0f,(d-.12f)/.88f);StickX=x/d*mag;StickY=y/d*mag;}
}
static int stick_directions(void){
    int bits=0; float d=sqrtf(StickX*StickX+StickY*StickY);
    if(d<.18f)return 0;
    if(StickX/d>.38f)bits|=PAD_RIGHT;else if(StickX/d<-.38f)bits|=PAD_LEFT;
    if(StickY/d>.38f)bits|=PAD_DOWN;else if(StickY/d<-.38f)bits|=PAD_UP;
    return bits;
}
int touch_sticks(unsigned char out[4]){
    SDL_Window *win=host_window();int w,h;const MobileProfile *p;
    if(!win||!SDL_GetWindowSizeInPixels(win,&w,&h)||w<=0||h<=0) return 0;
    p=mobile_profile(w,h);if(!p||!p->b[0].on||StickOwner<0)return 0;
    mobile_stick(p,w,h);if(StickOwner<0)return 0;
    out[0]=out[1]=128;
    out[2]=(unsigned char)SDL_clamp((int)(128+127*StickX),0,255);
    out[3]=(unsigned char)SDL_clamp((int)(128+127*StickY),0,255);
    return 1;
}

/* -1: as the system starts them (shown on Android, where a touch screen is how most play) */
static int Shown = -1;
static Uint64 LastTouch;

/* Where everything is, in the window's pixels */
typedef struct {
    float u;                  /* the shorter side */
    float pad_x, pad_y;       /* the d-pad's centre */
    float face_x, face_y;     /* the face buttons' centre */
    float button_r, spacing;  /* a face button's drawn size, and how far each is from that centre */
    float shoulder[4][4];     /* L1, L2, R1, R2: x0, y0, x1, y1 */
    float small[2][4];        /* Select, Start */
    int apart;                /* in a part of the window of their own, not over the picture */
} Layout;

static const int ShoulderBits[4] = { PAD_L1, PAD_L2, PAD_R1, PAD_R2 };
static const int SmallBits[2] = { PAD_SELECT, PAD_START };
/* Triangle, Circle, Cross, Square: up, right, down, left of the centre */
static const int FaceBits[4] = { PAD_TRIANGLE, PAD_CIRCLE, PAD_CROSS, PAD_SQUARE };
static const float FaceDir[4][2] = { { 0, -1 }, { 1, 0 }, { 0, 1 }, { -1, 0 } };

static int shown(void) {
    if (Shown < 0) {
#ifdef SDL_PLATFORM_ANDROID
        Shown = 1;
#else
        Shown = 0;
#endif
        LastTouch = SDL_GetTicks();
    }
    return Shown;
}

/* The buttons are sized by the screen's short side, up to a phone's: this many of the units a screen's scale is in (Android's dp, 160
   to the inch or so; 420 is the commonest phone's short side). A thumb's no bigger for the screen being so, so a tablet, or the inside
   screen of a phone that folds, gets buttons the size a phone's are, not ones twice that. */
#define PHONE_SHORT_SIDE 420.0f
/* Taller than this for its width, a screen's held upright, with room under a 4:3 picture for the buttons. One nearer square (a folding
   phone's inside screen, either way up) is laid out as one held sideways is. */
#define UPRIGHT_FROM (4.0f / 3)

/* The buttons apart from the picture (the settings' buttons_apart, an option on Android: the user's word, 2026-11-12, for the inside
   screen of a phone that folds): the picture has one part of the screen and the buttons the rest, with nothing of the game under a
   thumb. The buttons are either all below the picture, the shoulder buttons over the d-pad and the face buttons, in a band this much
   of their size (the shoulder buttons clear of the d-pad's reach for a finger); or at its sides, where they are anyway on a screen
   held sideways, the d-pad's width to the left of it and the face buttons' to the right. Whichever leaves a 4:3 picture more room:
   below on a screen that's upright or near square, at the sides on a wide one. */
#define BAND_BELOW 0.66f
#define BAND_SIDE 0.37f
/* There they have no picture to keep out of the way of, so they are plain to see, and stay so */
#define APART_BODY_ALPHA 0.30f
#define APART_MARK_ALPHA 0.90f
enum { BUTTONS_OVER, BUTTONS_BELOW, BUTTONS_SIDES };

/* A window's edges inside its safe area, and the buttons' size, in its pixels */
typedef struct {
    float left, top, right, bottom, u;
} Edges;

static void edges(int w, int h, Edges *e) {
    SDL_Window *win = host_window();
    SDL_Rect safe;
    int ww = 0, wh = 0;
    float scale = win != NULL ? SDL_GetWindowDisplayScale(win) : 0;

    e->left = 0;
    e->top = 0;
    e->right = (float)w;
    e->bottom = (float)h;
    e->u = (float)(w < h ? w : h);
    /* the safe area is in the window's own units, which may not be its pixels */
    if (win != NULL && SDL_GetWindowSafeArea(win, &safe) && SDL_GetWindowSize(win, &ww, &wh) && ww > 0 && wh > 0) {
        float sx = (float)w / ww, sy = (float)h / wh;

        e->left = safe.x * sx;
        e->top = safe.y * sy;
        e->right = (safe.x + safe.w) * sx;
        e->bottom = (safe.y + safe.h) * sy;
    }
    if (scale > 0 && e->u > PHONE_SHORT_SIDE * scale) {
        e->u = PHONE_SHORT_SIDE * scale;
    }
}

static int apart(void) {
    return shown() && settings()->buttons_apart;
}

/* Where the buttons are, and the part of the window that leaves the picture: x0, y0, x1, y1 */
static int placing(int w, int h, const Edges *e, float area[4]) {
    float below = e->bottom - BAND_BELOW * e->u, sides = e->right - e->left - 2 * BAND_SIDE * e->u;

    area[0] = 0;
    area[1] = 0;
    area[2] = (float)w;
    area[3] = (float)h;
    if (!apart() || (below <= 0 && sides <= 0)) {
        return BUTTONS_OVER;
    }
    /* by the height of the 4:3 picture that fits */
    if (SDL_min(below, w * 0.75f) >= SDL_min((float)h, sides * 0.75f)) {
        area[3] = below;
        return BUTTONS_BELOW;
    }
    area[0] = e->left + BAND_SIDE * e->u;
    area[2] = e->right - BAND_SIDE * e->u;
    return BUTTONS_SIDES;
}

void touch_picture_area(int w, int h, int *x, int *y, int *area_w, int *area_h) {
    Edges e;
    float area[4];

    edges(w, h, &e);
    placing(w, h, &e, area);
    *x = (int)area[0];
    *y = (int)area[1];
    *area_w = (int)area[2] - *x;
    *area_h = (int)area[3] - *y;
}

int touch_area_changed(void) {
    static int was = -1;
    int now = apart(), changed = was >= 0 && now != was;

    was = now;
    return changed;
}

static void layout(int w, int h, Layout *l) {
    Edges e;
    float left, top, right, bottom, u, m, area[4];
    int i, upright = h > w * UPRIGHT_FROM, placed, below;

    edges(w, h, &e);
    placed = placing(w, h, &e, area);
    below = placed == BUTTONS_BELOW;
    l->apart = placed != BUTTONS_OVER;
    left = e.left;
    top = e.top;
    right = e.right;
    bottom = e.bottom;
    u = e.u;
    if (below) {
        top = area[3];
    } else if (!upright && bottom - u > top) {
        /* sideways, the shoulder buttons are a phone's height above the bottom, where a phone has them, not up at the top of a big
           screen out of the thumbs' reach */
        top = bottom - u;
    }
    m = 0.025f * u;
    l->u = u;
    l->pad_x = left + m + 0.16f * u;
    l->pad_y = bottom - m - 0.16f * u;
    l->face_x = right - m - 0.16f * u;
    l->face_y = l->pad_y;
    l->button_r = 0.047f * u;
    l->spacing = 0.098f * u;
    for (i = 0; i < 4; i++) {
        float w_ = 0.15f * u, h_ = 0.058f * u, y0 = top + m + (i & 1) * (h_ + 0.022f * u);
        float x0 = i < 2 ? left + m : right - m - w_;

        l->shoulder[i][0] = x0;
        l->shoulder[i][1] = y0;
        l->shoulder[i][2] = x0 + w_;
        l->shoulder[i][3] = y0 + h_;
    }
    /* Select and Start: on a screen held sideways, at the sides under L2 and R2; held upright, or with the buttons all below the
       picture, at the bottom between the d-pad and the face buttons */
    for (i = 0; i < 2; i++) {
        float w_ = 0.085f * u, h_ = 0.04f * u, cx, y0;

        if (!upright && !below) {
            cx = (l->shoulder[i * 2 + 1][0] + l->shoulder[i * 2 + 1][2]) / 2;
            y0 = l->shoulder[i * 2 + 1][3] + 0.04f * u;
        } else {
            cx = w / 2.0f + (i == 0 ? -1 : 1) * 0.08f * u;
            y0 = bottom - m - h_;
        }
        l->small[i][0] = cx - w_ / 2;
        l->small[i][1] = y0;
        l->small[i][2] = cx + w_ / 2;
        l->small[i][3] = y0 + h_;
    }
}

static int in_rect(const float r[4], float x, float y, float slack) {
    return x >= r[0] - slack && x <= r[2] + slack && y >= r[1] - slack && y <= r[3] + slack;
}

/* What a finger at x, y (pixels) presses: more than what's drawn, as a fingertip's no smaller for the buttons being thin */
static int pressed_at(const Layout *l, float x, float y) {
    float dx = x - l->pad_x, dy = y - l->pad_y, d = sqrtf(dx * dx + dy * dy);
    int i, best = -1;
    float best_d = 0;

    if (d < 0.27f * l->u) {
        int b = 0;

        if (d < 0.03f * l->u) {
            return 0;
        }
        /* eight ways: a diagonal is a wedge of its own between two arms */
        if (dx / d > 0.38f) {
            b |= PAD_RIGHT;
        } else if (dx / d < -0.38f) {
            b |= PAD_LEFT;
        }
        if (dy / d > 0.38f) {
            b |= PAD_DOWN;
        } else if (dy / d < -0.38f) {
            b |= PAD_UP;
        }
        return b;
    }
    for (i = 0; i < 4; i++) {
        float bx = l->face_x + FaceDir[i][0] * l->spacing - x, by = l->face_y + FaceDir[i][1] * l->spacing - y;
        float bd = sqrtf(bx * bx + by * by);

        if (bd < 0.085f * l->u && (best < 0 || bd < best_d)) {
            best = i;
            best_d = bd;
        }
    }
    if (best >= 0) {
        return FaceBits[best];
    }
    for (i = 0; i < 4; i++) {
        if (in_rect(l->shoulder[i], x, y, 0.03f * l->u)) {
            return ShoulderBits[i];
        }
    }
    for (i = 0; i < 2; i++) {
        if (in_rect(l->small[i], x, y, 0.03f * l->u)) {
            return SmallBits[i];
        }
    }
    return 0;
}

int touch_claims(float nx,float ny) {
    SDL_Window *win=host_window();
    int w,h;
    Layout l;
    if(!win || !SDL_GetWindowSizeInPixels(win,&w,&h) || w<=0 || h<=0) return 0;
    layout(w,h,&l);
    return pressed_at(&l,nx*w,ny*h)!=0;
}
static int held(const Layout *l, int w, int h) {
    int b = 0, i;
    const MobileProfile *p=mobile_profile(w,h);

    if(p){mobile_stick(p,w,h);b|=stick_directions();}
    for (i = 0; i < MAX_FINGERS; i++) {
        if (Fingers[i].down && (!p || !Fingers[i].stick)) {
            b |= p ? mobile_hit(p,w,h,Fingers[i].x*w,Fingers[i].y*h) : pressed_at(l, Fingers[i].x * w, Fingers[i].y * h);
        }
    }
    return b;
}

void touch_event(const SDL_Event *e) {
    int i, free_slot = -1;

    if (e->type != SDL_EVENT_FINGER_DOWN && e->type != SDL_EVENT_FINGER_MOTION && e->type != SDL_EVENT_FINGER_UP &&
        e->type != SDL_EVENT_FINGER_CANCELED) {
        return;
    }
    LastTouch = SDL_GetTicks();
    for (i = 0; i < MAX_FINGERS; i++) {
        if (Fingers[i].down && Fingers[i].id == e->tfinger.fingerID) {
            break;
        }
        if (!Fingers[i].down && free_slot < 0) {
            free_slot = i;
        }
    }
    if (e->type == SDL_EVENT_FINGER_UP || e->type == SDL_EVENT_FINGER_CANCELED) {
        if (i < MAX_FINGERS) {
            Fingers[i].down = 0; Fingers[i].stick=0;
            if(StickOwner==i)stick_reset();
        }
        return;
    }
    if (i == MAX_FINGERS) {
        if (e->type != SDL_EVENT_FINGER_DOWN || free_slot < 0) {
            return;
        }
        i = free_slot;
        Fingers[i].id = e->tfinger.fingerID;
        Fingers[i].down = 1; Fingers[i].stick=0;
        {SDL_Window *win=host_window();int w,h;
         if(win&&SDL_GetWindowSizeInPixels(win,&w,&h)&&w>0&&h>0){
            const MobileProfile *p=mobile_profile(w,h);
            if(p&&p->b[0].on&&StickOwner<0){
                float dx=(e->tfinger.x-p->b[0].x)*w,dy=(e->tfinger.y-p->b[0].y)*h,r=p->b[0].r*SDL_min(w,h)*1.24f;
                if(dx*dx+dy*dy<=r*r){StickOwner=i;Fingers[i].stick=1;}
            }
         }}
    }
    Fingers[i].x = e->tfinger.x;
    Fingers[i].y = e->tfinger.y;
    Shown = 1;
}

void touch_other_input(void) {
    shown();
    Shown = 0; stick_reset();
}

int touch_buttons(void) {
    SDL_Window *win = host_window();
    int w = 0, h = 0, i, any = 0;
    Layout l;

    for (i = 0; i < MAX_FINGERS; i++) {
        any |= Fingers[i].down;
    }
    if (!any || win == NULL || !SDL_GetWindowSizeInPixels(win, &w, &h) || w <= 0 || h <= 0) {
        return 0;
    }
    layout(w, h, &l);
    return held(&l, w, h);
}

/* --- the shapes --- */

typedef struct {
    TouchVert *v;
    int n, max;
} Out;

static void tri(Out *o, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t rgb) {
    if (o->n + 3 > o->max) {
        return;
    }
    o->v[o->n].x = x0;
    o->v[o->n].y = y0;
    o->v[o->n++].rgb = rgb;
    o->v[o->n].x = x1;
    o->v[o->n].y = y1;
    o->v[o->n++].rgb = rgb;
    o->v[o->n].x = x2;
    o->v[o->n].y = y2;
    o->v[o->n++].rgb = rgb;
}

static void rect(Out *o, float x0, float y0, float x1, float y1, uint32_t rgb) {
    tri(o, x0, y0, x1, y0, x1, y1, rgb);
    tri(o, x0, y0, x1, y1, x0, y1, rgb);
}

static void disc(Out *o, float cx, float cy, float r, uint32_t rgb) {
    int i, n = 40;

    for (i = 0; i < n; i++) {
        float a0 = 6.2831853f * i / n, a1 = 6.2831853f * (i + 1) / n;

        tri(o, cx, cy, cx + r * cosf(a0), cy + r * sinf(a0), cx + r * cosf(a1), cy + r * sinf(a1), rgb);
    }
}

/* A stroke t thick from one point to another, run on by t at each end so strokes meet without gaps */
static void line(Out *o, float x0, float y0, float x1, float y1, float t, uint32_t rgb) {
    float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy), nx, ny;

    if (len <= 0) {
        return;
    }
    dx /= len;
    dy /= len;
    x0 -= dx * t / 2;
    y0 -= dy * t / 2;
    x1 += dx * t / 2;
    y1 += dy * t / 2;
    nx = -dy * t / 2;
    ny = dx * t / 2;
    tri(o, x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, rgb);
    tri(o, x0 + nx, y0 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny, rgb);
}

/* A band t wide round a circle, its pieces meeting edge to edge: see-through, overlaps would show */
static void ring(Out *o, float cx, float cy, float r, float t, uint32_t rgb) {
    int i, n = 40;
    float in = r - t / 2, out = r + t / 2;

    for (i = 0; i < n; i++) {
        float a0 = 6.2831853f * i / n, a1 = 6.2831853f * (i + 1) / n;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);

        tri(o, cx + in * c0, cy + in * s0, cx + out * c0, cy + out * s0, cx + out * c1, cy + out * s1, rgb);
        tri(o, cx + in * c0, cy + in * s0, cx + out * c1, cy + out * s1, cx + in * c1, cy + in * s1, rgb);
    }
}

/* A rectangle's edge, t wide inside it, in four pieces that don't overlap */
static void outline(Out *o, const float r[4], float t, uint32_t rgb) {
    rect(o, r[0], r[1], r[2], r[1] + t, rgb);
    rect(o, r[0], r[3] - t, r[2], r[3], rgb);
    rect(o, r[0], r[1] + t, r[0] + t, r[3] - t, rgb);
    rect(o, r[2] - t, r[1] + t, r[2], r[3] - t, rgb);
}

/* A stroke along x or y from one corner to the next of a shape that turns at each: the horizontal ones take the corners, so each is
   drawn once */
static void edge(Out *o, float x0, float y0, float x1, float y1, float t, uint32_t rgb) {
    if (y0 == y1) {
        rect(o, SDL_min(x0, x1) - t / 2, y0 - t / 2, SDL_max(x0, x1) + t / 2, y0 + t / 2, rgb);
    } else {
        rect(o, x0 - t / 2, SDL_min(y0, y1) + t / 2, x0 + t / 2, SDL_max(y0, y1) - t / 2, rgb);
    }
}

/* Letters as strokes in a box from 0, 0 (top left) to 1, 1: pairs of points, each pair a stroke */
static const float GlyphL[] = { 0, 0, 0, 1, 0, 1, 0.75f, 1 };
static const float GlyphR[] = { 0, 1, 0, 0, 0, 0, 0.6f, 0, 0.6f, 0, 0.8f, 0.15f, 0.8f, 0.15f, 0.8f, 0.35f, 0.8f, 0.35f, 0.6f, 0.5f,
                                0.6f, 0.5f, 0, 0.5f, 0.35f, 0.5f, 0.8f, 1 };
static const float Glyph1[] = { 0.15f, 0.25f, 0.5f, 0, 0.5f, 0, 0.5f, 1 };
static const float Glyph2[] = { 0, 0.2f, 0.15f, 0, 0.15f, 0, 0.6f, 0, 0.6f, 0, 0.8f, 0.2f, 0.8f, 0.2f, 0.8f, 0.4f, 0.8f, 0.4f, 0, 1, 0, 1,
                                0.85f, 1 };

static void glyph(Out *o, const float *pts, int count, float x, float y, float w, float h, float t, uint32_t rgb) {
    int i;

    for (i = 0; i + 3 < count; i += 4) {
        line(o, x + pts[i] * w, y + pts[i + 1] * h, x + pts[i + 2] * w, y + pts[i + 3] * h, t, rgb);
    }
}

/* See-through over the picture, as phones' games have them: faint glass, lit while held, with white outlines and marks */
#define BODY 0x808080u
#define BODY_HELD 0xFFFFFFu
#define MARK 0xFFFFFFu

static unsigned mobile_rgb(unsigned c) { return ((c&255u)<<16)|(c&0xff00u)|((c>>16)&255u); }
static int mobile_shapes(const MobileProfile *p,int w,int h,TouchVert *out,int max,int *bodies,float alpha[2]) {
    Out o={out,0,max}; int i,j; float u=(float)SDL_min(w,h);
    int pressed=0;
    mobile_stick(p,w,h);
    for(j=0;j<MAX_FINGERS;j++) if(Fingers[j].down&&!Fingers[j].stick) pressed|=mobile_hit(p,w,h,Fingers[j].x*w,Fingers[j].y*h);
    alpha[0]=p->alpha*0.27f; alpha[1]=p->alpha;
    for(i=0;i<MOBILE_BUTTONS;i++) {
        const MobileButton *b=&p->b[i]; float x=b->x*w,y=b->y*h,r=b->r*u;
        unsigned c=(pressed&b->bit)?0xffffff:mobile_rgb(b->rgb);
        if(!b->on) continue;
        if(i==0){disc(&o,x,y,r,0x151b26);disc(&o,x+StickX*r*.65f,y+StickY*r*.65f,r*.43f,c);continue;}
        if(b->shape==1) rect(&o,x-r,y-r,x+r,y+r,c);
        else if(b->shape==0) disc(&o,x,y,r,c);
    }
    *bodies=o.n;
    for(i=0;i<MOBILE_BUTTONS;i++) {
        const MobileButton *b=&p->b[i]; float x=b->x*w,y=b->y*h,r=b->r*u,s=r*0.57f,t=SDL_max(1.0f,r*0.075f);
        unsigned c=mobile_rgb(b->rgb),white=0xffffff;
        float box[4]={x-r,y-r,x+r,y+r};
        if(!b->on) continue;
        if(i==0) {
            float kx=x+StickX*r*.65f,ky=y+StickY*r*.65f;
            ring(&o,x,y,r,SDL_max(1,r*.026f),c);
            ring(&o,kx,ky,r*.43f,SDL_max(1,r*.035f),white);
            ring(&o,kx,ky,r*.30f,SDL_max(1,r*.018f),c);
            continue;
        }
        if(b->shape==1) outline(&o,box,t*.55f,c); else ring(&o,x,y,r,t*.55f,c);
        switch(b->icon) {
        case 1: /* jump: upward arrow, ground and launch trails */
            tri(&o,x,y-s,x-s*.65f,y-s*.15f,x+s*.65f,y-s*.15f,white);
            rect(&o,x-s*.22f,y-s*.15f,x+s*.22f,y+s*.45f,white);
            line(&o,x-s*.78f,y+s*.85f,x+s*.78f,y+s*.85f,t,white);break;
        case 2: /* fist */
            for(j=0;j<4;j++){float xx=x-s*.83f+j*s*.45f;rect(&o,xx,y-s*.65f,xx+s*.34f,y+s*.12f,white);}
            rect(&o,x-s*.83f,y+s*.12f,x+s*.85f,y+s*.55f,white);
            rect(&o,x-s*.32f,y+s*.55f,x+s*.65f,y+s*.96f,white);
            line(&o,x-s*.94f,y+s*.38f,x-s*.55f,y-s*.06f,t*2,white);break;
        case 3: /* projectile, pointed nose and casing; two motion lines */
            rect(&o,x-s*.18f,y-s*.28f,x+s*.54f,y+s*.28f,white);
            tri(&o,x+s*.54f,y-s*.28f,x+s,y,x+s*.54f,y+s*.28f,white);
            rect(&o,x-s*.35f,y-s*.28f,x-s*.23f,y+s*.28f,c);
            line(&o,x-s*.95f,y-s*.17f,x-s*.49f,y-s*.17f,t,white);
            line(&o,x-s*.78f,y+s*.22f,x-s*.49f,y+s*.22f,t,white);break;
        case 4: /* crate and lift/throw arrow */
            outline(&o,(float[4]){x-s,y-s*.08f,x+s*.20f,y+s},t,white);
            line(&o,x-s,y-s*.08f,x+s*.20f,y+s,t,white);line(&o,x-s,y+s,x+s*.20f,y-s*.08f,t,white);
            line(&o,x+s*.40f,y+s*.25f,x+s*.92f,y-s*.65f,t*1.6f,white);
            line(&o,x+s*.92f,y-s*.65f,x+s*.24f,y-s*.65f,t,white);line(&o,x+s*.92f,y-s*.65f,x+s*.92f,y+s*.02f,t,white);break;
        case 5: /* boost */ tri(&o,x-s,y-s,x,y,x-s,y+s,white);tri(&o,x,y-s,x+s,y,x,y+s,white);break;
        case 6: /* brake */ rect(&o,x-s,y-s,x+s,y+s,white);break;
        case 7: /* pause */ rect(&o,x-s,y-s,x-s*.3f,y+s,white);rect(&o,x+s*.3f,y-s,x+s,y+s,white);break;
        case 8: /* bomb and fuse */
            disc(&o,x-s*.1f,y+s*.18f,s*.68f,white);
            rect(&o,x-s*.18f,y-s*.58f,x+s*.18f,y-s*.40f,white);
            line(&o,x,y-s*.58f,x+s*.36f,y-s*.86f,t,white);
            line(&o,x+s*.36f,y-s*.86f,x+s*.60f,y-s*.70f,t,white);
            line(&o,x+s*.60f,y-s*.96f,x+s*.60f,y-s*.48f,t,c);
            line(&o,x+s*.37f,y-s*.72f,x+s*.83f,y-s*.72f,t,c);break;
        case 9: /* shield */ line(&o,x-s,y-s*.65f,x+s,y-s*.65f,t,white);line(&o,x-s,y-s*.65f,x-s*.7f,y+s*.35f,t,white);line(&o,x+s,y-s*.65f,x+s*.7f,y+s*.35f,t,white);line(&o,x-s*.7f,y+s*.35f,x,y+s,t,white);line(&o,x+s*.7f,y+s*.35f,x,y+s,t,white);break;
        case 10: case 11: {float sign=b->icon==10?-1:1; ring(&o,x,y,s*.7f,t,white);tri(&o,x+sign*s,y-s*.45f,x+sign*s*.15f,y-s,x+sign*s*.15f,y+s*.1f,white);break;}
        case 12: /* kick / ball */ disc(&o,x+s*.35f,y-s*.25f,s*.4f,white);line(&o,x-s,y+s*.55f,x+s*.55f,y+s*.55f,t*2,white);line(&o,x-s,y+s*.55f,x-s*.5f,y-s*.5f,t*2,white);break;
        case 13: /* attract */ line(&o,x-s,y-s,x-s,y+s*.2f,t*2,white);line(&o,x+s,y-s,x+s,y+s*.2f,t*2,white);line(&o,x-s,y+s*.2f,x+s,y+s*.2f,t*2,white);break;
        case 14: /* acceleration pedal */ outline(&o,(float[4]){x-s*.5f,y-s,x+s*.5f,y+s},t,white);for(j=0;j<3;j++)line(&o,x-s*.3f,y-s*.6f+j*s*.6f,x+s*.3f,y-s*.6f+j*s*.6f,t,white);break;
        case 15: /* mallet */ rect(&o,x-s,y-s,x+s,y-s*.15f,white);line(&o,x,y-s*.15f,x,y+s,t*2,white);break;
        case 16: /* powder trail */ for(j=0;j<4;j++)disc(&o,x-s+j*s*.6f,y+s*.5f-j*s*.35f,s*.17f,white);break;
        case 17: /* shockwave */ ring(&o,x,y,s,t,white);ring(&o,x,y,s*.45f,t,white);break;
        case 18: /* taunt */ ring(&o,x,y,s*.75f,t,white);disc(&o,x-s*.28f,y-s*.20f,s*.10f,white);disc(&o,x+s*.28f,y-s*.20f,s*.10f,white);line(&o,x-s*.38f,y+s*.15f,x,y+s*.4f,t,white);line(&o,x,y+s*.4f,x+s*.38f,y+s*.15f,t,white);break;
        default: /* mapped PS button */ 
            if(b->bit==PAD_CIRCLE) ring(&o,x,y,s,t,white);
            else if(b->bit==PAD_SQUARE) outline(&o,(float[4]){x-s,y-s,x+s,y+s},t,white);
            else if(b->bit==PAD_TRIANGLE) {line(&o,x,y-s,x+s,y+s,t,white);line(&o,x+s,y+s,x-s,y+s,t,white);line(&o,x-s,y+s,x,y-s,t,white);}
            else if(b->bit==PAD_CROSS) {line(&o,x-s,y-s,x+s,y+s,t,white);line(&o,x-s,y+s,x+s,y-s,t,white);}
            else if(b->bit==PAD_START) {rect(&o,x-s,y-s,x-s*.3f,y+s,white);rect(&o,x+s*.3f,y-s,x+s,y+s,white);}
            else if(b->bit==PAD_L1||b->bit==PAD_L2||b->bit==PAD_R1||b->bit==PAD_R2) {
                int left=b->bit==PAD_L1||b->bit==PAD_L2,one=b->bit==PAD_L1||b->bit==PAD_R1;
                glyph(&o,left?GlyphL:GlyphR,left?(int)SDL_arraysize(GlyphL):(int)SDL_arraysize(GlyphR),x-s,y-s*.7f,s*.7f,s*1.4f,t*.7f,white);
                glyph(&o,one?Glyph1:Glyph2,one?(int)SDL_arraysize(Glyph1):(int)SDL_arraysize(Glyph2),x+s*.2f,y-s*.7f,s*.7f,s*1.4f,t*.7f,white);
            } else {line(&o,x-s,y-s*.3f,x+s,y-s*.3f,t,white);line(&o,x-s,y+s*.3f,x+s,y+s*.3f,t,white);}
        }
    }
    return o.n;
}

int touch_shapes(int w, int h, TouchVert *out, int max, int *bodies, float alpha[2]) {
    Out o;
    Layout l;
    int b, i;
    float u, a, r, t, t2, share = 1;
    Uint64 idle;

    *bodies = 0;
    if (!shown() || w <= 0 || h <= 0) {
        return 0;
    }
    { const MobileProfile *p=mobile_profile(w,h); if(p) return mobile_shapes(p,w,h,out,max,bodies,alpha); }
    layout(w, h, &l);
    b = held(&l, w, h);
    /* fainter once nothing's touched them for a while */
    idle = b != 0 ? 0 : SDL_GetTicks() - LastTouch;
    if (idle > IDLE_MS) {
        float f = SDL_min(1.0f, (float)(idle - IDLE_MS) / FADE_MS);

        share = 1 - (1 - IDLE_SHARE) * f;
    }
    alpha[0] = l.apart ? APART_BODY_ALPHA : TOUCH_BODY_ALPHA * share;
    alpha[1] = l.apart ? APART_MARK_ALPHA : TOUCH_MARK_ALPHA * share;
    u = l.u;
    o.v = out;
    o.n = 0;
    o.max = max;

    /* the buttons themselves */
    a = 0.038f * u; /* the d-pad's arms' half-width */
    r = 0.13f * u;  /* and reach */
    rect(&o, l.pad_x - a, l.pad_y - a, l.pad_x + a, l.pad_y + a, BODY);
    rect(&o, l.pad_x - a, l.pad_y - r, l.pad_x + a, l.pad_y - a, b & PAD_UP ? BODY_HELD : BODY);
    rect(&o, l.pad_x - a, l.pad_y + a, l.pad_x + a, l.pad_y + r, b & PAD_DOWN ? BODY_HELD : BODY);
    rect(&o, l.pad_x - r, l.pad_y - a, l.pad_x - a, l.pad_y + a, b & PAD_LEFT ? BODY_HELD : BODY);
    rect(&o, l.pad_x + a, l.pad_y - a, l.pad_x + r, l.pad_y + a, b & PAD_RIGHT ? BODY_HELD : BODY);
    for (i = 0; i < 4; i++) {
        disc(&o, l.face_x + FaceDir[i][0] * l.spacing, l.face_y + FaceDir[i][1] * l.spacing, l.button_r, b & FaceBits[i] ? BODY_HELD : BODY);
    }
    for (i = 0; i < 4; i++) {
        rect(&o, l.shoulder[i][0], l.shoulder[i][1], l.shoulder[i][2], l.shoulder[i][3], b & ShoulderBits[i] ? BODY_HELD : BODY);
    }
    for (i = 0; i < 2; i++) {
        rect(&o, l.small[i][0], l.small[i][1], l.small[i][2], l.small[i][3], b & SmallBits[i] ? BODY_HELD : BODY);
    }
    *bodies = o.n;

    /* their marks: thin outlines, so they read over a bright picture; arrows, the PlayStation's four shapes in their colours, the
       shoulders' names, Select's bars and Start's arrow */
    t = 0.0075f * u;
    t2 = 0.0035f * u;
    {
        /* the d-pad's cross, corner by corner: 1 is an arm's half-width out, 2 its reach */
        static const signed char Plus[13][2] = { { -1, -2 }, { 1, -2 }, { 1, -1 }, { 2, -1 }, { 2, 1 }, { 1, 1 }, { 1, 2 },
                                                 { -1, 2 }, { -1, 1 }, { -2, 1 }, { -2, -1 }, { -1, -1 }, { -1, -2 } };

        for (i = 0; i < 12; i++) {
            float x0 = Plus[i][0] * (Plus[i][0] == 1 || Plus[i][0] == -1 ? a : r / 2);
            float y0 = Plus[i][1] * (Plus[i][1] == 1 || Plus[i][1] == -1 ? a : r / 2);
            float x1 = Plus[i + 1][0] * (Plus[i + 1][0] == 1 || Plus[i + 1][0] == -1 ? a : r / 2);
            float y1 = Plus[i + 1][1] * (Plus[i + 1][1] == 1 || Plus[i + 1][1] == -1 ? a : r / 2);

            edge(&o, l.pad_x + x0, l.pad_y + y0, l.pad_x + x1, l.pad_y + y1, t2, MARK);
        }
        for (i = 0; i < 4; i++) {
            ring(&o, l.face_x + FaceDir[i][0] * l.spacing, l.face_y + FaceDir[i][1] * l.spacing, l.button_r, t2, MARK);
        }
        for (i = 0; i < 4; i++) {
            outline(&o, l.shoulder[i], t2, MARK);
        }
        for (i = 0; i < 2; i++) {
            outline(&o, l.small[i], t2, MARK);
        }
    }
    {
        float e = r - 0.022f * u, s = 0.022f * u;

        tri(&o, l.pad_x, l.pad_y - e, l.pad_x - s, l.pad_y - e + s, l.pad_x + s, l.pad_y - e + s, MARK);
        tri(&o, l.pad_x, l.pad_y + e, l.pad_x + s, l.pad_y + e - s, l.pad_x - s, l.pad_y + e - s, MARK);
        tri(&o, l.pad_x - e, l.pad_y, l.pad_x - e + s, l.pad_y + s, l.pad_x - e + s, l.pad_y - s, MARK);
        tri(&o, l.pad_x + e, l.pad_y, l.pad_x + e - s, l.pad_y - s, l.pad_x + e - s, l.pad_y + s, MARK);
    }
    {
        float s = 0.5f * l.button_r;
        float tx = l.face_x, ty = l.face_y - l.spacing;     /* Triangle, green */
        float cx = l.face_x + l.spacing, cy = l.face_y;     /* Circle, red */
        float xx = l.face_x, xy = l.face_y + l.spacing;     /* Cross, blue */
        float sx = l.face_x - l.spacing, sy = l.face_y;     /* Square, pink */

        line(&o, tx, ty - s, tx + s * 0.95f, ty + s * 0.6f, t, 0x9FE03Fu);
        line(&o, tx + s * 0.95f, ty + s * 0.6f, tx - s * 0.95f, ty + s * 0.6f, t, 0x9FE03Fu);
        line(&o, tx - s * 0.95f, ty + s * 0.6f, tx, ty - s, t, 0x9FE03Fu);
        ring(&o, cx, cy, s * 0.85f, t, 0x5F5FFFu);
        line(&o, xx - s * 0.8f, xy - s * 0.8f, xx + s * 0.8f, xy + s * 0.8f, t, 0xFF9F7Fu);
        line(&o, xx + s * 0.8f, xy - s * 0.8f, xx - s * 0.8f, xy + s * 0.8f, t, 0xFF9F7Fu);
        line(&o, sx - s * 0.75f, sy - s * 0.75f, sx + s * 0.75f, sy - s * 0.75f, t, 0xDF7FFFu);
        line(&o, sx + s * 0.75f, sy - s * 0.75f, sx + s * 0.75f, sy + s * 0.75f, t, 0xDF7FFFu);
        line(&o, sx + s * 0.75f, sy + s * 0.75f, sx - s * 0.75f, sy + s * 0.75f, t, 0xDF7FFFu);
        line(&o, sx - s * 0.75f, sy + s * 0.75f, sx - s * 0.75f, sy - s * 0.75f, t, 0xDF7FFFu);
    }
    for (i = 0; i < 4; i++) {
        const float *r4 = l.shoulder[i];
        float gh = (r4[3] - r4[1]) * 0.45f, gw = gh * 0.7f, cx = (r4[0] + r4[2]) / 2, y = (r4[1] + r4[3]) / 2 - gh / 2;

        glyph(&o, i < 2 ? GlyphL : GlyphR, i < 2 ? (int)SDL_arraysize(GlyphL) : (int)SDL_arraysize(GlyphR), cx - gw * 1.25f, y, gw, gh,
              t * 0.7f, MARK);
        glyph(&o, i & 1 ? Glyph2 : Glyph1, i & 1 ? (int)SDL_arraysize(Glyph2) : (int)SDL_arraysize(Glyph1), cx + gw * 0.25f, y, gw, gh,
              t * 0.7f, MARK);
    }
    {
        const float *s4 = l.small[0], *t4 = l.small[1];
        float sh = s4[3] - s4[1], scx = (s4[0] + s4[2]) / 2, scy = (s4[1] + s4[3]) / 2;
        float tcx = (t4[0] + t4[2]) / 2, tcy = (t4[1] + t4[3]) / 2;

        line(&o, scx - sh * 0.3f, scy - sh * 0.12f, scx + sh * 0.3f, scy - sh * 0.12f, t * 0.7f, MARK);
        line(&o, scx - sh * 0.3f, scy + sh * 0.12f, scx + sh * 0.3f, scy + sh * 0.12f, t * 0.7f, MARK);
        tri(&o, tcx - sh * 0.2f, tcy - sh * 0.28f, tcx + sh * 0.28f, tcy, tcx - sh * 0.2f, tcy + sh * 0.28f, MARK);
    }
    return o.n;
}
