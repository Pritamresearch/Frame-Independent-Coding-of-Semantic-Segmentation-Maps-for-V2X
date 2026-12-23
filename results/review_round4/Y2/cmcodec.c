/* Y2: context-mixing label-map codec with a real bitstream. Trained offline, then frozen; no state is carried between frames.
   mode 0: spatial contexts; 1: + co-located previous frame; 2: + 32x32 block motion-compensated previous frame (motion coded in the stream).
   Encoder and decoder share codeframe(); in decoding, the current map is unknown (overwritten with 0xFF) and rebuilt.
   Usage: cmcodec K mode test_scene train_stride   -> CSV rows on stdout: K,mode,scene,cam,frame,bits,motion_bits,ok,enc_ms,dec_ms */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <time.h>
#include <sys/mman.h>
#include <fcntl.h>
#define H 450
#define W 800
#define P 24
#define SW (W+2*P)
#define SH (H+2*P)
#define TB 22
#define NC 14
#define NF 32
#define NSEL 4096
typedef uint8_t u8; typedef uint32_t u32; typedef uint64_t u64;
static int K,LB; static u8 cur[SH*SW],org[SH*SW],ref[SH*SW],mc[SH*SW],work[SH*SW]; typedef struct{uint16_t p,n;}Sl; static Sl*T[NC];
static float WT[3][NSEL][NF] __attribute__((aligned(64))); static double U[8*8][8]; static Sl MV[64]; static float st[4096];
/* arithmetic coder, 64-bit, 24-bit probabilities */
enum{TRAIN,ENC,DEC}; static int dir; static u64 x1,x2,xx; static u8 bs[4<<20]; static long bp; static double tbits;
static void cstart(void){x1=0;x2=~0ull;bp=0;if(dir==DEC){xx=0;for(int i=0;i<8;i++)xx=xx<<8|bs[bp++];}}
static inline int cbit(int bit,double p1){ u32 q=(u32)(p1*16777216.0); if(q<256)q=256; if(q>16777216-256)q=16777216-256;
  if(dir==TRAIN)return bit; u64 m=x1+(x2-x1)/16777216*q; if(dir==DEC)bit=xx<=m; if(bit)x2=m;else x1=m+1;
  while(!((x1^x2)>>56)){ if(dir==ENC)bs[bp++]=x2>>56; else xx=xx<<8|bs[bp++]; x1<<=8;x2=x2<<8|255; } return bit; }
