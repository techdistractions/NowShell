/* Native host utility: emit and inspect an uncompressed Win16 NE image.
 * All target code is assembled separately with GNU as (.arch i8086).
 * The host byte order and word size do not affect the output. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define CAP 65536u
#ifndef LIMIT
#define LIMIT 4096u
#endif
#define NE 68u
#define REQUIRE(x) do { if (!(x)) fail(#x); } while (0)
typedef struct { unsigned char b[CAP]; size_t n; } Buf;
typedef struct { unsigned site, module, ordinal; } Fix;
static void fail(const char *s) { fprintf(stderr, "NE: %s\n", s); exit(1); }
static unsigned w(const unsigned char *b, size_t p) { return b[p] | ((unsigned)b[p+1]<<8); }
static unsigned long d(const unsigned char *b, size_t p) { return w(b,p) | ((unsigned long)w(b,p+2)<<16); }
static void pw(Buf *b,size_t p,unsigned v) { REQUIRE(p+2<=b->n && v<=65535); b->b[p]=(unsigned char)v; b->b[p+1]=(unsigned char)(v>>8); }
static void pd(Buf *b,size_t p,unsigned long v) { pw(b,p,(unsigned)(v&65535)); pw(b,p+2,(unsigned)(v>>16)); }
static void append(Buf *b,const void *p,size_t n) { REQUIRE(n<=CAP-b->n); memcpy(b->b+b->n,p,n); b->n+=n; }
static void byte(Buf *b,unsigned v) { unsigned char c=(unsigned char)v; append(b,&c,1); }
static void word(Buf *b,unsigned v) { byte(b,v); byte(b,v>>8); }
static void zero(Buf *b,size_t n) { REQUIRE(n<=CAP-b->n); memset(b->b+b->n,0,n); b->n+=n; }
static void align(Buf *b) { if(b->n&1) byte(b,0); }
static void pascal(Buf *b,const char *s) { byte(b,(unsigned)strlen(s)); append(b,s,strlen(s)); }
static void load(Buf *b,const char *path) { FILE *f=fopen(path,"rb"); if(!f) fail(path); b->n=fread(b->b,1,CAP,f); REQUIRE(!ferror(f)&&feof(f)); REQUIRE(!fclose(f)); }
static void save(const Buf *b,const char *path) { FILE *f=fopen(path,"wb"); if(!f) fail(path); REQUIRE(fwrite(b->b,1,b->n,f)==b->n); REQUIRE(!fclose(f)); }
static int valid(unsigned m,unsigned o) {
    static const unsigned k[]={3,25,30,47,50,51,58,91};
    static const unsigned u[]={1,2,5,6,22,23,33,37,41,42,56,57,69,87,88,89,90,91,92,93,99,100,101,107,108,110,113,114,124,125,150,153,154,159,173,174};
    const unsigned *a=m==1?k:u; size_t n=m==1?sizeof(k)/sizeof(*k):sizeof(u)/sizeof(*u),i;
    if(m==3) return o==57||o==69;
    if(m!=1&&m!=2) return 0;
    for(i=0;i<n;i++) if(a[i]==o) return 1;
    return 0;
}
static void iconcheck(const Buf *b,const char *glyph) {
    static const unsigned h[]={1,0,0,16,16,2,0}; unsigned i,j,a,x; char row[80]; FILE *f;
    REQUIRE(b->n==78); for(i=0;i<7;i++) REQUIRE(w(b->b,2*i)==h[i]);
    f=fopen(glyph,"r"); if(!f) fail(glyph);
    for(i=0;i<16;i++) { REQUIRE(fgets(row,sizeof row,f)!=NULL); REQUIRE(strcspn(row,"\r\n")==16);
        a=b->b[14+2*i]*256u+b->b[15+2*i]; x=b->b[46+2*i]*256u+b->b[47+2*i]; REQUIRE(!(a&x));
        for(j=0;j<16;j++){ unsigned mask=1u<<(15-j); REQUIRE(row[j]==((a&mask)?'.':(x&mask)?'W':'#')); }
    } REQUIRE(fgets(row,sizeof row,f)==NULL); fclose(f);
}
/* The compact action state shares SS with DS. Check the assembled offset
 * constants against linked addresses, including signed API displacements. */
