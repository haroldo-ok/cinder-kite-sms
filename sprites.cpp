// prerender ship/enemies/effects from polygon models -> RGBA frames; and the title picture
#include "r3d.h"
struct C{u8 r,g,b;};
const int pal[16]={0,RGBS(0,0,0),RGBS(1,1,1),RGBS(2,2,2),RGBS(3,3,3),RGBS(1,0,0),RGBS(3,0,0),RGBS(3,1,0),RGBS(3,3,0),RGBS(0,1,1),RGBS(0,2,2),RGBS(1,3,3),RGBS(1,0,2),RGBS(2,1,3),RGBS(0,2,0),RGBS(3,2,1)};
// materials 0 teal hull,1 bronze,2 grey,3 fire,4 violet,5 red,6 dark,7 white,8 yellow,9 green
vector<Mat> mt={{{9,10,11}},{{5,7,15}},{{2,3,4}},{{7,8,8}},{{12,13,13}},{{5,6,7}},{{1,2,2}},{{3,4,4}},{{7,8,4}},{{9,14,14}}};
Mesh kite(){Mesh m;auto P=[&](vector<V>p,int c){m.push_back({p,c});};
 // Cinder Kite: broad diamond kite hull, drooped wing-tips, twin tail booms
 V n{0,0,2.2},l{-2.1,-.1,-.3},r{2.1,-.1,-.3},t{0,.55,-.5},b{0,-.35,-.6},e{0,.1,-1.3};
 P({n,l,t},0);P({n,r,t},0);P({l,e,t},0);P({r,e,t},0);P({n,l,b},6);P({n,r,b},6);P({l,e,b},6);P({r,e,b},6);
 for(int s=-1;s<=1;s+=2){float q=s;P({{q*2.1f,-.1,.3},{q*2.55f,-.8,-1.5},{q*2.0f,-.05,-1.0}},1);P({{q*2.1f,-.1,.3},{q*2.0f,-.05,-1.0},{q*1.4f,.1,-.2}},1);
  add(m,box(-.16,.16,-.14,.18,-1.9,.1,2),T(q*1.05,.1,0));P({{q*1.05f,.25,-.9},{q*1.25f,1.1,-1.9},{q*1.05f,.25,-1.85}},1);add(m,prism(6,.2,0,.12,.1,3,3),T(q*1.05,.05,-1.92)*RX(-M_PI/2));}
 P({{0,.42,.9},{-.35,.42,-.1},{0,.75,-.2}},7);P({{0,.42,.9},{.35,.42,-.1},{0,.75,-.2}},7);add(m,prism(6,.32,0,.2,.1,3,3),T(0,.1,-1.25)*RX(-M_PI/2));return m;}
Mesh enemy(int k,float a){Mesh m;
 if(k==0){ // SHARD: split arrowhead
  for(int s=-1;s<=1;s+=2){float q=s;m.push_back({{{q*.25f,0,-1.6},{q*2.2f,.5,.9},{q*.3f,.45,.6}},5});m.push_back({{{q*.25f,0,-1.6},{q*2.2f,.5,.9},{q*.3f,-.4,.6}},1});m.push_back({{{q*2.2f,.5,.9},{q*1.5f,1.6,1.2},{q*1.1f,.45,.7}},1});}add(m,octa(.4,-.4,.4,.7,8),T(0,0,-.2));}
 if(k==1){ // WHIRL: core with three spinning paddles
  add(m,prism(6,.75,-.5,.75,.5,4,4),RX(M_PI/2));add(m,prism(6,.35,0,.35,.2,8,8),T(0,0,-.55)*RX(-M_PI/2));for(int i=0;i<3;i++)add(m,box(.7,2.1,-.28,.28,-.15,.15,2),RZ(a+i*2*M_PI/3)*RX(.5));}
 if(k==2){ // BARGE: slab carrier with side drums
  add(m,box(-1.1,1.1,-.6,.5,-1,1,2),T(0,0,0));add(m,box(-.7,.7,.5,1.0,-.4,.8,9),T(0,0,0));for(int s=-1;s<=1;s+=2)add(m,prism(7,.6,-1.3,.6,1.3,9,5),T(s*1.7,-.1,0)*RX(M_PI/2));add(m,box(-.45,.45,-.35,.1,-1.15,-1,8),T(0,0,0));}
 if(k==3){ // CALTROP: spiked mine
  add(m,octa(.9,-.9,.9,.9,6),RY(.4));V d[6]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{.5,.5,-.7},{-.5,.5,-.7}};M q=RZ(a)*RX(.5);for(auto&v:d){V u=norm(v),x=norm(cross(u,V{.3,.2,.9})),y=cross(u,x);V p0=u*.6+x*.35,p1=u*.6+x*-.18+y*.3,p2=u*.6+x*-.18+y*-.3,p3=u*2.0;for(auto&t:{p0,p1,p2,p3})(void)t;add(m,{{{p0,p1,p3},7},{{p1,p2,p3},2},{{p2,p0,p3},7}},q);}add(m,octa(.4,-.4,.4,.4,5),T(0,0,-.8));}
 if(k==4){ // GLIDER: long scythe wing
  for(int s=-1;s<=1;s+=2){float q=s;m.push_back({{{0,.1,-.9},{q*1.4f,.7,0},{0,.3,.7}},4});m.push_back({{{q*1.4f,.7,0},{q*2.4f,-.5,-.5},{q*1.2f,.3,.5}},4});m.push_back({{{0,.1,-.9},{q*1.4f,.7,0},{0,-.3,.5}},7});}add(m,octa(.35,-.6,.4,1.2,8),T(0,0,0));}
 return m;}
