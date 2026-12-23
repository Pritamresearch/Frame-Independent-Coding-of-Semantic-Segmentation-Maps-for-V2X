
/* Receiver-side delay compensation from label maps alone. The receiver holds A=F(t-1) and B=F(t); the target is C=F(t+2).
   A motion field v (B(x)~A(x-v)) is found by window matching on a 16-px grid (window 64x64, range +-64 px: coarse at 1/4 scale, then refined +-3 px
   on every second pixel), cost = weighted mismatches + lam*|v|_1*window weight. Prediction P(x)=B(x-2v(x)), v bilinear between grid points, labels copied from the nearest pixel.
   variants run: hold; global vector; local with three lam (u_l1..3); class-weighted matching (w_*) was worse on the first two camera streams and is skipped; last: ORACLE field matched directly from B to C (uses the future; upper reference only). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#define H 450
#define W 800
#define N (H*W)
#define h4 112
#define w4 200
#define GY 29
#define GX 51
static int K; typedef unsigned char u8;
static int wt[2][9]; /* class weights */

#define PD 160
#define PW (W+2*PD)
#define PH (H+2*PD)
static u8 Ap[PH][PW],Wp[PH][PW],Wb[N]; /* A padded with label 0 (always a mismatch, weight 1) */
static void field(const u8*A,const u8*B,int wm,const double*lams,int nl,float (*vy)[GY][GX],float (*vx)[GY][GX]){
  memset(Ap,0,sizeof Ap);memset(Wp,1,sizeof Wp); for(int i=0;i<H;i++){memcpy(&Ap[i+PD][PD],A+i*W,W);for(int j=0;j<W;j++){Wp[i+PD][j+PD]=wt[wm][A[i*W+j]];Wb[i*W+j]=wt[wm][B[i*W+j]];}}
  static u8 a[h4+80][w4+80],wa[h4+80][w4+80],bq[h4][w4],wb[h4][w4]; for(int i=0;i<h4+80;i++)for(int j=0;j<w4+80;j++){a[i][j]=Ap[4*i+1][4*j+1];wa[i][j]=Wp[4*i+1][4*j+1];} /* offset 40 cells = 160 px */
  for(int i=0;i<h4;i++)for(int j=0;j<w4;j++){bq[i][j]=B[(4*i+1)*W+4*j+1];wb[i][j]=Wb[(4*i+1)*W+4*j+1];}
  static double best[8][GY][GX]; for(int l=0;l<nl;l++)for(int y=0;y<GY;y++)for(int x=0;x<GX;x++)best[l][y][x]=1e18;
  static int S[h4/4+1][w4/4+1]; int R=16;
  for(int dy=-R/2;dy<=R/2;dy++)for(int dx=-R;dx<=R;dx++){
    for(int y=0;y<h4/4;y++){ uint16_t col[w4]; memset(col,0,sizeof col); for(int i=4*y;i<4*y+4;i++){const u8*p=&a[i-dy+40][40-dx],*wq=&wa[i-dy+40][40-dx],*q=bq[i],*w2=wb[i];for(int j=0;j<w4;j++){u8 m=wq[j]>w2[j]?wq[j]:w2[j];col[j]+=p[j]!=q[j]?m:0;}}
      int r=0;for(int x=0;x<w4/4;x++){r+=col[4*x]+col[4*x+1]+col[4*x+2]+col[4*x+3];S[y+1][x+1]=S[y][x+1]+r;}}
    for(int y=0;y<GY;y++)for(int x=0;x<GX;x++){int y0=y-2<0?0:y-2,y1=y+2>h4/4?h4/4:y+2,x0=x-2<0?0:x-2,x1=x+2>w4/4?w4/4:x+2;double c=(S[y1][x1]-S[y0][x1]-S[y1][x0]+S[y0][x0])/(16.0*(y1-y0)*(x1-x0));
      for(int l=0;l<nl;l++){double q=c+lams[l]*4*(abs(dy)+abs(dx)); if(q<best[l][y][x]){best[l][y][x]=q;vy[l][y][x]=4*dy;vx[l][y][x]=4*dx;}}}}
  for(int y=0;y<GY;y++)for(int x=0;x<GX;x++){int cy=16*y,cx=16*x,y0=cy-32<0?0:cy-32,y1=cy+32>H?H:cy+32,x0=cx-32<0?0:cx-32,x1=cx+32>W?W:cx+32,n=(y1-y0+1)/2*(x1-x0);
    for(int l=0;l<nl;l++){int by=vy[l][y][x],bx=vx[l][y][x],ry=by,rx=bx; int same=-1;for(int k=0;k<l;k++)(void)k; double bc=1e18;(void)same;
     for(int dy=by-3;dy<=by+3;dy++)for(int dx=bx-3;dx<=bx+3;dx++){unsigned c=0;for(int i=y0;i<y1;i+=2){const u8*p=&Ap[i-dy+PD][x0-dx+PD],*wq=&Wp[i-dy+PD][x0-dx+PD],*q=B+i*W+x0,*w2=Wb+i*W+x0;unsigned r=0;for(int j=0;j<x1-x0;j++){u8 m=wq[j]>w2[j]?wq[j]:w2[j];r+=(u8)(p[j]!=q[j]?m:0);}c+=r;}
       double q=(double)c/n+lams[l]*(abs(dy)+abs(dx)); if(q<bc){bc=q;ry=dy;rx=dx;}} vy[l][y][x]=ry;vx[l][y][x]=rx;}}
}
static void warp(const u8*B,float (*vy)[GX],float (*vx)[GX],float s,u8*P){ for(int i=0;i<H;i++){int y=i/16;float fy=(i%16)/16.f;for(int j=0;j<W;j++){int x=j/16;float fx=(j%16)/16.f;
   float a=(1-fy)*((1-fx)*vy[y][x]+fx*vy[y][x+1])+fy*((1-fx)*vy[y+1][x]+fx*vy[y+1][x+1]),b=(1-fy)*((1-fx)*vx[y][x]+fx*vx[y][x+1])+fy*((1-fx)*vx[y+1][x]+fx*vx[y+1][x+1]);
   int ii=lrintf(i-s*a),jj=lrintf(j-s*b); ii=ii<0?0:ii>=H?H-1:ii; jj=jj<0?0:jj>=W?W-1:jj; P[i*W+j]=B[ii*W+jj];}}}