static void statecheck(const char *path) {
    struct Sym { char name[128]; unsigned long addr; char kind; };
    static struct Sym sym[2048];
    FILE *f=fopen(path,"r"); char line[256],name[128],target[128],kind;
    unsigned long addr,base=0; size_t n=0,i,j,checks=0; int found=0,delta;
    REQUIRE(f!=NULL);
    while(fgets(line,sizeof line,f)) if(sscanf(line,"%lx %c %127s",&addr,&kind,name)==3) {
        REQUIRE(n<sizeof sym/sizeof *sym); strcpy(sym[n].name,name); sym[n].addr=addr; sym[n++].kind=kind;
        if(!strcmp(name,"state_page")){base=addr;found=1;}
    }
    REQUIRE(!ferror(f)); fclose(f); REQUIRE(found);
    for(i=0;i<n;i++) if(!strncmp(sym[i].name,"S_",2)) {
        REQUIRE(sym[i].kind=='a'||sym[i].kind=='A');
        delta=(int)(sym[i].addr&65535u); if(delta>=32768) delta-=65536;
        REQUIRE(delta>=-128 && delta<=127);
        if(!strncmp(sym[i].name,"S_api_",6)) snprintf(target,sizeof target,"api_slot_%s",sym[i].name+6);
        else snprintf(target,sizeof target,"%s",sym[i].name+2);
        for(j=0;j<n;j++) if(!strcmp(sym[j].name,target)) break;
        REQUIRE(j<n && (long)sym[j].addr==(long)base+delta); checks++;
    }
    REQUIRE(checks==57); printf("PASS: %zu linked action-state offsets (signed 8-bit).\n",checks);
}
static void emit(const char **v) {
    static Buf code,data,menu,icon,out; static Fix fix[CAP/5]; static unsigned char symbols[CAP];
    size_t i,j,count=0,seen=0,st,rs[2],at; unsigned m,o,mark; char line[256],name[128],kind; unsigned long addr; FILE *f;
    statecheck(v[2]); load(&code,v[0]); load(&data,v[1]); load(&menu,v[3]); load(&icon,v[4]); iconcheck(&icon,v[5]);
    REQUIRE(code.n>0 && data.n>0 && code.n<65536 && data.n<65536 && menu.n>0);
    f=fopen(v[2],"r"); if(!f) fail(v[2]);
    while(fgets(line,sizeof line,f)) if(sscanf(line,"%lx %c %127s",&addr,&kind,name)==3 && !strncmp(name,"api_site_",9)) {
        REQUIRE(addr+5<=code.n && !symbols[addr] && code.b[addr]==0x9a && w(code.b,addr+1)==65535); symbols[addr]=1; seen++;
    } REQUIRE(!ferror(f)); fclose(f);
    for(i=0;i+4<code.n;i++) if(code.b[i]==0x9a && w(code.b,i+1)==65535) {
        REQUIRE(symbols[i]); mark=w(code.b,i+3); m=(mark>>12)-8; o=mark&4095; REQUIRE(valid(m,o));
        REQUIRE(count<sizeof fix/sizeof *fix); fix[count++]=(Fix){(unsigned)i+1,m,o}; pw(&code,i+3,0);
    } REQUIRE(count==seen && count>0);
    zero(&out,NE+64+16); memcpy(out.b,"MZ",2); pw(&out,8,4); pw(&out,12,65535); pw(&out,16,0xb8); pw(&out,24,0x40); pd(&out,60,NE);
    memcpy(out.b+64,"\xb4\x4c\xcd\x21",4); memcpy(out.b+NE,"NE\x05\x01",4);
    pw(&out,NE+6,1); pw(&out,NE+12,2); pw(&out,NE+14,2); pw(&out,NE+16,4096); pw(&out,NE+18,4096);
    pw(&out,NE+22,1); pw(&out,NE+26,2); pw(&out,NE+28,2); pw(&out,NE+30,2); pw(&out,NE+32,1); pw(&out,NE+34,64); pw(&out,NE+50,1); pw(&out,NE+52,2); out.b[NE+54]=2; pw(&out,NE+62,0x0201);
    st=NE+64; pw(&out,NE+36,(unsigned)(out.n-NE)); word(&out,1);
    for(i=0;i<2;i++){ word(&out,i?0x8004:0x8003); word(&out,1); zero(&out,4); rs[i]=out.n; zero(&out,4); word(&out,i?0x70:0x30); word(&out,0x8001); zero(&out,4); }
    zero(&out,3); pw(&out,NE+38,(unsigned)(out.n-NE)); pascal(&out,"NS"); zero(&out,3);
    pw(&out,NE+40,(unsigned)(out.n-NE)); word(&out,1); word(&out,8);
    pw(&out,NE+42,(unsigned)(out.n-NE)); byte(&out,0); pascal(&out,"KERNEL"); pascal(&out,"USER");
    pw(&out,NE+4,(unsigned)(out.n-NE)); byte(&out,0); pd(&out,NE+44,(unsigned long)out.n); byte(&out,0); align(&out);
    at=out.n; append(&out,code.b,code.n); word(&out,(unsigned)count);
    /* Preserve first-occurrence import ordering and one relocation per site. */
    for(i=0;i<count;i++) {
        for(j=0;j<i;j++) if(fix[j].module==fix[i].module&&fix[j].ordinal==fix[i].ordinal) break;
        if(j<i) continue;
        for(j=i;j<count;j++) if(fix[j].module==fix[i].module&&fix[j].ordinal==fix[i].ordinal) {
            byte(&out,3); byte(&out,1); word(&out,fix[j].site); word(&out,fix[j].module); word(&out,fix[j].ordinal);
        }
    }
    pw(&out,st,(unsigned)(at/2)); pw(&out,st+2,(unsigned)code.n); pw(&out,st+4,0x1d70); pw(&out,st+6,(unsigned)code.n);
    align(&out); at=out.n; i=data.n; while(i&&data.b[i-1]==0) i--; append(&out,data.b,i); byte(&out,0); if((i+1)&1){byte(&out,0);i++;}
    pw(&out,st+8,(unsigned)(at/2)); pw(&out,st+10,(unsigned)(i+1)); pw(&out,st+12,0x0c51); pw(&out,st+14,(unsigned)data.n);
    for(i=0;i<2;i++){ Buf *b=i?&menu:&icon; align(&out); at=out.n; append(&out,b->b,b->n); align(&out); pw(&out,rs[i],(unsigned)(at/2)); pw(&out,rs[i]+2,(unsigned)((out.n-at)/2)); }
    pw(&out,2,(unsigned)(out.n%512)); pw(&out,4,(unsigned)((out.n+511)/512)); if(out.n>LIMIT) fprintf(stderr,"NE candidate: %zu bytes; exceeds %u-byte limit by %zu bytes\n",out.n,LIMIT,out.n-LIMIT); REQUIRE(out.n<=LIMIT); save(&out,v[6]);
    printf("NE: %zu bytes, %zu code, %zu stored data, %zu allocated data, %zu import fixups, %zu bytes free\n",out.n,code.n,(size_t)w(out.b,st+10),data.n,count,LIMIT-out.n);
}
static int contains(const unsigned char *b,size_t n,const unsigned char *p,size_t k) { size_t i; for(i=0;i+k<=n;i++) if(!memcmp(b+i,p,k)) return 1; return 0; }
/* Validate the ordered module/ordinal tables and their zero-initialized
   far-pointer slots, including the optional GDI group. */
