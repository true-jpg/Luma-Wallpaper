// One child per attempt. Keep the candidate hidden until its parent and
// stacking order have both been validated. Never modify Explorer windows.
enum { DIRECT=1, REPARENT, NESTED, CLASSIC };
static int alternate,mode,seenView,seenWorker;
static U shellPID;
static P oldHost;
static W trace[460];
static U used;
static void appendText(const W *s){
 while(*s&&used<459)trace[used++]=*s++;
 trace[used]=0;
}
static void number(U value){
 W digits[12];int n=0;
 do{digits[n++]=48+value%10;value/=10;}while(value);
 while(n&&used<459)trace[used++]=digits[--n];
 trace[used]=0;
}
static void failure(int path,const W *step,U err){
 appendText(L"\nL");number(path);appendText(L"  ");appendText(step);
 if(err){appendText(L"  (Windows ");number(err);appendText(L")");}
}
static int fromShell(P win){
 U pid=0;if(!win)return 0;
 GetWindowThreadProcessId(win,&pid);return pid&&pid==shellPID;
}
static int findHost(P h,L unused){
 (void)unused;
 if(!fromShell(h))return 1;
 W cls[64]={0};GetClassNameW(h,cls,64);
 if(lstrcmpiW(cls,L"WorkerW")&&lstrcmpiW(cls,L"Progman"))return 1;
 if(!FindWindowExW(h,0,L"SHELLDLL_DefView",0))return 1;
 seenView=1;
 P target=FindWindowExW(0,h,L"WorkerW",0);
 if(!fromShell(target)||FindWindowExW(target,0,L"SHELLDLL_DefView",0))return 1;
 oldHost=target;seenWorker=1;return 0;
}
static int attach(P parent,P below,int how){
 const U child=0x44000000;
 int layered=below!=0;
 int popup=how==REPARENT;
 Point pt={0,0};
 if(!ScreenToClient(parent,&pt)){failure(how,L"ScreenToClient",GetLastError());return 0;}
 SetLastError(0);
 P w=CreateWindowExW(0x08000080|(layered?0x80000:0),L"LumaCanvas1",L"",
   popup?0x80000000:child,pt.x,pt.y,sw,sh,popup?0:parent,0,app,0);
 if(!w){failure(how,L"CreateWindow",GetLastError());return 0;}
 if(layered&&!SetLayeredWindowAttributes(w,0,255,2)){
  failure(how,L"Layered",GetLastError());goto fail;
 }
 if(popup){
  SetLastError(0);
  if(!SetWindowLongW(w,-16,(int)child)&&GetLastError()){
   failure(how,L"Style",GetLastError());goto fail;
  }
  SetLastError(0);
  if(!SetParent(w,parent)&&GetLastError()){
   failure(how,L"SetParent",GetLastError());goto fail;
  }
 }
 if(GetAncestor(w,1)!=parent){failure(how,L"Parent",0);goto fail;}
 if(!SetWindowPos(w,below,pt.x,pt.y,sw,sh,0x30)){
  failure(how,L"Position",GetLastError());goto fail;
 }
 wall=w;host=parent;icons=below;mode=how;return 1;
fail:
 DestroyWindow(w);return 0;
}
static int desktop(void){
 host=icons=oldHost=0;mode=seenView=seenWorker=0;used=0;trace[0]=0;
 appendText(L"Luma 0.2 — подключение к рабочему столу");
 P prog=FindWindowW(L"Progman",0);
 if(!prog||!GetWindowThreadProcessId(prog,&shellPID)){
  failure(0,L"Progman",0);return 0;
 }
 sw=GetSystemMetrics(0);sh=GetSystemMetrics(1);
 if(sw<=0||sh<=0){failure(0,L"Display",0);return 0;}
 P view=0,worker=0;
 raised=(GetWindowLongW(prog,-20)&0x200000)!=0;
 for(int round=0;round<4;round++){
  Q result=0;
  if(round==0||round==2)
   SendMessageTimeoutW(prog,0x52c,round?0:13,round?0:1,2,450,&result);
  if(round)Sleep(60);
  view=FindWindowExW(prog,0,L"SHELLDLL_DefView",0);
  worker=FindWindowExW(prog,0,L"WorkerW",0);
  if(!fromShell(view))view=0;
  if(!fromShell(worker)||FindWindowExW(worker,0,L"SHELLDLL_DefView",0))worker=0;
  if(view)seenView=1;
  if(worker)seenWorker=1;
  if(view&&worker)break;
  if(!raised||!view){EnumWindows(findHost,0);if(oldHost)break;}
  if(raised&&view&&!alternate&&round==1)break;
 }
 appendText(L"\nСлои R / V / W    ");number(raised);appendText(L" / ");
 number(seenView);appendText(L" / ");number(seenWorker);
 if(alternate&&worker&&attach(worker,0,NESTED))return 1;
 if(oldHost&&attach(oldHost,0,CLASSIC))return 1;
 if(view){
  if(attach(prog,view,DIRECT)||attach(prog,view,REPARENT))return 1;
 }
 if(!alternate&&worker&&attach(worker,0,NESTED))return 1;
 if(!view&&!worker&&!oldHost)failure(0,L"DesktopHost",0);
 return 0;
}
static void desktopError(void){
 stopWallpaper();draw(1);
 appendText(L"\n\nНе удалось применить обои. Пришлите снимок этого окна.");
 warning(trace);
}
