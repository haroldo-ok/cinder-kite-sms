// Cinder Kite - prerendered level reels. All geometry original, built from code.
#include "r3d.h"
const int W=256,H=176; const float F=150,CY=80,SHIPZ=5; const float VS=1.25; // units per step
struct Obj{float z;Mesh m;float x,y;int kind;float ox0,ox1,oy0,oy1,hx0,hx1,hy0,hy1;float spin;}; // kind 0 deco 1 solid 2 solid with hole
static unsigned rs;float rnd(){rs=rs*1103515245+12345;return((rs>>16)&0x7fff)/32768.f;} float rr(float a,float b){return a+(b-a)*rnd();}
enum{ROCK,ROCK2,CRYS,METAL,METAL2,GLOW,HULL,TRIM,GROUND,NM};
struct Stage{u8 pal[16];vector<Mat>m;int haze;float hz;};
Stage st[3];
void setup(){
 // 0 Salt Meridian: violet dusk over pale flats
 u8 p0[16]={RGBS(0,0,0),RGBS(0,0,1),RGBS(1,0,2),RGBS(2,0,2),RGBS(3,1,1),RGBS(3,2,1),RGBS(3,3,2),RGBS(1,1,2),RGBS(0,1,2),RGBS(0,2,2),RGBS(1,3,3),RGBS(1,1,1),RGBS(2,2,2),RGBS(3,3,3),RGBS(2,1,1),RGBS(3,0,0)};
 memcpy(st[0].pal,p0,16);st[0].m={{{2,14,4}},{{2,3,14}},{{8,9,10}},{{1,11,12}},{{11,12,13}},{{15,15,15}},{{1,14,5}},{{8,9,10}},{{7,7,7}}};st[0].haze=3;st[0].hz=36;
 // 1 Spindle Yard: scrap ring in cold space
 u8 p1[16]={RGBS(0,0,0),RGBS(0,0,1),RGBS(0,1,1),RGBS(0,1,2),RGBS(1,2,2),RGBS(1,1,1),RGBS(2,2,2),RGBS(3,3,3),RGBS(1,1,0),RGBS(2,2,0),RGBS(3,3,1),RGBS(1,0,1),RGBS(2,0,1),RGBS(3,1,2),RGBS(0,3,2),RGBS(3,0,0)};
 memcpy(st[1].pal,p1,16);st[1].m={{{1,2,3}},{{2,3,4}},{{11,12,13}},{{5,6,7}},{{2,3,4}},{{15,15,15}},{{8,9,10}},{{11,12,13}},{{1,1,2}}};st[1].haze=1;st[1].hz=38;
 // 2 Kiln Trench: volcanic cut
 u8 p2[16]={RGBS(0,0,0),RGBS(1,0,0),RGBS(2,0,0),RGBS(3,0,0),RGBS(3,1,0),RGBS(3,2,0),RGBS(3,3,1),RGBS(1,0,1),RGBS(1,1,1),RGBS(2,1,1),RGBS(2,2,2),RGBS(3,3,3),RGBS(0,1,1),RGBS(0,2,1),RGBS(3,2,0),RGBS(0,3,3)};
 memcpy(st[2].pal,p2,16);st[2].m={{{0,7,8}},{{7,8,9}},{{12,13,13}},{{8,10,11}},{{7,8,10}},{{15,15,15}},{{1,2,4}},{{12,13,13}},{{14,14,14}}};st[2].haze=1;st[2].hz=34;
}
// ---- props ----
Mesh obelisk(float w,float h,int mat){Mesh m=prism(5,w,0,w*.65f,h*.75f,mat,mat);add(m,prism(5,w*.65f,h*.75f,0,h,CRYS,CRYS),T(0,0,0));return m;}
Mesh arch(float hw,float t,float h,int mat,int trim){Mesh m=box(-hw-t,-hw,0,h,-.7,.7,mat);add(m,box(hw,hw+t,0,h,-.7,.7,mat),T(0,0,0));add(m,box(-hw-t-.5,hw+t+.5,h,h+t,-.9,.9,trim),T(0,0,0));return m;}
Obj solid(float x,float z,float w,float h,Mesh m){return{z,m,x,0,1,-w,w,0,h,0,0,0,0,0};}
Obj gate(float x,float z,float hw,float t,float h,Mesh m){return{z,m,x,0,2,-hw-t,hw+t,0,h+t,-hw,hw,-1,h,0};}
Obj deco(float x,float y,float z,Mesh m,float spin=0){return{z,m,x,y,0,0,0,0,0,0,0,0,0,spin};}
Mesh girder(float L,float r){Mesh m=box(-L,L,r,r+.25,-.15,.15,METAL);add(m,box(-L,L,-r-.25,-r,-.15,.15,METAL),T(0,0,0));int n=max(2,(int)(L/r));float d=2*L/n;for(int i=0;i<n;i++){float a=-L+i*d;V p{a,i&1?r:-r,0},q{a+d,i&1?-r:r,0};V o{.18,.18,0};m.push_back({{p-o,p+o,q+o,q-o},METAL2});}return m;}
Mesh pod(float r,float l){Mesh m;add(m,prism(6,r,-l,r,l,HULL,HULL),RX(M_PI/2));add(m,prism(6,r*1.15,-l*.2,r*1.15,l*.2,METAL,METAL),RX(M_PI/2));return m;}
// objects shared by every junction of a stage (z relative to junction camera)
const float FAR=44; const int SEG=64; const float SL=SEG*VS; // 80 units
void side(int s,vector<Obj>&o,float z){ // roadside scenery
 float sd=rnd()<.5?-1:1;
 if(s==0){float x=sd*rr(6.5,15);if(rnd()<.5)o.push_back(deco(x,0,z,obelisk(rr(.8,1.6),rr(2.5,7),ROCK)));else{Mesh m;add(m,octa(1.2,-1,rr(2,4),1.2,CRYS),T(0,.6,0)*RZ(rr(-.4,.4)));add(m,octa(.7,-1,rr(1,2.4),.7,CRYS),T(1.1,.3,.4)*RZ(-.5));o.push_back(deco(x,0,z,m));}}
 if(s==1){float a=rr(0,6.28),r=rr(6.5,11);float x=r*cosf(a)*1.4,y=r*sinf(a)*.8;if(fabsf(x)<5&&fabsf(y)<5)y+=y>0?4:-5;int k=rnd()*3;Mesh m;if(k==0)add(m,girder(3,.6),RZ(rr(0,3))*RY(rr(-.6,.6)));else if(k==1)add(m,pod(rr(.9,1.6),rr(1.5,3)),RY(rr(-.8,.8))*RX(rr(-.6,.6)));else add(m,box(-1.6,1.6,-.1,.1,-2,2,METAL2),RZ(rr(0,3))*RX(rr(-.7,.7)));o.push_back(deco(x,y+3,z,m));}
}
void common(int s,vector<Obj>&o,float z0){rs=77+s*13;for(float z=4;z<FAR;z+=s==1?6:7)side(s,o,z0+z);}
void segobjs(int s,int g,vector<Obj>&o){ // unique contents, z from FAR to SL (junction at SL)
 common(s,o,0);common(s,o,SL);rs=1000+s*100+g*7;
 for(float z=FAR+3;z<SL;z+=7)side(s,o,z);
 auto P=[&](float x,float z,float w,float h){o.push_back(solid(x,z,w,h,obelisk(w*1.15,h*1.2,ROCK)));};
 if(s==0){
  if(g==1){for(int i=0;i<3;i++){float x=i&1?1.6:-1.6;o.push_back(gate(x,FAR+2+i*13,1.7,.9,4.0,arch(1.7,.9,4.0,ROCK,ROCK2)));}}
  if(g==2){P(-2.6,FAR+1,.8,7);P(1.0,FAR+8,.8,7);P(3.0,FAR+15,.8,7);P(-1.0,FAR+22,.8,7);P(2.2,FAR+29,.8,7);}
  if(g==3){Mesh m=box(-9,9,3.4,5,-1,1,ROCK,ROCK2);add(m,box(-9,-6,0,3.4,-1,1,ROCK),T(0,0,0));add(m,box(6,9,0,3.4,-1,1,ROCK),T(0,0,0));Obj b{FAR+4,m,0,0,1,-9,9,3.4,5.4,0,0,0,0,0};o.push_back(b);P(-2,FAR+14,.9,7);P(2,FAR+14,.9,7);b.z=FAR+26;o.push_back(b);}
 }
 if(s==1){
  if(g==1)for(int i=0;i<3;i++){Obj b{FAR+2+i*13,ring(8,2.3,3.1,.6,HULL,GLOW,.5),i&1?-1.4f:1.4f,i==1?4.f:3.f,2,-3.0,3.0,-3.0,3.0,-2.0,2.0,-2.0,2.0,0};o.push_back(b);}
  if(g==2)for(int i=0;i<5;i++){bool v=i&1;Mesh m;float q=(i%3-1)*2.;if(v){add(m,girder(9,.55),RZ(M_PI/2));o.push_back({FAR+1+i*7,m,q,3,1,-.7,.7,-9,9,0,0,0,0,0});}else{add(m,girder(12,.55),T(0,0,0));o.push_back({FAR+1+i*7,m,0,i==2?1.6f:4.3f,1,-12,12,-.75,.75,0,0,0,0,0});}}
  if(g==3){ // the duct: a long octagonal pipe you fly through
   for(int i=0;i<7;i++){Mesh m;int n=8;float r=5.2,L=4;for(int k=0;k<n;k++){float a=(k+.5)*2*M_PI/n,b=(k+1.5)*2*M_PI/n;V p{r*cosf(a)*1.25f,r*sinf(a)*.8f,0},q{r*cosf(b)*1.25f,r*sinf(b)*.8f,0};V l{0,0,L};m.push_back({{p,q,q+l,p+l},((k+i)&1)?ROCK:ROCK2});}
    o.push_back(deco(0,3,FAR-1+i*L,m));}
   Mesh e=ring(8,4.9,5.9,.4,HULL,HULL,.5);for(auto&q:e)for(auto&v:q.p){v.x*=1.25;v.y*=.8;}o.push_back(deco(0,3,FAR-1.5,e));
   Mesh m;add(m,box(-.6,.6,-4,4,-.4,.4,METAL),T(0,0,0));o.push_back({FAR+8,m,-1.8,3,1,-.6,.6,-4,4,0,0,0,0,0});o.push_back({FAR+18,m,1.8,3,1,-.6,.6,-4,4,0,0,0,0,0});}
 }
 if(s==2){
  if(g==1)for(int i=0;i<3;i++)o.push_back(gate(i==1?1.7:-1.5,FAR+2+i*13,1.8,1.,4.2,arch(1.8,1.,4.2,ROCK,ROCK2)));
  if(g==2){P(-1.8,FAR+1,.9,8);P(2.2,FAR+9,.9,8);P(-.2,FAR+17,.9,8);P(-3,FAR+25,.9,8);P(2.6,FAR+25,.9,8);}
  if(g==3)for(int i=0;i<3;i++){Mesh m=box(-9,9,-.8,.8,-.8,.8,ROCK,ROCK2);float y=i==1?1.3:4.6;o.push_back({FAR+3+i*12,m,0,y,1,-9,9,-.9,.9,0,0,0,0,0});}
 }
}
void sky(R&r,int s){for(int y=0;y<H;y++)for(int x=0;x<W;x++){int c;
  if(s==0){c=y<20?1:y<44?2:y<62?3:y<73?4:5;float dx=x-176,dy=y-62;if(dx*dx+dy*dy<20*20)c=(y>62&&(y/3&1))?5:6;
   float t=x*.05f;int mh=80-(int)(6+5*fabsf(sinf(t*.7f))+ (((x/28)*37)%9));mh=min(mh,78);int fl=80-((x/36*53)%16)-2;if(y>=fl+((x%36)<4?4-(x%36):(x%36)>31?(x%36)-31:0))c=2;}
  else if(s==1){c=0;unsigned h=(x/8*73856093u)^(y/8*19349663u);h^=h>>13;h*=0x5bd1e995;h^=h>>15;if(h%9==0&&x%8==(h>>8)%8&&y%8==(h>>12)%8)c=(h>>20)&1?7:4;
   float dx=x-70,dy=y-40,d=dx*dx+dy*dy;if(d<30*30){c=dx*.8+dy*-.6<-6?1:dx*.8-dy*.6<10?11:12;}float e=dy+dx*.35;if(fabsf(dx)<54&&fabsf(e)<3&&!(d<900&&e<0))c=9;}
  else{c=y<24?0:y<46?1:y<62?2:y<72?3:4;}
  r.px[y*W+x]=c;}}
