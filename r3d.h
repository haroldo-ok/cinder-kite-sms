// tiny software polygon renderer -> palette-index image
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#include <functional>
#include <string>
using namespace std; typedef unsigned char u8;
struct V{float x,y,z;};
inline V operator+(V a,V b){return{a.x+b.x,a.y+b.y,a.z+b.z};} inline V operator-(V a,V b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V operator*(V a,float s){return{a.x*s,a.y*s,a.z*s};}
inline V cross(V a,V b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V norm(V a){float l=sqrtf(dot(a,a));return l>0?a*(1/l):a;}
struct M{float m[9];V t;}; // row-major
inline V operator*(const M&a,V v){return{a.m[0]*v.x+a.m[1]*v.y+a.m[2]*v.z+a.t.x,a.m[3]*v.x+a.m[4]*v.y+a.m[5]*v.z+a.t.y,a.m[6]*v.x+a.m[7]*v.y+a.m[8]*v.z+a.t.z};}
inline M operator*(const M&a,const M&b){M r;for(int i=0;i<3;i++)for(int j=0;j<3;j++)r.m[i*3+j]=a.m[i*3]*b.m[j]+a.m[i*3+1]*b.m[3+j]+a.m[i*3+2]*b.m[6+j];r.t=a*b.t;return r;}
inline M T(float x,float y,float z){return{{1,0,0,0,1,0,0,0,1},{x,y,z}};}
inline M S(float x,float y,float z){return{{x,0,0,0,y,0,0,0,z},{0,0,0}};}
inline M RX(float a){float c=cosf(a),s=sinf(a);return{{1,0,0,0,c,-s,0,s,c},{0,0,0}};}
inline M RY(float a){float c=cosf(a),s=sinf(a);return{{c,0,s,0,1,0,-s,0,c},{0,0,0}};}
inline M RZ(float a){float c=cosf(a),s=sinf(a);return{{c,-s,0,s,c,0,0,0,1},{0,0,0}};}
// materials: 3 shades dark..light; y up, z forward. Polygons are double-sided (normal turned to the eye).
struct Poly{vector<V>p;int mat;};
typedef vector<Poly> Mesh;
inline void add(Mesh&d,const Mesh&s,const M&m){for(auto&q:s){Poly r;r.mat=q.mat;for(auto&v:q.p)r.p.push_back(m*v);d.push_back(r);}}
// frustum of an n-gon along y: radius r0 at y0, r1 at y1
inline Mesh prism(int n,float r0,float y0,float r1,float y1,int side,int cap,float ph=0.5f){Mesh m;vector<V>a,b;
 for(int i=0;i<n;i++){float t=(i+ph)*2*M_PI/n;a.push_back({r0*cosf(t),y0,r0*sinf(t)});b.push_back({r1*cosf(t),y1,r1*sinf(t)});}
 for(int i=0;i<n;i++){int j=(i+1)%n;m.push_back({{a[i],a[j],b[j],b[i]},side});}
 if(r0>0)m.push_back({a,cap});if(r1>0)m.push_back({b,cap});return m;}
inline Mesh box(float x0,float x1,float y0,float y1,float z0,float z1,int mat,int top=-1){if(top<0)top=mat;Mesh m;
 V v[8];for(int i=0;i<8;i++)v[i]={i&1?x1:x0,i&2?y1:y0,i&4?z1:z0};
 int f[6][4]={{0,1,3,2},{4,5,7,6},{0,2,6,4},{1,3,7,5},{0,1,5,4},{2,3,7,6}};
 for(int k=0;k<6;k++)m.push_back({{v[f[k][0]],v[f[k][1]],v[f[k][2]],v[f[k][3]]},k==5?top:mat});return m;}
inline Mesh octa(float rx,float yb,float yt,float rz,int mat){Mesh m;V r[4]={{rx,0,0},{0,0,rz},{-rx,0,0},{0,0,-rz}};
 for(int i=0;i<4;i++){m.push_back({{r[i],r[(i+1)%4],{0,yt,0}},mat});m.push_back({{r[i],r[(i+1)%4],{0,yb,0}},mat});}return m;}
// annulus in the xy plane with depth, n segments, inner/outer radius
inline Mesh ring(int n,float ri,float ro,float d,int mat,int inner,float ph=0,int from=0,int to=99){Mesh m;to=min(to,n);
 for(int i=from;i<to;i++){float a=(i+ph)*2*M_PI/n,b=(i+1+ph)*2*M_PI/n;V ia{ri*cosf(a),ri*sinf(a),-d},ib{ri*cosf(b),ri*sinf(b),-d},oa{ro*cosf(a),ro*sinf(a),-d},ob{ro*cosf(b),ro*sinf(b),-d};V k{0,0,2*d};
  m.push_back({{ia,ib,ob,oa},mat});m.push_back({{ia+k,ib+k,ob+k,oa+k},mat});m.push_back({{ia,ib,ib+k,ia+k},inner});m.push_back({{oa,ob,ob+k,oa+k},mat});
  if(to-from<n){if(i==from)m.push_back({{ia,oa,oa+k,ia+k},inner});if(i==to-1)m.push_back({{ib,ob,ob+k,ib+k},inner});}}return m;}
struct Mat{int c[3];};
struct R{int w,h;float f,cx,cy;vector<u8>px;vector<float>zb;V light;vector<Mat>mats;float hazez=1e9;int haze=0;
 R(int W,int H,float F,float X,float Y):w(W),h(H),f(F),cx(X),cy(Y),px(W*H),zb(W*H,0.f){light=norm({-0.5,0.9,-0.6});}
 void clear(){fill(zb.begin(),zb.end(),0.f);}
 void poly(const vector<V>&in,int col,float bias=1){vector<V>p;int n=in.size();const float N=0.35f;
  for(int i=0;i<n;i++){V a=in[i],b=in[(i+1)%n];bool A=a.z>N,B=b.z>N;if(A)p.push_back(a);if(A!=B){float t=(N-a.z)/(b.z-a.z);p.push_back(a+(b-a)*t);}}
  n=p.size();if(n<3)return;vector<V>s(n);for(int i=0;i<n;i++){float iz=1/p[i].z;s[i]={cx+p[i].x*f*iz,cy-p[i].y*f*iz,iz*bias};}
  for(int i=1;i+1<n;i++)tri(s[0],s[i],s[i+1],col);}
 void tri(V a,V b,V c,int col){float A=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(fabsf(A)<1e-6)return;
  int y0=max(0,(int)ceilf(min({a.y,b.y,c.y})-.5f)),y1=min(h-1,(int)floorf(max({a.y,b.y,c.y})-.5f));
  float dzx=((b.z-a.z)*(c.y-a.y)-(c.z-a.z)*(b.y-a.y))/A,dzy=((c.z-a.z)*(b.x-a.x)-(b.z-a.z)*(c.x-a.x))/A;
  V e[3]={a,b,c};for(int y=y0;y<=y1;y++){float Y=y+.5f,l=1e9,r=-1e9;for(int i=0;i<3;i++){V p=e[i],q=e[(i+1)%3];if((p.y<=Y)!=(q.y<=Y)){float x=p.x+(q.x-p.x)*(Y-p.y)/(q.y-p.y);l=min(l,x);r=max(r,x);}}
   if(l>r)continue;l=max(l,-1.f);r=min(r,w+1.f);int x0=max(0,(int)ceilf(l-.5f)),x1=min(w-1,(int)ceilf(r-.5f)-1);float z=a.z+(x0+.5f-a.x)*dzx+(Y-a.y)*dzy;
   for(int x=x0;x<=x1;x++,z+=dzx){int o=y*w+x;if(z>zb[o]){zb[o]=z;px[o]=col;}}}}
 int shade(const Poly&q){V n=norm(cross(q.p[1]-q.p[0],q.p[2]-q.p[0]));V c{0,0,0};for(auto&v:q.p)c=c+v;c=c*(1.f/q.p.size());if(dot(n,c)>0)n=n*-1;
  float l=dot(n,light);int s=l<-0.05f?0:l<0.52f?1:2;if(c.z>hazez)return haze;return mats[q.mat].c[s];}
 void draw(const Mesh&m,const M&t){for(auto&q:m){Poly r;r.mat=q.mat;for(auto&v:q.p)r.p.push_back(t*v);bool vis=false;for(auto&v:r.p)if(v.z>.35f)vis=true;if(vis)poly(r.p,shade(r));}}
};
#define RGBS(r,g,b) ((r)|((g)<<2)|((b)<<4))