FILE*fo,*ft;
// render mesh at pixel size (model units*scale) into w x h with 4x supersampling and dark outline
void rend(const Mesh&m,M o,float sc,int w,int h,bool outl,const char*tag){const int SS=4;R r(w*SS,h*SS,100,w*SS/2.f,h*SS/2.f);r.mats=mt;fill(r.px.begin(),r.px.end(),0);r.clear();
 float D=40;r.f=sc*SS*D;r.draw(m,T(0,0,D)*o);vector<u8>q(w*h,0);
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){int n=0,c[3]={0};for(int j=0;j<SS;j++)for(int i=0;i<SS;i++){int k=r.px[(y*SS+j)*w*SS+x*SS+i];if(k){n++;for(int e=0;e<3;e++)c[e]+=(pal[k]>>(2*e)&3)*85;}}
  if(n<SS*SS*.45)continue;int b=1;float bd=1e9;for(int k=1;k<16;k++){float d=0;for(int e=0;e<3;e++){float z=c[e]/(float)n-(pal[k]>>(2*e)&3)*85;d+=z*z*(e==1?3:e==0?2:1);}if(d<bd){bd=d;b=k;}}q[y*w+x]=b;}
 if(outl){auto p=q;for(int y=0;y<h;y++)for(int x=0;x<w;x++)if(!p[y*w+x]){bool n=(x&&p[y*w+x-1])||(x<w-1&&p[y*w+x+1])||(y&&p[y*w-w+x])||(y<h-1&&p[y*w+w+x]);if(n)q[y*w+x]=1;}}
 fprintf(ft,"%s %d %d\n",tag,w,h);fwrite(q.data(),1,w*h,fo);}
// ---- title ----
Mesh letter(char c){Mesh m;const float w=.26,d=.35;auto st=[&](float x0,float y0,float x1,float y1){V a{x0,y0,0},b{x1,y1,0};V n=norm(V{-(y1-y0),x1-x0,0})*(w/2);V e=norm(b-a)*(w/2);a=a-e;b=b+e;V k{0,0,d};m.push_back({{a+n,a-n,b-n,b+n},0});m.push_back({{a+n,b+n,b+n+k,a+n+k},1});m.push_back({{a-n,b-n,b-n+k,a-n+k},2});m.push_back({{a-n,a+n,a+n+k,a-n+k},2});m.push_back({{b-n,b+n,b+n+k,b-n+k},2});};
 switch(c){case'C':st(.8,1.2,.2,1.2);st(0,1,0,.2);st(.2,0,.8,0);st(0,1,.2,1.2);st(0,.2,.2,0);break;case'I':st(.3,0,.3,1.2);break;case'N':st(0,0,0,1.2);st(0,1.2,.8,0);st(.8,0,.8,1.2);break;case'D':st(0,0,0,1.2);st(0,1.2,.5,1.2);st(.5,1.2,.8,.9);st(.8,.9,.8,.3);st(.8,.3,.5,0);st(.5,0,0,0);break;case'E':st(0,0,0,1.2);st(0,1.2,.75,1.2);st(0,.6,.55,.6);st(0,0,.75,0);break;case'R':st(0,0,0,1.2);st(0,1.2,.6,1.2);st(.6,1.2,.8,.95);st(.8,.95,.6,.6);st(.6,.6,0,.6);st(.35,.6,.8,0);break;case'K':st(0,0,0,1.2);st(0,.5,.75,1.2);st(.25,.7,.8,0);break;case'T':st(.4,0,.4,1.2);st(0,1.2,.8,1.2);break;}return m;}
