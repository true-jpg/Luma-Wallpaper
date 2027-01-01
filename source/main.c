#include "render.h"
#include "win.h"
#include "ui.h"

extern U artwork[];
#ifndef TESTING
void *memcpy(void *dest,const void *src,Q n){
 void *d=dest;__asm__ volatile ("rep movsb":"+D"(d),"+S"(src),"+c"(n)::"memory");return dest;
}
void *memset(void *dest,int a,Q n){
 void *d=dest;__asm__ volatile ("rep stosb":"+D"(d),"+c"(n):"a"(a):"memory");return dest;
}
#endif
static P alloc(Q size){return VirtualAlloc(0,size,0x3000,4);}
static void drop(Surf *s){if(s->p)VirtualFree(s->p,0,0x8000);s->p=0;}
static P app,mainWin,wall,host,icons,dc,bitmap,oldBmp,arrow,hand,icon;
static int raised,sw,sh,uw,uh,manualClose,inTray,winW,winH;
static Q gdip;
static U restartMsg;
static Notify tray;
static W cfgPath[512];
static Surf still,screenFrame,userImage;
static float sceneTime;
static void warning(W *msg){MessageBoxW(mainWin,msg,L"Luma",0x30);}
static Surf scene(int id){return (Surf){1280,720,artwork+id*1280*720};}
static Info info(int w,int h){return (Info){40,w,-h,1,32,0,0,0,0,0,0};}
static U rgb(U c){return (c&0xff00)|((c&255)<<16)|(c>>16);}
static void words(P target,int x,int y,int w,int h,W *str,int size,U color,int weight,int center){
 Rect r={x,y,x+w,y+h};
 P font=CreateFontW(-size,0,0,0,weight,0,0,0,1,0,0,5,0,L"Segoe UI");
 P prev=SelectObject(target,font);
 SetBkMode(target,1);SetTextColor(target,rgb(color));DrawTextW(target,str,-1,&r,0x8824|center);
 SelectObject(target,prev);DeleteObject(font);
}
static void label(int x,int y,int w,int h,W *str,int size,U color,int weight,int center){
 words(dc,x,y,w,h,str,size,color,weight,center);
}
static void clockText(P target,int w,int h){
 unsigned short d[8];GetLocalTime(d);W t[]={48+d[4]/10,48+d[4]%10,58,48+d[5]/10,48+d[5]%10,0};
 int f=h/8;
 words(target,2,h/6+3,w,f*2,t,f,0x17202f,600,1);
 words(target,0,h/6,w,f*2,t,f,WHITE,600,1);
}
static void draw(int all){
 if(!dc)return;
 GdiFlush();
 if(all)panel(elapsed);else showPreview(elapsed);
 if(opt.clock&&opt.id!=5){
  unsigned short t[8];GetLocalTime(t);
  W txt[]={48+t[4]/10,48+t[4]%10,58,48+t[5]/10,48+t[5]%10,0};
  label(27,138,PW,80,txt,40,0x17202f,600,1);label(26,136,PW,80,txt,40,WHITE,600,1);
 }
 GdiFlush();Rect r={26,82,602,406};InvalidateRect(mainWin,all||uw!=WIDTH?0:&r,0);
}
static void loadPreview(void){
 if(opt.id<5)scale(opt.id==4?userImage:scene(opt.id),cover,0,0,PW,PH);
 elapsed=0;
}
static void save(void){
 if(!cfgPath[0])return;
 P f=CreateFileW(cfgPath,0x40000000,0,0,2,128,0);
 if(f!=(P)-1){U n;WriteFile(f,&current,sizeof(current),&n,0);CloseHandle(f);}
}
static int photo(W *name){
 P image=0,bmp=0,g=0;U w=0,h=0;int ok=0;
 if(!gdip||GdipLoadImageFromFile(name,&image))return 0;
 GdipGetImageWidth(image,&w);GdipGetImageHeight(image,&h);
 if(!w||!h||w>30000||h>30000||(Q)w*h>100000000){GdipDisposeImage(image);return 0;}
 float a=w>h?w:h;a=a>2880?2880/a:1;
 int x=max(1,(int)(w*a)),y=max(1,(int)(h*a));
 Surf src={x,y,alloc(4*x*y)};
 if(src.p&&!GdipCreateBitmapFromScan0(x,y,x*4,0x22009,(Byte*)src.p,&bmp)&&!GdipGetImageGraphicsContext(bmp,&g)){
  GdipSetInterpolationMode(g,7);ok=!GdipDrawImageRectI(g,image,0,0,x,y);
 }
 if(g)GdipDeleteGraphics(g);
 if(bmp)GdipDisposeImage(bmp);
 GdipDisposeImage(image);
 if(!ok){drop(&src);return 0;}
 drop(&userImage);userImage=src;return 1;
}
static void settings(void){
 if(SHGetFolderPathW(0,0x1c,0,0,cfgPath))return;
 int i=0;while(cfgPath[i])i++;
 lstrcpynW(cfgPath+i,L"\\Luma-v1.dat",512-i);
 P f=CreateFileW(cfgPath,0x80000000,1,0,3,128,0);
 if(f==(P)-1)return;
 U n=0;Options a;int good=ReadFile(f,&a,sizeof a,&n,0);CloseHandle(f);
 if(!good||n!=sizeof a||(U)a.id>5||(U)a.effect>4||(U)a.speed>2||(U)a.fps>2||
   (U)a.clock>1||(U)a.battery>1||(U)a.full>1||a.path[511])return;
 if(a.id>=4&&(!a.path[0]||a.path[1]!=58||a.path[2]!=92))return;
 if(a.id==4&&!photo(a.path))return;
 opt=a;
}
static int browse(void){
 static W file[512];file[0]=0;
 FileDlg d={0};d.size=sizeof d;d.owner=mainWin;d.file=file;d.max=512;
 d.flags=0x1000|0x800|0x8|0x80000;
 d.filter=L"Обои (*.jpg, *.png, *.bmp, *.mp4, *.wmv)\0*.jpg;*.jpeg;*.png;*.bmp;*.mp4;*.wmv\0Изображения\0*.jpg;*.jpeg;*.png;*.bmp\0Видео\0*.mp4;*.wmv\0";
 d.caption=L"Выбрать файл для обоев";
 if(!GetOpenFileNameW(&d))return 0;
 W *ext=file+d.ext;
 int video=!lstrcmpiW(ext,L"mp4")||!lstrcmpiW(ext,L"wmv");
 if(file[1]!=58||file[2]!=92){warning(L"Выберите файл на локальном диске.");return 0;}
 if(!video&&!photo(file)){warning(L"Не удалось открыть картинку. Выберите JPG, PNG или BMP.");return 0;}
 opt.id=video?5:4;opt.effect=3;lstrcpynW(opt.path,file,512);
 loadPreview();return 1;
}

