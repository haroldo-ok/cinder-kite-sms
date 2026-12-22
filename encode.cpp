// frames -> op stream (banked). tiles go to free slots first, then name-table chunks swap the picture in VBlank.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <map>
#include <array>
#include <algorithm>
#include <string>
using namespace std;typedef unsigned char u8;typedef array<u8,64> Tl;
const int NC=704;vector<int> SL; // VRAM tile numbers usable by the picture
int NS;int pd[16][16];
Tl fl(const Tl&t,int f){Tl r;for(int y=0;y<8;y++)for(int x=0;x<8;x++)r[y*8+x]=t[(f&2?7-y:y)*8+(f&1?7-x:x)];return r;}
Tl canon(const Tl&t,int&f){Tl b=t;f=0;for(int k=1;k<4;k++){Tl q=fl(t,k);if(q<b){b=q;f=k;}}return b;}
int dist(const Tl&a,const Tl&b,int lim){int s=0;for(int i=0;i<64;i+=8){for(int j=0;j<8;j++)s+=pd[a[i+j]][b[i+j]];if(s>=lim)return lim;}return s;}
struct Cell{short s;u8 f;bool operator==(const Cell&o)const{return s==o.s&&f==o.f;}};
struct St{vector<Tl>t;vector<char>known;vector<Cell>c;};
vector<u8> out;int bank0;const int BK=16384;
int hist[10];int maxnew,thr,maxchunk;long totT=0,tot2=0,totC=0,steps=0;double errs=0;int mxT=0;long worstcy=0;
void emit(const vector<u8>&r){int left=BK-(int)(out.size()%BK);if((int)r.size()+1>left){out.push_back(0xff);while(out.size()%BK)out.push_back(0xff);}out.insert(out.end(),r.begin(),r.end());}
// ops: 0x00 end of tiles, 0x02 next bank; hi byte|0x40 raw, |0x80 two-colour. record = hi,lo,...
void tileop(int slot,const Tl&t){int a=SL[slot]*32;vector<u8>r;int c0=t[0],c1=-1;bool two=true;for(u8 c:t)if(c!=c0){if(c1<0)c1=c;else if(c!=c1)two=false;}
 if(two){if(c1<0)c1=c0;r={(u8)(0x80|a>>8),(u8)a};int off=(c0*16+c1)*8;r.push_back(off);r.push_back(off>>8);for(int y=0;y<8;y++){int m=0;for(int x=0;x<8;x++)if(t[y*8+x]!=c0)m|=0x80>>x;r.push_back(m);}tot2++;}
 else{r={(u8)(0x40|a>>8),(u8)a};for(int y=0;y<8;y++)for(int p=0;p<4;p++){int m=0;for(int x=0;x<8;x++)if(t[y*8+x]>>p&1)m|=0x80>>x;r.push_back(m);}}
 totT++;emit(r);}
void cellops(const vector<Cell>&o,const vector<Cell>&n){ // chunks of runs: [n|rep80][lo][hi]data ... 0 = end chunk ; first byte of section = chunk count
 vector<vector<u8>>ch(1);int cy=0;long tc=0;
 auto ent=[&](int i){return SL[n[i].s]|n[i].f<<9;};
 for(int row=0;row<22;row++){int i=row*32,e=i+32;while(i<e){if(o[i]==n[i]){i++;continue;}int j=i,last=i;while(j<e&&j-last<=5){if(!(o[j]==n[j]))last=j;j++;}int len=last-i+1;
   int k=i;while(k<i+len){int a=ent(k),r=1;while(k+r<i+len&&ent(k+r)==a)r++;int addr=0x7800+(64+k)*2;vector<u8>q;int c;
     if(r>=5){q={(u8)(0x80|r),(u8)addr,(u8)(addr>>8),(u8)a,(u8)(a>>8)};c=150+r*41;k+=r;}
     else{int m=k;while(m<i+len){int b=ent(m),z=1;while(m+z<i+len&&ent(m+z)==b)z++;if(z>=5)break;m+=z;}int L=m-k;q={(u8)L,(u8)addr,(u8)(addr>>8)};for(int x=k;x<m;x++){q.push_back(ent(x));q.push_back(ent(x)>>8);}c=150+L*32;totC+=L;k=m;}
     if(cy+c>maxchunk){ch.push_back({});tc+=cy;cy=0;}cy+=c;auto&d=ch.back();d.insert(d.end(),q.begin(),q.end());}
   i+=len;}}
 if(steps%1000>=0&&o[0].s>=0){worstcy=max(worstcy,tc+cy);hist[min(9,(int)ch.size())]++;}vector<u8>r{(u8)ch.size()};for(auto&c:ch){r.insert(r.end(),c.begin(),c.end());r.push_back(0);}emit(r);}
