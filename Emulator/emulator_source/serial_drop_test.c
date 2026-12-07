#include <stdlib.h>
#include <stdio.h>
#include "cc784.h"
#include "render.h"
static float R[CC_ROWS][CC_COLS],G[CC_ROWS][CC_COLS]; static uint32_t buf[RENDER_W*RENDER_H];
int main(int c,char**v){ static uint8_t rom[0x4000]; FILE*f=fopen(v[1],"rb"); if(!fread(rom,1,0x4000,f))return 1;
 static uint8_t msg[256]; f=fopen(v[2],"rb"); int n=fread(msg,1,256,f); fclose(f); double delay=atof(v[3]);
 static cc784 m; static uint8_t keep[0x800];
 cc784_init(&m,rom,0x4000); m.in_detect=1; m.in_b1=0; cc784_run_cycles(&m,m.cpu_hz*5);
 for(int i=0;i<0x800;i++) keep[i]=m.ram[i];
 cc784_init(&m,rom,0x4000); m.in_detect=0; m.in_b1=1; if(getenv("KEEP")) for(int i=0;i<0x800;i++) m.ram[i]=keep[i];
 cc784_send_serial(&m,msg,n); m.tx_next=m.cpu.cyc+(uint64_t)(delay*m.cpu_hz);
 cc784_run_cycles(&m,m.cpu_hz*12);
 printf("delay %.1f ram: ",delay); for(int a=0x2C4;a<0x2C4+48;a++) printf("%02X ",m.ram[a]); printf("\n");
 cc784_run_cycles(&m,m.cpu_hz/30); cc784_take_frame(&m,R,G); cc784_run_cycles(&m,m.cpu_hz/30); cc784_take_frame(&m,R,G);
 render_sign(buf,R,G,0); FILE*o=fopen("out/drop.ppm","wb"); fprintf(o,"P6 %d %d 255\n",RENDER_W,RENDER_H);
 for(int i=0;i<RENDER_W*RENDER_H;i++){fputc(buf[i]>>16,o);fputc(buf[i]>>8,o);fputc(buf[i],o);} fclose(o);
}
