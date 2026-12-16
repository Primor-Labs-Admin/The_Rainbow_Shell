#ifndef CT_TE_SHA256_H
#define CT_TE_SHA256_H
/* SHA-256 (FIPS 180-4), self-contained, header-only. Moved out of ct_te_r14.h
 * (unchanged) so small headers (TE-27 catalog) can use it without the R14 I/O. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
static inline uint32_t CtTeSha256Rot(uint32_t x,unsigned n){return (x>>n)|(x<<(32-n));}
static inline void CtTeSha256Block(uint32_t h[8],const uint8_t b[64]){
  static const uint32_t k[64]={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t w[64],a[8];
  for(unsigned i=0;i<16;i++)w[i]=(uint32_t)b[i*4]<<24|(uint32_t)b[i*4+1]<<16|(uint32_t)b[i*4+2]<<8|b[i*4+3];
  for(unsigned i=16;i<64;i++){
    uint32_t s0=CtTeSha256Rot(w[i-15],7)^CtTeSha256Rot(w[i-15],18)^(w[i-15]>>3);
    uint32_t s1=CtTeSha256Rot(w[i-2],17)^CtTeSha256Rot(w[i-2],19)^(w[i-2]>>10);
    w[i]=w[i-16]+s0+w[i-7]+s1;
  }
  memcpy(a,h,sizeof a);
  for(unsigned i=0;i<64;i++){
    uint32_t t1=a[7]+(CtTeSha256Rot(a[4],6)^CtTeSha256Rot(a[4],11)^CtTeSha256Rot(a[4],25))+
      ((a[4]&a[5])^(~a[4]&a[6]))+k[i]+w[i];
    uint32_t t2=(CtTeSha256Rot(a[0],2)^CtTeSha256Rot(a[0],13)^CtTeSha256Rot(a[0],22))+
      ((a[0]&a[1])^(a[0]&a[2])^(a[1]&a[2]));
    memmove(a+1,a,7*sizeof a[0]);a[4]+=t1;a[0]=t1+t2;
  }
  for(unsigned i=0;i<8;i++)h[i]+=a[i];
}
static inline void CtTeSha256(const uint8_t* p,size_t n,uint8_t out[32]){
  uint32_t h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
  uint8_t blk[64];
  /* Quotient and remainder make the block and padding bounds explicit. */
  size_t blocks=n/64, r=n%64;
  for(size_t i=0;i<blocks;i++){memcpy(blk,p+i*64,64);CtTeSha256Block(h,blk);}
  memset(blk,0,sizeof blk);if(r)memcpy(blk,p+(n-r),r);blk[r]=0x80;
  if(r>=56){CtTeSha256Block(h,blk);memset(blk,0,sizeof blk);}
  uint64_t bits=(uint64_t)n*8;
  for(unsigned j=0;j<8;j++)blk[63-j]=(uint8_t)(bits>>(8*j));
  CtTeSha256Block(h,blk);
  for(unsigned j=0;j<32;j++)out[j]=(uint8_t)(h[j/4]>>(24-8*(j%4)));
}

/* Lower-case hex of a SHA-256 digest of p[0..n). */
static inline void CtTeSha256Hex(const uint8_t* p,size_t n,char out[65]){
  static const char hex[]="0123456789abcdef";uint8_t d[32];CtTeSha256(p,n,d);
  for(unsigned i=0;i<32;i++){out[2*i]=hex[d[i]>>4];out[2*i+1]=hex[d[i]&15];}
  out[64]=0;
}
#endif