// MFPlay events are posted back to the UI thread, never handled on decoder threads.
typedef int (*Method)(P,...);
static P player,mf;
static int ready;
#define CALL(p,i,...) ((*(Method**)(p))[i]((p),##__VA_ARGS__))
static int query(P self,U *iid,P *out){
 *out=0;
 if((iid[0]==0&&iid[1]==0&&iid[2]==0xc0&&iid[3]==0x46000000)||
 (iid[0]==0x766c8ffb&&iid[1]==0x4fea5fdb&&iid[2]==0x12b98da2&&iid[3]==0xbd516f99)){
  *out=self;return 0;}
 return (int)0x80004002;
}
static U ref(P self){(void)self;return 2;}
typedef struct {U type;int result;P player;U state;P properties;} Event;
static void media(P self,Event *e){
 (void)self;
 if(e->result<0||e->type==6||e->type==10||e->type==11)
  PostMessageW(mainWin,0x8002,e->result<0?10:e->type,(L)e->player);
}
static P callbacks[4],callbackObj;
static void closeMovie(void){
 if(player){P p=player;player=0;ready=0;CALL(p,38);CALL(p,2);}
}
static int startMovie(W *path){
 if(!mf)mf=LoadLibraryExW(L"mfplay.dll",0,0x800);
 if(!mf)return 0;
 typedef int (*CreatePlayer)(W*,int,U,P,P,P*);
 CreatePlayer create=(CreatePlayer)GetProcAddress(mf,"MFPCreateMediaPlayer");
 callbacks[0]=(P)query;callbacks[1]=callbacks[2]=(P)ref;callbacks[3]=(P)media;callbackObj=callbacks;
 if(!create||create(0,0,0,&callbackObj,wall,&player)<0)return 0;
 P item=0;
 if(CALL(player,14,path,1,(Q)0,&item)<0||!item)return 0;
 int status=CALL(player,16,item);
 CALL(item,2);
 return status>=0;
}
static void stopWallpaper(void){
 active=paused=automatic=0;
 closeMovie();
 if(wall&&IsWindow(wall)){P old=wall;wall=0;DestroyWindow(old);}
 drop(&still);drop(&screenFrame);
 if(host&&IsWindow(host))InvalidateRect(host,0,1);
}
#include "desktop.h"
static int autoPause(void){
 if(current.battery){Byte power[16];if(GetSystemPowerStatus(power)&&power[0]==0)return 1;}
 if(!current.full)return 0;
 P f=GetForegroundWindow();Rect r;
 if(!f||f==mainWin||f==wall||f==host||IsIconic(f)||!GetWindowRect(f,&r))return 0;
 W cls[96]={0};GetClassNameW(f,cls,96);
 if(!lstrcmpiW(cls,L"Progman")||!lstrcmpiW(cls,L"WorkerW")||!lstrcmpiW(cls,L"Shell_TrayWnd"))return 0;
 return r.l<=0&&r.t<=0&&r.r>=sw&&r.b>=sh;
}
static void playState(void){
 if(player&&ready){if(automatic||paused)CALL(player,4);else CALL(player,3);}
 draw(1);
}
static void movieError(void){
 stopWallpaper();draw(1);
 warning(L"Видео не запустилось. Попробуйте локальный MP4 с кодеком H.264. Для видео нужны медиакомпоненты Windows.");
}
static void apply(void){
 if(active&&!dirty)return;
 stopWallpaper();
 if(!desktop()){desktopError();return;}
 current=opt;active=1;dirty=0;automatic=autoPause();sceneTime=elapsed;
 if(current.id==5){
  if(!startMovie(current.path)){movieError();return;}
 }else{
  int w=min(sw,1600),h=max(1,(int)((Q)w*sh/sw));
  if(h>1600){h=1600;w=max(1,(int)((Q)h*sw/sh));}
  still=(Surf){w,h,alloc(w*h*4)};screenFrame=(Surf){w,h,alloc(w*h*4)};
  if(!still.p||!screenFrame.p){stopWallpaper();draw(1);warning(L"Недостаточно памяти для обоев.");return;}
  scale(current.id==4?userImage:scene(current.id),still,0,0,w,h);
  animate(still,screenFrame,current.effect,sceneTime);save();
 }
 if(!SetWindowPos(wall,icons,0,0,0,0,0x53)){
  failure(mode,L"Show",GetLastError());desktopError();return;
 }
 appendText(L"\nПодключено в режиме L");number(mode);
 InvalidateRect(wall,0,0);UpdateWindow(wall);draw(1);
}
static L canvasProc(P hwnd,U msg,Q wp,L lp){
 if(msg==0x14)return 1;
 if(msg==2&&wall==hwnd)wall=0;
 if(msg==0xf){
  Paint paint;P out=BeginPaint(hwnd,&paint);
  if(active&&hwnd==wall){
   if(player){if(ready)CALL(player,32);}
   else if(screenFrame.p){
    Info bi=info(screenFrame.w,screenFrame.h);
    SetStretchBltMode(out,3);
    StretchDIBits(out,0,0,sw,sh,0,0,screenFrame.w,screenFrame.h,screenFrame.p,&bi,0,0xcc0020);
    if(current.clock)clockText(out,sw,sh);
   }
  }
  EndPaint(hwnd,&paint);return 0;
 }
 return DefWindowProcW(hwnd,msg,wp,lp);
}
static void restore(void){
 ShowWindow(mainWin,9);SetForegroundWindow(mainWin);draw(1);
}
static void trayIcon(int add){
 tray.size=sizeof(tray);tray.window=mainWin;tray.id=1;tray.flags=7;
 tray.message=0x8001;tray.icon=icon;lstrcpynW(tray.tip,L"Luma • Живые обои",128);
 inTray=Shell_NotifyIconW(add?0:2,&tray)&&add;
}
static void quit(void){
 manualClose=1;
 stopWallpaper();trayIcon(0);DestroyWindow(mainWin);
}
static void trayMenu(void){
 P m=CreatePopupMenu();
 AppendMenuW(m,0,1,L"Открыть Luma");
 AppendMenuW(m,active?0:1,2,paused?L"Продолжить":L"Пауза");
 AppendMenuW(m,active?0:1,3,L"Отключить обои");
 AppendMenuW(m,0x800,0,0);AppendMenuW(m,0,4,L"Выход");
 Point p;GetCursorPos(&p);SetForegroundWindow(mainWin);
 U choice=TrackPopupMenu(m,0x102,p.x,p.y,0,mainWin,0);DestroyMenu(m);
 if(choice==1)restore();
 if(choice==2){paused=!paused;playState();}
 if(choice==3){stopWallpaper();draw(1);}
 if(choice==4)quit();
}
static void click(int id){
 if(!id)return;
 if(id==16){apply();return;}
 if(id==17){stopWallpaper();draw(1);return;}
 if(id==18){paused=!paused;playState();return;}
 if(id==1&&!browse())return;
 if(id>=2&&id<=5){
  opt.id=id-2;opt.effect=opt.id;
  memset(opt.path,0,sizeof(opt.path));loadPreview();
 }
 if(id==6){
  P menu=CreatePopupMenu();LOOP(5)AppendMenuW(menu,opt.effect==i?8:0,i+1,effect(i));
  Point p={648*uw/WIDTH,191*uh/HEIGHT};ClientToScreen(mainWin,&p);
  int selected=TrackPopupMenu(menu,0x100,p.x,p.y,0,mainWin,0);DestroyMenu(menu);
  if(!selected)return;
  opt.effect=selected-1;
 }
 if(id>=7&&id<=9)opt.speed=id-7;
 if(id>=10&&id<=12)opt.fps=id-10;
 if(id==13)opt.clock=!opt.clock;
 if(id==14)opt.full=!opt.full;
 if(id==15)opt.battery=!opt.battery;
 dirty=1;draw(1);
}
static void tick(void){
 static Q check,nextWall,nextUI,lastWall,lastUI;
 static int interval;
 Q now=GetTickCount64();
 int visible=IsWindowVisible(mainWin)&&!IsIconic(mainWin);
 if(now>=check){
  check=now+750;
  if(active&&(!wall||!IsWindow(wall)||!IsWindow(host))){
   stopWallpaper();restore();
   warning(L"Проводник обновил рабочий стол. Снова нажмите «Применить обои».");
   return;
  }
  if(active){int state=autoPause();if(state!=automatic){automatic=state;playState();}}
 }
 int running=!paused&&!automatic;
 int show=visible&&opt.id<5&&!automatic&&(!paused||dirty||!active);
 int moving=active&&running&&current.id<5;
 int desired=(show&&opt.effect!=4)||(moving&&current.effect!=4)?16:400;
 if(desired!=interval){SetTimer(mainWin,1,desired,0);interval=desired;}
 if(moving&&now>=nextWall){
  int delta=min((int)(now-lastWall),100);lastWall=now;
  sceneTime+=delta*.001f*speed(current.speed);
  animate(still,screenFrame,current.effect,sceneTime);
  InvalidateRect(wall,0,0);
  int step=current.effect==4?1000:1000/fps(current.fps);
  nextWall=nextWall+step>now?nextWall+step:now+step;
 }
 if(show&&now>=nextUI){
  int delta=min((int)(now-lastUI),100);lastUI=now;
  elapsed+=delta*.001f*speed(opt.speed);
  if(active&&!dirty)elapsed=sceneTime;
  draw(0);nextUI=now+(opt.effect==4?1000:55);
 }
}
static L mainProc(P hwnd,U msg,Q wp,L lp){
 if(msg==0x14)return 1;
 if(msg==0x0f){
  Paint paint;P out=BeginPaint(hwnd,&paint);
  if(dc){SetStretchBltMode(out,uw==WIDTH?3:4);StretchBlt(out,0,0,uw,uh,dc,0,0,WIDTH,HEIGHT,0xcc0020);}
  EndPaint(hwnd,&paint);return 0;
 }
 if(msg==0x200||msg==0x202){
  int id=hit((short)lp*WIDTH/uw,(short)(lp>>16)*HEIGHT/uh);
  if(msg==0x202)click(id);
  else{
   SetCursor(id?hand:arrow);
   if(id!=hover){hover=id;draw(1);}
  }
  return 0;
 }
 if(msg==0x100){
  if(wp==13)apply();
  if(wp==0x77&&!(lp&(1<<30))){alternate=!alternate;dirty=1;apply();}
  if(wp==0x70&&!(lp&(1<<30)))MessageBoxW(mainWin,used?trace:L"Выберите сцену и нажмите «Применить обои».",L"Luma 0.2",0x40);
  if(wp==32&&active&&!(lp&(1<<30))){paused=!paused;playState();}
  if(wp>='1'&&wp<='4')click((int)wp-'1'+2);
  return 0;
 }
 if(msg==0x113){tick();return 0;}
 if(msg==0x8001){
  if(lp==0x202)restore();
  if(lp==0x205)trayMenu();
  return 0;
 }
 if(msg==0x8002){
  if(!player||(P)lp!=player)return 0;
  if(wp==10){movieError();return 0;}
  if(wp==6){
   Point sz={0},aspect={0};
   if(CALL(player,25,&sz,&aspect)<0||sz.x<=0||CALL(player,24,1)<0){movieError();return 0;}
   if(aspect.x>0&&aspect.y>0)sz=aspect;
   float ratio=(float)sz.x*sh/(sw*(float)sz.y),crop[4]={0,0,1,1};
   if(ratio>1){crop[0]=(1-1/ratio)*.5f;crop[2]=1-crop[0];}
   else{crop[1]=(1-ratio)*.5f;crop[3]=1-crop[1];}
   CALL(player,27,crop);CALL(player,29,0);ready=1;
   if(!paused&&!automatic&&CALL(player,3)<0){movieError();return 0;}
   save();InvalidateRect(wall,0,0);
  }
  if(wp==11&&ready){
   CALL(player,5);
   if(!paused&&!automatic)CALL(player,3);
  }
  return 0;
 }
 if(msg==0x7e&&active&&wall){
  Point origin={0,0};ScreenToClient(host,&origin);
  sw=GetSystemMetrics(0);sh=GetSystemMetrics(1);
  if(sw>0&&sh>0)SetWindowPos(wall,icons,origin.x,origin.y,sw,sh,0x10);
  InvalidateRect(wall,0,0);return 0;
 }
 if(restartMsg&&msg==restartMsg){trayIcon(1);if(!inTray)restore();return 0;}
 if(msg==16){
  if(!manualClose&&active&&inTray)ShowWindow(hwnd,0);else quit();
  return 0;
 }
 if(msg==2){PostQuitMessage(0);return 0;}
 return DefWindowProcW(hwnd,msg,wp,lp);
}
static P makeIcon(void){
 static Byte mask[128];static U data[32*32];
 LOOP(32*32){
  int x=i%32,y=i/32;
  int p=x+y/2-12;
  data[i]=0xff101523;
  if(y>=6&&y<=25&&p>=0&&p<19&&p%7<5)
   data[i]=0xff000000|(p<7?0x918cff:p<14?0x5dc7ff:MINT);
 }
 return CreateIcon(app,32,32,1,32,mask,(Byte*)data);
}
void start(void){
 if(FindWindowW(L"LumaControlPanel1",0)){
  warning(L"Открыта старая версия Luma. Закройте её через значок у часов → «Выход», затем откройте Luma 0.2.");ExitProcess(0);
 }
 P prev=FindWindowW(L"LumaControlPanel2",0);
 if(prev){ShowWindow(prev,9);SetForegroundWindow(prev);ExitProcess(0);}
 CoInitializeEx(0,2);
 struct {U version;P callback;int bg,codecs;} startup={1,0,0,0};
 GdiplusStartup(&gdip,&startup,0);
 app=GetModuleHandleW(0);arrow=LoadCursorW(0,(P)32512);hand=LoadCursorW(0,(P)32649);
 icon=makeIcon();if(!icon)icon=LoadIconW(0,(P)32512);
 Class ctrl={3,mainProc,0,0,app,icon,arrow,0,0,L"LumaControlPanel2"};
 Class canvas={3,canvasProc,0,0,app,0,0,0,0,L"LumaCanvas1"};
 if(!RegisterClassW(&ctrl)||!RegisterClassW(&canvas)){warning(L"Ошибка регистрации окна.");ExitProcess(1);}
 Rect work={0,0,GetSystemMetrics(0),GetSystemMetrics(1)};SystemParametersInfoW(48,0,&work,0);
 int aw=work.r-work.l,ah=work.b-work.t;
 uw=max(320,min(WIDTH,min(aw-30,(ah-56)*WIDTH/HEIGHT)));uh=uw*HEIGHT/WIDTH;
 Rect r={0,0,uw,uh};U style=0xca0000;
 AdjustWindowRectEx(&r,style,0,0);winW=r.r-r.l;winH=r.b-r.t;
 mainWin=CreateWindowExW(0,ctrl.name,L"Luma 0.2  •  Живые обои",style,work.l+(aw-winW)/2,work.t+(ah-winH)/2,winW,winH,0,0,app,0);
 if(!mainWin){warning(L"Не удалось создать окно.");ExitProcess(1);}
 dc=CreateCompatibleDC(0);Info bi=info(WIDTH,HEIGHT);P buf=0;
 bitmap=CreateDIBSection(dc,&bi,0,&buf,0,0);
 if(!dc||!bitmap||!buf){warning(L"Ошибка создания буфера экрана.");ExitProcess(1);}
 oldBmp=SelectObject(dc,bitmap);
 ui=(Surf){WIDTH,HEIGHT,buf};cover=(Surf){PW,PH,back};preview=(Surf){PW,PH,front};
 LOOP(4){thumb[i]=(Surf){133,75,small[i]};scale(scene(i),thumb[i],0,0,133,75);}
 settings();loadPreview();draw(1);
 restartMsg=RegisterWindowMessageW(L"TaskbarCreated");trayIcon(1);
 ShowWindow(mainWin,5);UpdateWindow(mainWin);
 SetTimer(mainWin,1,16,0);
 Message msg;while(GetMessageW(&msg,0,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 stopWallpaper();drop(&userImage);
 SelectObject(dc,oldBmp);DeleteObject(bitmap);DeleteDC(dc);
 if(gdip)GdiplusShutdown(gdip);
 CoUninitialize();ExitProcess(0);
}
