#pragma once
// The rules do not depend on the renderer, clock, file system or keyboard layout.
namespace orbit {
constexpr int N=4,H=8;
using U=unsigned;
using B=unsigned char;
struct I {
 int x,y,z;
 I operator+(I b)const{return {x+b.x,y+b.y,z+b.z};}
 I operator-(I b)const{return {x-b.x,y-b.y,z-b.z};}
 bool operator==(I b)const{return x==b.x&&y==b.y&&z==b.z;}
};
inline I turn(I a,int axis){
 if(axis==0)return {a.x,-a.z,a.y};
 if(axis==1)return {-a.z,a.y,a.x};
 return {-a.y,a.x,a.z};
}
inline I viewDir(int x,int z,int quarter) {
 switch(quarter&3){
  case 1:return {z,0,-x}; case 2:return {-x,0,-z}; case 3:return {-z,0,x};
 }
 return {x,0,z};
}
struct Shape {int count,id; I cells[5];};
constexpr Shape shapes[]={
 {5,1,{{0,0,0},{-1,0,0},{1,0,0},{0,0,1},{1,1,0}}},
 {4,2,{{0,0,0},{0,1,0},{1,0,0},{1,0,1}}},
 {3,3,{{0,0,0},{0,0,1},{1,0,0}}},
 {4,4,{{0,0,0},{1,0,0},{0,0,1},{0,1,0}}},
 {3,5,{{0,0,0},{1,0,0},{-1,0,0}}},
 {2,6,{{0,0,0},{0,1,0}}},
 {4,7,{{0,0,0},{0,0,1},{0,1,0},{-1,1,0}}},
 {3,1,{{0,0,0},{0,0,-1},{0,1,0}}},
 {4,3,{{0,0,0},{1,0,0},{0,0,-1},{1,0,-1}}},
 {1,5,{{0,0,0}}},
 {4,6,{{0,0,0},{0,1,0},{0,0,1},{0,0,-1}}},
 {3,2,{{0,0,0},{0,0,-1},{1,0,0}}}
};
constexpr int SCOUNT=sizeof(shapes)/sizeof(Shape);
enum Phase {Ready,Run,Pause,Over};
enum Modal {Closed,Help,Options,Confirm};
enum Sound {Silent,Step,Rotate,Thump,Clear,Power,Click,Lost,Denied};
enum Act {None,Left,Right,Up,Down,RotX,RotY,RotZ,CamL,CamR,Drop,Slow,Pulse,Enter,Escape,PauseKey,SoundKey,How,Config,NewRound,Back,Full,Graphics,GhostKey,ParticlesKey,Fresh,Retry,ZoomKey,ConfirmReset};
inline int low(int a,int b){return a<b?a:b;}
inline int high(int a,int b){return a>b?a:b;}
struct Game {
 B board[H][N][N]{}; // y up, z toward the viewer at yaw 0
 Shape cur{},next{}; I p{};
 U rng=123; int bag[SCOUNT]{},left=0;
 int score=0,best=0,lines=0,combo=0,charge=4,count=0,quarter=0;
 float fall=0,lock=0,clock=0,impact=0,flash=0,delay=0,deny=0;
 int burst=0,bonus=0,resets=0,signal=0;
 unsigned generation=0,revision=0,fxSerial=0;
 Phase phase=Ready; Modal modal=Closed;
 bool slow=false,ghost=true,fx=true,audio=true,full=false,zoom=false;
 // 0 native, 1 DLAA, 2 Quality, 3 Balanced, 4 Performance, 5 Ultra Performance
 int dlss=0,support=0;
 int renderW=0,renderH=0,outW=0,outH=0;
 int level()const{return lines/4+1;}
 float speed()const{return 1.14f/(1+.162f*(level()-1))+.088f;}
 U roll(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
 Shape draw(){
  if(!left){left=SCOUNT;for(int i=0;i<left;i++)bag[i]=i;}
  int k=roll()%left;
  int i=bag[k];bag[k]=bag[--left];
  return shapes[i];
 }
 void sound(int k){if(audio)signal=k;}
 bool fits(const Shape&s,I o)const{
  for(int i=0;i<s.count;i++){
   I q=s.cells[i]+o;
   if(q.y<0||q.y>=H||q.x<0||q.x>=N||q.z<0||q.z>=N||board[q.y][q.z][q.x])return false;
  }
  return true;
 }
 int ground()const{
  int y=p.y;
  while(y>0&&fits(cur,{p.x,y-1,p.z}))--y;
  return y;
 }
 void add(int amount){
  score=low(99999999,score+amount);best=high(score,best);
 }
 void spawn(){
  cur=next;next=draw();int hi=0;
  for(int i=0;i<cur.count;i++)hi=high(hi,cur.cells[i].y);
  p={1,H-1-hi,1};fall=lock=0;resets=0;generation++;
  if(!fits(cur,p)){phase=Over;slow=false;sound(Lost);}
 }
 void reset(bool preset=true){
  for(auto &a:board)for(auto &row:a)for(auto &c:row)c=0;
  if(preset){
   const B start[2][4][4]={
    {{4,4,3,3},{0,0,0,3},{6,0,2,2},{6,7,7,5}},
    {{4,2,2,3},{0,0,0,3},{6,0,0,0},{0,0,0,5}}
   };
   for(int y=0;y<2;y++)for(int z=0;z<N;z++)for(int x=0;x<N;x++)board[y][z][x]=start[y][z][x];
  }
  phase=Ready;modal=Closed;score=lines=combo=count=left=quarter=bonus=burst=0;
  clock=impact=flash=delay=deny=0;slow=zoom=false;charge=4;revision++;
  next=preset?shapes[0]:draw();spawn();if(preset)next=shapes[1];
 }
 int collapse(int mask){
  int dst=0;
  for(int y=0;y<H;y++){
   if(mask&(1<<y))continue;
   if(dst!=y)for(int z=0;z<N;z++)for(int x=0;x<N;x++)board[dst][z][x]=board[y][z][x];
   dst++;
  }
  for(int y=dst;y<H;y++)for(auto&r:board[y])for(auto&c:r)c=0;
  return H-dst;
 }
 void explode(int mask,int points){
  burst=mask;bonus=points;flash=.88f;fxSerial++;revision++;
 }
 void commit(){
  if(phase!=Run)return;
  for(int i=0;i<cur.count;i++){I q=p+cur.cells[i];board[q.y][q.z][q.x]=(B)cur.id;}
  int mask=0;count++;impact=fx?.19f:0;
  for(int y=0;y<H;y++){
   bool complete=true;
   for(auto&r:board[y])for(B c:r)if(!c)complete=false;
   if(complete)mask|=1<<y;
  }
  add(10);int n=collapse(mask);
  charge=low(8,charge+1+n);
  if(n){
   ++combo;int points=200*n*n*level()+50*(combo-1);
   add(points);lines+=n;explode(mask,points);sound(Clear);
  }else{combo=0;sound(Thump);}
  spawn();delay=.13f;
 }
 void adjust(){if(ground()<p.y)lock=0;else if(resets<9){lock=0;resets++;}}
 bool move(int dx,int dz){
  I target=p+viewDir(dx,dz,quarter);
  if(!fits(cur,target))return false;
  p=target;adjust();sound(Step);return true;
 }
 bool spin(int axis){
  Shape r=cur;
  for(int i=0;i<r.count;i++){
   I q=r.cells[i];
   // Rotate about axes relative to the selected camera quadrant.
   I t=viewDir(q.x,q.z,-quarter);t.y=q.y;t=turn(t,axis);
   I w=viewDir(t.x,t.z,quarter);w.y=t.y;r.cells[i]=w;
  }
  constexpr I kicks[]={{0,0,0},{-1,0,0},{1,0,0},{0,0,-1},{0,0,1},{0,-1,0},{0,1,0},{-1,-1,0},{1,-1,0},{0,-1,1},{0,-1,-1}};
  for(I k:kicks)if(fits(r,p+k)){p=p+k;cur=r;adjust();sound(Rotate);return true;}
  sound(Denied);return false;
 }
 void pause(){slow=false;if(phase==Run)phase=Pause;}
 void act(int a){
  if(a==Full){full=!full;return;}
  if(a==SoundKey){audio=!audio;signal=0;sound(Click);return;}
  if(a==Back||a==Escape||a==PauseKey){
   if(modal!=Closed){modal=Closed;sound(Click);return;}
   if(a==Back&&phase!=Pause)return;
   if(phase==Run){pause();sound(Click);}
   else if(phase==Pause){phase=Run;sound(Click);}
   else if(phase==Ready&&a==PauseKey){phase=Run;sound(Click);}
   return;
  }
  if(a==How||a==Config){Modal to=a==How?Help:Options;modal=modal==to?Closed:to;slow=false;sound(Click);return;}
  if(modal==Options){
   if(a==Graphics&&support==1)dlss=(dlss+1)%6;
   if(a==GhostKey)ghost=!ghost;
   if(a==ParticlesKey)fx=!fx;
   if(a==Fresh){reset(false);phase=Run;}
   if(a==ConfirmReset)modal=Confirm;
   if(a==Enter)modal=Closed;
   sound(Click);return;
  }
  if(modal==Help){if(a==Enter||a==Drop)modal=Closed;return;}
  if(a==Retry||a==NewRound||(modal==Confirm&&a==Enter)){reset();phase=Run;sound(Click);return;}
  if(modal!=Closed)return;
  if(a==CamL||a==CamR){quarter+=(a==CamL?-1:1);sound(Step);return;}
  if(a==ZoomKey){zoom=!zoom;sound(Step);return;}
  if(a==Enter||a==Drop){
   if(phase==Over){if(a==Enter){reset();phase=Run;sound(Click);}return;}
   if(phase!=Run){phase=Run;sound(Click);return;}
   if(delay>0)return;
   int y=ground();add(2*(p.y-y));p.y=y;commit();return;
  }
  if(phase==Ready&&a>=Left&&a<=RotZ)phase=Run;
  if(phase!=Run)return;
  switch(a){
   case Left:move(-1,0);break; case Right:move(1,0);break;
   case Up:move(0,-1);break; case Down:move(0,1);break;
   case RotX:case RotY:case RotZ:spin(a-RotX);break;
   case Slow:slow=true;break;
   case Pulse:{
    if(charge<8){deny=1.2f;sound(Denied);return;}
    int mask=0;
    for(int y=0;y<H&&!mask;y++)for(auto&r:board[y])for(B c:r)if(c)mask=1<<y;
    if(!mask){sound(Denied);return;}
    Game before=*this;collapse(mask);
    // When sliding under an overhang, a collapsing layer can reach the active piece.
    if(!fits(cur,p)){
     I lower=p+I{0,-1,0};
     if(fits(cur,lower))p=lower;
     else{*this=before;sound(Denied);return;}
    }
    charge=0;explode(mask,0);lock=0;sound(Power);break;
   }
  }
 }
 void tick(float dt){
  if(phase!=Run||modal!=Closed)return;
  clock+=dt;flash-=dt;deny-=dt;impact-=dt;delay-=dt;
  float rate=slow?.065f:speed();
  if(slow&&fall>rate)fall=rate;
  if(p.y==ground()){
   lock+=dt;if(lock>=(slow?.12f:.55f))commit();
  }else{
   lock=0;fall+=dt;
   while(fall>=rate){
    fall-=rate;I np=p+I{0,-1,0};if(!fits(cur,np)){fall=0;break;}p=np;if(slow)add(1);
    if(p.y==ground()){fall=0;break;}
   }
  }
 }
};
}