static void cend(void){ if(dir==ENC){ bs[bp++]=(x1>>56)+1; memset(bs+bp,0,16);} }
static inline float sq(float x){ if(x>11)x=11; if(x<-11)x=-11; return 1.f/(1.f+expf(-x)); }
static inline u64 mx(u64 h,u64 v){ h^=v+0x9E3779B97F4A7C15ull+(h<<6)+(h>>2); return h*0xD6E8FEB86659FD93ull; }
static void pad(u8*b){ for(int y=P;y<P+H;y++){memset(b+y*SW,b[y*SW+P],P);memset(b+y*SW+P+W,b[y*SW+P+W-1],P);} for(int y=0;y<P;y++){memcpy(b+y*SW,b+P*SW,SW);memcpy(b+(P+H+y)*SW,b+(P+H-1)*SW,SW);} }
static void load(u8*b,const u8*s){ for(int y=0;y<H;y++)for(int x=0;x<W;x++)b[(y+P)*SW+P+x]=s[y*W+x]-1; pad(b); }
static int sbit(int bit,int c){ double p=MV[c].p/65536.0; bit=cbit(bit,p); if(dir==TRAIN){int n=MV[c].n;float r=1.f/(n+1.6f);if(r<1/200.f)r=1/200.f;int q=MV[c].p+(int)(((bit?65535:0)-(int)MV[c].p)*r);MV[c].p=q<64?64:q>65471?65471:q;if(n<255)MV[c].n++;} return bit; }
static int sint(int v,int c){ if(!sbit(v!=0,c))return 0; int a=abs(v),s=v<0; s=sbit(s,c+1); int k=0; if(dir!=DEC){while((a>>(k+1)))k++;} int i=0; while(sbit(i<k,c+2+(i<6?i:6)))i++; k=i; int r=1; for(int b=k-1;b>=0;b--)r=r<<1|sbit((a>>b)&1,c+10+(b<4?b:4)); return s?-r:r; }
static double mvb(int v){v=abs(v);int k=1;while(v){k+=2;v>>=1;}return k;}
static void motion(void){ const int B=32,R=20; const double L=0.10; for(int by=0;by<H;by+=B){ int px=0,py=0; for(int bx=0;bx<W;bx+=B){ int h=by+B>H?H-by:B,w=bx+B>W?W-bx:B,vx=px,vy=py;
   u8 q=ref[(by+P)*SW+P+bx]; int uni=1; for(int y=0;y<h&&uni;y++)for(int x=0;x<w;x++)if(ref[(by+y+P)*SW+P+bx+x]!=q){uni=0;break;}
   if(dir!=DEC){ double bc=1e9; for(int pass=0;pass<2;pass++)for(int dy=pass?-R:py;dy<=(pass?R:py);dy++)for(int dx=pass?-R:px;dx<=(pass?R:px);dx++){ if(pass&&bc<3)break; if(by+dy<-P||by+h+dy>H+P||bx+dx<-P||bx+w+dx>W+P)continue; double sd=(dx!=px||dy!=py)?1+mvb(dx-px)+mvb(dy-py):0; if(sd>=bc)continue; int e=0; double lim=(bc-sd)/L;
       for(int y=0;y<h&&e<lim;y++){u8*a=cur+(by+y+P)*SW+P+bx,*r=ref+(by+y+dy+P)*SW+P+bx+dx;int z=0;for(int x=0;x<w;x++)z+=a[x]!=r[x];e+=z;} if(sd+L*e<bc){bc=sd+L*e;vx=dx;vy=dy;} } }
   int ch=sbit(vx!=px||vy!=py,uni); if(ch){vx=px+sint(vx-px,2);vy=py+sint(vy-py,20);}else{vx=px;vy=py;} px=vx;py=vy;
   for(int y=0;y<h;y++)memcpy(mc+(by+y+P)*SW+P+bx,ref+(by+y+vy+P)*SW+P+bx+vx,w); } } pad(mc); }
