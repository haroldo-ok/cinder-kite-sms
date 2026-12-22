/* CINDER KITE - an original rail shooter for the Sega Master System */
#include "SMSlib.h"
#include "PSGlib.h"
typedef unsigned char u8;typedef unsigned int u16;typedef signed char s8;typedef int s16;
typedef struct{u8 bank;u16 addr;u8 n;}seg_t;
#include "../gen/segtab.h"
extern const u8 f_bank[],f_w[],f_h[],f_mask[],spr_pal[],title_pal[],stage_pal[3][16],scale[],zsize[];
extern const u16 f_addr[],qsq[],song_ptr[],sfx_ptr[],title_ntiles;
extern u8*vp;extern volatile u8 vb,ticks;extern u8 up_n;
void frame_isr(void);u8 vid_tiles(void);void vid_cells(void);void fast_up(const void*s,u16 d) __sdcccall(1);
#define SFXBANK 5
#define TITLEBANK 6
#define T_BOOM 80
#define T_SHOT 96
#define T_ORB 102
#define T_CELL 108
#define T_RET 112
#define FONT 400
enum{SFX_SHOT,SFX_BOOM,SFX_HURT,SFX_GET,SFX_CLANK,SFX_BOMB,SFX_WARN};
enum{M_TITLE,M_S1,M_S2,M_S3,M_BOSS,M_CLEAR};
/* ---- state (globals so the tests can see them) ---- */
u8 game_state,stage,lives,bombs,shield,inv,dead_t,paused;
u16 score_lo;u8 score_hi; /* score_hi counts 10000s */
u16 best_lo;u8 best_hi;
u8 seg_i,seg_id,step_n;u16 step_total;u8 vstate,vtimer,vchunks,vbank;u8 side[12];
u16 lagframes;u16 shown_steps;
u8 boss_on,boss_hp,boss_flash,boss_dead,boss_t;
u8 kills,spawns,gates;
s16 px,py,pvx,pvy;u8 ship_cur,ship_want;s8 aim_x,aim_y;
u8 fire_cd,rnd_s,frame_n,shake,flash;
u16 keys,okeys;
typedef struct{u8 on,type,pat,hp,t,cur,want,flash;s16 x,y,z,vx,vy,vz;}en_t;en_t en[4];
typedef struct{u8 on;s16 x,y;u8 z;s16 vx,vy;}shot_t;shot_t sh[4];
typedef struct{u8 on;s16 x,y,z,vx,vy;}orb_t;orb_t ob[5];
typedef struct{u8 t;s8 x,y;u8 z;}bm_t;bm_t bm[4];
struct{u8 on;s16 x,y,z;}cell;
u8 spi;u16 spstep; /* spawn script cursor */
typedef struct{u8 on;u8 dt,type,pat;s8 x,y;}pend_t;pend_t pend[4];
/* HUD */
char msg[22];u8 msg_pos,msg_t,hud_dirty,shown_shield,shown_boss;
static s16 sx,sy;s8 sway;

