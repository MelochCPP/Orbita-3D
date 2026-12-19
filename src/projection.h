#pragma once
#include "ui.h"
#include <cstdint>
#include <limits>
#include <sl_struct.h>
#include <sl_consts.h>
namespace orbit {
struct Reprojection{
 static sl::float3 v3(V v){return {v.x,v.y,v.z};}
 static sl::float4x4 projection(Camera c,float w,float h,bool inverse){
  // Row vectors. View space z starts at the eye 13 units from the origin.
  float a=2*c.s/w,b=2*c.s/h,x=2*c.x/w-1,y=1-2*c.y/h;
  sl::float4x4 m{};
  m[0]={inverse?1/a:a,0,0,0};m[1]={0,inverse?1/b:b,0,0};m[2]={0,0,inverse?24.f:1.f/24,0};
  m[3]=inverse?sl::float4(-x/a,-y/b,1,1):sl::float4(x,y,-1.f/24,1);return m;
 }
 static V world(Camera c,float w,float h,float x,float y,float z){
  return c.right*((w*(1+x)*.5f-c.x)/c.s)+c.up*((c.y-h*(1-y)*.5f)/c.s)+c.eye*(12-24*z);
 }
 static sl::float4x4 reproj(Camera from,Camera to,float w,float h){
  auto map=[&](float x,float y,float z)->V{
   V p=to.projection(world(from,w,h,x,y,z));return {p.x*2/w-1,1-p.y*2/h,p.z};
  };
  V o=map(0,0,0),x=map(1,0,0)-o,y=map(0,1,0)-o,z=map(0,0,1)-o;
  sl::float4x4 m;m[0]={x.x,x.y,x.z,0};m[1]={y.x,y.y,y.z,0};m[2]={z.x,z.y,z.z,0};m[3]={o.x,o.y,o.z,1};return m;
 }
 static sl::Constants constants(const App &a,float jx,float jy,bool reset){
  Camera c=a.saved,b=a.oldCam;sl::Constants k{};
  k.cameraViewToClip=projection(c,a.w,a.h,false);k.clipToCameraView=projection(c,a.w,a.h,true);
  k.clipToPrevClip=reproj(c,b,a.w,a.h);k.prevClipToClip=reproj(b,c,a.w,a.h);
  k.jitterOffset={jx,jy};k.mvecScale={1,1};k.cameraPinholeOffset={0,0};
  k.cameraPos=v3(c.eye*13);k.cameraUp=v3(c.up);k.cameraRight=v3(c.right);k.cameraFwd=v3(c.eye*-1);
  k.cameraNear=1;k.cameraFar=25;k.cameraAspectRatio=a.w/a.h;k.cameraFOV=2*atanf(a.h/(26*c.s));
  k.depthInverted=sl::eFalse;k.cameraMotionIncluded=sl::eTrue;k.motionVectors3D=sl::eFalse;
  k.orthographicProjection=sl::eTrue;k.motionVectorsDilated=sl::eFalse;k.motionVectorsJittered=sl::eFalse;
  k.reset=reset?sl::eTrue:sl::eFalse;
  return k;
 }
};
}
