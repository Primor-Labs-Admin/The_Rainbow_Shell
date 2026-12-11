/* Synthetic registry-shaped table pack. Never loaded into gameplay; only
 * early startup failure tests with a deliberately nonexistent assets file. */
#include "datapack.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void p32(unsigned char* p,uint32_t v){for(int i=0;i<4;i++)p[i]=(unsigned char)(v>>(i*8));}
static void p64(unsigned char* p,uint64_t v){for(int i=0;i<8;i++)p[i]=(unsigned char)(v>>(i*8));}
static void add(FILE* f,unsigned char* directory,unsigned type,unsigned id,const unsigned char* b,size_t n){long pos=ftell(f);if(pos<0||n>UINT32_MAX||fwrite(b,1,n,f)!=n)exit(2);p32(directory,type);p32(directory+4,id);p32(directory+8,(uint32_t)pos);p32(directory+12,(uint32_t)n);}
int main(int argc,char**argv){
 if(argc!=2)return 2;FILE* f=fopen(argv[1],"wb");if(!f)return 2;
 unsigned count=(unsigned)ctTableDescCount+3;size_t head=12+count*16;unsigned char* d=calloc(1,head);if(!d)return 2;
 memcpy(d,"CTAS",4);p32(d+4,1);p32(d+8,count);if(fwrite(d,1,head,f)!=head)return 2;
 unsigned char h[32]={0};memcpy(h,"CTTB",4);p32(h+4,1);p32(h+8,sizeof(void*));p32(h+12,1);p32(h+16,ctTableDescCount);p32(h+20,ctTableDefineCount);p64(h+24,ctTableSetHash);
 add(f,d+12,64,0,h,sizeof h);unsigned char pool[1]={0};add(f,d+28,66,0,pool,1);
 size_t defs=4;for(int i=0;i<ctTableDefineCount;i++)defs+=1+strlen(ctTableDefines[i].name)+8;
 unsigned char* db=calloc(1,defs);if(!db)return 2;p32(db,ctTableDefineCount);size_t at=4;
 for(int i=0;i<ctTableDefineCount;i++){const CtTableDefine* t=&ctTableDefines[i];size_t z=strlen(t->name);if(z>255)return 2;db[at++]=(unsigned char)z;memcpy(db+at,t->name,z);at+=z;p64(db+at,t->var?0:(uint64_t)t->value);at+=8;}
 add(f,d+44,67,0,db,defs);free(db);
 for(int i=0;i<ctTableDescCount;i++){const CtTableDesc*t=&ctTableDescs[i];size_t name=strlen(t->name),off=(1+name+3)&~(size_t)3,rel=(t->elemSize?t->size/t->elemSize:0)*t->nPtr,n=off+16+4*rel+t->size;unsigned char* b=calloc(1,n);if(!b||name>255||n>UINT32_MAX)return 2;b[0]=(unsigned char)name;memcpy(b+1,t->name,name);p32(b+off,t->size);p64(b+off+4,t->layout);p32(b+off+12,rel);
  for(size_t r=0;r<rel;r++){size_t k=(r/t->nPtr)*t->elemSize+t->ptrOffs[r%t->nPtr];if(k+8>t->size)return 2;p32(b+off+16+4*r,k);p64(b+off+16+4*rel+k,UINT64_MAX);}
  add(f,d+60+16*i,65,(unsigned)i,b,n);free(b);
 }
 if(fseek(f,0,SEEK_SET)||fwrite(d,1,head,f)!=head||fclose(f))return 2;free(d);return 0;
}