static u8 rnd(void){rnd_s=(u8)(rnd_s*5+113);return rnd_s^(rnd_s>>4)^ticks;}
static void sfx(u8 n){SMS_mapROMBank(SFXBANK);PSGSFXPlay((void*)sfx_ptr[n],SFX_CHANNELS2AND3);SMS_mapROMBank(vbank);}
static void music(u8 n){SMS_mapROMBank(SFXBANK);if(n==M_CLEAR)PSGPlayNoRepeat((void*)song_ptr[n]);else PSGPlay((void*)song_ptr[n]);SMS_mapROMBank(vbank);}
static void sound(void){SMS_mapROMBank(SFXBANK);PSGFrame();PSGSFXFrame();SMS_mapROMBank(vbank);}
static void waitvb(void){vb=0;while(!vb);vb=0;}
/* v * scale[z] / 128, exact, via quarter squares */
s16 proj(s8 v,u8 z) __sdcccall(1);
extern u8 SpriteTableY[],SpriteTableXN[],SpriteNextFree;
/* ---- text ---- */
static u16 glyph(char c){u8 g=0;if(c>='A'&&c<='Z')g=c-'A'+1;else if(c>='0'&&c<='9')g=c-'0'+27;else if(c=='.')g=37;else if(c=='-')g=38;else if(c=='!')g=39;else if(c==':')g=40;else if(c=='%')g=41;return(FONT+g)|TILE_USE_SPRITE_PALETTE;}
static void text(u8 x,u8 y,const char*s){SMS_setNextTileatXY(x,y);while(*s)SMS_setTile(glyph(*s++));}
static void num(u8 x,u8 y,u16 v,u8 d){char b[6];u8 i=d;b[d]=0;while(i){b[--i]='0'+v%10;v/=10;}text(x,y,b);}
static void put_score(u8 x,u8 y,u8 hi,u16 lo){num(x,y,hi,2);num(x+2,y,lo,4);}
static void add_score(u16 n){score_lo+=n;while(score_lo>=10000){score_lo-=10000;score_hi++;if(score_hi>99)score_hi=99;if(!(score_hi&1)&&lives<9)lives++;}hud_dirty|=1;}
static void say(const char*s){u8 i=0;while(*s&&i<21)msg[i++]=*s++;while(i<21)msg[i++]=' ';msg[21]=0;msg_pos=0;msg_t=80;}
/* one small HUD job per frame */
static void hud(void){u8 i,v;
 if(msg_t&&msg_pos<21&&!boss_on){SMS_setTileatXY(10+msg_pos,1,glyph(msg[msg_pos]));msg_pos++;if(msg_pos<21){SMS_setTile(glyph(msg[msg_pos]));msg_pos++;}return;}
 if(msg_t){msg_t--;if(!msg_t&&!boss_on)say("");if(msg[0]==' '&&msg_pos>=21)msg_t=0;if(msg_pos<21)return;}
 if(shown_shield!=shield){shown_shield=shield;SMS_setNextTileatXY(1,1);v=shield;for(i=0;i<8;i++){SMS_setTile((v>=2?FONT+44:v?FONT+43:FONT+42)|TILE_USE_SPRITE_PALETTE);v=v>=2?v-2:0;}return;}
 if(boss_on&&shown_boss!=boss_hp){shown_boss=boss_hp;SMS_setNextTileatXY(15,1);v=(boss_hp+1)>>1;for(i=0;i<16;i++){SMS_setTile((v>=2?FONT+46:v?FONT+45:FONT+42)|TILE_USE_SPRITE_PALETTE);v=v>=2?v-2:0;}return;}
 if(hud_dirty&1){hud_dirty&=~1;put_score(4,0,score_hi,score_lo);return;}
 if(hud_dirty&2){hud_dirty&=~2;num(20,0,lives,1);num(29,0,bombs,1);}}
/* ---- video stream ---- */
static void vread(u8*d,u8 n){while(n--)*d++=*vp++;}
static void vfix(void){if(*vp==0xff){vbank++;SMS_mapROMBank(vbank);vp=(u8*)0x8000;}}
static void seg_open(u8 k){const seg_t*s=&segtab[stage][k+1];seg_id=k;step_n=0;vbank=s->bank;SMS_mapROMBank(vbank);vp=(u8*)s->addr;}
static const u8 order[3][14]={{0,0,1,0,2,1,3,0,2,3,1,2,9},{0,1,0,2,3,0,1,2,0,3,2,1,9},{0,1,2,0,3,1,2,3,0,2,1,3,9}};
static void step_open(void){vfix();vread(side,12);vfix();vstate=0;vtimer=0;}
static void step_done(void){step_n++;step_total++;shown_steps++;
 if(step_n>=segtab[stage][seg_id+1].n){if(seg_id<4){seg_i++;seg_open(order[stage][seg_i]==9?4:order[stage][seg_i]);if(seg_id==4){say("WARNING: LARGE CONTACT");sfx(SFX_WARN);}}
  else{if(seg_id==4){boss_on=1;boss_hp=64;shown_boss=0;boss_t=0;text(10,1,"                     ");music(M_BOSS);}seg_open(5);}}}
/* full-speed synchronous load with the display off */
static void snapshot(void){u8 n;seg_open(0xff);step_open();while(!vid_tiles())vb=0;vbank=SMS_getROMBank();vfix();n=*vp++;while(n--)vid_cells();}
/* ---- drawing ---- */
static void meta(u8 f,s16 x,s16 y,u8 tile){u8 r,c,m=f_mask[f],w=f_w[f],h=f_h[f],n=SpriteNextFree,yb,xb;u8*yp,*xp;x-=w<<2;y-=h<<3;if(n>54)return;yp=SpriteTableY+n;xp=SpriteTableXN+(n<<1);
 for(r=h;r;r--){if(y>0&&y<192){yb=y-1;if(x>=0&&x<224){xb=x;for(c=w;c;c--){if(m&1){*yp++=yb;*xp++=xb;*xp++=tile;n++;}m>>=1;tile+=2;xb+=8;}}
   else{s16 xx=x;for(c=w;c;c--){if(m&1&&xx>=0&&xx<256){*yp++=yb;*xp++=xx;*xp++=tile;n++;}m>>=1;tile+=2;xx+=8;}}}else{tile+=w<<1;m>>=w;}y+=16;}SpriteNextFree=n;}