static void glob(const u8*A,const u8*B,int*gy,int*gx){double bc=1e18;for(int dy=-32;dy<=32;dy+=2)for(int dx=-64;dx<=64;dx+=2){long c=0,n=0;for(int i=2;i<H;i+=8)for(int j=2;j<W;j+=8){int ii=i-dy,jj=j-dx;if(ii<0||ii>=H||jj<0||jj>=W)continue;n++;c+=A[ii*W+jj]!=B[i*W+j];}double q=(double)c/n+1e-5*(abs(dy)+abs(dx));if(q<bc){bc=q;*gy=dy;*gx=dx;}}}
int main(int ac,char**av){K=atoi(av[1]);const char*sc=av[2];char n[99];sprintf(n,"/home/claude/w/scene-%s%s.raw",sc,K==8?"_k8":"");FILE*g=fopen(n,"rb");u8*D=malloc(600l*N);if(!g||fread(D,1,600l*N,g)!=600l*N)return 1;fclose(g);
  int small=K==4?3:8; for(int c=0;c<9;c++){wt[0][c]=1;wt[1][c]=1;} if(K==4){wt[1][3]=8;wt[1][2]=3;}else{wt[1][8]=8;wt[1][7]=8;wt[1][6]=3;} (void)small;
  double lam[3]={0.0003,0.001,0.003}; const char*nm[9]={"hold","global","u_l1","u_l2","u_l3","w_l1","w_l2","w_l3","oracle"};
  static float vy[3][GY][GX],vx[3][GY][GX]; u8*P=malloc(N);
  for(int m=0;m<6;m++){ static double In[9][9],Un[9][9],ac_[9];memset(In,0,sizeof In);memset(Un,0,sizeof Un);memset(ac_,0,sizeof ac_);int fr=0;
   for(int t=1;t+2<100;t++){const u8*A=D+(m*100l+t-1)*N,*B=A+N,*C=B+2l*N;fr++;
    for(int v=0;v<9;v++){ if(v>=5&&v<8)continue; if(v==0)memcpy(P,B,N); else if(v==1){int gy=0,gx=0;glob(A,B,&gy,&gx);for(int i=0;i<H;i++)for(int j=0;j<W;j++){int ii=i-2*gy,jj=j-2*gx;ii=ii<0?0:ii>=H?H-1:ii;jj=jj<0?0:jj>=W?W-1:jj;P[i*W+j]=B[ii*W+jj];}}
      else if(v<8){int w=(v-2)/3,l=(v-2)%3;if(l==0)field(A,B,w,lam,3,vy,vx);warp(B,vy[l],vx[l],2,P);} else {double z=0.0003;field(B,C,0,&z,1,vy,vx);warp(B,vy[0],vx[0],1,P);}
      long cp[9]={0},cc[9]={0},ci[9]={0};for(int i=0;i<N;i++){cp[P[i]]++;cc[C[i]]++;ci[P[i]]+=P[i]==C[i];} long s=0;for(int c=1;c<=K;c++){s+=ci[c];In[v][c]+=ci[c];Un[v][c]+=cp[c]+cc[c]-ci[c];}ac_[v]+=(double)s/N;}}
   for(int v=0;v<9;v++){if(v>=5&&v<8)continue;printf("%d,%s,%d,%s,%d,%.6f",K,sc,m,nm[v],fr,ac_[v]);for(int c=1;c<=K;c++)printf(",%.0f,%.0f",In[v][c],Un[v][c]);printf("\n");}fflush(stdout);} }
