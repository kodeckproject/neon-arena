#include "../Game.h"
#include <cassert>
int main(){
 setup();assert(sizeof(Packet)==198);
 for(int m=0;m<4;m++)for(int g=4;g<=5;g++){
  mapId=m;gameType=g;enter(SOLO);assert(wave==1&&humans()==1&&teams&&tanks[0].l.team==0);
  for(int i=0;i<P;i++)if(on(i))assert(!blocked(tanks[i].x,tanks[i].y,classes[tanks[i].l.cls].radius));
  for(int round=1;round<=waveLimit();round++){
   assert(wave==round);if(boss(7)){assert(tanks[7].hp==250);bossClock=74;bossAttack();int n=0;for(auto &b:shots)if(b.life&&b.owner==7)n++;assert(n==8);}
   for(int i=4;i<P;i++)if(alive(i)){tanks[i].shield=0;damageTank(0,i,1000);assert(!alive(i));}
   objectives();if(round==waveLimit()){assert(winner==1);break;}
   assert(intermission==90);for(int tick=0;tick<90;tick++)objectives();assert(wave==round+1&&!intermission&&!winner);
  }
  enter(SOLO);tanks[0].shield=0;damageTank(7,0,1000);objectives();assert(winner==2&&!alive(0));
  // Wall destruction through actual projectile simulation.
  enter(SOLO);auto w=maps[m][0];assert(blocked(w.x+w.w/2,w.y+w.h/2,1));
  for(int j=0;j<2;j++){shots[0]={(float)(w.x+w.w/2),(float)(w.y+w.h/2),0,0,0,1,65,0};simulate();}
  assert(wallHP[0]==0&&!blocked(w.x+w.w/2,w.y+w.h/2,1));draw();
  // Co-op: a surviving ally revives a fallen one after a cleared wave.
  enter(SOLO);active|=2;tanks[1].l=build;tanks[1].l.team=0;spawn(1);tanks[0].hp=0;
  for(int i=4;i<P;i++)tanks[i].hp=0;objectives();assert(intermission==90&&!winner);for(int tick=0;tick<90;tick++)objectives();assert(alive(0));
  // Unscripted simulation, rendering and map collision bounds.
  for(int tick=0;tick<1800;tick++){simulate();objectives();draw();if(winner)break;}
 }
 puts("PvE: all 4 maps / 2 modes; wave transitions, boss burst, death, revive, destruction and draw PASS");
}