static void small(s16 x,s16 y,u8 tile){u8 n;x-=4;y-=9;if((x&0xff00)||(y&0xff00)||(u8)y>183)return;n=SpriteNextFree;if(n>62)return;SpriteTableY[n]=y;{u8*q=SpriteTableXN+(n<<1);*q++=x;*q=tile;}SpriteNextFree=n+1;}
static void big16(s16 x,s16 y,u8 tile){small(x-4,y,tile);small(x+4,y,tile+2);}
static void pt(s8 x,s8 y,u8 z){sx=128+sway+proj(x,z);sy=96+proj(y,z);}
static void boom(s8 x,s8 y,u8 z){u8 i;bm_t*b=bm;for(i=0;i<4;i++,b++)if(!b->t){b->t=1;b->x=x;b->y=y;b->z=z;return;}}
#define HI(v) ((s8)((v)>>8))
/* ---- enemies ---- */
static const u8 ehp[5]={1,2,4,3,1};static const u8 epts[5]={10,20,40,30,15};
static void spawn(u8 type,u8 pat,s8 x,s8 y){u8 i;en_t*e=en;for(i=0;i<4;i++,e++)if(!e->on){e->on=1;e->type=type;e->pat=pat;e->hp=ehp[type]+(stage==2&&type!=0);e->t=0;e->flash=0;e->cur=0xff;e->want=0;e->x=x*256;e->y=y*256;e->z=90*256;e->vx=e->vy=0;e->vz=-(pat==3?160:pat==0?250+stage*30:pat==4?300:230);spawns++;return;}}
static void orb(s8 x,s8 y,u8 z,s8 tx,s8 ty){u8 i;orb_t*o=ob;for(i=0;i<5;i++,o++)if(!o->on){o->on=1;o->x=x*256;o->y=y*256;o->z=z*256;
  if(z>36){o->vx=((s16)tx-x)<<2;o->vy=((s16)ty-y)<<2;}else{o->vx=((s16)tx-x)<<3;o->vy=((s16)ty-y)<<3;}
  /* 64 or 32 frames to reach the ship plane */return;}}
static void hurt(u8 n){if(inv||dead_t||boss_dead)return;sfx(SFX_HURT);flash=4;inv=50;
 if(shield>n)shield-=n;else{shield=0;dead_t=2;boom(HI(px),HI(py),2);sfx(SFX_BOOM);}}
static void kill(en_t*e){e->on=0;kills++;boom(HI(e->x),HI(e->y),e->z>>8);sfx(SFX_BOOM);add_score((u16)epts[e->type]*10);
 if(e->type==2&&!cell.on){cell.on=1;cell.x=e->x;cell.y=e->y;cell.z=e->z;}}
static void enemies(void){u8 i,z,v;s16 d;en_t*e=en;s8 ex,ey;
 for(i=0;i<4;i++,e++){if(!e->on)continue;e->t+=2;if(e->flash)e->flash--;
  ex=HI(e->x);ey=HI(e->y);z=e->z>>8;
  switch(e->pat){
   case 1:e->vx+=ex>0?-28:28;if(e->t<90)e->vy+=ey>0?-18:18;break;                       /* weave */
   case 2:if(z<34&&e->t<220){e->vz=0;d=px-e->x;e->vx+=d>0?16:-16;if(e->vx>380)e->vx=380;if(e->vx<-380)e->vx=-380;d=py-e->y;e->vy=d>0?90:-90;}else if(e->t>=220){e->vz=-300;e->vy=-200;}break; /* hover and strafe */
   case 4:if(z<50){e->vx+=ex>HI(px)?-20:20;e->vy+=ey>HI(py)?-16:16;}break;                 /* homing swoop */
  }
  e->x+=e->vx<<1;e->y+=e->vy<<1;if(e->x>28000)e->x=28000;if(e->x<-28000)e->x=-28000;if(e->y>17000)e->y=17000;if(e->y<-17000)e->y=-17000;
  e->z+=e->vz<<1;
  if(e->z<768){e->on=0;continue;}
  z=e->z>>8;
  if(z<=5&&z>=2){s8 dx=(px>>8)-ex,dy=(py>>8)-ey;if(dx<19&&dx>-19&&dy<14&&dy>-14&&!inv&&!dead_t){hurt(3);e->hp=1;kill(e);continue;}}
  if(e->pat!=3&&z>20&&((e->t&(stage==2?47:63))==40||(e->pat==2&&(e->t&31)==8&&stage)))orb(ex,ey,z,HI(px),HI(py));
  v=(e->type==1||e->type==3)?((e->t>>2)%3):(e->vx>120?2:e->vx<-120?0:1);
  e->want=15+e->type*24+zsize[z]+v;
 }}
