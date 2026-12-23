/* Y1a: SemCM range coder in C, a port of cm_prior_adaptive_encode / cm_compact_temp_adaptive_encode
   (results/review_round2/X2/temporal_cv.py). Every coded frame is decoded and compared.
   Usage: semcm K out.csv
   Columns: K,scene,cam,frame, intra, chain_x2 (counts kept from frame 0, as in X2),
   chain10, chain30 (counts reset to the trained table at every refresh), star10, star30
   (reference = last intra frame, counts start from the trained table of that reference age).
   Refresh frames cost the intra size. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <sys/mman.h>
#include <fcntl.h>
#define H 450
#define W 800
#define N (H*W)
typedef uint8_t u8; typedef int64_t i64;
static int K,CI,CT; static const char*SC[10]={"0061","0103","0553","0655","0757","0796","0916","1077","1094","1100"};
static u8*D[10];
static inline int spat(const u8*m,int r,int c){ int w=c?m[r*W+c-1]-1:0,n=r?m[(r-1)*W+c]-1:0,nw=(r&&c)?m[(r-1)*W+c-1]-1:0;
  if(K==4){int ne=(r&&c<W-1)?m[(r-1)*W+c+1]-1:0; return w|n<<2|nw<<4|ne<<6;} return w|n<<3|nw<<6; }
static void bmap(const u8*p,u8*b){ for(int r=0;r<H;r++)for(int c=0;c<W;c++){u8 v=p[r*W+c];int u=r?r-1:0,d=r<H-1?r+1:H-1,l=c?c-1:0,q=c<W-1?c+1:W-1; b[r*W+c]=p[u*W+c]!=v||p[d*W+c]!=v||p[r*W+l]!=v||p[r*W+q]!=v;} }
static inline int temp(const u8*m,const u8*p,const u8*b,int r,int c){ int s=spat(m,r,c); u8 v=p[r*W+c]; int mw=c&&v==m[r*W+c-1],mn=r&&v==m[(r-1)*W+c]; return s|(mw|mn<<1|b[r*W+c]<<2)*CI; }
typedef struct{int*c;int*t;int n;}Tab; static Tab newt(int n){Tab t={malloc(n*K*4),malloc(n*4),n};return t;} static void cpy(Tab a,Tab b){memcpy(a.c,b.c,b.n*K*4);memcpy(a.t,b.t,b.n*4);}
#define TOP (1<<24)
#define BOT (1<<16)
static u8 buf[2*N+4096];
static void upd(int*c,int*t,int s){ c[s]++; if(++*t>=16384){int z=0;for(int i=0;i<K;i++){c[i]=(c[i]+1)>>1;z+=c[i];}*t=z;} }
static int enc(const u8*m,const u8*p,const u8*b,Tab T){ i64 low=0,rg=0xFFFFFFFF;int o=0; for(int r=0;r<H;r++)for(int c=0;c<W;c++){int x=p?temp(m,p,b,r,c):spat(m,r,c),s=m[r*W+c]-1;int*cc=T.c+x*K;i64 tot=T.t[x],a=0;for(int i=0;i<s;i++)a+=cc[i];i64 e=a+cc[s];
   i64 cl=a*16384/tot,ch=e*16384/tot;if(ch<=cl)ch=cl+1;if(ch>16384)ch=16384;i64 st=rg/16384;low+=cl*st;rg=(ch-cl)*st;upd(cc,T.t+x,s);
   for(;;){ if((low^(low+rg))<TOP){buf[o++]=low>>24;low=(low<<8)&0xFFFFFFFF;rg=(rg<<8)&0xFFFFFFFF;} else if(rg<BOT){buf[o++]=low>>24;rg=((-low)&(BOT-1))<<8;low=(low<<8)&0xFFFFFFFF;} else break; } }
  for(int i=0;i<4;i++){buf[o++]=low>>24;low=(low<<8)&0xFFFFFFFF;} memset(buf+o,0,8); return o; }
static u8 out[N];
static int dec(const u8*m,const u8*p,const u8*b,Tab T){ i64 low=0,rg=0xFFFFFFFF,code=0;int q=0;for(;q<4;q++)code=code<<8|buf[q]; for(int r=0;r<H;r++)for(int c=0;c<W;c++){int x=p?temp(out,p,b,r,c):spat(out,r,c);int*cc=T.c+x*K;i64 tot=T.t[x],st=rg/16384,v=(code-low)/st;if(v<0)v=0;if(v>16383)v=16383;i64 a=0,cl=0,ch=16384;int s=K-1;for(int i=0;i<K;i++){cl=a*16384/tot;ch=(a+cc[i])*16384/tot;if(ch<=cl)ch=cl+1;if(v>=cl&&v<ch){s=i;break;}a+=cc[i];}
   low+=cl*st;rg=(ch-cl)*st;out[r*W+c]=s+1;upd(cc,T.t+x,s);
   for(;;){ if((low^(low+rg))<TOP){code=(code<<8|buf[q++])&0xFFFFFFFF;low=(low<<8)&0xFFFFFFFF;rg=(rg<<8)&0xFFFFFFFF;} else if(rg<BOT){code=(code<<8|buf[q++])&0xFFFFFFFF;rg=((-low)&(BOT-1))<<8;low=(low<<8)&0xFFFFFFFF;} else break; } }
  return !memcmp(out,m,N); }
static long fails,coded;
static int code(const u8*m,const u8*p,const u8*b,Tab T,Tab sc){ cpy(sc,T); int n=enc(m,p,b,T); if(!dec(m,p,b,sc)) fails++; coded++; return n*8; }
#define NG 12
static const int G0[NG]={1,2,3,4,5,6,7,8,9,10,15,20},G1[NG]={1,2,3,4,5,6,7,8,9,14,19,29};
static int grp(int a){for(int g=0;g<NG;g++)if(a<=G1[g])return g;return NG-1;}
static void norm(i64*c,int n,Tab T){ for(int x=0;x<n;x++){i64 t=0;for(int s=0;s<K;s++)t+=c[x*K+s];int z=0;for(int s=0;s<K;s++){double v=(double)c[x*K+s]/t*(16384.0/K*4);int q=(int)nearbyint(v);if(q<1)q=1;T.c[x*K+s]=q;z+=q;}T.t[x]=z;} }
int main(int ac,char**av){ K=atoi(av[1]); CI=K==4?256:512; CT=CI*8; FILE*f=fopen(av[2],"w"); fprintf(f,"K,scene,cam,frame,intra,chain_x2,chain10,chain30,star10,star30\n");
 for(int s=0;s<10;s++){char n[80];sprintf(n,"/home/claude/w/scene-%s%s.raw",SC[s],K==8?"_k8":"");int g=open(n,O_RDONLY);D[s]=mmap(0,600ul*N,PROT_READ,MAP_SHARED,g,0);if(D[s]==MAP_FAILED)return 1;}
 i64*ci=calloc(10l*CI*K,8),*ct=calloc(10l*NG*CT*K,8); static u8 b[N];
 for(int s=0;s<10;s++)for(int c=0;c<6;c++){ for(int t=1;t<100;t++){u8*m=D[s]+(c*100l+t)*N;for(int r=0;r<H;r+=2)for(int x=0;x<W;x+=2)ci[((i64)s*CI+spat(m,r,x))*K+m[r*W+x]-1]++;}
   for(int g=0;g<NG;g++)for(int a=G0[g];a<=G1[g];a++){ int step=(G1[g]-G0[g]+1); for(int t=a;t<100;t++){ if(step>1&&t%step!=a%step)continue; u8*m=D[s]+(c*100l+t)*N,*p=m-(i64)a*N;bmap(p,b);for(int r=0;r<H;r+=2)for(int x=0;x<W;x+=2)ct[(((i64)s*NG+g)*CT+temp(m,p,b,r,x))*K+m[r*W+x]-1]++;} } }
 fprintf(stderr,"trained\n");
 for(int s=0;s<10;s++){ Tab TI=newt(CI),TT[NG],w1=newt(CT),w2=newt(CT),w3=newt(CT),w=newt(CT),z=newt(CT); i64*q=malloc((i64)CT*K*8);
   for(i64 i=0;i<CI*K;i++){q[i]=8;for(int o=0;o<10;o++)if(o!=s)q[i]+=ci[o*(i64)CI*K+i];} norm(q,CI,TI);
   for(int g=0;g<NG;g++){TT[g]=newt(CT);for(i64 i=0;i<CT*K;i++){q[i]=8;for(int o=0;o<10;o++)if(o!=s)q[i]+=ct[((i64)o*NG+g)*CT*K+i];}norm(q,CT,TT[g]);
     memcpy(TT[g].c,TI.c,CI*K*4);memcpy(TT[g].t,TI.t,CI*4);} /* as in X2: flag state 0 takes the intra table */
   for(int c=0;c<6;c++){ cpy(w1,TT[0]); for(int t=0;t<100;t++){ u8*m=D[s]+(c*100l+t)*N; int v[6]; cpy(w,TI); v[0]=code(m,0,0,w,z); for(int i=1;i<6;i++)v[i]=v[0];
      if(t){ bmap(m-N,b); v[1]=code(m,m-N,b,w1,z);
        if(t%10==0)cpy(w2,TT[0]); else {if(t==1)cpy(w2,TT[0]);v[2]=code(m,m-N,b,w2,z);} if(t%30==0)cpy(w3,TT[0]); else {if(t==1)cpy(w3,TT[0]);v[3]=code(m,m-N,b,w3,z);}
        for(int j=0;j<2;j++){int NN=j?30:10,a=t%NN;if(a){ if(j&&a==t%10&&t%30<10){v[5]=v[4];continue;} u8*p=m-(i64)a*N;bmap(p,b);cpy(w,TT[grp(a)]);v[4+j]=code(m,p,b,w,z);}} }
      fprintf(f,"%d,scene-%s,%d,%d,%d,%d,%d,%d,%d,%d\n",K,SC[s],c,t,v[0],v[1],v[2],v[3],v[4],v[5]); } }
   fprintf(stderr,"%s coded %ld fails %ld\n",SC[s],coded,fails); }
 fclose(f); printf("K=%d coded=%ld decode_fails=%ld\n",K,coded,fails); return fails!=0; }
