#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cc784.h"
static cc784 m; static uint8_t last_b4; static uint64_t edges[200000]; static uint8_t lev[200000]; static int ne;
static void (*orig_w)(void*,uint16_t,uint8_t);
static void hook(void*u,uint16_t a,uint8_t v){ if(a>=0x8000&&a<0xC000){ uint8_t b=(v>>4)&1; if(b!=last_b4&&ne<200000){edges[ne]=m.cpu.cyc;lev[ne]=b;ne++;last_b4=b;} } orig_w(u,a,v);}
int main(int c,char**v){ static uint8_t rom[0x4000]; FILE*f=fopen(v[1],"rb"); if(!fread(rom,1,0x4000,f))return 1;
 cc784_init(&m,rom,0x4000); m.in_detect=0; m.in_b1=1; int normal=c>2?atoi(v[2]):0; cc784_set_serial_sense(&m,normal);
 orig_w=m.cpu.write_byte; m.cpu.write_byte=hook; last_b4=normal; /* idle */
 cc784_run_cycles(&m,m.cpu_hz*3);
 static uint8_t msg[]="\x01\x0eHELLO WORLD\x0d"; int n=strlen((char*)msg);
 for(int i=0;i<n;i++){ cc784_send_serial(&m,msg+i,1); cc784_run_cycles(&m,m.cpu_hz/4); }
 cc784_run_cycles(&m,m.cpu_hz*3);
 /* decode TX edges: line level = b4 (inverted if !normal) */
 double bit=(double)m.cpu_hz/300; printf("echo: ");
 int idle = normal?1:0;
 for(int i=0;i<ne;i++){ if(lev[i]==idle) continue; /* start edge */
   uint64_t t0=edges[i]; int byte=0;
   for(int b=0;b<8;b++){ uint64_t ts=t0+(uint64_t)((1.5+b)*bit); int l=idle; for(int k=0;k<ne&&edges[k]<=ts;k++) l=lev[k]; int mark=(l==idle); byte|=mark<<b; }
   printf("%02X'%c' ",byte,byte>=32&&byte<127?byte:'.');
   uint64_t tend=t0+(uint64_t)(9.6*bit); while(i+1<ne&&edges[i+1]<tend) i++; }
 printf("\nram msgs: "); for(int a=0x2C4;a<0x2F0;a++) printf("%02X ",m.ram[a]); printf("\n");
}