float camx(int s,int i,int n){float t=2*M_PI*i/n;return s==0?sinf(t)*1.1f:s==1?sinf(t)*1.0f:0;}
float camy(int s,int i,int n){float t=2*M_PI*i/n;return s==1?3.f:3.f+.5f*(1-cosf(t))*.7f;}
void ground(R&r,int s,float z0,float cx,float cy){
 if(s==1)return;
 if(s==0){r.poly({{-400,-cy,.4},{400,-cy,.4},{400,-cy,900},{-400,-cy,900}},7);
  const float P=10;float b=floorf(z0/P)*P;for(int k=-1;k<6;k++){rs=5;for(int i=0;i<7;i++){float x=-26+i*8+rr(-2,2),w=rr(1.2,2.6),z=rr(0,6),l=rr(1,2);r.poly({{x-w-cx,-cy,b+k*P+z-z0},{x+w-cx,-cy,b+k*P+z-z0},{x+w*.7f-cx,-cy,b+k*P+z+l-z0},{x-w*1.2f-cx,-cy,b+k*P+z+l-z0}},i%3==0?12:11,1.002);}}}
 if(s==2){r.poly({{-400,-cy,.4},{400,-cy,.4},{400,-cy,900},{-400,-cy,900}},14);
  const float P=10;float b=floorf(z0/P)*P;for(int k=-1;k<5;k++){rs=9;for(int i=0;i<4;i++){float x=-6+i*4+rr(-1,1),w=rr(.8,1.5),z=rr(0,7),l=rr(1,2);r.poly({{x-w-cx,-cy,b+k*P+z-z0},{x+w-cx,-cy,b+k*P+z-z0},{x+w*.7f-cx,-cy,b+k*P+z+l-z0},{x-w*1.2f-cx,-cy,b+k*P+z+l-z0}},i&1?2:1,1.002);}}
  // canyon walls, 20-unit period
  static const float jx[4]={7.2,8.6,7.6,9.0},jh[4]={6.5,8.6,7.4,9.6};int b0=(int)floorf(z0/5)-1;for(int k=0;k<9;k++){for(int sd=-1;sd<=1;sd+=2){int a=(b0+k+(sd>0?1:0))&3,n=(a+1)&3;float za=(b0+k)*5-z0,zb=za+5;
    V A{sd*jx[a]-cx,-cy,za},B{sd*jx[n]-cx,-cy,zb},C{sd*(jx[n]+1.6f)-cx,jh[n]-cy,zb},D{sd*(jx[a]+1.6f)-cx,jh[a]-cy,za};Poly p{{A,B,C},ROCK},q{{A,C,D},ROCK2};r.poly(p.p,r.shade(p));r.poly(q.p,r.shade(q));
    V E{sd*40.f,jh[n]-cy,zb},G{sd*40.f,jh[a]-cy,za};r.poly({D,C,E,G},r.mats[ROCK].c[2]);}}
 }}
