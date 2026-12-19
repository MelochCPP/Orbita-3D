#pragma once
#include "game.h"
#include "glyphs.h"
#ifdef __wasm__
extern "C" float sinf(float),cosf(float);
#else
#include <cmath>
#endif
namespace orbit {
constexpr float PI=3.14159265f,TAU=2*PI;
inline float rt(float x){return __builtin_sqrtf(x);}
inline float mx(float a,float b){return a>b?a:b;}
inline float mn(float a,float b){return a<b?a:b;}
inline float sat(float a){return mx(0,mn(1,a));}
inline float absf(float f){return f<0?-f:f;}
inline float mix(float a,float b,float t){return a+(b-a)*t;}
inline float noise(U n){n=(n^(n>>16))*0x45d9f3bu;n=(n^(n>>16))*0x45d9f3bu;return ((n^(n>>16))&65535)/65535.f;}
struct V{
 float x,y,z;
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator*(float t)const{return {x*t,y*t,z*t};}
};
inline V vec(I p){return {(float)p.x,(float)p.y,(float)p.z};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
constexpr V center={1.5f,3.5f,1.5f};
struct Color{
 float r,g,b,a;
 constexpr Color(U rgb=0xffffff,float alpha=1):r(float(rgb>>16&255)),g(float(rgb>>8&255)),b(float(rgb&255)),a(alpha){}
 constexpr Color(float R,float G,float B,float A):r(R),g(G),b(B),a(A){}
 Color fade(float k)const{return {r,g,b,a*k};}
 Color lit(float s)const{return {r*s,g*s,b*s,a};}
 Color to(Color c,float t)const{return {mix(r,c.r,t),mix(g,c.g,t),mix(b,c.b,t),mix(a,c.a,t)};}
 Color white(float k)const{return to({0xffffff,a},k);}
 U rgba()const{return U(mn(255,mx(0,r)))|(U(mn(255,mx(0,g)))<<8)|(U(mn(255,mx(0,b)))<<16)|(U(255*sat(a))<<24);}
};
constexpr Color white(0xf4f8ff),ice(0x67fee1),muted(0xa6b8d7),dim(0x7087aa),ink(0x07192b);
constexpr Color palette[]={0x172b4b,0x04e8db,0xa56bff,0xff9838,0x3c88ff,0xffd64b,0xff508e,0x57e596};
struct Camera{
 V right,up,eye;
 float x,y,s;
 void set(float px,float py,float scale,float yaw,float tilt){
  x=px;y=py;s=scale;
  float ca=cosf(yaw),sa=sinf(yaw),ce=cosf(tilt),se=sinf(tilt);
  right={ca,0,-sa};up={-sa*se,ce,-ca*se};eye={sa*ce,se,ca*ce};
 }
 V projection(V a)const{return {x+s*dot(a,right),y-s*dot(a,up),.5f-dot(a,eye)/24};}
};
struct Pt{float x,y,z=.99f,dx=0,dy=0;};
struct Vertex{float x,y,z,vx,vy,u,v;U color;};
constexpr int capacity=155000;
struct Canvas{
 inline static Vertex mesh[capacity];
 int nv,ends[6];
 float w,h,iw,ih;
 Camera cam,prev;
 V lastMove;
 inline void start(float W,float Ht){w=W;h=Ht;iw=1/w;ih=1/h;nv=0;lastMove={};}
 inline Pt project(V v)const{
  V a=cam.projection(v),b=prev.projection(v+lastMove);
  return {a.x,a.y,a.z,b.x-a.x,b.y-a.y};
 }
 inline void put(Pt p,Color c,float u=4,float v=4){
  if(nv<capacity)mesh[nv++]={p.x*iw*2-1,1-p.y*ih*2,p.z,p.dx*iw,p.dy*ih,u/2048,v/1024,c.rgba()};
 }
 void tri(Pt a,Pt b,Pt c,Color col){put(a,col);put(b,col);put(c,col);}
 void quad(Pt a,Pt b,Pt c,Pt d,Color ca,Color cb,Color cc,Color cd){
  put(a,ca);put(b,cb);put(c,cc);put(a,ca);put(c,cc);put(d,cd);
 }
 void quad(Pt a,Pt b,Pt c,Pt d,Color col){quad(a,b,c,d,col,col,col,col);}
 void plane(V a,V b,V c,V d,Color col){quad(project(a),project(b),project(c),project(d),col);}
 void rect(float x,float y,float a,float b,Color c){
  quad({x,y},{x+a,y},{x+a,y+b},{x,y+b},c);
 }
 void sprite(float x,float y,float a,float b,float u,float v,float l,float k,Color c){
  put({x,y},c,u,v);put({x+a,y},c,u+l,v);put({x+a,y+b},c,u+l,v+k);
  put({x,y},c,u,v);put({x+a,y+b},c,u+l,v+k);put({x,y+b},c,u,v+k);
 }
 void glow(float x,float y,float rx,float ry,Color col){
  sprite(x-rx,y-ry,2*rx,2*ry,12.5f,.5f,255,255,col);
 }
 void round(float x,float y,float a,float b,float r,Color top,Color bottom){
  r=mn(r,mn(a,b)*.5f);
  Pt m{x+a*.5f,y+b*.5f},p{x,y+r};
  Color c=top.to(bottom,.5f),q=top.to(bottom,r/b);
  for(int j=0;j<4;j++){
   float cx=x+(j==0||j==3?r:a-r),cy=y+(j<2?r:b-r);
   for(int i=0;i<=7;i++){
    float ang=PI*(1+.5f*j+i/14.f);
    Pt pt{cx+cosf(ang)*r,cy+sinf(ang)*r};Color cc=top.to(bottom,(pt.y-y)/b);
    put(m,c);put(p,q);put(pt,cc);p=pt;q=cc;
   }
  }
  put(m,c);put(p,q);put({x,y+r},top.to(bottom,r/b));
 }
 void round(float x,float y,float a,float b,float r,Color c){round(x,y,a,b,r,c,c);}
 void line(Pt a,Pt b,float size,Color c,Color end){
  float dx=b.x-a.x,dy=b.y-a.y,l=rt(dx*dx+dy*dy);if(l<.0001f)return;
  float u=dy/l*size*.5f,v=-dx/l*size*.5f;
  Pt p=a,q=b;p.x+=u;p.y+=v;q.x+=u;q.y+=v;a.x-=u;a.y-=v;b.x-=u;b.y-=v;
  quad(p,q,b,a,c,end,end,c);
 }
 void line(Pt a,Pt b,float size,Color c){line(a,b,size,c,c);}
 void ln(float x,float y,float X,float Y,float t,Color c){line({x,y},{X,Y},t,c);}
 void seg(V a,V b,float size,Color c){line(project(a),project(b),size,c);}
 void arc(float x,float y,float rx,float ry,float from,float to,float size,Color c,int steps=28){
  Pt a{x+cosf(from)*rx,y+sinf(from)*ry};
  for(int i=1;i<=steps;i++){
   float k=mix(from,to,i/float(steps));
   Pt b{x+cosf(k)*rx,y+sinf(k)*ry};line(a,b,size,c);a=b;
  }
 }
 void dot2(float x,float y,float r,Color c,int steps=12){
  Pt a{x+r,y};
  for(int i=1;i<=steps;i++){float k=TAU*i/steps;Pt p{x+r*cosf(k),y+r*sinf(k)};tri({x,y},a,p,c);a=p;}
 }
 static int index(char16_t c){
  if(c>=32&&c<=126)return c-32;
  if(c>=1040&&c<=1103)return c-1040+95;
  for(int i=159;i<167;i++)if(glyphs[0][i].code==c)return i;
  return '?' -32;
 }
 float width(const char16_t*txt,float size,int f=0,float track=0){
  float x=0;
  for(;*txt;txt++)x+=glyphs[f][index(*txt)].advance*size/(64*GLYPH_SIZE[f])+track;
  return mx(0,x-track);
 }
 // align 0 left, 1 centre, 2 right. y is cap-height centre.
 void text(const char16_t*txt,float x,float y,float size,Color c,int f=0,int align=0,float track=0){
  if(align)x-=align*.5f*width(txt,size,f,track);
  float unit=size/GLYPH_SIZE[f];y+=size*.353f;
  for(;*txt;txt++){
   auto &g=glyphs[f][index(*txt)];
   if(*txt!=' ')sprite(x+unit*g.left,y+unit*g.top,g.w*unit,g.h*unit,g.x,g.y,g.w,g.h,c);
   x+=g.advance*unit/64+track;
  }
 }
 void num(int n,int pad,float x,float y,float s,Color c,int f=1,int a=0,float track=0){
  char16_t buf[16]={};int j=15;
  do{buf[--j]=(char16_t)('0'+n%10);n/=10;}while(n||15-j<pad);
  text(buf+j,x,y,s,c,f,a,track);
 }
 // A beveled block has 6 planar faces, 12 chamfers and 8 corner triangles.
 void box(V pos,V half,Color base,float bevel,bool bright=false,bool detail=true){
  V axes[3]={{1,0,0},{0,1,0},{0,0,1}};
  float sz[3]={half.x,half.y,half.z};
  auto shade=[&](V n){
   float side=n.x*.30f+n.z*.45f;
   float light=.76f+n.y*.33f+side*.21f;
   Color q=base.lit(light);
   if(n.y>.4f)q=q.white(.12f+n.y*.15f);
   if(n.x>.6f)q=q.to(Color(0x182467,base.a),.24f);
   if(n.z<-.6f)q=q.to(Color(0x121c57,base.a),.1f);
   if(!detail)q=base.lit(.8f+n.y*.35f+side*.13f);
   return q;
  };
  for(int i=0;i<3;i++){
   int j=(i+1)%3,k=(i+2)%3;
   float sign=dot(axes[i],cam.eye)>0?1.f:-1.f;
   V n=axes[i]*sign;
   V o=pos+n*sz[i],a=axes[j]*(sz[j]-bevel),b=axes[k]*(sz[k]-bevel);
   Color col=shade(n);
   auto tone=[&](V f){
    if(!detail)return col;
    float light=f.y*.24f-f.x*.067f-f.z*.056f;
    if(i==1)light=-f.z*.17f-f.x*.055f;
    return col.lit(1+light).white(mx(0.f,light)*.75f+(bright?.035f:0.f));
   };
   quad(project(o-a-b),project(o+a-b),project(o+a+b),project(o-a+b),tone(a*-1-b),tone(a-b),tone(a+b),tone(b-a));
   if(detail&&bevel>.01f){
    // Inset light strip, dark bottom lip and a crisp reflected highlight.
    V u=i==0?b:a,t=i==0?a:b;
    V front=o+n*.001f;
    if(i==1){u=b;t=a*-1;}
    Color top=col.white(bright?.56f:.38f),bottom=col.lit(.72f);
    plane(front+t-u,front+t+u,front+t*.935f+u,front+t*.935f-u,top);
    plane(front-t-u,front-t+u,front-t*.94f+u,front-t*.94f-u,bottom);
    plane(front+t*.935f-u,front+t*.935f-u*.943f,front-t*.94f-u*.943f,front-t*.94f-u,col.white(.18f));
    plane(front+t*.935f+u,front+t*.935f+u*.955f,front-t*.94f+u*.955f,front-t*.94f+u,col.lit(.87f));
   }
   for(int d=-1;d<=1;d+=2)for(int e=-1;e<=1;e+=2){
    V na=axes[j]*float(d),nb=axes[k]*float(e);
    V norm=(na+nb)*.707107f;
    if(dot(norm,cam.eye)<=0)continue;
    V r=pos+na*(sz[j]-bevel)+nb*(sz[k]-bevel);
    V aa=r+na*bevel,bb=r+nb*bevel,ax=axes[i]*(sz[i]-bevel);
    Color edge=shade(norm).white(detail?(norm.y>.2f?.40f:norm.y<-.2f?.03f:.23f):.12f);
    if(norm.y<0)edge=edge.lit(.78f);
    quad(project(aa-ax),project(aa+ax),project(bb+ax),project(bb-ax),edge.lit(.98f),edge,edge,edge.lit(.98f));
   }
  }
  for(int i=0;i<8;i++){
   V n{(i&1)?1.f:-1.f,(i&2)?1.f:-1.f,(i&4)?1.f:-1.f};
   if(dot(n,cam.eye)<=0)continue;
   V o=pos+V{n.x*(half.x-bevel),n.y*(half.y-bevel),n.z*(half.z-bevel)};
   tri(project(o+V{n.x*bevel,0,0}),project(o+V{0,n.y*bevel,0}),project(o+V{0,0,n.z*bevel}),shade(n*.57735f).white(detail&&n.y>0?.53f:.12f));
  }
 }
 void cube(V p,int id,bool active=false){
  box(p,{.489f,.489f,.489f},palette[id],.067f,active,true);
 }
};
} // namespace orbit
