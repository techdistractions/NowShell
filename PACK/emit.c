/* Rehouse a validated uncompressed NE using the assembled bootstrap.
 * Preserve loader data prefix, module/ordinal imports and resource bytes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#ifndef PACK_LIMIT
#define PACK_LIMIT 4096u
#endif
#define CHECK(x) do{if(!(x)){fprintf(stderr,"packed NE: %s\n",#x);exit(1);}}while(0)
static unsigned char orig[65536],stub[65536],out[65536];
static unsigned w(const unsigned char*p,unsigned i){return p[i]+256u*p[i+1];}
static void put(unsigned char*p,unsigned i,unsigned v){CHECK(v<65536);p[i]=v;p[i+1]=v>>8;}
static unsigned readf(const char*p,unsigned char*b){FILE*f=fopen(p,"rb");CHECK(f);unsigned n=fread(b,1,65536,f);CHECK(n<65536&&!ferror(f));fclose(f);return n;}
int main(int argc,char**argv){CHECK(argc==5);unsigned n=readf(argv[1],orig),sn=readf(argv[2],stub),h=w(orig,60),st=h+w(orig,h+34),co=2*w(orig,st),cn=w(orig,st+2),data=2*w(orig,st+8),dn=w(orig,st+10),rn=w(orig,co+cn),p=co+cn+2,i,j,slots=0,tramp=0,stream=0,sy;char line[256],sym[128],kind;FILE*f=fopen(argv[3],"r");CHECK(f);while(fgets(line,sizeof line,f))if(sscanf(line,"%x %c %127s",&sy,&kind,sym)==3){if(!strcmp(sym,"slots"))slots=sy;if(!strcmp(sym,"tramp"))tramp=sy;if(!strcmp(sym,"stream"))stream=sy;}fclose(f);CHECK(!memcmp(orig+h,"NE",2)&&w(orig,h+50)==1&&w(orig,h+28)==2&&rn==5&&slots+4*rn==sn&&tramp<stream&&stream-tramp<=255&&stream<slots&&sn<cn+dn-16&&dn>16&&dn-16<=510&&!(dn&1));CHECK(w(orig,st+14)==20480&&w(orig,h+22)==1&&w(orig,h+20)==0);CHECK(sn-stream+16<=0x1000&&0x1000+338<20480);/* Load the compressed stream directly into DGROUP, with fixups in
 the data segment rather than the bootstrap. The native file is unchanged. */
 memcpy(out,orig,co);memcpy(out+co,stub,stream);unsigned at=co+stream;
 if(at&1)out[at++]=0;
 unsigned newdata=at;
 memcpy(out+at,orig+data,16);at+=16;
 memcpy(out+at,stub+stream,sn-stream);at+=sn-stream;
 unsigned newdn=at-newdata;put(out,at,rn);at+=2;
 for(i=0;i<rn;i++){unsigned site=w(orig,p+8*i+2),rank=0;for(j=0;j<rn;j++)if(w(orig,p+8*j+2)<site)rank++;
 CHECK(orig[p+8*i]==3&&orig[p+8*i+1]==1&&w(orig,co+site)==65535&&w(stub,slots+4*rank)==65535&&w(stub,slots+4*rank+2)==0);
 memcpy(out+at,orig+p+8*i,8);put(out,at+2,16+slots-stream+4*rank);at+=8;}
 if(at&1)out[at++]=0;
 unsigned rbase=at;memcpy(out+at,orig+data+dn,n-data-dn);at+=n-data-dn;
 CHECK(!((data+dn)&1)&&!(rbase&1));
 put(out,st+2,stream);put(out,st+4,0x0040);put(out,st+6,cn+dn-16+stream-tramp);
 put(out,st+8,newdata/2);put(out,st+10,newdn);put(out,st+12,w(orig,st+12)|0x0100);
 p=h+w(orig,h+36);CHECK(w(orig,p)==1);p+=2;unsigned count=0;while(w(orig,p)){unsigned k=w(orig,p+2);p+=8;while(k--){unsigned ro=2*w(orig,p),rl=2*w(orig,p+2),newro=rbase+ro-data-dn;CHECK(ro>=data+dn&&ro+rl<=n&&newro+rl<=at&&!memcmp(orig+ro,out+newro,rl));put(out,p,newro/2);p+=12;count++;}}CHECK(count==2);put(out,2,at%512);put(out,4,(at+511)/512);printf("Packed NE %u B; original %u B; bootstrap %u B; stream %u B; import slots %u B; code allocation %u B (extra %u B); loader data prefix 16 B\n",at,n,stream,slots-stream,4*rn,w(out,st+6),w(out,st+6)-cn);CHECK(at<=PACK_LIMIT);f=fopen(argv[4],"wb");CHECK(f);CHECK(fwrite(out,1,at,f)==at&&!fclose(f));puts("PASS: native icon/menu bytes, module/ordinal records, loader prefix, segment bounds and configured packed ceiling.");return 0;}
