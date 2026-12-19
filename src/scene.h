#pragma once
#include "draw.h"
namespace orbit {
struct Hit{float x,y,w,h;int code;bool has(float a,float b)const{return a>=x&&a<=x+w&&b>=y&&b<=y+h;}};
struct World:Canvas{
 Game g{};
 float time=0,mouseX=-1,mouseY=-1,yaw=.57f,pitch=.50f,slide=0,baseY=0;
 int holds[30]{},nh=0;
 Hit hits[70]; int nHits=0;
 unsigned generation=0,revision=0;
 bool portrait=false,touch=false,cut=true,newCamera=true;
 V active[5],old[5];
 Camera saved,oldCam;
 float cx,cy,scale;
 void layout(float ratio,bool tactile){
  portrait=ratio<1.10f;touch=tactile||portrait;
  if(portrait){
   float W=mx(400,704*ratio);start(W,W/ratio);
   cx=.363f*w;cy=(h-337)*.5f+140;
   scale=mn((h-354)/10.28f,(w*.66f)/6.03f);
  }else{
   float th=mx(900,1060/ratio);start(th*ratio,th);baseY=(h-900)*.5f;
   cx=w/2;cy=baseY+387;scale=58.6f;
  }
  nHits=0;
 }
 void update(float dt){
  float step=mn(dt,.18f);
  if(g.phase!=Pause&&g.modal==Closed)time+=step;
  while(step>.00001f){float tick=mn(.025f,step);g.tick(tick);step-=tick;}
  bool change=revision!=g.revision;
  cut=newCamera||change;
  float goal=.57f+g.quarter*PI/2;
  float t=1/(1+mx(0,dt)*16);
  if(newCamera||(g.phase==Ready&&change)){yaw=goal;pitch=g.zoom?1.19f:.50f;}
  yaw=mix(goal,yaw,t);pitch=mix(g.zoom?1.19f:.50f,pitch,t);
  if(absf(yaw-goal)<.0008f)yaw=goal;
  float bump=mx(0,g.impact)*sinf(g.impact*34)*scale*.2f;
  cam.set(cx,cy+bump,scale,yaw,pitch);
  prev=newCamera?cam:saved;
  oldCam=prev;saved=cam;
  for(int i=0;i<g.cur.count;i++){
   V target=vec(g.cur.cells[i]+g.p)-center;
   bool fresh=generation!=g.generation||newCamera||change;
   if(g.phase==Ready)target.y-=.53f-(g.fx?.085f*sinf(time*1.72f):0);
   old[i]=fresh?target:active[i];
   float a=mn(1,dt*19);a=1-(1-a)*(1-a);
   active[i]=g.phase==Ready?target:old[i]+(target-old[i])*a;
  }
  if(generation!=g.generation)cut=true;
  generation=g.generation;revision=g.revision;newCamera=false;
 }
 void cosmos(){
  quad({0,0},{w,0},{w,h},{0,h},0x060b1e,0x0c132e,0x0b1027,0x060919);
  glow(w*.54f,h*.43f,w*.69f,h*.86f,Color(0x1e4880,.54f));
  glow(w*.15f,h*.67f,w*.5f,h*.83f,Color(0x322383,.34f));
  glow(w*.9f,h*.16f,w*.48f,h*.7f,Color(0x0d536a,.34f));
  glow(cx+scale,cy+scale*1.6f,scale*7,scale*7,Color(0x155aa6,.37f));
  glow(cx-scale,cy-scale*1.9f,scale*5,scale*6,Color(0x166680,.40f));
  // Sweeping orbital arcs and distant particles.
  for(int j=0;j<3;j++){
   float rad=mx(w,850.f)*(.82f+j*.013f);
   float ox=w*.61f,oy=h+rad*.81f;
   arc(ox,oy,rad*1.35f,rad,PI,TAU,.82f,Color(0x77aaf6,j==1?.02f:.094f),160);
  }
  for(int j=0;j<2;j++){
   float a=w*.42f+j*14,b=w*.84f+j*15;
   arc(w*-.136f,-w*.31f,a,b,.1f,PI*.78f,.76f,Color(0x799ae7,j?.052f:.119f),122);
  }
  int n=low(1600,int(w*h*.00086f));
  for(int i=0;i<n;i++){
   float x=noise(i*4+61)*w,y=noise(i*4+62)*h,k=noise(i*4+63);
   float a=(.14f+noise(i*4+64)*.60f)*(g.fx?.83f+.17f*cosf(.8f*time+i):1);
   Color c=Color(i%4==0?0x79dfff:i%9==0?0xbaafff:0xc2d6ff,a);
   float r=.36f+k*k*.71f;
   if(k>.976f){
    glow(x,y,10,10,c.fade(.35f));glow(x,y,1.3f,7,c);glow(x,y,7,1.3f,c);
    r=1.4f;
   }
   rect(x-r*.5f,y-r*.5f,r*1.28f,r*1.28f,c);
  }
  glow(cx,cy+scale*4.06f,scale*5.7f,scale*1.43f,Color(0x1675dc,.43f));
  for(int j=0;j<2;j++){
   float rx=(3.56f+j*.36f)*scale;
   arc(cx,cy+scale*3.93f,rx,rx*.236f,0,TAU,1,Color(0x55caff,j?.078f:.17f),100);
  }
 }
 void star(Pt p,float k,Color c){
  glow(p.x,p.y,8*k,8*k,c.fade(.37f));
  glow(p.x,p.y,1.8f*k,8*k,c);glow(p.x,p.y,8*k,1.8f*k,c);
 }
 void walls(){
  const float d=2.015f;
  float sx=cam.eye.x>0?1.f:-1.f,sz=cam.eye.z>0?1.f:-1.f;
  for(int axis=0;axis<2;axis++){
   auto p=[&](float a,float y)->V{return axis?V{a,y,-d*sz}:V{-d*sx,y,a};};
   quad(project(p(-d,4)),project(p(d,4)),project(p(d,-4)),project(p(-d,-4)),Color(0x29659b,.13f),Color(0x29659b,.13f),Color(0x0a244d,.49f),Color(0x0a244d,.49f));
   for(int a=-1;a<=1;a++)seg(p(a,4),p(a,-4),mx(.82f,scale*.014f),Color(0x82c5fc,.21f));
   for(int a=-3;a<=3;a++)seg(p(-d,a),p(d,a),mx(.82f,scale*.014f),Color(0x82c5fc,.205f));
   for(int a=-1;a<=1;a++)for(int j=-3;j<=3;j++){
    Pt q=project(p(a,j));dot2(q.x,q.y,.0175f*scale,Color(0xb8deff,.4f),6);
   }
  }
  for(int i=0;i<4;i++){
   float x=i&1?d:-d,z=i&2?d:-d;
   bool nearestCorner=x*sx>0&&z*sz>0;
   if(!nearestCorner){
    seg({x,-4,z},{x,4,z},mx(scale*.023f,1),Color(0x72b5ff,.57f));
    seg({x,-4,z},{x,4,z},scale*.094f,Color(0x258afa,.1f));
   }
   if((x*sx>0)!=(z*sz>0)){
    float dx=x*sx>0?.14f*sx:-.14f*sx;
    for(int k=-3;k<=3;k++){
     seg({x,k*1.f,z},{x+dx,k*1.f,z},1.42f,Color(0x95ddff,.72f));
    }
   }
   V l={x,4,z},r;
   // Connect each corner exactly once along each axis.
   r=((i==0)||(i==3))?V{-x,4,z}:V{x,4,-z};
   seg(l,r,mx(1,scale*.024f),Color(0x81d8ff,.8f));seg(l,r,scale*.09f,Color(0x1fbefe,.08f));
   seg(l,l+(r-l)*.11f,scale*.047f,Color(0xb6efff,.87f));
   seg(r,r+(l-r)*.11f,scale*.047f,Color(0xb6efff,.87f));
   seg(l,l+V{0,-.32f,0},scale*.048f,Color(0xb6efff,.83f));
   star(project(l),scale/63,Color(0x80e8ff,.88f));
  }
  if(g.phase!=Over){
   for(int i=0;i<g.cur.count;i++){
    auto p=project(active[i]);glow(p.x,p.y,scale*1.96f,scale*1.96f,palette[g.cur.id].fade(.16f));
   }
  }
 }
 void platform(){
  box({0,-4.29f,0},{2.18f,.155f,2.18f},0x101c3f,.079f,false,false);
  box({0,-4.154f,0},{2.165f,.04f,2.165f},0x18aeee,.028f,false,false);
  box({0,-4.088f,0},{2.209f,.086f,2.209f},0x234174,.064f,false,false);
  for(int i=0;i<4;i++){
   float x=(i&1?2.206f:-2.206f),z=(i&2?2.206f:-2.206f);
   auto p=V{x,-4.045f,z};V q=(i==0||i==3)?V{-x,p.y,z}:V{x,p.y,-z};
   seg(p,q,scale*.027f,Color(0x5ebdeb));
   seg(p,p+(q-p)*.173f,scale*.048f,ice);seg(q,q+(p-q)*.173f,scale*.048f,ice);
  }
  for(int i=0;i<N;i++)for(int j=0;j<N;j++){
   float x=i-1.998f,z=j-1.998f,k=.97f,y=-4.f;
   plane({x,y,z},{x+k,y,z},{x+k,y,z+k},{x,y,z+k},(i+j)%2?0x132d54:0x112748);
  }
  for(int i=-2;i<=2;i++){
   seg({-2,-3.998f,(float)i},{2,-3.998f,(float)i},scale*.021f,0x3e779e);
   seg({(float)i,-3.998f,-2},{(float)i,-3.998f,2},scale*.021f,0x3e779e);
  }
 }
 void tower(){
  for(int y=0;y<H;y++)for(int z=0;z<N;z++)for(int x=0;x<N;x++){
   if(g.board[y][z][x])cube(vec({x,y,z})-center,g.board[y][z][x]);
  }
  if(g.phase==Over)return;
  for(int i=0;i<g.cur.count;i++){
   lastMove=old[i]-active[i];cube(active[i],g.cur.id,true);
  }
  lastMove={};
 }
 void overlays(){
  if(g.ghost&&g.phase!=Over){
   float ground=g.ground();Color c=palette[g.cur.id].white(.36f);
   float alpha=.65f+(g.fx?.13f*sinf(time*3):0);
   if(ground<g.p.y){
    for(int j=0;j<g.cur.count;j++){
     V p=vec(g.cur.cells[j]+g.p)-center;p.y+=ground-g.p.y;
     bool top=true;
     for(int k=0;k<g.cur.count;k++){
      I d=g.cur.cells[k]-g.cur.cells[j];
      if(!d.x&&!d.z&&d.y>0)top=false;
     }
     if(top){
      float drop=active[j].y-p.y-1;
      for(float y=.48f;y<drop-.32f;y+=.245f)seg(p+V{0,y,0},p+V{0,y+.115f,0},mx(1,scale*.018f),c.fade(.42f));
     }
     V axis[3]={{.467f,0,0},{0,.467f,0},{0,0,.467f}};
     for(int i=0;i<3;i++){
      V a=axis[i],b=axis[(i+1)%3],d=axis[(i+2)%3];
      V o=p+a*(dot(a,cam.eye)>0?1.f:-1.f);
      plane(o-b-d,o+b-d,o+b+d,o-b+d,c.fade(i==1?.193f:.104f));
      for(int m=-1;m<=1;m+=2)for(int n=-1;n<=1;n+=2){
       V r=p+b*float(m)+d*float(n);
       seg(r-a,r+a,mx(1,scale*.022f),c.fade(dot(r-p,cam.eye)>-.11f?alpha:.18f));
      }
     }
    }
   }
  }
  float x=cam.eye.x>0?2.015f:-2.015f,z=cam.eye.z>0?2.015f:-2.015f;
  line(project({x,4,z}),project({x,-4,z}),mx(.8f,scale*.018f),Color(0x91dcff,.26f),Color(0x8dd3ff,.14f));
  if(g.flash>0&&g.fx){
   float life=1-g.flash/.88f;
   for(int y=0;y<H;y++)if(g.burst&(1<<y)){
    V p={0,y-3.5f,0};Pt b=project(p);
    glow(b.x,b.y,scale*5,scale*.94f,ice.fade(g.flash*g.flash*.75f));
    for(int j=0;j<58;j++){
     float ang=j*2.39f,dist=2+life*(1.1f+noise(j+233)*2);
     Pt v=project(p+V{cosf(ang)*dist,(noise(683+j)*4.7f+1)*life-4*life*life,sinf(ang)*dist});
     Color col=palette[1+j%7].white(.47f).fade(g.flash);
     if(j%4==0)star(v,g.flash*1.5f,col);
     else dot2(v.x,v.y,g.flash*scale*.054f,col,5);
    }
   }
  }
 }
};
}
