#include "ui.h"
using namespace orbit;
App orb;
extern "C" {
void* memset(void *d,int c,__SIZE_TYPE__ n){auto p=(B*)d;while(n--)*p++=B(c);return d;}
void* memcpy(void *d,const void*s,__SIZE_TYPE__ n){auto p=(B*)d;auto q=(const B*)s;while(n--)*p++=*q++;return d;}
void init(int best,int prefs,U seed){
 Game&g=orb.g;g.best=low(99999999,high(0,best));g.rng=seed|1;
 g.audio=prefs&1;g.ghost=prefs&2;g.fx=prefs&4;g.reset();
}
void frame(float dt,float aspect,int touch){
 orb.render(dt,aspect,touch);
}
int part(int i){return orb.ends[i];}
Vertex* verts(){return orb.mesh;}
int mouse(float x,float y){orb.mouseX=x*orb.w;orb.mouseY=y*orb.h;return orb.pick(orb.mouseX,orb.mouseY);}
void act(int a){if(a==-1)orb.g.slow=false;else if(a==-2)orb.g.pause();else orb.input(a);}
int get(int k){
 Game&g=orb.g;
 if(k==0){int t=g.signal;g.signal=0;return t;}
 if(k==1)return g.best;
 if(k==2)return g.audio+2*g.ghost+4*g.fx;
 if(k==3)return g.phase;
 if(k==4)return g.modal;
 if(k==5)return g.score;
 if(k==6)return g.lines;
 if(k==7)return g.full;
 if(k==8)return g.quarter;
 if(k==9)return g.cur.id;
 if(k==10)return g.count;
 if(k==11)return g.p.x;
 if(k==12)return g.p.z;
 return 0;
}
void fullscreen(int b){orb.g.full=b!=0;}
}
