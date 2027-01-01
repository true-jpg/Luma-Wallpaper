// Tests the controller using simulated display and window services on Linux.
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#define TESTING
#include "main.c"
U artwork[1280*720*4];
static int onBattery,game,legacy,missing,errors,hidden,ended,frames,closed;
static Q now;
static int rejectLayer,delayed,attempts,noWorker,noView,badParent,failShow,noWindows;
static P ancestor;
static U lastError;
U GetLastError(void){return lastError;}
void SetLastError(U e){lastError=e;}
void Sleep(U wait){}
U GetWindowThreadProcessId(P h,U *pid){if(!h)return 0; *pid=7;return 5;}
int GetClassNameW(P h,W *out,int n){out[0]=h==(P)10?'G':'W';out[1]=0;return 1;}
int ScreenToClient(P h,Point *p){return 1;}
P GetAncestor(P h,U f){return ancestor;}
P SetParent(P h,P parent){if(badParent){lastError=5;return 0;}ancestor=parent;return (P)1;}
int SetWindowLongW(P h,int index,int style){assert(index==-16&&(U)style==0x44000000);return 1;}
L SendMessageTimeoutW(P a,U b,Q c,L d,U e,U f,Q*g){attempts++;return 1;}
P VirtualAlloc(P a,Q n,U b,U c){return calloc(1,n);}
int VirtualFree(P a,Q b,U c){free(a);return 1;}
int MessageBoxW(P a,W*b,W*c,U d){errors++;return 1;}
P FindWindowW(W*a,W*b){return missing?0:(P)1;}
P FindWindowExW(P a,P b,W*c,W*d){
 if(delayed&&attempts<2)return 0;
 if(c[0]=='S'&&!noView){
  if(legacy&&a==(P)9)return (P)2;
  if(!legacy&&a==(P)1)return (P)2;
 }
 if(c[0]=='W'&&!noWorker){
  if(legacy&&!a&&b==(P)9)return (P)3;
  if(!legacy&&a==(P)1)return (P)4;
 }
 return 0;
}
int EnumWindows(int (*cb)(P,L),L l){return cb((P)9,l);}
int GetWindowLongW(P a,int b){return legacy?0:0x200000;}
int IsWindow(P h){return h!=0;}
int IsWindowVisible(P h){return !hidden;}
int ShowWindow(P h,int how){hidden=!how;return 1;}
int DestroyWindow(P h){if(h==mainWin)ended++;else closed++;return 1;}
int GetSystemMetrics(int x){return x?1080:1920;}
int SetWindowPos(P a,P b,int x,int y,int w,int h,U flags){if((flags&0x40)&&failShow){lastError=1400;return 0;}return 1;}
int SetLayeredWindowAttributes(P h,U c,Byte b,U f){if(rejectLayer==2||(rejectLayer&&ancestor)){lastError=87;return 0;}return 1;}
P CreateWindowExW(U a,W*b,W*c,U style,int x,int y,int w,int h,P parent,P m,P inst,P arg){
 assert(w==1920&&h==1080);
 if(noWindows){lastError=5;return 0;}
 if(!parent)assert(style==0x80000000);
 else assert((style&0x40000000)&&(parent==(legacy?(P)3:(P)1)||parent==(P)4));
 ancestor=parent;return (P)6;
}
P GetForegroundWindow(void){return game?(P)10:0;}
int GetWindowRect(P h,Rect*r){*r=(Rect){0,0,1920,1080};return 1;}
int GetSystemPowerStatus(Byte*p){p[0]=!onBattery;return 1;}
int lstrcmpiW(W*a,W*b){return a[0]!=b[0];}
Q GetTickCount64(void){return now;}
int InvalidateRect(P w,Rect* r,int b){if(w&&w==wall)frames++;return 1;}
int main(void){
 mainWin=(P)7;uw=WIDTH;uh=HEIGHT;
 cover=(Surf){PW,PH,back};preview=(Surf){PW,PH,front};
 for(int i=0;i<4;i++){
  legacy=i%2;click(i+2);assert(opt.id==i&&opt.effect==i);
  click(10+i%3);click(7+i%3);click(16);
  assert(active&&wall&&!dirty&&current.fps==i%3&&current.speed==i%3);
  assert(mode==(legacy?CLASSIC:DIRECT));
  assert(screenFrame.w==1600&&screenFrame.h==900);
  int before=frames;
  for(int j=0;j<125;j++){now+=16;tick();}
  int n=frames-before;assert(n>=fps(current.fps)*2-1&&n<=fps(current.fps)*2+2);
  printf("Scene %d: %d redraws over 2 s.\n",i,n);
  click(18);now+=1000;tick();assert(paused&&frames==before+n);
  click(18);game=1;now+=1000;tick();assert(automatic&&!paused);
  game=0;now+=1000;tick();assert(!automatic);
  if(!opt.battery)click(15);
  click(16);onBattery=1;now+=1000;tick();assert(automatic);
  onBattery=0;now+=1000;tick();assert(!automatic);
  inTray=1;mainProc(mainWin,16,0,0);assert(hidden&&!ended);restore();assert(!hidden);
  click(17);assert(!active&&!wall&&!screenFrame.p&&!still.p);
 }
 assert(!errors);legacy=0;
 click(4);assert(opt.id==2);click(12);click(16);assert(active&&mode==DIRECT&&current.fps==2);
 mainProc(mainWin,0x100,0x77,0);assert(active&&mode==NESTED&&alternate);
 mainProc(mainWin,0x100,0x77,0);assert(active&&mode==DIRECT&&!alternate);click(17);
 rejectLayer=1;click(16);assert(active&&mode==REPARENT);click(17);
 badParent=1;click(16);assert(active&&mode==NESTED);click(17);badParent=0;
 rejectLayer=2;click(16);assert(active&&mode==NESTED);click(17);rejectLayer=0;
 noView=1;click(16);assert(active&&mode==NESTED);click(17);noView=0;
 noWorker=1;click(16);assert(active&&mode==DIRECT);click(17);noWorker=0;
 delayed=1;attempts=0;click(16);assert(active&&attempts==2);click(17);delayed=0;
 assert(!errors);
 failShow=1;click(16);assert(!active&&!wall&&errors==1&&!screenFrame.p);failShow=0;
 noWorker=noView=1;click(16);assert(!active&&!wall&&errors==2);noWorker=noView=0;
 noWindows=1;click(16);assert(!active&&!wall&&errors==3&&used>100);noWindows=0;
 missing=1;click(16);assert(!active&&!wall&&errors==4);
 puts("Direct, legacy, fallback, delayed shell, F8 and failure cleanup passed.");
 mainProc(mainWin,16,0,0);assert(ended&&!inTray);puts("Controller checks passed.");
}
