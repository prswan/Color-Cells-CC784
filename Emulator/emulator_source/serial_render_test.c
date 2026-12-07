#include <stdio.h>
#include <string.h>
#include "cc784.h"
#include "render.h"
static float R[CC_ROWS][CC_COLS],G[CC_ROWS][CC_COLS]; static uint32_t buf[RENDER_W*RENDER_H];
int main(int c,char**v){ static uint8_t rom[0x4000]; FILE*f=fopen(v[1],"rb"); if(!fread(rom,1,0x4000,f))return 1;
 static cc784 m; cc784_init(&m,rom,0x4000); m.in_detect=0; m.in_b1=1;
 cc784_run_cycles(&m,m.cpu_hz*3);
 static uint8_t msg[]="\x01\x0e\x15" "BHELLO \x15" "EWORLD\x0d"; int n=strlen((char*)msg);
 for(int i=0;i<n;i++){ cc784_send_serial(&m,msg+i,1); cc784_run_cycles(&m,m.cpu_hz/4); }
 for(int k=0;k<3;k++){ cc784_run_cycles(&m,m.cpu_hz*1.3); cc784_run_cycles(&m,m.cpu_hz/30); cc784_take_frame(&m,R,G); cc784_run_cycles(&m,m.cpu_hz/30); cc784_take_frame(&m,R,G);
 render_sign(buf,R,G,0); char name[64]; sprintf(name,"out/serial_%d.ppm",k); FILE*o=fopen(name,"wb"); fprintf(o,"P6 %d %d 255\n",RENDER_W,RENDER_H);
 for(int i=0;i<RENDER_W*RENDER_H;i++){fputc(buf[i]>>16,o);fputc(buf[i]>>8,o);fputc(buf[i],o);} fclose(o);}
}
