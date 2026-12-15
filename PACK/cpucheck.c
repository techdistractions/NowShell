/* Bounded independent instruction-level model of the emitted 8086 bootstrap.
 * This is deliberately not a general x86 or Windows emulator. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#ifndef PACK_LIMIT
#define PACK_LIMIT 4096u
#endif
#define C(x) do{if(!(x)){fprintf(stderr,"CPU check failure line %d IP=%04x: %s\n",__LINE__,ip,#x);exit(1);}}while(0)
static uint8_t mem[4][65536],orig[65536],packed[65536];
static unsigned r[8],s[4],ip,flags,steps;
static unsigned protected_mode,alias_live,alias_failure,exited;
static unsigned bank(unsigned seg){unsigned sel=s[seg]; C(sel<4 || (sel==4&&alias_live)); return sel==4?1:sel;} 
static unsigned word(const uint8_t*b,unsigned p){return b[p]+256u*b[p+1];}
static unsigned rd(unsigned seg,unsigned p,unsigned n){unsigned x=mem[bank(seg)][p&65535];if(n==2)x|=(unsigned)mem[bank(seg)][(p+1)&65535]<<8;return x;}
static void wr(unsigned seg,unsigned p,unsigned n,unsigned v){C(!protected_mode || s[seg]!=1);mem[bank(seg)][p&65535]=v;if(n==2)mem[bank(seg)][(p+1)&65535]=v>>8;}
static unsigned fetch(unsigned n){unsigned v=rd(1,ip,n);ip=(ip+n)&65535;return v;}
static int rel(unsigned n){unsigned v=fetch(n);return (n==1&&v>=128)?(int)v-256:(n==2&&v>=32768)?(int)v-65536:(int)v;}
static unsigned get(unsigned i,unsigned bits){return bits==16?r[i]:(r[i&3]>>(i&4?8:0))&255;}
static void set(unsigned i,unsigned bits,unsigned v){if(bits==16)r[i]=v&65535;else{unsigned sh=i&4?8:0;r[i&3]=(r[i&3]&~(255u<<sh))|((v&255)<<sh);}}
static void push(unsigned v){r[4]=(r[4]-2)&65535;wr(2,r[4],2,v);}
static unsigned pop(void){unsigned v=rd(2,r[4],2);r[4]=(r[4]+2)&65535;return v;}
static void fl(unsigned v,unsigned bits,int cf,int keep){flags=(flags&~(keep?0x40u:0x41u))|((v&(bits==16?65535:255))?0:0x40)|(keep?0:!!cf);}
static void step(void){unsigned o=fetch(1),seg=3,rep=0,m,a,b,bits,x,y,v,p=0,memop=0,cf=0;int d,take;steps++;if(o==0x2e||o==0x26){seg=o==0x2e?1:0;o=fetch(1);}if(o==0xf3){rep=1;o=fetch(1);}if(o>=0x50&&o<=0x57){push(r[o-0x50]);return;}if(o>=0x58&&o<=0x5f){r[o-0x58]=pop();return;}if(o>=0xb8&&o<=0xbf){r[o-0xb8]=fetch(2);return;}if(o>=0xb0&&o<=0xb7){set(o-0xb0,8,fetch(1));return;}if(o>=0x40&&o<=0x47){a=o-0x40;set(a,16,r[a]+1);fl(r[a],16,0,1);return;}if(o>=0x90&&o<=0x97){a=o-0x90;x=r[0];r[0]=r[a];r[a]=x;return;}
 switch(o){case 0x24: x=get(0,8)&fetch(1);set(0,8,x);fl(x,8,0,0);return;case 0x3c: x=get(0,8);y=fetch(1);fl(x-y,8,x<y,0);return;case 0xcd: {unsigned intr=fetch(1); if(intr==0x2f){C(r[0]==0x1686);if(protected_mode)r[0]=0;return;}if(intr==0x31){C(protected_mode);if(r[0]==10){C(r[3]==1&&!alias_live);if(alias_failure){flags|=1;return;}alias_live=1;r[0]=4;flags&=~1u;return;}C(r[0]==1&&r[3]==4&&alias_live);alias_live=0;flags&=~1u;return;}C(intr==0x21&&r[0]==0x4c01&&protected_mode);exited=1;return;}case 6:case 14:case 22:case 30:push(s[(o-6)/8]);return;case 7:case 23:case 31:s[(o-7)/8]=pop();return;case 0x9c:push(flags);return;case 0x9d:flags=pop();return;case 0xe3:d=rel(1);if(!r[1])ip=(ip+d)&65535;return;case 0xe2:d=rel(1);r[1]=(r[1]-1)&65535;if(r[1])ip=(ip+d)&65535;return;case 0xfc:flags&=~0x400u;return;case 0xa4:case 0xa5:case 0xaa:case 0xac:case 0xad:{unsigned n=(o==0xa5||o==0xad)?2:1,count=rep?r[1]:1;d=flags&0x400?-(int)n:(int)n;while(count--){if(o!=0xaa){v=rd(seg,r[6],n);r[6]=(r[6]+d)&65535;}else v=get(0,8);if(o==0xa4||o==0xa5||o==0xaa){wr(0,r[7],n,v);r[7]=(r[7]+d)&65535;}else set(0,n*8,v);}if(rep)r[1]=0;return;}
 case 0xe8:d=rel(2);push(ip);ip=(ip+d)&65535;return;case 0xe9:d=rel(2);ip=(ip+d)&65535;return;case 0xc3:ip=pop();return;case 0xeb:case 0x72:case 0x73:case 0x74:case 0x75:d=rel(1);take=o==0xeb||(o==0x72&&(flags&1))||(o==0x73&&!(flags&1))||(o==0x74&&(flags&0x40))||(o==0x75&&!(flags&0x40));if(take)ip=(ip+d)&65535;return;default:break;}
 C(o==0x39||o==0x09||o==0x87||o==0x08||o==0x38||o==0x28||o==0x8a||o==0x00||o==0x01||o==0xf6||o==0xfe||o==0xd2||o==0x10||o==0x11||o==0x29||o==0x30||o==0x31||o==0x88||o==0x89||o==0x81||o==0xd0);
 m=fetch(1);a=m&7;b=(m>>3)&7;bits=(o==0x39||o==0x09||o==0x87||o==0x01||o==0x11||o==0x29||o==0x31||o==0x89||o==0x81)?16:8;
 if(m<0xc0){if((m>>6)==0&&a==7){p=r[3];}else if((m>>6)==1&&a==4){p=(r[6]+rel(1))&65535;}else{C((m>>6)==2&&a==7);p=(r[3]+fetch(2))&65535;}memop=1;x=rd(seg,p,bits/8);}else x=get(a,bits);y=get(b,bits);
 if(o==0x87){C(!memop);set(a,bits,y);set(b,bits,x);return;}
 if(o==0x8a){set(b,bits,x);return;}
 if(o==0xf6){if(b==4){r[0]=get(0,8)*x;return;}C(b==3);v=0-x;cf=x!=0;}
 else if(o==0xfe){C(b==0);v=x+1;fl(v,bits,0,1);set(a,bits,v);return;}
 else if(o==0xd2||o==0xd0){C(b==5);unsigned cnt=o==0xd0?1:get(1,8);C(cnt>0&&cnt<=8);v=x>>cnt;cf=(x>>(cnt-1))&1;}
 else if(o==0x81){C(b==7);y=fetch(2);fl(x-y,bits,x<y,0);return;}
 else if(o==0x88||o==0x89){v=y;if(memop)wr(seg,p,bits/8,v);else set(a,bits,v);return;}
 else if(o==0x28||o==0x38||o==0x29||o==0x39){v=x-y;cf=x<y;}
 else if(o==0x00||o==0x01||o==0x10||o==0x11){v=x+y+((o==0x10||o==0x11)&&(flags&1));cf=v>(bits==16?65535u:255u);}
 else if(o==0x08||o==0x09)v=x|y;else v=x^y;
 fl(v,bits,cf,0);if(o!=0x38&&o!=0x39){if(memop)wr(seg,p,bits/8,v);else set(a,bits,v);}
}
static unsigned load(const char*p,uint8_t*b){FILE*f=fopen(p,"rb");C(f);unsigned n=fread(b,1,65536,f);C(n<65536&&!ferror(f));fclose(f);return n;}
int main(int argc,char**argv){C(argc==3);load(argv[1],orig);unsigned pn=load(argv[2],packed),h=word(orig,60),st=h+word(orig,h+34),co=2*word(orig,st),cn=word(orig,st+2),dn=word(orig,st+10),data=2*word(orig,st+8),ph=word(packed,60),pst=ph+word(packed,ph+34),pc=2*word(packed,pst),pl=word(packed,pst+2),pd=2*word(packed,pst+8),nr=word(orig,co+cn),i,j;C(pn<=PACK_LIMIT&&word(packed,pd)==word(orig,data)&&word(packed,pd+word(packed,pst+10))==nr);for(unsigned seed=0;seed<17;seed++){protected_mode=seed>=8;alias_failure=seed==16;alias_live=exited=0;uint8_t expected[65536]={0};unsigned ri[8],si[4],fi;memset(mem,0,sizeof mem);memcpy(mem[1],packed+pc,pl);memcpy(mem[2],packed+pd,word(packed,pst+10));C(!memcmp(mem[2],orig+data,16));memcpy(expected,orig+co,cn);for(i=0;i<nr;i++){unsigned a=co+cn+2+8*i,b=pd+word(packed,pst+10)+2+8*i,os=word(orig,a+2),ps=word(packed,b+2);C(!memcmp(orig+a,packed+b,2)&&!memcmp(orig+a+4,packed+b+4,4));for(j=0;j<4;j++)expected[os+j]=mem[2][ps+j]=(uint8_t)(seed*71+i*29+j*17);}for(i=0;i<8;i++)r[i]=ri[i]=(seed*1777+i*2197+0xa531)&65535;r[4]=ri[4]=0x6000;s[0]=si[0]=0;s[1]=si[1]=1;s[2]=si[2]=2;s[3]=si[3]=seed&2?3:2;flags=fi=0x202|(seed&1?0x401:0);/* Mimic loader-owned words, not merely a zero prefix. */for(i=0;i<16;i++)mem[2][i]=(uint8_t)(seed*11+i*7);ip=steps=0;do{step();C(steps<2000000);}while(ip&&!exited);if(protected_mode){C(exited&&!alias_live);puts("PASS: real-mode-only packed executable refused protected-mode launch");continue;}C(!alias_live&&!exited);C(!memcmp(r,ri,sizeof r)&&!memcmp(s,si,sizeof s)&&flags==fi);C(!memcmp(mem[1],expected,cn));for(i=0;i<16;i++)C(mem[2][i]==(uint8_t)(seed*11+i*7));C(!memcmp(mem[2]+16,orig+data+16,dn-16));for(i=dn;i<20480;i++)C(mem[2][i]==0);printf("PASS CPU seed %u: %u instructions, loader prefix, code, imports, DGROUP, entry registers and flags restored\n",seed,steps);}return 0;}