// ---- bosses: t in [0,1) over the loop, returns core position
struct BI{V core;bool open;float hw,hh;};
BI boss(R&r,int s,float t,float z){float a=2*M_PI*t;BI b;
 if(s==0){ // THE LOOM: hexagonal frame, three crystal shuttles, central eye
  float x=2.6f*sinf(a),y=1.1f+.8f*sinf(2*a);b.open=fmodf(t*4,1)<.55f;M m=T(x,y,z)*RY(.35f*cosf(a));
  r.draw(ring(6,3.1,3.9,.5,METAL,TRIM,.5),m);for(int i=0;i<3;i++){M q=m*RZ(a+i*2*M_PI/3)*T(2.1,0,-.3);r.draw(octa(1.2,-.55,.55,.5,CRYS),q);}
  for(int i=0;i<2;i++){float d=i?1:-1;r.draw(box(-.9,.9,-.35,.35,-.8,.8,HULL),m*T(d*4.4,0,0));r.draw(prism(4,.55,0,0,2.6,HULL,HULL),m*T(d*4.4,-.3,0)*RZ(M_PI+d*.25f));}
  r.draw(prism(8,1.25,-.5,1.0,.5,METAL2,METAL2),m*RX(-M_PI/2));if(b.open)r.draw(prism(8,.8,0,.65,.5,GLOW,GLOW),m*T(0,0,-.5)*RX(-M_PI/2));
  b.core={x,y,z};b.hw=4.8;b.hh=3.4;}
 else if(s==1){ // ORRERY: globe with sweeping plates
  float x=2.2f*sinf(a),y=.9f*sinf(2*a+.6f);b.open=true;M m=T(x,y,z);
  for(int k=0;k<4;k++){float l0=-1.2+k*.6f,l1=l0+.6f;auto rad=[](float q){return 2.1f*sqrtf(max(0.f,1-q*q/1.44f));};r.draw(prism(8,rad(l0),l0*1.7,rad(l1),l1*1.7,k&1?METAL:METAL2,METAL),m*RY(a/2*0+.2));}
  float best=9;for(int i=0;i<3;i++){float q=a*1+i*2*M_PI/3;V c{3.5f*sinf(q),.5f*sinf(q),-3.5f*cosf(q)};r.draw(box(-1.0,1.0,-1.7,1.7,-.18,.18,HULL),m*T(c.x,c.y,c.z)*RY(-q));if(c.z<0)best=min(best,fabsf(c.x));}
  b.open=best>1.5;r.draw(prism(8,.95,0,.75,.5,GLOW,GLOW),m*T(0,0,-1.95)*RX(-M_PI/2));r.draw(girder(5.2,.25),m*RZ(.5f*sinf(a)));b.core={x,y,z};b.hw=3.0;b.hh=2.4;}
 else{ // THE KILN: furnace with four sliding shutters
  float x=1.9f*sinf(a),y=.8f+.5f*sinf(2*a);float o=max(0.f,min(1.f,1.6f*sinf(2*a)+.5f));b.open=o>.5;M m=T(x,y,z)*RZ(.12f*sinf(a));
  r.draw(prism(8,3.3,-.9,2.7,.9,HULL,HULL),m*RX(-M_PI/2));r.draw(ring(8,2.0,2.5,.3,METAL,METAL,.5),m*T(0,0,-1.1));r.draw(prism(8,1.5,0,1.3,.2,GLOW,GLOW),m*T(0,0,-.95)*RX(-M_PI/2));
  for(int i=0;i<4;i++){M q=m*RZ(i*M_PI/2+M_PI/4)*T(.75f+o*1.7f,0,-1.45);r.draw(box(-.78,.78,-1.1,1.1,-.15,.15,METAL2),q);}
  for(int d=-1;d<=1;d+=2){r.draw(prism(5,.8,-1.6,.8,1.6,METAL,METAL),m*T(d*3.9,1,0));r.draw(prism(5,.8,0,.2,1.2,CRYS,CRYS),m*T(d*3.9,2.6,0));r.draw(box(-.5,.5,-.3,.3,-.3,.3,METAL),m*T(d*3.2,0,0));}
  b.core={x,y,z};b.hw=4.2;b.hh=3.2;}
 return b;}