/* formations: up to 4 entries of delay(steps),type,pattern,x,y ; type 9 = none */
typedef struct{u8 dt,type,pat;s8 x,y;}fm_t;
static const fm_t forms[12][4]={
 {{0,0,0,-60,-20},{4,0,0,0,-34},{8,0,0,60,-20},{0,9}},
 {{0,0,1,-90,10},{5,0,1,-90,10},{10,0,1,-90,10},{0,9}},
 {{0,1,1,80,-30},{4,1,1,-80,-30},{0,9},{0,9}},
 {{0,2,2,0,-30},{0,9},{0,9},{0,9}},
 {{0,3,3,-40,10},{3,3,3,20,-20},{6,3,3,70,20},{9,3,3,-10,40}},
 {{0,4,4,-100,-50},{0,4,4,100,-50},{8,4,4,0,-60},{0,9}},
 {{0,2,0,-50,0},{0,0,0,-90,-20},{0,0,0,-10,-20},{0,9}},
 {{0,1,2,-60,-20},{0,1,2,60,-20},{0,9},{0,9}},
 {{0,4,1,90,20},{4,4,1,90,20},{8,4,1,90,20},{12,4,1,90,20}},
 {{0,3,3,0,0},{2,0,0,-70,0},{2,0,0,70,0},{8,3,3,0,-30}},
 {{0,2,2,-60,-10},{0,2,2,60,-10},{0,9},{0,9}},
 {{0,0,4,-100,30},{3,0,4,100,30},{6,0,4,-100,-40},{9,0,4,100,-40}}};
static const u8 script[3][30]={{0,0,1,3,0,2,1,6,0,3,5,1,2,6,8,3,0,7,1,5,6,0,2,3,8,1,6,7,99},{4,2,5,3,1,4,7,8,3,2,9,5,4,6,7,8,3,11,4,2,10,5,9,7,3,8,4,11,99},{5,9,7,3,11,8,4,10,5,2,9,3,11,7,6,8,10,4,5,9,3,11,7,10,8,2,9,11,99}};
static void waves(void){u8 i,f;pend_t*p=pend;static u16 last;const fm_t*m;
 if(last==step_total)return;last=step_total;
 for(i=0;i<4;i++,p++)if(p->on){if(p->dt)p->dt--;else{p->on=0;spawn(p->type,p->pat,p->x,p->y);}}
 if(seg_id<4&&step_total>=spstep){f=script[stage][spi];if(f==99)return;spi++;spstep=step_total+26;m=forms[f];p=pend;for(i=0;i<4;i++,p++,m++)if(m->type!=9&&!p->on){p->on=1;p->dt=m->dt;p->type=m->type;p->pat=m->pat;p->x=m->x;p->y=m->y;}}
 /* boss volleys */
 if(boss_on&&!boss_dead){boss_t++;f=side[9];{s16 bx=((s16)f-128);s8 x,y;bx=(bx*5)>>1;x=bx>110?110:bx<-110?-110:bx;bx=(((s16)side[10]-96)*5)>>1;y=bx>90?90:bx<-90?-90:bx;
   i=boss_hp<24?7:15;if((boss_t&i)==3)orb(x,y,18,HI(px),HI(py));
   if(stage&&(boss_t&31)==12){orb(x,y,18,HI(px)-50,HI(py));orb(x,y,18,HI(px)+50,HI(py));}
   if(stage==0&&(boss_t&31)==20){orb(x,y,18,HI(px),HI(py)-34);orb(x,y,18,HI(px),HI(py)+34);}
   if((boss_t&63)==50)spawn(stage==0?0:stage==1?1:4,stage==1?1:4,rnd()&1?80:-80,-40);}}}
/* baked world collision, checked on the step where scenery crosses the ship plane */
static u8 inbox(const u8*b){s16 x=128+HI(px),y=96+HI(py);return x+9>b[0]&&x-9<(s16)b[1]&&y+5>b[2]&&y-5<(s16)b[3];}
static void world(void){u8 f=side[0]&7;if(!f||seg_id>3)return;
 if(f&4){s16 x=128+HI(px),y=96+HI(py);const u8*h=side+5;if(x-7>=h[0]&&x+7<=(s16)h[1]&&y-4>=h[2]&&y+4<=(s16)h[3]){gates++;add_score(500);sfx(SFX_GET);say("THREADED! 500");if(shield<16)shield++;return;}if(inbox(side+1))hurt(4);return;}
 if(inbox(side+1)||((f&2)&&inbox(side+5)))hurt(4);}