// encode one step. goal!=null -> must land exactly on that state. keep!=null -> stay out of its slots.
int lastdbg;
void step(St&s,const u8*img,const u8*side,const St*goal,const St*keep,int phase){
 vector<Tl>want(NC);vector<int>wf(NC);for(int i=0;i<NC;i++){Tl t;for(int y=0;y<8;y++)memcpy(&t[y*8],img+(i/32*8+y)*256+i%32*8,8);want[i]=canon(t,wf[i]);}
 vector<char>used(NS,0);for(auto&c:s.c)if(c.s>=0)used[c.s]=1;
 emit(vector<u8>(side,side+12));vector<Cell>nc(NC);vector<Tl>nt=s.t;vector<char>nk=s.known;
 vector<char>gu(NS,0);const St*G=goal?goal:keep;if(G)for(auto&c:G->c)gu[c.s]=1;
 if(goal){for(int i=0;i<NS;i++)if(gu[i]&&!(s.known[i]&&s.t[i]==goal->t[i])){if(used[i]){fprintf(stderr,"converge conflict slot %d\n",i);exit(1);}tileop(i,goal->t[i]);nt[i]=goal->t[i];nk[i]=1;}
  nc=goal->c;}
 else{auto ok=[&](int i){return s.known[i]&&!(keep&&phase>=1&&gu[i]&&!(s.t[i]==keep->t[i]));};
  map<Tl,int>have;for(int i=0;i<NS;i++)if(ok(i))have[s.t[i]]=i;
  map<Tl,vector<int>>need;vector<int>asg(NC,-1);vector<int>af(NC,0);
  for(int i=0;i<NC;i++){auto it=have.find(want[i]);if(it!=have.end()){asg[i]=it->second;af[i]=wf[i];continue;}
   if(s.c[i].s>=0&&ok(s.c[i].s)){Tl cur=fl(s.t[s.c[i].s],s.c[i].f);Tl w=fl(want[i],wf[i]);if(dist(cur,w,thr)<thr){asg[i]=s.c[i].s;af[i]=s.c[i].f;continue;}}need[want[i]].push_back(i);}
  // candidates for substitution: tiles already in VRAM, and other new tiles
  vector<Tl>N;vector<vector<int>>cu;for(auto&p:need){N.push_back(p.first);cu.push_back(p.second);}int n=N.size();
  vector<int>to(n,-1),tf(n,0),bd(n,1<<20);vector<char>alive(n,1);
  auto upd=[&](int a){bd[a]=1<<20;to[a]=-1;for(int f=0;f<4;f++){Tl q=fl(N[a],f);for(int i=0;i<NS;i++)if(ok(i)){int d=dist(q,s.t[i],bd[a]);if(d<bd[a]){bd[a]=d;to[a]=i;tf[a]=f;}}for(int b=0;b<n;b++)if(b!=a&&alive[b]){int d=dist(q,N[b],bd[a]);if(d<bd[a]){bd[a]=d;to[a]=1000+b;tf[a]=f;}}}};
  for(int a=0;a<n;a++)upd(a);
  auto freecnt=[&]{vector<char>k(used);for(int i=0;i<NC;i++)if(asg[i]>=0)k[asg[i]]=1;for(int a=0;a<n;a++)if(!alive[a]&&to[a]<1000)k[to[a]]=1;int c=0;for(int i=0;i<NS;i++)if(!k[i]&&!(keep&&gu[i]))c++;return c;};
  int live=n;for(;;){int b=-1;long bc=1L<<40;for(int a=0;a<n;a++)if(alive[a]){long c=(long)bd[a]*(1+cu[a].size());if(c<bc){bc=c;b=a;}}if(b<0)break;int fr=freecnt();if(bd[b]>=thr&&live<=maxnew&&live<=fr)break;
   alive[b]=0;live--;if(to[b]>=1000)cu[to[b]-1000].insert(cu[to[b]-1000].end(),cu[b].begin(),cu[b].end()); // weight follows
   for(int a=0;a<n;a++)if(alive[a]&&to[a]==1000+b)upd(a);}
  // allocate
  vector<char>kp(used);for(int i=0;i<NC;i++)if(asg[i]>=0)kp[asg[i]]=1;for(int a=0;a<n;a++)if(!alive[a]&&to[a]<1000)kp[to[a]]=1;
  vector<int>sl(n,-1);static int rot=0;int cnt=0;for(int a=0;a<n;a++)if(alive[a]){int k=0;while(k<NS){rot=(rot+1)%NS;if(!kp[rot]&&!(keep&&gu[rot]))break;k++;}if(k>=NS){fprintf(stderr,"no slot\n");exit(1);}kp[rot]=1;sl[a]=rot;tileop(rot,N[a]);nt[rot]=N[a];nk[rot]=1;cnt++;}
  mxT=max(mxT,cnt);lastdbg=cnt;
  for(int a=0;a<n;a++){int b=a,f=0;while(!alive[b]&&to[b]>=1000){f^=tf[b];b=to[b]-1000;}int slot;if(alive[b])slot=sl[b];else{slot=to[b];f^=tf[b];}
    for(int i:need[N[a]]){asg[i]=slot;af[i]=wf[i]^f;}}
  for(int i=0;i<NC;i++)nc[i]={(short)asg[i],(u8)af[i]};}
 emit({0});cellops(s.c,nc);
 s.t=nt;s.known=nk;s.c=nc;steps++;
 for(int i=0;i<NC;i++){Tl a=fl(s.t[s.c[i].s],s.c[i].f),w=fl(want[i],wf[i]);for(int j=0;j<64;j++)errs+=a[j]!=w[j];}
}
int main(int c,char**v){maxnew=atoi(v[1]);thr=atoi(v[2]);maxchunk=12500;bank0=atoi(v[3]);
 for(int i=128;i<400;i++)SL.push_back(i);for(int i=496;i<504;i++)SL.push_back(i);NS=SL.size();
 FILE*f=fopen("gen/frames.bin","rb"),*g=fopen("gen/side.bin","rb"),*sg=fopen("gen/segs.txt","r"),*dv=fopen("gen/dec.bin","wb");FILE*h=fopen("gen/segtab.h","w");
 fprintf(h,"/* bank, address, steps for each reel segment: [stage][snapshot,4 flight,boss-in,boss-loop] */\nconst seg_t segtab[3][7]={\n");
 for(int s=0;s<3;s++){u8 pal[16];FILE*p=fopen(("gen/pal"+to_string(s)+".bin").c_str(),"rb");fread(pal,1,16,p);fclose(p);
  for(int a=0;a<16;a++)for(int b=0;b<16;b++){int d=0;for(int k=0;k<6;k+=2){int q=(pal[a]>>k&3)-(pal[b]>>k&3);d+=q*q*(k==2?3:k==0?2:1);}pd[a][b]=a==b?0:d+1;}
  St J,B,cur;fprintf(h," {");
  for(int k=-1;k<6;k++){int a,b,n;fscanf(sg,"%d %d %d",&a,&b,&n);vector<u8>im((size_t)n*45056),sd(n*12);fread(im.data(),1,im.size(),f);fread(sd.data(),1,sd.size(),g);
   size_t z0=out.size();if(k<0){cur.t.assign(NS,Tl{});cur.known.assign(NS,0);cur.c.assign(NC,{-1,0});}else if(k<5)cur=J;else cur=B;
   // unreferenced slots hold unknown data at a junction
   {vector<char>u(NS,0);for(auto&q:cur.c)if(q.s>=0)u[q.s]=1;for(int i=0;i<NS;i++)if(!u[i])cur.known[i]=0;}
    size_t start=out.size();if(BK-start%BK<16){while(out.size()%BK)out.push_back(0xff);start=out.size();}
   fprintf(h,"{%d,0x%04x,%d},",(int)(bank0+start/BK),(int)(0x8000+start%BK),n);
   const St*goal=k<0||k==4?0:k<4?&J:&B;double e0=errs;long t0=totT;int m0=mxT;mxT=0;int sv=maxnew;
   for(int i=0;i<n;i++){int left=n-1-i;const St*G=goal&&left==0?goal:0,*K=goal&&left>0&&left<=8?goal:0;if(k<0)maxnew=150;step(cur,&im[(size_t)i*45056],&sd[i*12],G,K,K&&left<=1?1:0);maxnew=sv;
    if(k==0||k==5||k==2){u8 o[45056];for(int q=0;q<NC;q++){Tl t=fl(cur.t[cur.c[q].s],cur.c[q].f);for(int y=0;y<8;y++)memcpy(o+(q/32*8+y)*256+q%32*8,&t[y*8],8);}fwrite(o,1,45056,dv);}}
   if(k<0)J=cur;if(k==4)B=cur;
   printf("stage %d seg %2d: %6zu bytes, tiles/step %.1f max %d, err %.2f%%\n",s,k,out.size()-z0,(double)(totT-t0)/n,mxT,100*(errs-e0)/n/45056);mxT=max(m0,mxT);}
  fprintf(h,"},\n");}
 fprintf(h,"};\n");while(out.size()%BK)out.push_back(0xff);FILE*o=fopen("gen/reel.bin","wb");fwrite(out.data(),1,out.size(),o);fclose(o);fclose(h);fclose(dv);
 for(int i=1;i<9;i++)printf("chunks %d: %d steps\n",i,hist[i]);printf("total %zu KB (%zu banks) %ld steps, 2-colour %.0f%%, err %.2f%%, worst cell cycles %ld\n",out.size()/1024,out.size()/BK,steps,100.*tot2/totT,100*errs/steps/45056,worstcy);}
