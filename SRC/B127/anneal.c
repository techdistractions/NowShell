#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define N 5000
#ifndef SEED
#define SEED 0x94b93
#endif
#ifndef ITERS
#define ITERS 100
#endif
#ifndef TRIALS
#define TRIALS 30000
#endif
#ifndef PRIOR
#define PRIOR 0
#endif
#ifndef GROUPS
#define GROUPS 5
#endif
#define C (GROUPS*256+82+16)
#define T (GROUPS*256)
static unsigned char b[N],bad[N],site[N],out[N],best[N],rev[N],pc[N][C],v[N*16],f[N*16];
static uint16_t ctx[N*16],m[N][128][8];
static int gl[N],gd[N],gt[N]; static unsigned char global[N]; static int n,ne,counts[C][2],len[N],dist[N],typ[N],bl[N],bd[N],bt[N];
static double dp[N],cost[C][2],bc[256][2],blend;
static int emit,local,at;static int prevd,prev_at[N];
static double ev(int c,int x){if(emit){ctx[ne]=c;v[ne++]=x;counts[c][x]++;return 0;}return local?blend*bc[pc[at][c]][x]+(1-blend)*cost[c][x]:cost[c][x];}
static double num(int c,int x){int mask=1;double z=0;while(mask<=x/2)mask*=2;while(mask>>=1){z+=ev(c,1)+ev(c+1,!!(x&mask));c+=2;}return z+ev(c,0);}
static int group(int i,int k){if(k>=256)return 0;unsigned p=b[i-1],q=b[i-2];if((q&0xf8)==0xb8||(q&0xfe)==0xe8)return 1; if((p&0xf8)==0xb8||(p&0xfe)==0xe8)return 2; if((p&0xf0)==0x80)return 3; if((p&0xf0)==0x70||p==0xeb)return 4;return 0;}
static int tc(int i){
#if TM==1
 return i<0x9a?0:group(i,1);
#elif TM==2
 return i<0x9a?0:b[i-1]>>6;
#elif TM==3
 return i<0x9a?0:((b[i-1]&0xf8)==0xb8||(b[i-1]&0xfe)==0xe8);
#else
 return 0;
#endif
}
static double tok(int t,int l,int d){int tcx=tc(at);int token=tcx*256;if(t==2)return ev(token,1)+ev(T+1,1);if(t==1)return ev(token,1)+ev(T+1,0)+num(T+2,l-1)+num(T+42,REP?((d==(emit?prevd:prev_at[at]))?1:d+1):d);double z=ev(token,0);int k=1;for(int j=7;j>=0;j--){int bit=(d>>j)&1;z+=ev(k+256*(at<0x9a?0:group(at,k)),bit);k=2*k+bit;}return z;}
static unsigned char initial[C];
static void initprior(void){int cnt[C][2]={{0}},agg[256][2]={{0}};for(int i=0;i<n;i++)if(!bad[i]){int g=i<0x9a?0:group(i,1),k=1;for(int j=7;j>=0;j--){int v=(b[i]>>j)&1;cnt[g*256+k][v]++;agg[k][v]++;k=k*2+v;}}memset(initial,128,C);
#if PRIOR>0
 for(int g=0;g<4;g++)for(int k=1;k<=((1<<DEPTH)-1);k++){int c=g*256+k;int a=PRIOR==1?agg[k][0]:cnt[c][0];int z=PRIOR==1?agg[k][1]:cnt[c][1];initial[c]=(a+BIAS)*256/(a+z+BIAS*2);}
#endif
}
static int encode(int cache){int p[C],x=256,o=0;ne=0;prevd=0;emit=1;memset(counts,0,sizeof counts);for(int i=0;i<C;i++)p[i]=initial[i];for(int i=0;i<n;i+=len[i]){at=i;if(cache)for(int j=i;j<i+len[i];j++)prev_at[j]=prevd;int begin=ne;if(cache)for(int j=i;j<i+len[i];j++)memcpy(pc[j],(unsigned char[C]){0},0);if(cache)for(int j=i;j<i+len[i];j++)for(int k=0;k<C;k++)pc[j][k]=p[k];tok(typ[i],len[i],dist[i]);if(typ[i]==1)prevd=dist[i];for(int j=begin;j<ne;j++){int c=ctx[j],a=p[c];f[j]=a;int sh=RATE; if(c>=T)sh=TRATE; else if((c&255)==0)sh=KRATE; p[c]=v[j]?a-(a>>sh):a+((256-a)>>sh);}}emit=0;for(int i=ne-1;i>=0;i--){int a=f[i],z=v[i]?256-a:a;while(x>=z*256){rev[o++]=x;x>>=8;}x=x/z*256+x%z+(v[i]?a:0);}out[0]=x;out[1]=x>>8;for(int i=0;i<o;i++)out[2+i]=rev[o-1-i];return o+2;}
static void keep(int k){memcpy(best,out,k);memcpy(bl,len,sizeof bl);memcpy(bd,dist,sizeof bd);memcpy(bt,typ,sizeof bt);}
static uint32_t rng=SEED;static uint32_t rnd(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(int argc,char**argv){FILE*fp=fopen(argv[1],"rb");n=fread(b,1,N,fp);fclose(fp);int sites[]={1,17,29,123,148};for(int i=0;i<5;i++){site[sites[i]]=1;memset(bad+sites[i],1,4);}initprior();fp=fopen("base.tokens","r");int i,l,d,t;while(fscanf(fp,"%d%d%d%d",&i,&l,&d,&t)==4){len[i]=l;dist[i]=d;typ[i]=t;if(t==0)dist[i]=b[i];}fclose(fp);int bestn=encode(1);keep(bestn);printf("seed %d\n",bestn);fflush(stdout);
for(i=0;i<n;i++)if(!bad[i])for(int j=i-1;j>=0;j--)if(!bad[j]&&b[i]==b[j]){int k=1;while(k<127&&i+k<n&&!bad[i+k]&&!bad[j+k]&&b[i+k]==b[j+k])k++;for(l=2;l<=k;l++){if(!m[i][l][0])m[i][l][0]=i-j;else if(!m[i][l][1])m[i][l][1]=i-j;else {int mslot=2;while(mslot<7&&m[i][l][mslot])mslot++;m[i][l][mslot]=i-j;}}}
for(i=0;i<C;i++)for(int k=0;k<2;k++)cost[i][k]=-log2((counts[i][k]+2.)/(counts[i][0]+counts[i][1]+4.));for(i=1;i<256;i++){bc[i][0]=-log2(i/256.);bc[i][1]=-log2((256-i)/256.);}
for(int it=0;it<ITERS;it++){local=1;blend=.1+.1*((it/10)%9);dp[n]=0;for(i=n-1;i>=0;i--){at=i;if(site[i]){typ[i]=2;len[i]=4;dist[i]=0;dp[i]=dp[i+4]+tok(2,4,0);continue;}if(bad[i])continue;typ[i]=0;len[i]=1;dist[i]=b[i];dp[i]=dp[i+1]+tok(0,1,b[i]);for(l=2;l<128&&i+l<=n&&m[i][l][0];l++)for(int j=0;j<8&&(d=m[i][l][j]);j++){double z=dp[i+l]+tok(1,l,d);if(z<dp[i]){dp[i]=z;typ[i]=1;len[i]=l;dist[i]=d;}}}int z=encode(1);if(z<bestn){bestn=z;keep(z);printf("dp %d %d\n",it,z);fflush(stdout);}for(i=0;i<C;i++)for(int k=0;k<2;k++)cost[i][k]=-log2((counts[i][k]+2.)/(counts[i][0]+counts[i][1]+4.));}
int boundary[N],starts[N],cnt=0; int globaln=bestn; memcpy(global,best,bestn);memcpy(gl,bl,sizeof bl);memcpy(gd,bd,sizeof bd);memcpy(gt,bt,sizeof bt);for(int trial=0;trial<TRIALS;trial++){if(trial%12000==0){bestn=globaln;memcpy(best,global,globaln);memcpy(bl,gl,sizeof bl);memcpy(bd,gd,sizeof bd);memcpy(bt,gt,sizeof bt);cnt=0;} if(!cnt){memset(boundary,0,sizeof boundary);for(i=0;i<n;i+=bl[i]){boundary[i]=1;if(!bad[i])starts[cnt++]=i;}boundary[n]=1;}i=starts[rnd()%cnt];memcpy(len,bl,sizeof bl);memcpy(dist,bd,sizeof bd);memcpy(typ,bt,sizeof bt);int max=1;while(max<127&&m[i][max+1][0])max++;l=1+rnd()%max;t=l>1;d=t?m[i][l][rnd()%8]:b[i];if(t&&!d)d=m[i][l][0];if(t&&(rnd()%4==0)){int count=0;for(int q=i-1;q>=0;q--){int k=0;while(k<l&&!bad[q+k]&&b[q+k]==b[i+k])k++;if(k==l&&rnd()%++count==0)d=i-q;}}if(l==bl[i]&&t==bt[i]&&d==bd[i])continue;len[i]=l;dist[i]=d;typ[i]=t;int j=i+l;while(j<n&&!boundary[j]){if(bad[j]){j=-1;break;}int k=1;while(j+k<n&&!boundary[j+k]&&!bad[j+k])k++;while(k>1&&(k>=128||!m[j][k][0]))k--;len[j]=k;typ[j]=k>1;dist[j]=k>1?m[j][k][0]:b[j];j+=k;}if(j<0)continue;int z=encode(0);if(z<bestn||(z==bestn && (rnd()%3==0))||(z==bestn+1&&z<=globaln+2&&trial%12000<8500&&rnd()%160==0)){if(z<bestn){printf("refine %d %d\n",trial,z);fflush(stdout);}bestn=z;keep(z);cnt=0;if(z<globaln){globaln=z;memcpy(global,best,z);memcpy(gl,bl,sizeof bl);memcpy(gd,bd,sizeof bd);memcpy(gt,bt,sizeof bt);printf("GLOBAL %d %d\n",trial,z);fflush(stdout);}}}
bestn=globaln;memcpy(best,global,globaln);memcpy(bl,gl,sizeof bl);memcpy(bd,gd,sizeof bd);memcpy(bt,gt,sizeof bt);FILE* tf=fopen("noff.tokens","w");for(int i=0;i<n;i+=bl[i])fprintf(tf,"%d %d %d %d\n",i,bl[i],bd[i],bt[i]);fclose(tf);char path[512];snprintf(path,sizeof path,"%s.prior",argv[2]);fp=fopen(path,"wb");fwrite(initial,1,C,fp);fclose(fp);fp=fopen(argv[2],"wb");fwrite(best,1,bestn,fp);fclose(fp);printf("final %d\n",bestn);return 0;}
