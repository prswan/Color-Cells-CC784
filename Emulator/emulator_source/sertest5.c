#include <stdio.h>
#include <string.h>
#include "cc784.h"
int main(int c,char**v){ static uint8_t rom[0x4000]; FILE*f=fopen(v[1],"rb"); if(!fread(rom,1,0x4000,f))return 1;
 static cc784 m; cc784_init(&m,rom,0x4000); m.in_detect=0; m.in_b1=1;
 cc784_run_cycles(&m,m.cpu_hz*3);
 static uint8_t msg[]="\x01\x0eTHE QUICK BROWN FOX JUMPS OVER THE LAZY DOG 0123456789\x0d"; int n=strlen((char*)msg);
 cc784_send_serial(&m,msg,n); cc784_run_cycles(&m,m.cpu_hz*10);
 printf("stored: "); for(int a=0x2C5;a<0x2C5+60;a++){int ch=m.ram[a]; if(ch>=0xD0)break; putchar(ch>=32&&ch<127?ch:'.');} printf("\n");
}
