/* Y1b: packet-loss simulation. Same channel model as X1/sim.py; one packet per frame; frame 0 intact.
   All designs see the same loss sequence; streams of one camera share it across scenes (as in the paper).
   Output rows: channel,design,delay,seed,scene,cam: sums for accuracy, IoU per class, age, sync, and age histogram. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#define N 360000
#define WD 5632
typedef uint64_t u64; static int K; static const char*SC[10]={"0061","0103","0553","0655","0757","0796","0916","1077","1094","1100"};
static u64 st[4]; static inline u64 rl(u64 x,int k){return x<<k|x>>(64-k);} static u64 nx(void){u64 r=rl(st[1]*5,7)*9,t=st[1]<<17;st[2]^=st[0];st[3]^=st[1];st[1]^=st[2];st[0]^=st[3];st[2]^=t;st[3]=rl(st[3],45);return r;}
static void sd(u64 x){for(int i=0;i<4;i++){x+=0x9e3779b97f4a7c15ull;u64 z=x;z=(z^z>>30)*0xbf58476d1ce4e5b9ull;z=(z^z>>27)*0x94d049bb133111ebull;st[i]=z^z>>31;}} static double U(void){return (nx()>>11)*0x1p-53;}
static u64 bp[100][8][WD/1]; static int cnt[100][8], in[100][100][8];
#define ND 5
static const char*DN[ND]={"independent","chained_N10","chained_N30","star_N10","star_N30"}; static const int NN[ND]={1,10,30,10,30};
static unsigned char L[3][5][6][100][100]; /* channel seed cam trial frame */
int main(int ac,char**av){ K=atoi(av[1]); double dt=1000.0/12; static const char*CH[3]={"random","burst50","burst100"}; double TB[3]={0,50,100};
 long lost[3]={0},tot=0; for(int c=0;c<3;c++)for(int s=0;s<5;s++)for(int m=0;m<6;m++){ sd(1000003ull*(s+1)+7919*(m+1)+104729*(c+1)); for(int r=0;r<100;r++){ int b=U()<0.1; double muB=c?1000/TB[c]:0,lam=muB*(1+0.1/0.9),E=c?1-exp(-lam*dt/1000):0; for(int t=1;t<100;t++){ int l; if(!c)l=U()<0.1; else {double u=U(); if(!b&&u<0.1*E)b=1; else if(b&&u<0.9*E)b=0; l=b;} L[c][s][m][r][t]=l; lost[c]+=l; } } }
 fprintf(stderr,"loss incl frame0: %.4f %.4f %.4f\n",lost[0]/3e5,lost[1]/3e5,lost[2]/3e5);
 FILE*o=fopen(av[2],"w"); fprintf(o,"K,channel,design,delay,seed,scene,cam,frames,acc_sum,sync,sent_intra,lag_sum"); for(int i=1;i<=K;i++)fprintf(o,",I%d,U%d",i,i); fprintf(o,"\n"); FILE*h=fopen(av[3],"w"); fprintf(h,"K,channel,design,seed,lag,count\n");
 static long hist[3][ND][5][100]; unsigned char*D=malloc(600ul*N);
 for(int s=0;s<10;s++){ char n[80];sprintf(n,"/home/claude/w/scene-%s%s.raw",SC[s],K==8?"_k8":"");FILE*g=fopen(n,"rb");if(!g||fread(D,1,600ul*N,g)!=600ul*N)return 1;fclose(g);
  for(int m=0;m<6;m++){ memset(bp,0,sizeof bp);memset(cnt,0,sizeof cnt); for(int t=0;t<100;t++){unsigned char*p=D+(m*100l+t)*N;for(int i=0;i<N;i++){int c=p[i]-1;bp[t][c][i>>6]|=1ull<<(i&63);cnt[t][c]++;}}
   for(int a=0;a<100;a++)for(int b=a;b<100;b++)for(int c=0;c<K;c++){long q=0;for(int w=0;w<5625;w++)q+=__builtin_popcountll(bp[a][c][w]&bp[b][c][w]);in[a][b][c]=q;}
   for(int c=0;c<3;c++)for(int d=0;d<ND;d++)for(int sd_=0;sd_<5;sd_++){ double ac_[2]={0};long fr[2]={0},sy=0,lg=0;double I[2][8]={{0}},Un[2][8]={{0}};
     for(int r=0;r<100;r++){ int src=0,ref_ok=1; for(int t=0;t<100;t++){ int l=t?L[c][sd_][m][r][t]:0,ok; if(d==0)ok=!l; else if(d<3)ok=!l&&(t%NN[d]==0||src==t-1); else { if(t%NN[d]==0){ref_ok=!l;ok=!l;} else ok=!l&&ref_ok; } if(ok)src=t; sy+=ok; lg+=t-src; hist[c][d][sd_][t-src]++;
        for(int e=0;e<2;e++){int T=t+2*e;if(T>99)continue;fr[e]++;long h_=0;for(int k=0;k<K;k++){int q=in[src][T][k];h_+=q;I[e][k]+=q;Un[e][k]+=cnt[src][k]+cnt[T][k]-q;}ac_[e]+=(double)h_/N;} } }
     for(int e=0;e<2;e++){fprintf(o,"%d,%s,%s,%d,%d,scene-%s,%d,%ld,%.6f,%ld,%d,%ld",K,CH[c],DN[d],2*e,sd_,SC[s],m,fr[e],ac_[e],sy,0,lg);for(int k=0;k<K;k++)fprintf(o,",%.0f,%.0f",I[e][k],Un[e][k]);fprintf(o,"\n");} } }
  fprintf(stderr,"%s\n",SC[s]); }
 for(int c=0;c<3;c++)for(int d=0;d<ND;d++)for(int s=0;s<5;s++)for(int l=0;l<100;l++)if(hist[c][d][s][l])fprintf(h,"%d,%s,%s,%d,%d,%ld\n",K,CH[c],DN[d],s,l,hist[c][d][s][l]); }