static void boss_hit(u8 n){if(boss_dead||!boss_on)return;boss_flash=4;if(boss_hp>n)boss_hp-=n;else{boss_hp=0;boss_dead=1;say("");add_score(5000);sfx(SFX_BOMB);}}
static u8 hz_[4];static s8 hx_[4],hy_[4];
static void shots(void){u8 i,j,oz,tol;shot_t*s=sh;s8 dx,dy,x,y;s16 d;en_t*e;u8 any=0;
 for(i=0;i<4;i++)if(sh[i].on)any=1;if(!any)return;
 for(i=0,e=en;i<4;i++,e++){hz_[i]=e->on?(u8)(e->z>>8)+2:0xf0;hx_[i]=HI(e->x);hy_[i]=HI(e->y);}
 for(i=0;i<4;i++,s++){if(!s->on)continue;oz=s->z;s->z+=6;s->x+=s->vx<<1;s->y+=s->vy<<1;if(s->z>86||s->x>30000||s->x<-30000||s->y>30000||s->y<-30000){s->on=0;continue;}
  x=HI(s->x);y=HI(s->y);tol=15+(s->z>>2);
  for(j=0;j<4;j++){u8 ez=hz_[j];if(ez>=oz&&ez<=(u8)(oz+10)){d=(s16)x-hx_[j];if(d<tol&&d>-(s16)tol){d=(s16)y-hy_[j];if(d<tol&&d>-(s16)tol){e=&en[j];if(!e->on)break;s->on=0;if(--e->hp==0)kill(e);else{e->flash=6;sfx(SFX_CLANK);}break;}}}}
  if(s->on&&boss_on&&oz<18&&s->z>=18){pt(x,y,18);d=sx-sway-side[9];if(d<0)d=-d;dx=d>100?100:d;d=sy-side[10];if(d<0)d=-d;dy=d>100?100:d;
   if(dx<15&&dy<15&&(side[0]&8)){s->on=0;boss_hit(2);boom(x,y,18);sfx(SFX_CLANK);}else if(dx<15&&dy<15){s->on=0;sfx(SFX_CLANK);}}
 }}
static void orbs(void){u8 i,z;orb_t*o=ob;s16 d;for(i=0;i<5;i++,o++){if(!o->on)continue;o->x+=o->vx<<1;o->y+=o->vy<<1;
  /* constant closing speed chosen at launch: far shots 64 frames, near shots 32 */
  o->z-=o->z>9216?560:400;z=o->z>>8;if(o->z<300||z>90){o->on=0;continue;}
  if(z<=3){d=HI(px)-HI(o->x);if(d<12&&d>-12){d=HI(py)-HI(o->y);if(d<9&&d>-9){o->on=0;hurt(2);}}}}
 if(cell.on){cell.z-=340;if(cell.x>px)cell.x-=200;else cell.x+=200;if(cell.y>py)cell.y-=140;else cell.y+=140;if(cell.z<300)cell.on=0;else if((cell.z>>8)<=3){d=HI(px)-HI(cell.x);if(d<24&&d>-24){d=HI(py)-HI(cell.y);if(d<20&&d>-20){cell.on=0;shield=shield>11?16:shield+5;sfx(SFX_GET);say("SHIELD RESTORED");}}}}}
static void nova(void){u8 i;en_t*e=en;bombs--;hud_dirty|=2;flash=12;sfx(SFX_BOMB);for(i=0;i<4;i++,e++)if(e->on)kill(e);for(i=0;i<5;i++)ob[i].on=0;if(boss_on)boss_hit(12);}
static s16 ease(s16 v,s16 t){s16 d=t-v;if(d<8&&d>-8)return t;return v+(d>>2);}
static void player(void){s16 tx=0,ty=0;u8 b,p,i;
 if(dead_t){dead_t+=2;if(dead_t==40){if(lives){lives--;hud_dirty|=2;}}if(dead_t>90){if(!lives){game_state=3;return;}dead_t=0;shield=16;inv=120;px=0;py=5000;}return;}
 if(!boss_dead){if(keys&PORT_A_KEY_LEFT)tx=-560;if(keys&PORT_A_KEY_RIGHT)tx=560;if(keys&PORT_A_KEY_UP)ty=-440;if(keys&PORT_A_KEY_DOWN)ty=440;}
 pvx=ease(pvx,tx);pvy=ease(pvy,ty);px+=pvx<<1;py+=pvy<<1;
 if(px>25600)px=25600;if(px<-25600)px=-25600;if(py>17408)py=17408;if(py<-14336)py=-14336;
 b=pvx>380?4:pvx>130?3:pvx<-380?0:pvx<-130?1:2;p=pvy>180?0:pvy<-180?2:1;ship_want=p*5+b;
 aim_x=pvx>>5;aim_y=pvy>>5;sway=(s8)((25600-px)>>13);if(sway>7)sway=7;
 if(inv)inv-=2;if(fire_cd)fire_cd-=2;
 if(boss_dead)return;
 if((keys&PORT_A_KEY_1)&&!fire_cd)for(i=0;i<4;i++)if(!sh[i].on){shot_t*s=&sh[i];s->on=1;s->x=px;s->y=py-700;s->z=4;s->vx=pvx>>1;s->vy=(pvy>>1)+(700>>5);fire_cd=8;sfx(SFX_SHOT);break;}
 if((keys&PORT_A_KEY_2)&&!(okeys&PORT_A_KEY_2)&&bombs)nova();}