static unsigned find_bytes(const unsigned char *b,size_t n,const void *v,size_t k) {
    size_t i; for(i=0;i+k<=n;i++) if(!memcmp(b+i,v,k)) return (unsigned)i;
    fail("expected byte sequence not found"); return 0;
}
static unsigned resolver_slots(const unsigned char *cs,size_t cn,const Buf *t) {
    unsigned off=find_bytes(cs,cn,t->b,t->n); size_t i; unsigned found=0,slot=0;
    for(i=0;i+6<=cn;i++) if(cs[i]==0xbe && w(cs,i+1)==off && cs[i+3]==0xbf) { slot=w(cs,i+4); found++; }
    REQUIRE(found==1); return slot;
}
static unsigned audit_resolver(const unsigned char *cs,size_t cn,const unsigned char *ds,size_t dn) {
    static Buf t,g; unsigned u,k,f,slot,gd,i; size_t j; unsigned refs[29]={0};
    static const unsigned char user[]={106,1,2,6,22,33,37,41,42,56,57,69,99,100,101,107,108,113,114,150,153,154,159,173,174,0};
    static const unsigned char kernel[]={3,25,58,0},gdi[]={57,69,0};
    u=find_bytes(ds,dn,"USER",5); k=find_bytes(ds,dn,"KERNEL",7); f=find_bytes(ds,dn,"GDI",4);
    t.n=g.n=0; word(&t,u); append(&t,user,sizeof user); word(&t,k); append(&t,kernel,sizeof kernel); word(&t,0);
    word(&g,f); append(&g,gdi,sizeof gdi); word(&g,0);
    slot=resolver_slots(cs,cn,&t)+4; gd=resolver_slots(cs,cn,&g);
    REQUIRE(slot>=dn && gd==slot+27*4 && gd+8<=20480);
    for(j=0;j+4<=cn;j++) if(cs[j]==0xff && cs[j+1]==0x1e) {
        unsigned p=w(cs,j+2); if(p>=slot && p<gd+8) { REQUIRE((p-slot)%4==0); refs[(p-slot)/4]++; }
    }
    /* State-page base immediately follows the 29 contiguous slots. */
    { unsigned base=slot+116,compact=0,base_loads=0;
      for(j=0;j+3<=cn;j++) {
          if(cs[j]==0xbd && w(cs,j+1)==base) base_loads++;
          if(cs[j]==0xff && cs[j+1]==0x5e) {
              int off=(int)cs[j+2]; if(off>=128) off-=256;
              if(off>=-116 && off<=-4 && off%4==0) { refs[(116+off)/4]++; compact++; }
          }
      }
      REQUIRE(compact==27 && base_loads==4);
      puts("PASS: 27 compact API references and four action-state entry points.");
    }
    for(i=0;i<29;i++) REQUIRE(refs[i]>0);
    REQUIRE(contains(ds,dn,(const unsigned char*)"NowShell\0Font",14));
    puts("PASS: dynamic import ordinal tables, 29 far-pointer slots, optional font key.");
    return slot+20*4; /* USER.154: CheckMenuItem */
}
static void audit(const char **v) {
    static Buf b,icon,menu; unsigned char *cs,*ds; size_t n,st,co,cn,doff,dn,ro,rl,p,i,j,count,table=0,hits=0,ident; unsigned m,o,checkmenu; static unsigned char seen[CAP];
    static const unsigned ids[]={8,7,6,3,4,9}; static const char *classes[]={"STATIC","LISTBOX","STATIC","STATIC","EDIT","EDIT"};
    load(&b,v[0]); load(&icon,v[1]); load(&menu,v[2]); iconcheck(&icon,v[3]);
    REQUIRE(b.n>=NE+80 && b.n<=LIMIT && !memcmp(b.b,"MZ",2) && d(b.b,60)==NE && !memcmp(b.b+NE,"NE\x05\x01",4)); n=NE;
    REQUIRE((w(b.b,4)-1)*512u+(w(b.b,2)?w(b.b,2):512)==b.n);
    REQUIRE(w(b.b,n+14)==2 && w(b.b,n+16)==4096 && w(b.b,n+18)==4096 && w(b.b,n+22)==1 && w(b.b,n+26)==2 && w(b.b,n+28)==2 && w(b.b,n+30)==2 && w(b.b,n+50)==1 && w(b.b,n+52)==2);
    st=n+w(b.b,n+34); REQUIRE(st+16<=b.n); co=2u*w(b.b,st); cn=w(b.b,st+2); doff=2u*w(b.b,st+8); dn=w(b.b,st+10);
    REQUIRE(co+cn+2<=doff && doff+dn<=b.n && dn>=16 && w(b.b,st+4)==0x1d70 && w(b.b,st+6)==cn && w(b.b,st+12)==0x0c51 && w(b.b,st+14)==20480);
    cs=b.b+co; ds=b.b+doff; REQUIRE(!memcmp(ds,"\0\0\0\0\5\0\0\0\0\0\0\0\0\0\0\0",16));
    /* The mov SI / mov DI signature also occurs in a file prompt; require
       a fully valid native control table before counting either reference. */
    for(i=0;i+6<=cn;i++) if(cs[i]==0xbe && !memcmp(cs+i+3,"\xbf\x0c\0",3)) {
        unsigned candidate=w(cs,i+1); size_t k;
        if(candidate+60>cn) continue;
        for(k=0;k<6;k++) {
            size_t c=cs[candidate+10*k];
            if(c+strlen(classes[k])+1>dn || memcmp(ds+c,classes[k],strlen(classes[k])+1) || cs[candidate+10*k+9]!=ids[k]) break;
        }
        if(k!=6) continue;
        if(hits) REQUIRE(table==candidate);
        table=candidate; hits++;
    }
    REQUIRE(hits==2 && table+60<=cn);
    p=co+cn; count=w(b.b,p); REQUIRE(count==5 && p+2+8*count<=doff); p+=2;
    for(i=0;i<count;i++,p+=8){ j=w(b.b,p+2); m=w(b.b,p+4); o=w(b.b,p+6); REQUIRE(b.b[p]==3 && b.b[p+1]==1 && j>0 && j+3<cn && !seen[j] && cs[j-1]==0x9a && w(cs,j)==65535 && w(cs,j+2)==0 && valid(m,o)); seen[j]=1; }
    for(i=0;i+4<cn;i++) if(cs[i]==0x9a && w(cs,i+1)==65535 && w(cs,i+3)==0) REQUIRE(seen[i+1]);
    checkmenu=audit_resolver(cs,cn,ds,dn);
    /* Keyboard-only clipboard: no editor menu clipboard entries. */
    { static const unsigned char editor[]={0x10,'E','d','i','t','o','r',0,0,20,0,'E','d','i','t',0,0,24,0,'S','a','v','e',0,0,28,0,'N','e','x','t',0,0x80,25,0,'C','l','o','s','e',0};
      REQUIRE(contains(menu.b,menu.n,editor,sizeof editor));
      puts("PASS: keyboard-only editor menu resource.");
    }
    p=n+w(b.b,n+36); REQUIRE(p+44<=b.n && w(b.b,p)==1); p+=2;
    for(i=0;i<2;i++){ Buf *r=i?&menu:&icon; REQUIRE(w(b.b,p)==(i?0x8004:0x8003) && w(b.b,p+2)==1); p+=8; ro=2u*w(b.b,p); rl=2u*w(b.b,p+2); ident=w(b.b,p+6); REQUIRE(ro>=doff+dn && ro+rl<=b.n && ident==0x8001 && w(b.b,p+4)==(i?0x70:0x30) && rl==((r->n+1)&~(size_t)1) && !memcmp(b.b+ro,r->b,r->n)); if(rl>r->n) REQUIRE(b.b[ro+r->n]==0); p+=12; }
    REQUIRE(w(b.b,p)==0);
    REQUIRE(contains(ds,dn,(const unsigned char*)"NowShell.Run",13) && contains(ds,dn,(const unsigned char*)"NowShell.Filters",17));
    REQUIRE(contains(cs,cn,(const unsigned char*)"\xbe\0\x48\xb8\x03\0",6) && contains(cs,cn,(const unsigned char*)"\xbe\0\x4c\xb8\x01\0",6));
    REQUIRE(contains(cs,cn,(const unsigned char*)"\x80\x7e\x2f\x02",4) && contains(cs,cn,(const unsigned char*)"\xac\x3c\x26",3));
    REQUIRE(contains(cs,cn,(const unsigned char*)"\xf6\xc4\x04",3));
    /* Details XOR, menu handle and check flag all reference the compact page. */
    hits=0; for(i=0;i+18<=cn;i++) if(cs[i]==0x80 && cs[i+1]==0x76 && cs[i+3]==8 && cs[i+4]==0xff && cs[i+5]==0x76 && !memcmp(cs+i+7,"\xb8\x13\0\x50\x8a\x46",6) && cs[i+13]==cs[i+2] && cs[i+14]==0x50 && !memcmp(cs+i+15,"\xff\x5e",2) && cs[i+17]==(unsigned char)(-36)) {
        unsigned char flag[]={0xf6,0x46,cs[i+2],8}, view[]={0x89,0x7e,cs[i+6]}; REQUIRE(cs[i+2]==58 && cs[i+6]==45 && contains(cs,cn,flag,sizeof flag)&&contains(cs,cn,view,sizeof view)); hits++;
    } REQUIRE(hits==1);
    /* Dense HWNDs: reversed creation index and same-index resize push. */
    { unsigned base=checkmenu+36, addr=base+33-2;
      unsigned char store[]={0x89,0x85,(unsigned char)addr,(unsigned char)(addr>>8)};
      unsigned char loadh[]={0xff,0xb5,(unsigned char)addr,(unsigned char)(addr>>8)};
      REQUIRE(contains(cs,cn,store,sizeof store)&&contains(cs,cn,loadh,sizeof loadh));
      puts("PASS: dense native handle creation/resize indexing.");
    }
    puts("PASS: NE layout, size, controls, imports, menu and icon resource integrity, icon masks, key caches, mnemonic handling, Details wiring.");
    puts("Runtime qualification: NOT RUN.");
}
/* Small stored-ZIP writer for build evidence. No compression library needed.
 * The archive contains only the explicitly selected relative file names. */