#define C_(dy,dx) (u64)c[(dy)*SW+(dx)]
#define R_(dy,dx) (u64)r[(dy)*SW+(dx)]
static long mvbytes;
static void codeframe(int mode){ u8*RF=ref; if(mode==2){motion();RF=mc;} mvbytes=bp; memset(work,0,sizeof work);
 for(int y=0;y<H;y++){ u8*o=work+(y+P)*SW+P; if(y)memset(o-P,o[-SW],P);
  for(int x=0;x<W;x++){ u8*c=o+x; int sym=dir==DEC?0:cur[(y+P)*SW+P+x]; int w1=C_(0,-1),n=C_(-1,0),nw=C_(-1,-1),ne=C_(-1,1),ww=C_(0,-2),nn=C_(-2,0),nne=C_(-2,1),nnw=C_(-2,-1),nee=C_(-1,2),nww=C_(-1,-2); u8*r=RF+(y+P)*SW+P+x;
   int uS=(w1==n&&w1==nw&&w1==ne&&w1==ww&&w1==nn&&w1==nne&&w1==nnw&&w1==nee&&w1==nww),uT=1; if(mode)for(int a=-2;a<=2&&uT;a++)for(int b=-2;b<=2;b++)if(r[a*SW+b]!=w1){uT=0;break;}
   if(uS&&uT){ double*u=U[w1*8+y*8/H],t=0;for(int i=0;i<K;i++)t+=u[i]; if(dir==TRAIN){u[sym]++;} else { if(cbit(sym==w1,u[w1]/t))sym=w1; else {t-=u[w1];int i,l=w1==K-1?K-2:K-1;for(i=0;i<l;i++){if(i==w1)continue;if(cbit(sym==i,u[i]/t))break;t-=u[i];}sym=i;} } c[0]=sym;continue; }
   u64 h[NC];int k=0; u64 s4=w1|n<<3|nw<<6|ne<<9; u64 s10=s4|(u64)ww<<12|(u64)nn<<15|(u64)nne<<18|(u64)nnw<<21|(u64)nee<<24|(u64)nww<<27;
   u64 s16=s10|C_(0,-3)<<30|C_(-1,3)<<33|C_(-1,-3)<<36|C_(-2,2)<<39|C_(-2,-2)<<42|C_(-3,0)<<45; u64 s24=mx(s16,C_(-3,-1)|C_(-3,1)<<3|C_(-3,2)<<6|C_(-3,-2)<<9|C_(-2,3)<<12|C_(-2,-3)<<15|C_(-1,4)<<18|C_(-1,-4)<<21);
   h[k++]=s4;h[k++]=s10;h[k++]=s16;h[k++]=s24; u64 row=0;for(int a=-7;a<=7;a++)row=row<<3|C_(-1,a);h[k++]=row<<3|w1; u64 r2=0;for(int a=-6;a<=6;a++)r2=r2<<3|C_(-2,a);h[k++]=mx(mx(row,r2),w1);
   u64 col=0;for(int a=1;a<=7;a++)col=mx(col,C_(-a,-1)|C_(-a,0)<<3|C_(-a,1)<<6|(a<5?C_(0,-a):0)<<9);h[k++]=col;
   if(mode){ u64 p0=R_(0,0),p5=p0|R_(0,1)<<3|R_(1,0)<<6|R_(0,-1)<<9|R_(-1,0)<<12,p9=p5|R_(-1,-1)<<15|R_(-1,1)<<18|R_(1,-1)<<21|R_(1,1)<<24,p25=0;for(int a=-2;a<=2;a++){u64 z=0;for(int b=-2;b<=2;b++)z=z<<3|R_(a,b);p25=mx(p25,z);}
     u64 f1=0,f2=0;for(int a=0;a<=5;a++)f1=f1<<3|R_(0,a);for(int a=-3;a<=3;a++)f1=f1<<3|R_(1,a);for(int a=-2;a<=2;a++)f2=f2<<3|R_(3,a); u64 ag=(w1==R_(0,-1))|(n==R_(-1,0))<<1|(nw==R_(-1,-1))<<2|(ne==R_(-1,1))<<3|(ww==R_(0,-2))<<4|(nn==R_(-2,0))<<5|(nee==R_(-1,2))<<6;
     h[k++]=s4|p5<<12;h[k++]=mx(s10,p9);h[k++]=mx(s4,p25);h[k++]=mx(s16,p5);h[k++]=ag|p9<<8|(u64)w1<<40|(u64)n<<44;h[k++]=mx(mx(f1,f2),s4);h[k++]=mx(mx(s24,p25),1); }
   int ord[8],m=0,seen=0,cand[5]={mode?r[0]:w1,w1,n,ne,nw}; for(int i=0;i<5;i++)if(!(seen>>cand[i]&1)){seen|=1<<cand[i];ord[m++]=cand[i];} for(int i=0;i<K;i++)if(!(seen>>i&1))ord[m++]=i;
   int ag2=mode?((w1==r[-1])|(n==r[-SW])<<1|(ne==r[-SW+1])<<2|uS<<3|uT<<4):uS<<3; int sh=(w1==n)|(n==ne)<<1|(n==nw)<<2|(w1==ww)<<3|(n==nn)<<4|(ne==nee)<<5; int j;
   for(j=0;j<K-1;j++){ float X[NF] __attribute__((aligned(64)))={0}; Sl*S[NC]; u64 tag=ord[j]+8*(j?ord[0]+1:0)+128*(u64)j; for(int i=0;i<k;i++){S[i]=T[i]+(mx(mx(h[i]+1,i*77),tag)>>(64-TB));__builtin_prefetch(S[i]);}
     for(int i=0;i<k;i++){int cn=S[i]->n;if(!cn)continue;int p=S[i]->p;float cf=cn>=30?1.f:cn/(cn+1.5f);X[2*i]=st[p>>4]*cf;X[2*i+1]=(p/65536.f-0.5f)*2*cf;} X[2*k]=0.4f;
     int sel[3]={j*64+ag2*2+(ord[0]==w1),j*64+sh,(j*8+ord[0])*8+w1}; float q=0,pr[3]; for(int s=0;s<3;s++){float d=0;float*w=WT[s][sel[s]];for(int i=0;i<NF;i++)d+=w[i]*X[i];if(d>11)d=11;if(d<-11)d=-11;pr[s]=d;q+=d;} float p1=sq(q/3);
     int bit=cbit(sym==ord[j],p1); if(dir==TRAIN){ for(int s=0;s<3;s++){float e=(bit-sq(pr[s]))*0.004f;float*w=WT[s][sel[s]];for(int i=0;i<NF;i++)w[i]+=e*X[i];} for(int i=0;i<k;i++){int cn=S[i]->n,p=S[i]->p;float rt=1.f/(cn+1.6f);if(rt<1/250.f)rt=1/250.f;p+=((bit?65535:0)-p)*rt;S[i]->p=p<16?16:p>65519?65519:p;if(cn<250)S[i]->n=cn+1;} }
     if(bit)break; }
   sym=ord[j]; c[0]=sym; }
  memset(o+W,o[W-1],P); if(y==0)for(int a=1;a<=P;a++)memcpy(work+(P-a)*SW,work+P*SW,SW); } }
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static const char*SC[10]={"0061","0103","0553","0655","0757","0796","0916","1077","1094","1100"};
int main(int ac,char**v){ K=atoi(v[1]);int mode=atoi(v[2]),ts=atoi(v[3]),stp=atoi(v[4]); int maxt=ac>5?atoi(v[5]):100;
 for(int i=0;i<4096;i++){double p=(i+.5)/4096;st[i]=log(p/(1-p));} for(int i=0;i<NC;i++){T[i]=malloc(sizeof(Sl)<<TB);for(int j=0;j<1<<TB;j++)T[i][j]=(Sl){32768,0};} for(int i=0;i<64;i++)MV[i]=(Sl){32768,0};
 for(int s=0;s<3;s++)for(int a=0;a<NSEL;a++)for(int i=0;i<2*NC;i+=2)WT[s][a][i]=mode?0.12f:0.2f; for(int a=0;a<64;a++)for(int i=0;i<8;i++)U[a][i]=(a/8==i)?1000:0.05;
 u8*D[10];for(int s=0;s<10;s++){char f[90];sprintf(f,"/home/claude/w/scene-%s%s.raw",SC[s],K==8?"_k8":"");int g=open(f,O_RDONLY);D[s]=mmap(0,600ul*H*W,PROT_READ,MAP_SHARED,g,0);if(D[s]==MAP_FAILED)return 1;}
 dir=TRAIN; for(int t=1;t<100;t+=stp)for(int c=0;c<6;c++)for(int s=0;s<10;s++)if(s!=ts){u8*m=D[s]+(c*100l+t)*H*W;load(cur,m);load(ref,m-H*W);codeframe(mode);}
 long used=0;for(int i=0;i<NC;i++)for(int j=0;j<1<<TB;j++)used+=T[i][j].n>0; fprintf(stderr,"K%d mode%d scene-%s used_slots %ld\n",K,mode,SC[ts],used);
 for(int c=0;c<6;c++)for(int t=mode?1:0;t<maxt;t++){ u8*m=D[ts]+(c*100l+t)*H*W; load(cur,m); if(t)load(ref,m-H*W); memcpy(org,cur,sizeof cur); double a=now(); dir=ENC;cstart();codeframe(mode);cend();double b=now(); long n=bp,mb=mode==2?mvbytes:0; memset(cur,0xFF,sizeof cur); memset(mc,0xFF,sizeof mc); memset(bs+n,0,64); dir=DEC;cstart();codeframe(mode);double d=now(); int ok=1;for(int y=P;y<P+H&&ok;y++)ok=!memcmp(work+y*SW+P,org+y*SW+P,W);
   printf("%d,%d,scene-%s,%d,%d,%ld,%ld,%d,%.1f,%.1f\n",K,mode,SC[ts],c,t,n*8,mb*8,ok,b-a,d-b); } }
