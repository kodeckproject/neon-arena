#include "../Game.h"
#include <cassert>
int main(){
 setup();assert(sizeof(Packet)==198);assert(!showFps);
 FrameMeter f;f.tick(0);for(int i=1;i<=16;i++)f.tick(i*33);assert(f.fps>30.2f&&f.fps<30.4f);assert(f.ms==33.f);
 FrameMeter slow;slow.tick(0);for(int i=1;i<=5;i++)slow.tick(i*100);assert(slow.fps==10.f&&slow.ms==100.f);
 FrameMeter wrap;wrap.tick(UINT32_MAX-249);wrap.tick(250);assert(wrap.fps==2.f);
 kodeck.heldMask=(1<<NEON_BUTTON_X)|(1<<NEON_BUTTON_Y);assert(engineeringTick(0));assert(!engineeringOpen);assert(engineeringTick(1199));assert(!engineeringOpen);assert(engineeringTick(1200));assert(engineeringOpen&&!engineeringArmed);assert(engineeringTick(2500));assert(engineeringPage==0);
 kodeck.heldMask=0;engineeringTick(2600);assert(engineeringArmed);
 kodeck.pressedMask=1<<BUTTON_A;engineeringTick(2700);assert(showFps&&kodeck.load("showfps",0)==1);kodeck.pressedMask=0;showFps=false;loadEngineering();assert(showFps);drawFpsOverlay();
 uint32_t t=3000;for(int page=1;page<=4;page++){kodeck.heldMask=1<<NEON_BUTTON_Y;engineeringTick(t);engineeringTick(t+900);assert(engineeringPage==page);engineeringTick(t+1000);assert(engineeringPage==page);kodeck.heldMask=0;engineeringTick(t+1100);t+=1200;}
 diagnosticTx=4;diagnosticTxFail=2;diagnosticRx=9;kodeck.pressedMask=1<<BUTTON_A;engineeringTick(t);assert(!diagnosticTx&&!diagnosticRx&&!diagnosticTxFail);kodeck.pressedMask=0;
 kodeck.heldMask=1<<NEON_BUTTON_X;engineeringTick(t+100);engineeringTick(t+1000);assert(!engineeringOpen);kodeck.heldMask=0;engineeringTick(t+1100);
 setFpsOverlay(false);assert(kodeck.load("showfps",1)==0);loadEngineering();assert(!showFps);
 enter(SOLO);kodeck.heldMask=(1<<NEON_BUTTON_X)|(1<<NEON_BUTTON_Y);assert(!engineeringTick(t+1200));assert(!engineeringOpen);
 puts("Engineering: actual FPS at 30.3 and 10; timer wrap; hold chord; release guard; all 5 pages; persisted toggle; counter reset; exit; combat guard PASS");
}
