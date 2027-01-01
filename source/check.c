#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>
#include <locale.h>
#include <string.h>
#include <assert.h>
#include "render.h"
#include "ui.h"
static U pixels[WIDTH*HEIGHT];
typedef void *P;
typedef struct {double x,y,w,h,dx,dy;} Ext;
P cairo_image_surface_create_for_data(void*,int,int,int,int);
P cairo_create(P);
void cairo_set_source_rgb(P,double,double,double),cairo_set_font_size(P,double),cairo_select_font_face(P,char*,int,int),cairo_text_extents(P,char*,Ext*),cairo_move_to(P,double,double),cairo_show_text(P,char*),cairo_destroy(P),cairo_surface_destroy(P);
static void label(int x,int y,int w,int h,W *str,int size,U col,int weight,int center){
 char buf[1024]={0};wcstombs(buf,str,1023);
 P fs=cairo_image_surface_create_for_data(ui.p,1,WIDTH,HEIGHT,4*WIDTH),c=cairo_create(fs);
 cairo_select_font_face(c,"Open Sans",0,weight>=600);
 cairo_set_font_size(c,size*.93);cairo_set_source_rgb(c,(col>>16)/255.,((col>>8)&255)/255.,(col&255)/255.);
 Ext e;cairo_text_extents(c,buf,&e);if(e.w>w+2)fprintf(stderr,"wide: %s %f > %d\n",buf,e.w,w);
 cairo_move_to(c,x+(center?(w-e.dx)*.5:0),y+h*.5+size*.33);
 cairo_show_text(c,buf);cairo_destroy(c);cairo_surface_destroy(fs);
}
static U art[4][1280*720];
int main(int argc,char **argv){
 setlocale(LC_ALL,"");
 ui=(Surf){WIDTH,HEIGHT,pixels};preview=(Surf){PW,PH,front};cover=(Surf){PW,PH,back};
 Surf src[4];
 LOOP(4){char path[32];sprintf(path,"scene%d.bin",i);FILE *f=fopen(path,"rb");assert(f&&fread(art[i],4,1280*720,f)==1280*720);fclose(f);src[i]=(Surf){1280,720,art[i]};thumb[i]=(Surf){133,75,small[i]};scale(src[i],thumb[i],0,0,133,75);}
 if(argc>1){
  static U result[1280*720];Surf out={1280,720,result};
  LOOP(4){for(int j=0;j<72;j++){animate(src[i],out,i,j/24.f);fwrite(result,4,1280*720,stdout);}}return 0;
 }
 for(int id=0;id<=5;id++){
  opt.effect=opt.id=id;scale(src[id%4],cover,0,0,PW,PH);
  panel(.4f);if(!id)fwrite(pixels,4,WIDTH*HEIGHT,stdout);
  assert(hit(800,32)==1); assert(hit(666,490)==16);
  assert(hit(670,230)==(id==5?0:7));
  LOOP(4)assert(hit(66+i*147,476)==i+2);
 }
}