static void draw(void){u8 i,k,z;s8 x,y;s16 q;SMS_initSprites();
 if(!dead_t){ if(!(inv&2))meta(ship_cur,128+sway+HI(px),96+HI(py),0);
  if(!boss_dead){q=HI(px)+(aim_x);x=q>120?120:q<-120?-120:q;q=HI(py)-2+aim_y;y=q>110?110:q<-110?-110:q;pt(x,y,10);small(sx,sy,T_RET);q=HI(px)+aim_x*2;x=q>120?120:q<-120?-120:q;q=HI(py)-1+aim_y*2;y=q>110?110:q<-110?-110:q;pt(x,y,26);small(sx,sy,T_RET+2);}}
 {static u8 rr;orb_t*o;if(++rr>4)rr=0;k=rr;for(i=0;i<5;i++){o=&ob[k];if(++k>4)k=0;if(o->on){z=o->z>>8;pt(HI(o->x),HI(o->y),z);small(sx,sy,z<8?T_ORB:z<20?T_ORB+2:T_ORB+4);}}}
 for(i=0;i<4;i++){bm_t*b=&bm[i];if(b->t){pt(b->x,b->y,b->z);k=b->t>>2;if(b->z<10){big16(sx-7,sy-5,T_BOOM+(k<<2));if(frame_n&1)big16(sx+8,sy+6,T_BOOM+((k?k-1:0)<<2));}else big16(sx,sy,T_BOOM+(k<<2));b->t+=2;if(b->t>=16)b->t=0;}}
 for(i=0;i<4;i++){k=(i+frame_n)&3;{en_t*e=&en[k];if(e->on&&e->cur!=0xff&&!(e->flash&2)){pt(HI(e->x),HI(e->y),e->z>>8);meta(e->cur,sx,sy,16+(k<<4));}}}
 for(i=0;i<4;i++)if(sh[i].on){z=sh[i].z;pt(HI(sh[i].x),HI(sh[i].y),z);small(sx,sy,z<12?T_SHOT:z<34?T_SHOT+2:T_SHOT+4);}
 if(cell.on){pt(HI(cell.x),HI(cell.y),cell.z>>8);big16(sx,sy,T_CELL);}}
/* choose at most one pattern upload for the next VBlank */
static u8 up_f,up_slot,up_rr;static u16 up_dst;
static void pick_upload(void){u8 i,k;up_f=0xff;
 if(vstate==2)return;
 if(ship_want!=ship_cur&&!(up_rr&1)){up_f=ship_want;up_dst=0;up_slot=9;up_rr++;}
 else{for(i=0;i<4;i++){k=(up_rr+i)&3;if(en[k].on&&en[k].want!=en[k].cur){up_f=en[k].want;up_dst=(16+(k<<4))*32;up_slot=k;up_rr=k+1;break;}}
  if(up_f==0xff&&ship_want!=ship_cur){up_f=ship_want;up_dst=0;up_slot=9;}}
 if(up_f!=0xff){up_n=f_w[up_f]*f_h[up_f];if(up_slot==9)ship_cur=up_f;else en[up_slot].cur=up_f;}}
