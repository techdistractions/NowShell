/* Native C adaptive rANS/LZ encoder and independent stream verifier.
 *  Host-only parse search blends per-position adaptive bit costs from the
 * previous parse with aggregate costs. Keep the smallest verified stream.
 * The on-disk format and initial probabilities are unchanged.
 * GNU binutils assembles the separate strict i8086 bootstrap. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#define N 8192
#define C 338
#define CHECK(x) do {if(!(x)){fprintf(stderr,"pack check failed: %s\n",#x);exit(1);}}while(0)
static unsigned char b[N],bad[N],site[N],code[N],stream[N],beststream[N],slots[N],rev[N];
static unsigned short match[N][N],match2[N][N],contexts[N*16];
static unsigned char values[N*16],freqs[N*16];
static double dp[N],cost[C][2],bcost[256][2]; static unsigned char pcache[N][C]; static int atpos, localcost; static double blend;static int clen[N],cdist[N],ctyp[N],counts[C][2],positions[N],ne,ns;
static unsigned w(const unsigned char *p,int i){return p[i]+256u*p[i+1];}
static void put(unsigned char*p,int i,unsigned v){p[i]=v;p[i+1]=v>>8;}
static int readfile(const char *p,unsigned char *buf){FILE*f=fopen(p,"rb");CHECK(f);int n=fread(buf,1,N,f);CHECK(n<N&&!ferror(f));CHECK(!fclose(f));return n;}
static void writefile(const char *p,const unsigned char *buf,int n){FILE*f=fopen(p,"wb");CHECK(f);CHECK(fwrite(buf,1,n,f)==(size_t)n);CHECK(!fclose(f));}
static double ev(int c,int v,int emit){CHECK(c<C);if(emit){CHECK(ne<N*16);contexts[ne]=c;values[ne++]=v;counts[c][v]++;}return localcost ? blend*bcost[pcache[atpos][c]][v]+(1-blend)*cost[c][v] : cost[c][v];}
static double num(int c,int v,int e){int mask=1;double s=0;while(mask<=v/2)mask*=2;for(mask>>=1;mask;mask>>=1,c+=2)s+=ev(c,1,e)+ev(c+1,!!(v&mask),e);return s+ev(c,0,e);}
static double tok(int t,int l,int v,int e){double s=0;int k=1,j,z;if(t==2)return ev(256,1,e)+ev(257,1,e);if(t==0){s=ev(256,0,e);for(j=7;j>=0;j--){z=(v>>j)&1;s+=ev(k,z,e);k=k*2+z;}return s;}return ev(256,1,e)+ev(257,0,e)+num(258,l-1,e)+num(298,v,e);}
static int filter_start,filter_end; static void filter(unsigned char *p,int reverse){for(int i=filter_start;i+2<filter_end;i++){if((p[i]&254)==232){put(p,i+1,w(p,i+1)+(reverse?-(i+3):i+3));i+=2;}}}
static int prob[C],x,pos,limit;static const unsigned char *in;
static int bit(int c){CHECK(c<C);int a=prob[c],v=(x&255)>=a;int f=v?256-a:a;x=f*(x>>8)+(x&255)-(v?a:0);prob[c]=v?a-(a>>4):a+((256-a)>>4);if(x<256){CHECK(pos<limit);x=x*256+in[pos++];}return v;}
static int number(int c){int v=1;while(bit(c)){v=2*v+bit(c+1);c+=2;CHECK(v<N);}return v;}
static void verify(int n,int len,const unsigned char *sl,const unsigned char *expected){unsigned char out[N];int i=0,s=0,j,k;in=beststream;limit=len;x=w(in,0);pos=2;for(j=0;j<C;j++)prob[j]=128;while(i<n){if(!bit(256)){k=1;while(k<256)k=k*2+bit(k);out[i++]=(unsigned char)k;}else if(bit(257)){CHECK(site[i]&&s<ns);memcpy(out+i,sl+4*s++,4);i+=4;}else{int l=number(258)+1,d=number(298);CHECK(d<=i&&i+l<=n);while(l--){out[i]=out[i-d];i++;}}}CHECK(i==n&&s==ns&&pos==len&&x==256&&!memcmp(out,expected,n));}
int main(int argc,char **argv){CHECK(argc==2);int size=readfile(argv[1],b),h=w(b,60),st=h+w(b,h+34),off=w(b,st)*2,cn=w(b,st+2),doff=w(b,st+8)*2,dn=w(b,st+10),r=off+cn,nr=w(b,r),n=cn+dn-16,i,j,k,t,l,dist,iter,best=N;CHECK(n<N&&nr==5&&dn>=16&&doff+dn<=size);memcpy(code,b+off,cn);memcpy(code+cn,b+doff+16,dn-16);for(i=0;i<nr;i++){int p=w(b,r+2+8*i+2);CHECK(b[r+2+8*i]==3&&b[r+3+8*i]==1&&p+4<=cn&&w(code,p)==65535&&w(code,p+2)==0);site[p]=1;memset(bad+p,1,4);}filter_end=cn;for(i=0;i<cn;i++)if(site[i])filter_start=i+4;CHECK(filter_start+2<cn);filter(code,0);for(i=0;i<n;i++)if(!bad[i]&&!bad[i+1])for(j=i-1;j>=0;j--)if(!bad[j]&&!bad[j+1]&&code[i]==code[j]&&code[i+1]==code[j+1]){for(k=2;i+k<n&&!bad[i+k]&&!bad[j+k]&&code[i+k]==code[j+k];k++);for(l=2;l<=k;l++)if(!match[i][l])match[i][l]=i-j;else if(!match2[i][l])match2[i][l]=i-j;}
for(i=0;i<C;i++)cost[i][0]=cost[i][1]=1;
for(i=1;i<256;i++){bcost[i][0]=-log2(i/256.0);bcost[i][1]=-log2((256-i)/256.0);}
for(iter=0;iter<300;iter++){localcost=iter>=10;blend=0.1+0.1*((iter/10)%9);dp[n]=0;for(i=n-1;i>=0;i--){atpos=i;if(site[i]){ctyp[i]=2;clen[i]=4;cdist[i]=0;dp[i]=dp[i+4]+tok(2,4,0,0);continue;}if(bad[i])continue;ctyp[i]=0;clen[i]=1;cdist[i]=code[i];dp[i]=dp[i+1]+tok(0,1,code[i],0);for(l=2;l<=n-i;l++)if((dist=match[i][l])){double d=dp[i+l]+tok(1,l,dist,0);if(d<dp[i]){dp[i]=d;ctyp[i]=1;clen[i]=l;cdist[i]=dist;}if((dist=match2[i][l])){d=dp[i+l]+tok(1,l,dist,0);if(d<dp[i]){dp[i]=d;ctyp[i]=1;clen[i]=l;cdist[i]=dist;}}}}
ne=0;localcost=0;memset(counts,0,sizeof counts);int p[C],state=256,out=0;for(i=0;i<C;i++)p[i]=128;for(i=0;i<n;i+=clen[i]){int begin=ne;for(j=i;j<i+clen[i];j++)for(k=0;k<C;k++)pcache[j][k]=p[k];tok(ctyp[i],clen[i],cdist[i],1);for(j=begin;j<ne;j++){int c=contexts[j],v=values[j],a=p[c];freqs[j]=a;p[c]=v?a-(a>>4):a+((256-a)>>4);}}for(i=ne-1;i>=0;i--){int a=freqs[i],v=values[i],f=v?256-a:a,start=v?a:0;while(state>=f*256){rev[out++]=state;state>>=8;}state=(state/f)*256+state%f+start;}CHECK(out+2<N);put(stream,0,state);for(i=0;i<out;i++)stream[i+2]=rev[out-1-i];out+=2;if(out<best){best=out;memcpy(beststream,stream,out);}printf("iteration %d stream %d\n",iter+1,out);for(i=0;i<C;i++)for(j=0;j<2;j++)cost[i][j]=-log2((counts[i][j]+2.0)/(counts[i][0]+counts[i][1]+4.0));}
for(i=0;i<n;i++){if(site[i]){positions[ns]=i;memcpy(slots+4*ns++,code+i,4);}}CHECK(ns==nr);verify(n,best,slots,code);{unsigned char restored[N];memcpy(restored,code,n);filter(restored,1);CHECK(!memcmp(restored,b+off,cn)&&!memcmp(restored+cn,b+doff+16,dn-16));}for(t=0;t<8;t++){unsigned char patched[N],s[N];memcpy(patched,code,n);memcpy(s,slots,ns*4);for(i=0;i<ns;i++){for(j=0;j<4;j++)s[4*i+j]=(unsigned char)(t*71+i*29+j*17);memcpy(patched+positions[i],s+4*i,4);}verify(n,best,s,patched);}writefile("stream.bin",beststream,best);writefile("slots.bin",slots,ns*4);FILE*f=fopen("sizes.inc","w");CHECK(f);fprintf(f,".equ CODE_SIZE,%d\n.equ DATA_SIZE,%d\n.equ OUTPUT_SIZE,%d\n.equ FILTER_START,%d\n",cn,dn-16,n,filter_start);fclose(f);printf("PASS: exact combined code/data round trip and 8 relocated stream simulations; %d bytes stream\n",best);return 0;}
