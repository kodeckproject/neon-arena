#include "../Game.h"
#include <cassert>
int main(){
 setup();assert(sizeof(Packet)==198);
 for(int m=0;m<4;m++){mapId=m;for(int g=0;g<4;g++){gameType=g;for(int c=0;c<6;c++)for(int w=0;w<10;w++){build.cls=c;build.gun=w;build.ability=w%6;enter(SOLO);for(int j=0;j<P;j++)assert(!blocked(tanks[j].x,tanks[j].y,classes[tanks[j].l.cls].radius));for(int i=0;i<60;i++){simulate();objectives();draw();}}}
 for(int k=0;k<3;k++)assert(!blocked(pickupX[k],pickupY[k],14));
 assert(!blocked(zoneX[m],zoneY[m],14));}
 gameType=2;mapId=0;enter(SOLO);active=3;tanks[0].l.team=0;tanks[1].l.team=1;tanks[0].x=zoneX[0];tanks[0].y=zoneY[0];
 for(int k=0;k<60;k++)objectives();assert(teamScore[0]==1&&zoneOwner==1);
 tanks[1].x=tanks[0].x+10;tanks[1].y=tanks[0].y;for(int k=0;k<60;k++)objectives();assert(teamScore[0]==1&&zoneOwner==0);
 tanks[0].x=pickupX[0];tanks[0].y=pickupY[0];tanks[0].hp=10;objectives();assert(tanks[0].hp==45&&!(pickupMask&1));tanks[0].x=40;tanks[0].y=55;for(int k=0;k<360;k++)objectives();assert(pickupMask&1);
 gameType=3;mapId=0;enter(SOLO);active=3;tanks[0].l.team=0;tanks[1].l.team=1;
 tanks[0].x=flagX[1];tanks[0].y=flagY;objectives();assert(carrier[1]==0);
 tanks[0].x=flagX[0];objectives();assert(teamScore[0]==1&&carrier[1]==255);
 tanks[0].x=flagX[1];objectives();tanks[0].shield=0;damageTank(1,0,1000);assert(carrier[1]==255&&teamScore[1]==0);
 puts("57600 simulation/draw ticks; map positions, contested objective, pickups and packet size PASS");
}