static void do_upload(void){if(up_f!=0xff){SMS_mapROMBank(f_bank[up_f]);fast_up((void*)f_addr[up_f],up_dst);SMS_mapROMBank(vbank);}}
static void clear_objs(void){u8 i;for(i=0;i<4;i++){en[i].on=0;sh[i].on=0;bm[i].t=0;pend[i].on=0;}for(i=0;i<5;i++)ob[i].on=0;cell.on=0;}
static void sprites_off(void){SMS_initSprites();}
static void pal_sub(u8 n){static const u8 k[4]={0,0x15,0x2a,0x3f};SMS_loadBGPaletteafterColorSubtraction(game_state==2?stage_pal[stage]:title_pal,k[n]);SMS_loadSpritePaletteafterColorSubtraction(spr_pal,k[n]);}
static void fade(u8 out){u8 i,j;for(i=0;i<4;i++){for(j=0;j<5;j++){waitvb();sound();}waitvb();pal_sub(out?i:3-i);sound();}}
static void common_tiles(void){SMS_mapROMBank(SFXBANK);SMS_loadTiles((void*)0x8000,T_BOOM,34*32+64);/* statics: 32 tiles + 4 reticle */SMS_loadTiles((void*)(0x8000+36*32),FONT,48*32);SMS_mapROMBank(vbank);}
static void clear_map(void){u16 i;SMS_setNextTileatXY(0,0);for(i=0;i<896;i++)SMS_setTile(FONT|TILE_USE_SPRITE_PALETTE);}
/* ---- screens ---- */
static void load_title(void){vbank=TITLEBANK;SMS_mapROMBank(vbank);SMS_loadTiles((void*)0x8000,0,title_ntiles*32);SMS_loadTileMap(0,0,(void*)(0x8000+title_ntiles*32),1536);
 SMS_mapROMBank(SFXBANK);SMS_loadTiles((void*)(0x8000+36*32),FONT,48*32);SMS_mapROMBank(vbank);}
static u8 pressed(void){okeys=keys;keys=SMS_getKeysStatus();return(keys&~okeys&(PORT_A_KEY_1|PORT_A_KEY_2))!=0;}
static void off(void){SMS_displayOff();SMS_setBGScrollX(0);sprites_off();waitvb();SMS_copySpritestoSAT();}
static void title(void){u8 t=0;game_state=0;off();load_title();clear_objs();
 text(10,21,"PRESS BUTTON");text(7,22,"BEST");put_score(12,22,best_hi,best_lo);text(19,22,"2026");SMS_VDPturnOffFeature(VDPFEATURE_LEFTCOLBLANK);
 pal_sub(3);waitvb();SMS_displayOn();music(M_TITLE);fade(0);game_state=1;keys=0xffff;
 for(;;){waitvb();sound();if(!(++t&31))text(10,21,t&32?"            ":"PRESS BUTTON");rnd();if(pressed())break;}
 sfx(SFX_GET);fade(1);PSGStop();}
static void init_stage(void){static const char*const nm[3]={"SALT MERIDIAN","SPINDLE YARD","KILN TRENCH"};
 off();SMS_VDPturnOnFeature(VDPFEATURE_LEFTCOLBLANK|VDPFEATURE_LOCKHSCROLL);clear_map();common_tiles();
 text(11,9,"STAGE ");num(17,9,stage+1,1);text(stage?10:9,11,nm[stage]);SMS_loadSpritePalette(spr_pal);SMS_zeroBGPalette();waitvb();SMS_displayOn();music(M_S1+stage);{u8 i;for(i=0;i<110;i++){waitvb();sound();}}
 off();clear_map();clear_objs();game_state=2;pal_sub(3);
 snapshot();seg_i=0;seg_open(order[stage][0]);step_total=0;spi=0;spstep=8;vstate=0;
 boss_on=boss_dead=boss_flash=0;kills=spawns=gates=0;px=0;py=2560;pvx=pvy=0;sway=3;inv=60;dead_t=0;shield=16;flash=0;msg_t=0;
 ship_cur=0xff;ship_want=7;up_f=0xff;up_n=8;vbank=vbank;ship_cur=7;SMS_mapROMBank(f_bank[7]);SMS_loadTiles((void*)f_addr[7],0,512);SMS_mapROMBank(vbank);
 text(1,0,"SC");text(19,0,"X");text(24,0,"NOVA");shown_shield=99;hud_dirty=3;SMS_setTileatXY(18,0,(FONT+47)|TILE_USE_SPRITE_PALETTE);
 {static const char*const hi[3]={"RELIGHT THE BEACON","WATCH THE GIRDERS","STAY OFF THE WALLS"};say(hi[stage]);}
 waitvb();SMS_displayOn();fade(0);step_open();}
static void cells(void){if(vstate==1){vfix();vchunks=*vp++;vstate=2;}vid_cells();if(!--vchunks)vstate=3;}
static void colours(void){
 if(flash){flash--;SMS_loadBGPaletteafterColorAddition(stage_pal[stage],flash>6?0x2a:flash?0x15:0);}
 else if(boss_flash){boss_flash--;SMS_setBGPaletteColor(15,boss_flash?0x3f:stage_pal[stage][15]);}
 else if(!(frame_n&3))SMS_setBGPaletteColor(15,frame_n&4?stage_pal[stage][15]:stage==2?0x3f:0x0b);}
