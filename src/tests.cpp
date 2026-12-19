#include "game.h"
#include <cassert>
#include <cstdio>
using namespace orbit;
int total(Game &g){int n=0;for(auto&a:g.board)for(auto&r:a)for(B b:r)n+=b>0;return n;}
void check(Game &g){
 if(g.phase!=Over){
  assert(g.fits(g.cur,g.p));
  for(int j=0;j<g.cur.count;j++)for(int i=0;i<j;i++)assert(!(g.cur.cells[i]==g.cur.cells[j]));
  assert(!g.fits(g.cur,{g.p.x,g.ground()-1,g.p.z}));
 }
 assert(g.charge>=0&&g.charge<=8&&g.score<=g.best);
 for(auto&a:g.board){int n=0;for(auto&r:a)for(B b:r){assert(b<=7);n+=b>0;}assert(n<16);}
}
int main(){
 Game g; g.reset();check(g);
 assert(g.ground()==0);assert(total(g)==19);
 g.act(Enter);g.act(Drop);assert(g.lines==1&&g.score==222&&total(g)==8);
 printf("Opening: %d points, %d layer, %d cells left\n",g.score,g.lines,total(g));
 g.act(PauseKey);int y=g.p.y;g.tick(5);g.act(Left);assert(g.p.y==y&&g.phase==Pause);
 g.act(Escape);g.act(How);g.tick(5);assert(g.p.y==y&&g.phase==Run);
 g.act(Back);g.tick(1.3f);assert(g.p.y==y-1);
 g.charge=8;g.act(Pulse);assert(total(g)==0&&g.charge==0);
 g.reset(false);g.phase=Run;g.cur=shapes[5];g.p={2,0,2};
 for(int h=0;h<2;h++)for(int z=0;z<N;z++)for(int x=0;x<N;x++)if(x!=2||z!=2)g.board[h][z][x]=4;
 g.board[2][3][1]=6;g.commit();assert(g.score==810&&g.lines==2&&g.board[0][3][1]==6);
 g.reset(false);g.phase=Run;g.cur=shapes[9];g.next=shapes[9];g.p={1,H-1,1};g.commit();assert(g.phase==Over);
 g.act(Enter);assert(g.phase==Run&&g.score==0&&g.best==810);
 for(int v=0;v<4;v++){
  auto d=viewDir(1,0,v);auto b=viewDir(0,1,v);
  assert(d.x*b.z-d.z*b.x==1);
  for(auto s:shapes)for(int a=0;a<3;a++){
   g.reset(false);g.phase=Run;g.p={1,4,1};g.cur=s;g.quarter=v;
   for(int j=0;j<4;j++)assert(g.spin(a));
   for(int j=0;j<s.count;j++)assert(s.cells[j]==g.cur.cells[j]);
  }
 }
 int games=0,steps=0;
 for(int k=0;k<120000;k++){
  if(g.phase==Over){g.reset((k%2)==0);g.phase=Run;games++;}
  int a=g.roll()%16;
  if(a<10)g.act(a+1);else if(a==10||a==11)g.act(Drop);else if(a==12)g.act(Pulse);
  g.tick(.08f);check(g);steps++;
 }
 printf("Passed wall kicks, 3-axis rotations, camera controls, lock, pause, power, collapse, game over and restart. %d random actions across %d games.\n",steps,games);
}
