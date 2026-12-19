#pragma once
#include "scene.h"
namespace orbit {
struct App:World{
 float nx,ny,ns;
 int pick(float x,float y)const{
  for(int j=nHits-1;j>=0;j--)if(hits[j].has(x,y))return hits[j].code;
  return 0;
 }
 bool hit(int a,float x,float y,float sw,float sh){
  Hit h1={x,y,sw,sh,a};
  if(nHits<70)hits[nHits++]=h1;
  return h1.has(mouseX,mouseY)&&mouseX>=0;
 }
 void panel(float x,float y,float sw,float sh,float r=23){
  round(x,y+5,sw,sh,r,Color(0x030618,.23f));
  round(x,y,sw,sh,r,Color(0x456089,.77f),Color(0x293d66,.8f));
  round(x+1.25f,y+1.25f,sw-2.5f,sh-2.5f,r-1,Color(0x142444,.976f),Color(0x0b1630,.989f));
 }
 void mark(float x,float y,float s){
  for(int i=0;i<3;i++){
   float yy=y+(1-i)*s*.23f;
   Color c=i==0?Color(0x4777ff):i==1?Color(0x27c6ff):ice;
   Pt l{x-s*.52f,yy},r{x+s*.52f,yy},b{x,yy+s*.246f},t{x,yy-s*.246f};
   quad(l,{l.x,l.y+s*.09f},{b.x,b.y+s*.09f},b,c.lit(.83f));
   quad(r,{r.x,r.y+s*.09f},{b.x,b.y+s*.09f},b,c.lit(.68f));
   if(i==2){
    quad(l,t,r,b,c.white(.17f),c.white(.46f),c,c);
    quad({x-s*.235f,yy},{x,yy-s*.108f},{x+s*.235f,yy},{x,yy+s*.108f},0x164460);
   }else{
    quad(l,{l.x+s*.128f,yy-s*.063f},{x,yy+s*.125f},b,c);
    quad(r,{r.x-s*.128f,yy-s*.063f},{x,yy+s*.125f},b,c);
   }
  }
 }
 void bolt(float x,float y,float s,Color c){
  quad({x+s*.24f,y-s*.61f},{x+s*.026f,y-.08f*s},{x+.425f*s,y-.08f*s},{x-.45f*s,y+.076f*s},c);
  quad({x+s*.425f,y-.08f*s},{x-.26f*s,y+.61f*s},{x-.053f*s,y+.075f*s},{x-.45f*s,y+.076f*s},c);
 }
 void trophy(float x,float y,float r,Color c){
  float t=r*.19f;
  ln(x-r*.61f,y-r*.79f,x+r*.61f,y-r*.79f,t,c);
  arc(x,y-.23f*r,.55f*r,.53f*r,0,PI,t,c,18);
  for(int d=-1;d<=1;d+=2){
   float k=d*r;
   ln(x+k*.55f,y-.86f*r,x+.55f*k,y-.2f*r,t,c);
   ln(x+k*.58f,y-.57f*r,x+.94f*k,y-.57f*r,t,c);
   arc(x+k*.57f,y-r*.55f,r*.39f,r*.54f,d==1?0:PI/2,d==1?PI/2:PI,t,c,10);
  }
  ln(x,y+.28f*r,x,y+.77f*r,t,c);ln(x-.5f*r,y+.8f*r,x+.5f*r,y+.8f*r,t,c);
 }
 void arrow(float x,float y,float u,float v,float size,Color c){
  float dx=u*size,dy=v*size;
  ln(x-dx*.92f,y-dy*.92f,x+dx*.79f,y+dy*.79f,size*.21f,c);
  for(int j=-1;j<=1;j+=2)ln(x+dx*.93f,y+dy*.93f,x+dx*.14f+dy*.8f*j,y+dy*.14f-dx*.8f*j,size*.21f,c);
 }
 void icon(int a,float x,float y,float r,Color c){
  float t=r*.18f;
  if(a==How)text(u"?",x,y,.081f+r*1.72f,c,3,1);
  if(a==Back){
   ln(x-r*.63f,y-r*.63f,x+r*.63f,y+r*.63f,t,c);
   ln(x-r*.63f,y+r*.63f,x+r*.63f,y-r*.63f,t,c);
  }
  if(a==SoundKey){
   rect(x-r*.93f,y-r*.32f,r*.45f,r*.64f,c);
   quad({x-r*.55f,y-.27f*r},{x+.01f*r,y-.79f*r},{x+.01f*r,y+.79f*r},{x-r*.55f,y+.27f*r},c);
   if(g.audio){
    arc(x-r*.24f,y,r*.79f,r*.72f,-.7f,.7f,t,c,12);
    arc(x-r*.21f,y,r*1.19f,r*1.12f,-.78f,.78f,t,c,15);
   }else{
    ln(x+r*.34f,y-.32f*r,x+.96f*r,y+.32f*r,t,c);
    ln(x+r*.34f,y+.32f*r,x+.96f*r,y-.32f*r,t,c);
   }
  }
  if(a==Config){
   for(int i=0;i<8;i++){
    float u=cosf(i*PI*.25f)*r,v=sinf(i*PI*.25f)*r;
    ln(x+u*.71f,y+v*.71f,x+u,y+v,r*.34f,c);
   }
   arc(x,y,r*.711f,r*.711f,0,TAU,r*.24f,c);arc(x,y,r*.30f,r*.30f,0,TAU,r*.16f,c);
  }
  if(a==PauseKey){
   if(g.phase!=Run&&g.phase!=Ready)
    tri({x-r*.53f,y-r*.8f},{x+r*.82f,y},{x-r*.53f,y+r*.8f},c);
   else for(int i=0;i<2;i++)round(x+(i?.166f:-.55f)*r,y-r*.74f,r*.38f,r*1.48f,1.7f,c);
  }
  if(a==CamL||a==CamR){
   float dir=a==CamL?-1.f:1.f;
   float k=dir*r;
   Pt last{x+.08f*k,y-r*.61f};
   for(int i=1;i<=35;i++){
    float theta=-PI*.5f-i*TAU*.837f/35;
    Pt cur{x+k*cosf(theta),y-.61f*r*(-sinf(theta))};
    line(last,cur,t,c);last=cur;
   }
   tri({x+k*.47f,y-r*.61f},{x-k*.17f,y-r*1.08f},{x-k*.17f,y-r*.14f},c);
  }
  if(a==Drop||a==Slow){
   for(int j=0;j<(a==Drop?2:1);j++){
    float off=y-r*.6f+j*r*.65f;
    ln(x-r*.69f,off,x,off+r*.55f,t*1.3f,c);
    ln(x+r*.69f,off,x,off+r*.55f,t*1.3f,c);
   }
  }
  if(a==Up||a==Down||a==Left||a==Right)arrow(x,y,a==Left?-1:a==Right?1:0,a==Up?-1:a==Down?1:0,r,c);
 }
 void tiny(int a,float x,float y,float s){
  bool on=hit(a,x-s*.5f,y-s*.5f,s,s);
  float l=x-s*.5f,t=y-s*.5f;
  round(l,t,s,s,s*.34f,on?Color(0x6bb4da):Color(0x364871,.8f));
  round(l+1,t+1,s-2,s-2,s*.32f,on?Color(0x1d3c59):Color(0x111f3a));
  icon(a,x,y,s*.258f,on?ice:white);
 }
 void head(){
  float x=portrait?20.f:mx(46,(w-1610)*.5f),y=portrait?35:53;
  float r=portrait?30:42,side=portrait?35:46;
  mark(x+r*.52f,y,r);
  text(u"ОРБИТА",x+r*1.42f,y,portrait?17.1f:26,white,1,0,portrait?0:.46f);
  if(!portrait){
   float k=x+r*1.42f+width(u"ОРБИТА",26,1,.46f)+12;
   round(k,y-11,39,22,6,Color(0x1b4255));
   text(u"3D",k+20,y+.1f,14,ice,2,1,.75f);
  }
  int btn[4]={PauseKey,Config,How,SoundKey};
  for(int i=0;i<4;i++)tiny(btn[i],w-x-side*.5f-i*(side+(portrait?7:13)),y,side);
 }
 void label(const char16_t* str,float x,float y,float s=14.5f,int align=0,Color col=muted){
  text(str,x,y,s,col,3,align,1.74f);
 }
 void key(const char16_t*str,float x,float y,float sw=31,float sh=30,bool hot=false){
  round(x-sw/2,y-sh/2,sw,sh+1,7,hot?Color(0x52cec0):Color(0x425878));
  round(x-sw/2+1,y-sh/2+1,sw-2,sh-2,6,hot?Color(0x204959):Color(0x182844));
  text(str,x,y,sh*.505f,hot?ice:white,2,1);
 }
 void pulse(float x,float y,float sw,float sh,bool compact=false){
  bool ready=g.charge==8,on=hit(Pulse,x,y,sw,sh);
  Color active=ready?ice:Color(0xb194ff);
  if(ready)glow(x+sw*.5f,y+sh*.5f,sw*1.1f,sh*1.3f,ice.fade(.18f));
  panel(x,y,sw,sh,compact?14:22);
  if(on||ready)round(x+1,y+1,sw-2,sh-2,compact?14:22,active.fade(on?.12f:.08f));
  if(compact){
   bolt(x+sw*.5f,y+sh*.36f,19,active);
   text(u"Импульс",x+sw*.5f,y+sh*.69f,12,white,3,1);
  }else{
   bolt(x+34,y+33,21,active);
   text(u"Импульс",x+56,y+33,21,white,3);
   key(u"F",x+sw-36,y+33,28,26,ready);
   text(ready?u"Убрать нижний слой":g.deny>0?u"Ещё не заряжен":u"Заряд",x+24,y+sh-24,14.7f,ready?active:muted,0);
   if(!ready){num(g.charge,1,x+sw-58,y+sh-24,15,active,2);text(u"/8",x+sw-45,y+sh-24,15,muted,2);}
  }
  float pad=compact?10:24,spacing=compact?2:4,cell=(sw-2*pad-7*spacing)/8;
  for(int j=0;j<8;j++)round(x+pad+(cell+spacing)*j,y+(compact?sh-11:61),cell,compact?3:7,2,j<g.charge?active:Color(0x293857));
 }
 void map(float x,float y,float s){
  float k=s/4,gap=s*.019f;
  for(int z=0;z<4;z++)for(int j=0;j<4;j++){
   I cell=viewDir(2*j-3,2*z-3,g.quarter);int xx=(cell.x+3)/2,zz=(cell.z+3)/2;
   int level=0,id=0;
   for(int a=0;a<H;a++)if(g.board[a][zz][xx]){level=a+1;id=g.board[a][zz][xx];}
   bool here=false;
   for(int i=0;i<g.cur.count;i++){I p=g.p+g.cur.cells[i];here|=p.x==xx&&p.z==zz;}
   here=here&&g.phase!=Over;
   float u=x+j*k+gap*.5f,v=y+z*k+gap*.5f,r=k-gap;
   Color c=id?palette[id].lit(.69f+level*.037f):Color(0x233555);
   round(u,v,r,r,k*.16f,c,c.lit(.78f));
   if(here){
    Color outline=palette[g.cur.id].white(.2f);
    round(u,v,r,r,k*.16f,outline);
    round(u+k*.068f,v+k*.068f,r-k*.136f,r-k*.136f,k*.105f,id?c:Color(0x16314a));
    dot2(u+r*.5f,v+r*.5f,k*.093f,outline);
   }else if(level>1)num(level,1,u+r*.5f,v+r*.49f,k*.42f,white.fade(.94f),2,1);
  }
  tri({x+s*.5f,y+s+4},{x+s*.5f-4.5f,y+s+9},{x+s*.5f+4.5f,y+s+9},ice);
 }
 void stats(){
  float sw=mn(259,(w-553)*.43f),l=cx-mn(563,w*.5f-41),r=w-l-sw,top=baseY+173;
  panel(l,top,sw,286);
  label(u"СЧЁТ",l+25,top+36);
  float size=mn(37,(sw-48)/(g.score>999999?6.7f:5.2f));
  num(g.score,6,l+23,top+87,size,white,1);
  trophy(l+36,top+139,10.5f,0xffd26b);
  text(u"Рекорд",l+56,top+139,16,muted);
  num(g.best,1,l+sw-25,top+139,17,white,2,2);
  rect(l+24,top+169,sw-48,1,0x2a3c5a);
  float ux=l+24,tx=l+sw*.57f;
  label(u"УРОВЕНЬ",ux,top+203,12.5f);
  label(u"СЛОИ",tx,top+203,12.5f);
  num(g.level(),2,ux,top+242,27,ice,1);
  num(g.lines,2,tx,top+242,27,white,1);
  rect(l+sw*.5f,top+196,1,59,0x2a3c5a);
  pulse(l,top+306,sw,115);
  panel(r,top,sw,179);
  label(u"СЛЕДУЮЩАЯ",r+sw*.5f,top+33,14.4f,1);
  nx=r+sw*.5f;ny=top+105;ns=34;
  glow(nx,ny+10,117,87,palette[g.next.id].fade(.16f));
  panel(r,top+199,sw,222);
  bool focus=hit(ZoomKey,r,top+199,sw,222);
  label(g.zoom?u"ОБЫЧНЫЙ ВИД":u"ВИД СВЕРХУ",r+sw*.5f,top+231,14.2f,1,focus||g.zoom?ice:muted);
  map(r+sw*.5f-70,top+254,140);
 }
 void mobileStats(){
  float ax=w*.73f,bw=w-ax-14,top=h*.5f-163;
  label(u"СЧЁТ",20,90,11);num(g.score,6,20,115,w<430&&g.score>999999?17:21,white,1);
  label(u"УРОВЕНЬ",w*.515f,90,10.5f,1);num(g.level(),2,w*.515f,115,21,ice,1,1);
  label(u"СЛОИ",w*.817f,90,10.5f,1);num(g.lines,2,w*.817f,115,21,white,1,1);
  rect(18,138,w-36,1,Color(0x344c6c,.55f));
  top=cy-155;
  panel(ax,top,bw,89,15);
  text(u"Далее",ax+bw*.5f,top+17,13,muted,3,1);
  nx=ax+bw*.5f;ny=top+55;ns=16;
  float ms=mn(86,bw-18);
  panel(ax,top+99,bw,ms+45,15);
  hit(ZoomKey,ax,top+99,bw,ms+45);
  text(g.zoom?u"Вернуться":u"Сверху",nx,top+116,13,muted,3,1);
  map(nx-ms*.5f,top+128,ms);
  pulse(ax,top+153+ms,bw,67,true);
  tiny(CamL,ax+bw*.25f,top+248+ms,38);
  tiny(CamR,ax+bw*.75f,top+248+ms,38);
 }
 void preview(){
  float a=.62f+(g.fx?.17f*sinf(time*.88f):0);
  V lo{},hi{};
  for(int i=0;i<g.next.count;i++){
   V v=vec(g.next.cells[i]);lo={mn(lo.x,v.x),mn(lo.y,v.y),mn(lo.z,v.z)};hi={mx(hi.x,v.x),mx(hi.y,v.y),mx(hi.z,v.z)};
  }
  cam.set(nx,ny,ns,a,.46f);prev=cam;
  for(int i=0;i<g.next.count;i++)cube(vec(g.next.cells[i])-(lo+hi)*.5f,g.next.id,true);
  cam=saved;prev=oldCam;
 }
 void primary(int a,const char16_t*txt,float x,float y,float sw,float sh,int symbol=0){
  bool on=hit(a,x-sw/2,y-sh/2,sw,sh);float left=x-sw/2,top=y-sh/2;
  glow(x,y+sh*.15f,sw*.88f,sh*1.55f,ice.fade(on?.32f:.17f));
  round(left,top+3,sw,sh,sh*.31f,0x127c86);
  round(left,top,sw,sh,sh*.31f,on?Color(0xacfdec):Color(0x79ffe5),on?ice:Color(0x2ee5d1));
  float fs=sh*.366f;
  if(symbol==1){
   float u=x-width(txt,fs,3)*.5f-fs*.61f;
   tri({u-fs*.26f,y-fs*.45f},{u-fs*.26f,y+fs*.45f},{u+fs*.46f,y},ink);
  }else if(symbol==2)icon(Drop,x-width(txt,fs,3)*.5f-fs*.66f,y,fs*.57f,ink);
  text(txt,x+(symbol?fs*.71f:0),y,fs,ink,3,1);
 }
 void padKey(int a,float x,float y,float w1,float h1,const char16_t*txt=nullptr){
  bool on=hit(a,x-w1*.5f,y-h1*.5f,w1,h1);
  panel(x-w1*.5f,y-h1*.5f,w1,h1,12);
  Color c=on?ice:white;
  if(txt)text(txt,x,y,h1*.40f,c,2,1);else icon(a,x,y,h1*.243f,c);
 }
 void pad(){
  float x=portrait?w*.25f:w*.29f,y=portrait?h-97:baseY+807;
  float step=portrait?52:54;
  padKey(Left,x-step,y,step-4,step-4);padKey(Up,x,y-step,step-4,step-4);
  padKey(Down,x,y+step,step-4,step-4);padKey(Right,x+step,y,step-4,step-4);
  padKey(Slow,x,y,step-4,step-4);
  float u=portrait?.731f*w:w*.71f;
  text(u"Поворот фигуры",u,y-61,14,muted,3,1);
  padKey(RotX,u-56,y-21,50,48,u"X");padKey(RotY,u,y-21,50,48,u"Y");padKey(RotZ,u+56,y-21,50,48,u"Z");
  primary(Drop,g.phase==Ready?u"Начать":u"Сбросить",u,y+42,166,53,g.phase==Ready?1:2);
 }
 void controls(){
  if(!portrait){
   float y=baseY+(touch?741:738);
   tiny(CamL,cx-170,y,50);tiny(CamR,cx+170,y,50);
   if(!touch)primary(Drop,g.phase==Ready?u"Начать игру":u"Сбросить",cx,y,243,56,g.phase==Ready?1:2);
   else text(u"Камера",cx,y,16,muted,3,1);
  }
  if(touch){pad();return;}
  float y=baseY+838;
  float start=cx-496,x=start;
  rect(start,y-44,992,1,Color(0x3c517a,.48f));
  for(int j=0;j<4;j++)key(j==0?u"W":j==1?u"A":j==2?u"S":u"D",x+14+j*34,y,29,30);
  text(u"Движение",x+143,y,16,muted,0);
  x+=261;
  for(int j=0;j<3;j++)key(j==0?u"X":j==1?u"Y":u"Z",x+14+j*34,y,29,30);
  text(u"Поворот",x+110,y,16,muted);
  x+=216;key(u"Q",x+14,y);key(u"E",x+50,y);
  text(u"Камера",x+78,y,16,muted);
  x+=181;key(u"Shift",x+31,y,63);text(u"Быстрее",x+76,y,16,muted);
  x+=183;key(u"Пробел",x+37,y,75);text(u"Сброс",x+87,y,16,muted);
  if(g.support!=0&&g.phase==Ready)text(u"NVIDIA RTX™    ·    DLSS Super Resolution",cx,y+40,11.6f,dim,3,1,.24f);
 }
 void feedback(){
  if(g.flash<=0||g.phase!=Run)return;
  float x=cx,y=cy-scale*.09f-(1-g.flash)*scale*.66f,s=portrait?18:25;
  float a=sat(g.flash*4);
  round(x-s*2.7f,y-s*.9f,s*5.4f,s*1.8f,16,Color(0x0b1c34,.86f*a));
  if(g.bonus){
   text(u"+",x-s*1.73f,y,s,ice.fade(a),3);
   num(g.bonus,1,x+s*.36f,y,s,white.fade(a),1,1);
  }else text(u"Импульс",x,y,s,ice.fade(a),3,1);
 }
 void choice(int code,const char16_t*str,const char16_t*value,float x,float y,float a,bool disabled=false){
  bool on=!disabled&&hit(code,x,y-22,a,44);
  round(x,y-22,a,44,12,Color(on?0x254466:0x1b2f50,disabled?.5f:1));
  float fs=portrait?13:16;
  text(str,x+14,y,fs,disabled?muted:white,0);
  text(value,x+a-14,y,fs,disabled?dim:ice,3,2);
 }
 void secondary(int code,const char16_t*str,float x,float y,float size){
  bool on=hit(code,x-size/2,y-23,size,46);
  round(x-size/2,y-23,size,46,15,on?0x2a4663:0x1d3153);
  text(str,x,y,17,white,3,1);
 }
 void modalBox(){
  if(g.modal==Closed&&g.phase!=Over&&g.phase!=Pause)return;
  nHits=0;
  bool help=g.modal==Help,options=g.modal==Options,confirm=g.modal==Confirm;
  float sw=mn(480,w-26),sh=help?535:options?506:confirm?286:370;
  float x=(w-sw)*.5f,y=(h-sh)*.5f,mid=w*.5f,inner=sw-46;
  rect(0,0,w,h,Color(0x020817,.765f));panel(x,y,sw,sh);
  if(help||options||confirm||g.phase==Pause)tiny(Back,x+sw-37,y+37,37);
  if(help){
   text(u"Как играть",x+26,y+43,26,white,3);
   float fs=portrait?14:16;
   text(u"Заполни все 16 клеток одного слоя.",x+25,y+94,fs,ice,3);
   text(u"Слой исчезнет, а башня опустится.",x+25,y+119,fs,muted);
   const char16_t* keys[]={touch?u"Стрелки":u"WASD",u"X Y Z",touch?u"Вращение":u"Q E",touch?u"Центр":u"Shift",touch?u"Сбросить":u"Пробел",touch?u"Сверху":u"V"};
   const char16_t* desc[]={u"Двигать фигуру",u"Вращать по трём осям",u"Повернуть камеру",u"Удерживать для ускорения",u"Сразу поставить фигуру",u"Изменить наклон камеры"};
   for(int i=0;i<6;i++){
    float p=y+164+i*35;key(keys[i],x+69,p,91,26);text(desc[i],x+130,p,fs,white);
   }
   text(u"Импульс убирает нижний слой.",x+25,y+388,fs,Color(0xc0adff),3);
   text(touch?u"Заряд растёт после каждого сброса.":u"Заряд копится за фигуры и слои. Нажми F.",x+25,y+413,fs,muted);
   primary(Back,u"Понятно",mid,y+482,195,48);return;
  }
  if(options){
   text(u"Настройки",x+26,y+42,26,white,3);
   const char16_t* modes[]={u"Выкл.",u"DLAA",u"Качество",u"Баланс",u"Скорость",u"Ультраскорость"};
   const char16_t* unavailable=g.support==-2?u"Ошибка":u"Недоступно";
   if(g.support==0)choice(Graphics,u"Рендеринг",u"WebGL 2",x+23,y+100,inner,true);
   else choice(Graphics,u"NVIDIA DLSS",g.support==1?modes[g.dlss]:unavailable,x+23,y+100,inner,g.support!=1);
   choice(GhostKey,u"Место посадки",g.ghost?u"Вкл.":u"Выкл.",x+23,y+153,inner);
   choice(ParticlesKey,u"Частицы и анимация",g.fx?u"Вкл.":u"Выкл.",x+23,y+206,inner);
   choice(SoundKey,u"Звук",g.audio?u"Вкл.":u"Выкл.",x+23,y+259,inner);
   choice(Full,u"Полный экран",g.full?u"Вкл.":u"Выкл.",x+23,y+312,inner);
   secondary(ConfirmReset,u"Новая игра",mid,y+379,inner);
   text(g.support==0?u"ОРБИТА   /   WEB":u"NVIDIA RTX™    ·    DLSS Super Resolution",mid,y+434,13.4f,muted,3,1);
   if(g.support==1&&g.dlss&&g.renderW){
    float size=portrait?12.7f:15;
    num(g.renderW,1,mid-96,y+464,size,ice,2,2);
    text(u"×",mid-86,y+464,size,ice,2,1);num(g.renderH,1,mid-75,y+464,size,ice,2);
    text(u" / ",mid,y+464,size,muted,2,1);
    num(g.outW,1,mid+75,y+464,size,white,2,2);
    text(u"×",mid+86,y+464,size,white,2,1);num(g.outH,1,mid+96,y+464,size,white,2);
   }else text(g.support==0?u"DLSS доступен в версии для Windows на RTX.":g.support==1?u"Direct3D 11    ·    NVIDIA Streamline":g.support==-2?u"Сбой DLSS. Используется обычный рендеринг.":u"Нужны GeForce RTX, драйвер и библиотеки DLSS.",mid,y+464,portrait?12.5f:14,muted,0,1);
   return;
  }
  if(confirm){
   text(u"Новая игра",mid,y+51,25,white,3,1);
   text(u"Текущая партия завершится.",mid,y+99,16,muted,0,1);
   primary(Retry,u"С начальной позицией",mid,y+162,275,46);
   secondary(Fresh,u"С пустым полем",mid,y+224,275);return;
  }
  bool over=g.phase==Over;
  text(over?u"Игра окончена":u"Пауза",mid,y+62,29,white,3,1);
  label(u"СЧЁТ",mid,y+115,13,1);
  num(g.score,1,mid,y+159,34,ice,1,1);
  text(u"Рекорд",mid-10,y+202,16,muted,0,2);num(g.best,1,mid+4,y+202,16,white,2);
  primary(over?Retry:Enter,over?u"Ещё раз":u"Продолжить",mid,y+260,238,49,1);
  secondary(over?Fresh:Config,over?u"С пустым полем":u"Настройки",mid,y+319,238);
 }
 void render(float dt,float aspect,bool tactile){
  layout(aspect,tactile);update(dt);
  cosmos();walls();ends[0]=nv;
  platform();tower();ends[1]=nv;
  overlays();ends[2]=nv;
  head();if(portrait)mobileStats();else stats();controls();feedback();ends[3]=nv;
  preview();ends[4]=nv;
  modalBox();ends[5]=nv;
 }
 void input(int a){
  if(a==Fresh&&(g.modal==Confirm||(g.modal==Closed&&g.phase==Over))){g.reset(false);g.phase=Run;g.sound(Click);}
  else g.act(a);
 }
};
} // namespace orbit
