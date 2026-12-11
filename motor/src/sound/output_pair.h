#ifndef CT_OUTPUT_PAIR_H
#define CT_OUTPUT_PAIR_H
#include <stdint.h>
/* Write the alternate stream at exactly the positions the primary FIFO will use,
   including overflow. head and len describe the primary ring before its write. */
static inline void CtOutputPairWrite(int16_t* dst,unsigned cap,unsigned head,unsigned len,const int16_t* src,int n) {
  if (!dst || !src || !cap || head>=cap || len>cap || n<=0) return;
  unsigned w=(head+len)%cap;
  for(int i=0;i<n;i++){
    dst[2*w]=src[2*i]; dst[2*w+1]=src[2*i+1];
    w=(w+1)%cap;
  }
}
#endif