int main(){fo=fopen("gen/spr.bin","wb");ft=fopen("gen/spr.txt","w");char tg[32];Mesh k=kite();
 for(int p=0;p<3;p++)for(int b=0;b<5;b++){sprintf(tg,"ship");rend(k,RZ(-(b-2)*.27)*RY((b-2)*.14)*RX(-.62-(p-1)*.24),6.1,32,32,true,tg);}
 int szs[8]={8,8,16,16,16,24,32,32};float px[8]={5,8,11,14,17,22,27,33};
 for(int e=0;e<5;e++)for(int s=0;s<8;s++)for(int v=0;v<3;v++){sprintf(tg,"e%d_%d_%d",e,s,v);float a=v*2*M_PI/9;Mesh m=enemy(e,a);M o=(e==1||e==3)?RX(.15):RZ((v-1)*.45)*RX(.3);int w=szs[s],h=szs[s]<=16?16:32;rend(m,o,px[s]/4.6,w,h,s>=3,tg);}
 // static effects
 for(int i=0;i<4;i++){Mesh m;rs:;srand(3+i);float R=i==0?1.2:i==1?2:i==2?2.4:2.5;for(int j=0;j<(i==3?7:9);j++){float a=j*.7+i,l=R*(i<2?.5:.8);auto q=octa(R*(i==3?.16:.4-.05*i),-R*(i==3?.16:.45),R*(i==3?.16:.45),R*.3,i==3?6:(j+i)%3==0?5:3);add(m,q,T(l*cosf(a),l*sinf(a)*.9,j*.05)*RZ(a));}if(i<2)add(m,octa(R*.6,-R*.6,R*.6,R*.6,8),T(0,0,-1));rend(m,RZ(0),3,16,16,false,"boom");}
 for(int i=0;i<3;i++){Mesh m;add(m,octa(i==0?.5:i==1?.35:.2,i==0?-1.3:i==1?-.9:-.5,i==0?1.3:i==1?.9:.5,.3,7),T(0,0,0));for(auto&q:m)q.mat=i==0?0:0;rend(m,RZ(0),5,8,16,false,"shot");}
 for(int i=0;i<3;i++){Mesh m=octa(1,-1,1,1,5);add(m,octa(.5,-.5,.5,.3,8),T(0,0,-1.5));rend(m,RY(.3),i==0?3.8:i==1?2.6:1.6,8,16,false,"orb");}
 {Mesh m=prism(6,1,-1.1,1,1.1,9,7);add(m,prism(6,1.2,-.25,1.2,.25,7,7),T(0,0,0));rend(m,RZ(.4)*RX(.4),4.6,16,16,true,"cell");}
 fclose(fo);fclose(ft);
 // title: violet dusk, big ship banking over the flats, polygon logo
 R r(256,192,190,128,96);u8 tp[16]={RGBS(0,0,0),RGBS(0,0,1),RGBS(1,0,2),RGBS(2,0,2),RGBS(3,1,1),RGBS(3,2,1),RGBS(3,3,2),RGBS(1,1,2),RGBS(0,1,1),RGBS(0,2,2),RGBS(1,3,3),RGBS(1,1,1),RGBS(2,2,2),RGBS(3,3,3),RGBS(2,1,0),RGBS(3,0,0)};
 for(int y=0;y<192;y++)for(int x=0;x<256;x++){int c=y<56?0:y<84?1:y<106?2:y<120?3:y<128?4:y<132?5:7;float dx=x-196,dy=y-116;if(y<132&&dx*dx+dy*dy<30*30)c=(y>112&&(y/4&1))?5:6;int fl=132-((x/40*53)%14)-3;if(y<132&&y>=fl+((x%40)<5?5-(x%40):(x%40)>34?(x%40)-34:0))c=2;r.px[y*256+x]=c;}
 r.clear();r.mats={{{8,9,10}},{{14,4,5}},{{11,12,13}},{{4,5,6}},{{2,3,3}},{{15,15,15}},{{1,11,11}},{{12,13,13}},{{5,6,6}},{{8,9,9}}};
 for(int i=0;i<9;i++){float x=-14+i*4+(i%3),z=9+(i*5)%16;V a{x,-3.4,z};r.poly({a,a+V{2.4,0,0},a+V{2.0,0,1},a+V{-.6,0,1}},i&1?11:2);}
 r.clear();r.draw(k,T(-.7,-1.25,8.6)*RZ(-.32)*RY(.35)*RX(-.75)*S(1.15,1.15,1.15));
 r.clear();r.mats={{{5,6,6}},{{4,4,5}},{{15,4,4}}};const char*t[2]={"CINDER","KITE"};for(int l=0;l<2;l++){int n=strlen(t[l]);float wd=0;for(int i=0;i<n;i++)wd+=t[l][i]=='I'?.85f:1.18f;float x=-wd/2+.12;for(int i=0;i<n;i++){r.draw(letter(t[l][i]),T(x*1.0f,l?.62:1.98,7.2)*RX(.16)*S(.95,.92,1));x+=t[l][i]=='I'?.85f:1.18f;}}
 for(int y=160;y<192;y++)for(int x=0;x<256;x++)r.px[y*256+x]=y<162?4:0;
 fo=fopen("gen/title.bin","wb");fwrite(r.px.data(),1,256*192,fo);fwrite(tp,1,16,fo);fclose(fo);}
