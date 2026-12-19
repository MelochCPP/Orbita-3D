#include "projection.h"
#include <cassert>
#include <cstdio>
using namespace orbit;
static App a;
static sl::float4 transform(sl::float4 v,const sl::float4x4&m){
 auto f=[&](float sl::float4::*p){return m[0].*p*v.x+m[1].*p*v.y+m[2].*p*v.z+m[3].*p*v.w;};
 return {f(&sl::float4::x),f(&sl::float4::y),f(&sl::float4::z),f(&sl::float4::w)};
}
static sl::float4 clip(Camera c,V pos){
 V q=c.projection(pos);return {2*q.x/a.w-1,1-2*q.y/a.h,q.z,1};
}
static void eq(sl::float4 x,sl::float4 y){
 assert(absf(x.x-y.x)<.00015f&&absf(x.y-y.y)<.00015f&&absf(x.z-y.z)<.00015f&&absf(x.w-y.w)<.00015f);
}
int main(){
 a.g.reset();a.g.phase=Run;
 int vertices=0;
 for(int n=0;n<260;n++){
  float ratio=(n<80?1.77f:n<180?.52f:1.16f);
  if(n%38==0)a.input(CamL);
  if(n%28==0)a.input(ZoomKey);
  if(n%52==0)a.input(RotY);
  if(n==80||n==180)a.newCamera=true;
  a.render(.017f,ratio,n<180);
  vertices=high(vertices,a.nv);
  assert(a.nv<capacity&&a.nv%3==0);
  for(int j=0;j<a.nv;j++){
   Vertex v=a.mesh[j];assert(v.z>=0&&v.z<=1&&std::isfinite(v.x+v.y+v.vx+v.vy)&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);
  }
  auto k=Reprojection::constants(a,.2f,-.3f,a.cut);
  Camera c=a.saved,b=a.oldCam;
  for(int i=0;i<100;i++){
   V p{noise(3*i)*4-2,noise(3*i+1)*8-4,noise(3*i+2)*4-2};
   sl::float4 v{dot(c.right,p),dot(c.up,p),13-dot(c.eye,p),1};
   auto now=clip(c,p),before=clip(b,p);
   eq(transform(v,k.cameraViewToClip),now);
   eq(transform(now,k.clipToCameraView),v);
   if(!a.cut){
    eq(transform(now,k.clipToPrevClip),before);eq(transform(before,k.prevClipToClip),now);
    auto s=a.project(p);
    assert(absf(now.x+2*s.dx/a.w-before.x)<.00015f&&absf(now.y-2*s.dy/a.h-before.y)<.00015f);
   }
  }
 }
 a.g.reset();a.g.phase=Run;
 for(auto&layer:a.g.board)for(auto&row:layer)for(auto&x:row)x=1;
 for(int i=0;i<H;i++)a.g.board[i][2][2]=0;
 a.g.modal=Options;a.g.support=1;a.g.dlss=4;a.g.renderW=1920;a.g.outW=3840;a.g.renderH=1080;a.g.outH=2160;
 a.g.explode(255,500);a.render(.016f,1.77f,false);
 assert(a.nv<capacity);
 printf("Pass: 260 frames, 26,000 points, projection, motion vectors, resize, camera yaw and tilt. Peak %d vertices. Stress %d/%d.\n",vertices,a.nv,capacity);
}