int main(){setup();FILE*f=fopen("gen/frames.bin","wb"),*g=fopen("gen/side.bin","wb"),*l=fopen("gen/segs.txt","w");R r(W,H,F,128,CY);
 const float BZ=13;auto u=[](float v){return(u8)max(0.f,min(255.f,v));};
 for(int s=0;s<3;s++){r.mats=st[s].m;r.haze=st[s].haze;r.hazez=st[s].hz;
  FILE*p=fopen(("gen/pal"+to_string(s)+".bin").c_str(),"wb");fwrite(st[s].pal,1,16,p);fclose(p);
  // seg 0..3 = flight, 4 = boss approach (48), 5 = boss loop (64). Frame i of a segment is the picture AFTER i+1 steps.
  for(int k=-1;k<6;k++){int n=k<0?1:k==4?48:64;fprintf(l,"%d %d %d\n",s,k,n);vector<Obj>o;if(k<0)common(s,o,0);else if(k<4)segobjs(s,k,o);else if(k==4)common(s,o,0);
   for(int i=0;i<n;i++){int st1=k<0?0:i+1;float z0=st1*VS;float cx=camx(s,k<4?st1:0,64),cy=camy(s,k<4?st1:0,64);sky(r,s);r.clear();ground(r,s,z0,cx,cy);u8 sd[12]={0};
    for(auto&b:o){float z=b.z-z0;if(z<-6||z>FAR+(k==3&&s==1?30:0))continue;float bx=b.x-cx,by=b.y-cy;r.draw(b.m,T(bx,by,z)*RZ(b.spin*z));
     if(b.kind&&z<=SHIPZ&&z>SHIPZ-VS){auto X=[&](float v){return u(128+(bx+v)*F/SHIPZ);};auto Y=[&](float v){return u(16+CY-(by+v)*F/SHIPZ);};
      u8 bb[4]={X(b.ox0),X(b.ox1),Y(b.oy1),Y(b.oy0)};int at=1;if(sd[0]&1){at=5;sd[0]|=2;}else sd[0]|=1;memcpy(sd+at,bb,4);if(b.kind==2){sd[0]|=4;u8 h[4]={X(b.hx0),X(b.hx1),Y(b.hy1),Y(b.hy0)};memcpy(sd+5,h,4);}}}
    if(k>=4){float t=k==5?(st1%64)/64.f:0;float e=k==4?(47-i)/47.f:0;float z=BZ+e*e*60;float rise=e*e*(s==0?-4:8);r.light=norm({-0.5,0.9,-0.6});float hz=r.hazez;r.hazez=1e9;
      R*rp=&r;BI b;{ // approach offset by sliding the principal point
        float c0=rp->cy;rp->cy-=rise*4;b=boss(r,s,t,z);rp->cy=c0;}r.hazez=hz;
      sd[0]|=k==5?(b.open?24:16):0;sd[9]=u(128+b.core.x*F/z);sd[10]=u(16+CY-b.core.y*F/z);sd[11]=u(b.hw*F/z);}
    fwrite(r.px.data(),1,W*H,f);fwrite(sd,1,12,g);}}}
 fclose(f);fclose(g);fclose(l);}
