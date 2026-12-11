#ifndef CT_CAPTURE_PNG_H
#define CT_CAPTURE_PNG_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* RGB24 PNG, filter 0 and stored DEFLATE blocks. No new library dependency.
 * Exclusive creation; never overwrite an existing capture. */
static inline uint32_t CtPngCrc(uint32_t crc,const uint8_t* p,size_t n){
  while(n--){crc^=*p++;for(int j=0;j<8;j++)crc=(crc>>1)^(0xedb88320u&-(crc&1u));}return crc;
}
static inline void CtPngBE(uint8_t p[4],uint32_t v){
  p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;
}
static inline int CtPngChunk(FILE* f,const char type[4],const uint8_t* p,size_t n){
  uint8_t size[4],crc[4];CtPngBE(size,(uint32_t)n);
  CtPngBE(crc,CtPngCrc(CtPngCrc(0xffffffffu,(const uint8_t*)type,4),p,n)^0xffffffffu);
  return fwrite(size,1,4,f)==4&&fwrite(type,1,4,f)==4&&
    (!n||fwrite(p,1,n,f)==n)&&fwrite(crc,1,4,f)==4;
}
static inline int CtCapturePng(const char* path,const uint8_t* rgb,int w,int h){
  if(!path||!rgb||w<1||h<1||w>4096||h>4096)return 0;
  size_t row=(size_t)w*3+1,n=row*h,blocks=(n+65534)/65535,cap=n+blocks*5+6;
  uint8_t* raw=malloc(n),*z=malloc(cap);
  if(!raw||!z){free(raw);free(z);return 0;}
  for(int y=0;y<h;y++){raw[(size_t)y*row]=0;memcpy(raw+(size_t)y*row+1,rgb+(size_t)y*w*3,row-1);}
  size_t pos=0,at=0;z[pos++]=0x78;z[pos++]=0x01;
  uint32_t a=1,b=0;
  while(at<n){
    unsigned len=(unsigned)((n-at)>65535?65535:(n-at)),inv=len^65535;
    z[pos++]=(at+len==n);z[pos++]=(uint8_t)len;z[pos++]=(uint8_t)(len>>8);
    z[pos++]=(uint8_t)inv;z[pos++]=(uint8_t)(inv>>8);
    memcpy(z+pos,raw+at,len);
    for(unsigned i=0;i<len;i++){a=(a+raw[at+i])%65521;b=(b+a)%65521;}
    pos+=len;at+=len;
  }
  CtPngBE(z+pos,(b<<16)|a);pos+=4;free(raw);
  FILE* f=fopen(path,"wbx");
  if(!f){free(z);return 0;}
  const uint8_t sig[8]={137,80,78,71,13,10,26,10};
  uint8_t header[13]={0};CtPngBE(header,(uint32_t)w);CtPngBE(header+4,(uint32_t)h);header[8]=8;header[9]=2;
  int ok=fwrite(sig,1,8,f)==8&&CtPngChunk(f,"IHDR",header,13)&&CtPngChunk(f,"IDAT",z,pos)&&CtPngChunk(f,"IEND",NULL,0);
  free(z);if(fclose(f))ok=0;
  if(!ok)remove(path);
  return ok;
}
#endif
