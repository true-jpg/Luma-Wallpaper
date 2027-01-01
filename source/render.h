typedef unsigned int U;
typedef unsigned long long Q;
typedef __WCHAR_TYPE__ W;
typedef unsigned char Byte;
typedef struct { int w,h; U *p; } Surf;
#define S(x,y) (s.p[(y)*s.w+(x)])
#define LOOP(n) for(int i=0;i<(n);i++)
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int clamp(int x,int a,int b){return min(max(x,a),b);}
static U mix(U a,U b,int q){
 U m=0xff00ff, n=0xff00;
 return (((a&m)*(256-q)+(b&m)*q)>>8&m) | (((a&n)*(256-q)+(b&n)*q)>>8&n);
}
static U hash(U a){a^=a>>16;a*=0x7feb352d;a^=a>>15;a*=0x846ca68b;return a^(a>>16);}
static float rnd(U n){return (hash(n)&65535)/65536.f;}
static float frac(float f){return f-(int)f+(f<(int)f);}
static float wave(float t){
 float u=frac(t)*2-1;
 float a=4*u*(1-(u<0?-u:u));
 return a*(0.775f+0.225f*(a<0?-a:a));
}
static void rect(Surf s,int x,int y,int w,int h,U c){
 for(int j=max(y,0);j<min(y+h,s.h);j++)for(int k=max(x,0);k<min(x+w,s.w);k++)S(k,j)=c;
}
static void dot(Surf s,float x,float y,float r,U c,int opacity,int soft){
 if(r<.55f)r=.55f;
 float rr=r*r, inv=1/rr;
 for(int j=max(0,(int)(y-r));j<=min(s.h-1,(int)(y+r));j++)
 for(int k=max(0,(int)(x-r));k<=min(s.w-1,(int)(x+r));k++){
  float d=((x-k)*(x-k)+(y-j)*(y-j))*inv;
  if(d<1){int q=soft?(int)(opacity*(1-d)*(1-d)):min(opacity,(int)(opacity*(1-d)*r));
   S(k,j)=mix(S(k,j),c,q);}
 }
}
static void scale(Surf src,Surf s,int x0,int y0,int w,int h){
 float ratio=src.w/(float)w; if(src.h/(float)h<ratio)ratio=src.h/(float)h;
 float dx=(src.w-w*ratio)*.5f,dy=(src.h-h*ratio)*.5f;
 for(int y=0;y<h;y++){
  float v=dy+y*ratio;int j=clamp((int)v,0,src.h-1),k=min(j+1,src.h-1);
  int b=clamp((int)((v-j)*256),0,256);
  for(int x=0;x<w;x++){
   float u=dx+x*ratio;int i=clamp((int)u,0,src.w-1),l=min(i+1,src.w-1);
   int a=clamp((int)((u-i)*256),0,256);
   S(x0+x,y0+y)=mix(mix(src.p[j*src.w+i],src.p[j*src.w+l],a),mix(src.p[k*src.w+i],src.p[k*src.w+l],a),b);
  }
 }
}
// A cached background and a separate front buffer keep every particle independent.
static void animate(Surf bg,Surf s,int fx,float t){
 __builtin_memcpy(s.p,bg.p,(Q)s.w*s.h*4);
 float k=s.w/1280.f;
 if(fx==0){
  // Rain in several depth planes. Each drop has a fixed trajectory.
  LOOP(1280){
   float z=rnd(i+5),u=rnd(i+8994)+t*(.54f+z*.75f);
   float v=frac(u),y=v*(s.h+64)-25,x=frac(rnd(i+11005)-.103f*v+.37f*(int)u)*s.w;
   int n=2+(int)((4+z*z*25)*k);
   U col=i%4?0xb7eaff:0xffa4ef;
   for(int j=0;j<n;j++){
    int a=(int)(x+.18f*j),b=(int)y-j;
    if((U)a<(U)s.w&&(U)b<(U)s.h)S(a,b)=mix(S(a,b),col,(int)((38+z*z*82)*(n-j)/n));
   }
  }
  LOOP(46){
   float x=rnd(i+144)*s.w,y=(.51f+.49f*rnd(i+700))*s.h;
   float z=frac(t*1.6f+rnd(i+801));
   if(z<.42f)for(int j=-8;j<9;j++)dot(s,x+j*k*z*3,y+z*z*j*j*.1f*k,k*1.15f,0xacebff,(int)(130-300*z),0);
  }
 }else if(fx==1){
  LOOP(310){
   float z=rnd(i+4),x=frac(1+rnd(i+39)+t*(.013f+z*.018f)+wave(t*.12f+rnd(i+445))*.02f);
   float y=frac(rnd(i+760)+t*(.033f+z*.103f));
   dot(s,x*s.w,y*s.h,k*(1.15f+z*z*4.2f)+.6f,0xebfcff,(int)(110+z*140),z>.85f);
  }
 }else if(fx==2){
  LOOP(94){
   float z=rnd(i+458),a=rnd(i+660)+t*(.25f+z*.25f);
   float x=s.w*frac(1+rnd(i+45)+t*(.025f+.04f*z)+wave(a)*.021f),y=s.h*frac(rnd(i+299)+t*(.034f+.048f*z)+.011f*wave(a+.2f));
   float r=(1.8f+z*4.5f)*k,dx=wave(a)*r,dy=wave(a+.25f)*r;
   U col=i%3==0?0xff7850:(i%3==1?0xffc478:0xffdec6);
   for(int j=-3;j<=3;j++)dot(s,x+dx*j/3,y+dy*j/3,r*(.5f+.18f*wave(2*a))*(1-.055f*j*j)+.54f,col,144,0);
  }
 }else if(fx==3){
  LOOP(125){
   float d=rnd(i+753),a=wave(t*(.14f+d*.17f)+rnd(i+83))*.5f+.5f;
   float x=s.w*frac(1+rnd(i+342)+.04f*wave(t*.09f+d)),y=s.h*frac(1+rnd(i+653)-t*(.01f+.02f*d)+wave(t*.18f+d)*.015f);
   float r=(1+d*2.7f)*k;
   dot(s,x,y,r*6,0xeaff56,(int)(90*a),1);dot(s,x,y,r+.65f,0xffffac,(int)(253*a),0);
  }
 }
}