static void swapped(void){world();step_done();step_open();}
static void stream(void){if(vstate==0){SMS_mapROMBank(vbank);if(vid_tiles())vstate=1;vbank=SMS_getROMBank();}}
/* two video frames per game tick: A = sprites + logic, B = picture swap + drawing. the reel streams in the slack of both */
static void play(void){vb=0;
 for(;;){
  if(vb)lagframes++;
  waitvb();UNSAFE_SMS_copySpritestoSAT();
  if(vstate==2)cells();else do_upload();
  SMS_setBGScrollX(sway);colours();if(vtimer<250)vtimer++;
  sound();if(vstate==3)swapped();
  okeys=keys;keys=SMS_getKeysStatus();
  if(SMS_queryPauseRequested()){SMS_resetPauseRequest();paused=1;PSGSilenceChannels();text(13,1,"PAUSED");while(!SMS_queryPauseRequested())waitvb();SMS_resetPauseRequest();PSGRestoreVolumes();paused=0;text(13,1,"      ");shown_boss=0xff;vb=0;}
  frame_n++;
  player();if(game_state==3)return;
  enemies();shots();orbs();waves();
  if(boss_dead){boss_dead++;if((boss_dead&3)==1){s16 x=((s16)side[9]-128)*2+(rnd()&63)-32,y=((s16)side[10]-96)*2+(rnd()&31)-16;boom(x>110?110:x<-110?-110:x,y>100?100:y<-100?-100:y,8);sfx(SFX_BOOM);}if(!(boss_dead&15))flash=6;if(boss_dead>100)return;}
  stream();
  if(vb)lagframes++;
  waitvb();
  if((vstate==1&&vtimer>=3)||vstate==2)cells();
  if(vtimer<250)vtimer++;
  sound();if(vstate==3)swapped();
  pick_upload();draw();hud();stream();
 }}
static void tally(void){u8 p,i;u16 b;fade(1);PSGStop();off();SMS_VDPturnOffFeature(VDPFEATURE_LEFTCOLBLANK);clear_map();SMS_zeroBGPalette();SMS_loadSpritePalette(spr_pal);
 p=spawns?(u8)(((u16)kills*100)/spawns):0;b=(u16)p*20+(u16)gates*100;
 text(9,6,"BEACON RELIT");text(7,10,"DOWNED");num(20,10,p,3);text(23,10,"%");text(7,12,"THREADED");num(21,12,gates,2);text(7,14,"BONUS");num(19,14,b,4);
 if(p>=75){lives++;text(8,18,"EXTRA KITE AWARDED");}add_score(b);text(7,16,"SCORE");put_score(17,16,score_hi,score_lo);
 waitvb();SMS_displayOn();music(M_CLEAR);for(i=0;i<250;i++){waitvb();sound();if(i>60&&pressed())break;}PSGStop();}
static void hiscore(void){if(score_hi>best_hi||(score_hi==best_hi&&score_lo>best_lo)){best_hi=score_hi;best_lo=score_lo;}}
static void ending(void){u16 i;off();game_state=4;load_title();text(4,20,"THREE BEACONS BURN AGAIN");text(5,21,"THE SKY ROADS ARE OPEN");text(9,22,"SCORE");put_score(16,22,score_hi,score_lo);pal_sub(3);waitvb();SMS_displayOn();music(M_TITLE);fade(0);for(i=0;i<1500;i++){waitvb();sound();if(i>120&&pressed())break;}fade(1);PSGStop();}
static void gameover(void){u16 i;fade(1);PSGStop();off();SMS_VDPturnOffFeature(VDPFEATURE_LEFTCOLBLANK);clear_map();SMS_zeroBGPalette();SMS_loadSpritePalette(spr_pal);text(11,9,"GAME OVER");text(9,12,"SCORE");put_score(16,12,score_hi,score_lo);waitvb();SMS_displayOn();music(M_CLEAR);for(i=0;i<400;i++){waitvb();sound();if(i>60&&pressed())break;}PSGStop();}
void main(void){SMS_displayOff();SMS_useFirstHalfTilesforSprites(1);SMS_setSpriteMode(SPRITEMODE_TALL);SMS_setBackdropColor(1);SMS_setFrameInterruptHandler(frame_isr);
 best_hi=2;best_lo=0;rnd_s=7;
 for(;;){title();score_lo=score_hi=0;lives=3;bombs=3;stage=0;
  for(;;){game_state=2;init_stage();play();if(game_state==3){gameover();break;}tally();if(bombs<5)bombs++;if(++stage==3){ending();break;}}hiscore();}}
SMS_EMBED_SEGA_ROM_HEADER(9999,0);
SMS_EMBED_SDSC_HEADER_AUTO_DATE(1,0,"Homebrew","Cinder Kite","Original prerendered 3D rail shooter for the Sega Master System");