typedef struct { const char *name; uint32_t crc,size,offset; } ZipEntry;
static void zw(FILE *f,unsigned v) { REQUIRE(fputc(v&255,f)!=EOF && fputc((v>>8)&255,f)!=EOF); }
static void zd(FILE *f,uint32_t v) { zw(f,v&65535); zw(f,v>>16); }
static uint32_t zpos(FILE *f) { long p=ftell(f); REQUIRE(p>=0 && (unsigned long)p<=UINT32_MAX); return (uint32_t)p; }
static uint32_t zcrc(uint32_t c,const unsigned char *b,size_t n) {
    size_t i; unsigned j; for(i=0;i<n;i++){ c^=b[i]; for(j=0;j<8;j++) c=(c>>1)^((c&1)?UINT32_C(0xedb88320):0); } return c;
}
static void zname(FILE *f,const char *s) { size_t n=strlen(s); REQUIRE(fwrite(s,1,n,f)==n); }
static void collect(int argc,char **argv) {
    ZipEntry entries[32]; unsigned char buf[8192]; uint32_t central,end; size_t i,n; FILE *out,*in; unsigned count=(unsigned)argc-3;
    REQUIRE(count>0 && count<=32); out=fopen(argv[2],"wb"); if(!out) fail(argv[2]);
    for(i=0;i<count;i++) {
        ZipEntry *e=&entries[i]; uint32_t crc=UINT32_MAX; uint32_t size=0; e->name=argv[i+3]; REQUIRE(strlen(e->name)<=65535);
        in=fopen(e->name,"rb"); if(!in) fail(e->name);
        while((n=fread(buf,1,sizeof buf,in))!=0){ REQUIRE(n<=UINT32_MAX-size); size+=(uint32_t)n; crc=zcrc(crc,buf,n); }
        REQUIRE(!ferror(in) && !fseek(in,0,SEEK_SET)); e->size=size; e->crc=crc^UINT32_MAX; e->offset=zpos(out);
        zd(out,UINT32_C(0x04034b50)); zw(out,20); zw(out,0); zw(out,0); zw(out,0); zw(out,0x21); zd(out,e->crc); zd(out,size); zd(out,size); zw(out,(unsigned)strlen(e->name)); zw(out,0); zname(out,e->name);
        while((n=fread(buf,1,sizeof buf,in))!=0) REQUIRE(fwrite(buf,1,n,out)==n);
        REQUIRE(!ferror(in)); fclose(in); REQUIRE(zpos(out)-e->offset==30+strlen(e->name)+size);
    }
    central=zpos(out);
    for(i=0;i<count;i++) {
        ZipEntry *e=&entries[i]; zd(out,UINT32_C(0x02014b50)); zw(out,20); zw(out,20); zw(out,0); zw(out,0); zw(out,0); zw(out,0x21); zd(out,e->crc); zd(out,e->size); zd(out,e->size);
        zw(out,(unsigned)strlen(e->name)); zw(out,0); zw(out,0); zw(out,0); zw(out,0); zd(out,0); zd(out,e->offset); zname(out,e->name);
    }
    end=zpos(out); zd(out,UINT32_C(0x06054b50)); zw(out,0); zw(out,0); zw(out,count); zw(out,count); zd(out,end-central); zd(out,central); zw(out,0); REQUIRE(!fclose(out));
}
int main(int argc,char **argv) {
    if(argc==9 && !strcmp(argv[1],"emit")) emit((const char **)argv+2);
    else if(argc==6 && !strcmp(argv[1],"audit")) audit((const char **)argv+2);
    else if(argc>=4 && !strcmp(argv[1],"collect")) collect(argc,argv);
    else fail("usage: ne emit code data symbols menu icon glyph output | ne audit executable icon menu glyph | ne collect output.zip files...");
    return 0;
}
