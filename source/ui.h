#define WIDTH 962
#define HEIGHT 608
#define PW 576
#define PH 324
#define WHITE 0xf1f4fc
#define MUTED 0xa2abc1
#define MINT 0x69edcc
#define DARK 0x0d1019
#define PANEL 0x171c29
#define LINE 0x2a3244
#define BLACK 0x0a2522
typedef struct {int id,effect,speed,fps,clock,full,battery; W path[512];} Options;
static Options opt={0,0,1,1,0,1,0,{0}},current;
static int active,paused,automatic,hover,dirty;
static U back[PW*PH],front[PW*PH],small[4][133*75];
static Surf ui,preview,cover,thumb[4];
static float elapsed;
static W *filename(W *p){ W *t=p;while(*p){if(*p==92||*p==47)t=p+1;p++;}return t; }
static W *title(int id){
 switch(id){case 0:return L"Неоновый Токио";case 1:return L"Полярная ночь";case 2:return L"Закат у Фудзи";case 3:return L"Тайный сад";case 4:return L"Моё фото";default:return L"Моё видео";}
}
static W *effect(int i){switch(i){case 0:return L"Дождь";case 1:return L"Снег";case 2:return L"Лепестки";case 3:return L"Светлячки";default:return L"Без эффекта";}}
static int fps(int i){return i==0?15:i==1?24:30;}
static float speed(int i){return i==0?.5f:i==1?1.f:1.5f;}
static void label(int x,int y,int w,int h,W *str,int size,U color,int weight,int center);
static void box(int x,int y,int w,int h,int r,U c){
 Surf s=ui;
 for(int j=0;j<h;j++){
  int dy=r-1-min(j,h-1-j),u=0;
  if(dy>0)while((r-u)*(r-u)+dy*dy>r*r)u++;
  for(int a=u;a<w-u;a++)S(x+a,y+j)=c;
 }
}
static void pic(Surf src,int x,int y,int r){
 Surf s=ui;
 for(int j=0;j<src.h;j++){
  int dy=r-1-min(j,src.h-1-j),a=0;
  if(dy>0)while((r-a)*(r-a)+dy*dy>r*r)a++;
  __builtin_memcpy(&S(x+a,y+j),&src.p[j*src.w+a],(src.w-2*a)*4);
 }
}
static void line(float x,float y,float a,float b,float w,U c){
 int steps=max((int)__builtin_fabsf(a-x),(int)__builtin_fabsf(b-y))*2+1;
 for(int i=0;i<=steps;i++)dot(ui,x+(a-x)*i/steps,y+(b-y)*i/steps,w,c,256,0);
}
static void toggle(int x,int y,int on,int id){
 box(x,y,38,21,10,on?MINT:hover==id?0x57617a:0x394358);
 dot(ui,x+(on?27:10),y+10,7.8f,on?BLACK:WHITE,256,0);
}
static void segment(int x,int y,int id,int on,W *str){
 int sel=id==hover;
 box(x,y,86,33,7,on?(sel?0x305255:0x244047):sel?0x333e54:0x202738);
 label(x,y,86,33,str,15,on?MINT:WHITE,on?650:400,1);
}
static int inside(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}
static int hit(int x,int y){
 if(inside(x,y,776,17,160,40))return 1;
 LOOP(4)if(inside(x,y,24+147*i,457,138,109))return i+2;
 if(opt.id!=5){
  if(inside(x,y,648,154,270,37))return 6;
  LOOP(3){
   if(inside(x,y,648+92*i,226,86,33))return 7+i;
   if(inside(x,y,648+92*i,294,86,33))return 10+i;
  }
  if(inside(x,y,648,345,270,34))return 13;
 }
 if(inside(x,y,648,383,270,34))return 14;
 if(inside(x,y,648,421,270,34))return 15;
 if(inside(x,y,648,475,270,46))return 16;
 if(active&&inside(x,y,648,529,270,36))return 17;
 if(active&&inside(x,y,472,568,130,35))return 18;
 return 0;
}
static void showPreview(float time){
 Surf s=preview;
 animate(cover,s,opt.effect,time);
 if(opt.id==5){rect(s,0,0,PW,PH,0x151f33);dot(s,PW/2,PH/2-20,155,0x1e6f73,136,1);}
 for(int y=PH-127;y<PH;y++){
  int b=y-PH+127;
  for(int x=0;x<PW;x++)S(x,y)=mix(S(x,y),0x060918,b*235/127);
 }
 pic(s,26,82,16);
 int live=active&&!dirty&&!paused&&!automatic;
 box(43,99,live?125:114,27,13,0x101a2b);
 dot(ui,58,112,4,live?MINT:0xb6bfff,256,0);
 label(69,99,110,27,live?L"НА ЭКРАНЕ":L"ПРОСМОТР",12,WHITE,650,0);
 if(opt.id==5){
  for(int j=0;j<20;j++)rect(ui,302+j,204+j*2/3,1,28-j*4/3,MINT);
  label(58,234,510,32,L"Видео запустится после применения",17,WHITE,500,1);
 }
 label(48,328,540,41,title(opt.id),31,WHITE,700,0);
 label(49,368,526,22,opt.id>=4?filename(opt.path):opt.id==0?L"Япония   /   Огни большого города":opt.id==1?L"Норвегия   /   Северное сияние":opt.id==2?L"Япония   /   Осенний вечер":L"Тропики   /   Лесной водопад",15,0xd3dbed,400,0);
}
static void panel(float time){
 Surf s=ui;rect(s,0,0,WIDTH,HEIGHT,DARK);
 LOOP(3)line(29+i*10,46,41+i*10,24,4.4f,i==0?0x8c86ff:i==1?0x60baff:MINT);
 label(77,12,95,46,L"Luma",28,WHITE,700,0);
 rect(s,169,26,1,22,LINE);
 label(187,15,250,42,L"Живые обои",16,MUTED,400,0);
 box(776,17,160,40,10,hover==1?0x313d52:0x202737);
 line(798,37,810,37,1.3f,MINT);line(804,31,804,43,1.3f,MINT);
 label(823,17,109,40,L"Свой файл",16,WHITE,600,0);
 showPreview(time);
 label(26,415,200,40,L"Коллекция",20,WHITE,650,0);
 label(545,419,60,35,L"4 сцены",14,MUTED,400,0);
 LOOP(4){
  int x=27+i*147,on=i==opt.id;
  if(on||hover==i+2)box(x-4,457,141,83,12,on?MINT:0x69738e);
  box(x-2,459,137,79,10,DARK);
  pic(thumb[i],x,461,8);
  label(x-3,539,139,31,title(i),14,on?MINT:0xc2cbdd,on?600:400,1);
 }
 box(628,82,308,499,16,PANEL);
 label(648,92,270,38,L"Настройки",20,WHITE,650,0);
 if(opt.id!=5){
  label(648,128,270,25,L"Эффект",14,MUTED,400,0);
  box(648,154,270,37,8,hover==6?0x333e54:0x222a3c);
  label(661,154,215,37,effect(opt.effect),16,WHITE,500,0);
  line(892,170,897,175,1.45f,MUTED);line(897,175,902,170,1.45f,MUTED);
  label(648,199,270,24,L"Скорость движения",14,MUTED,400,0);
  label(648,267,270,24,L"Частота кадров",14,MUTED,400,0);
  LOOP(3){
   segment(648+i*92,226,7+i,opt.speed==i,i==0?L"0,5×":i==1?L"1×":L"1,5×");
   segment(648+i*92,294,10+i,opt.fps==i,i==0?L"15 FPS":i==1?L"24 FPS":L"30 FPS");
  }
  rect(s,648,340,270,1,LINE);
  label(648,345,215,34,L"Часы на обоях",15,WHITE,400,0);
  toggle(880,351,opt.clock,13);
 }else{
  label(648,152,270,30,L"Режим видео",18,MINT,600,0);
  label(648,190,270,28,L"Повтор без звука",16,WHITE,400,0);
  label(648,222,270,28,L"Скорость и частота кадров",15,MUTED,400,0);
  label(648,246,270,28,L"зависят от исходного файла.",15,MUTED,400,0);
  label(648,291,270,28,L"Рекомендуется MP4 (H.264)",15,MUTED,400,0);
 }
 label(648,383,225,34,L"Пауза в играх",15,WHITE,400,0);
 label(648,421,225,34,L"Пауза от батареи",15,WHITE,400,0);
 toggle(880,389,opt.full,14);toggle(880,427,opt.battery,15);
 box(648,475,270,46,10,hover==16?0x99ffe5:MINT);
 label(648,475,270,46,active&&!dirty?L"Применено":L"Применить обои",17,BLACK,700,1);
 label(648,529,270,36,active?L"Отключить обои":L"Основной монитор",15,hover==17?WHITE:MUTED,400,1);
 dot(ui,32,585,4.5f,!active?MUTED:paused||automatic?0xffbe72:MINT,256,0);
 label(46,567,414,36,!active?L"Обои отключены":paused?L"На паузе":automatic?L"Автоматическая пауза":title(current.id),14,MUTED,400,0);
 if(active)label(470,568,130,35,paused?L"Продолжить":L"Пауза",15,hover==18?WHITE:MINT,600,1);
}
