#ifndef CT_MAPEDITS_H
#define CT_MAPEDITS_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define CTME_LIMIT (1u << 20)
static inline uint32_t ctme_u32(const uint8_t *p) {
    return (uint32_t)p[0] | (uint32_t)p[1]<<8 | (uint32_t)p[2]<<16 | (uint32_t)p[3]<<24;
}
static inline int ctme_valid(const uint8_t *p, size_t n) {
    if (!p || n < 12 || n > CTME_LIMIT || memcmp(p,"CTME",4)) return 0;
    uint32_t ver=ctme_u32(p+4), count=ctme_u32(p+8);
    size_t at=ver==2?20:12;
    if ((ver!=1 && ver!=2) || count>98304 || n!=at+6u*count) return 0;
    int active=count!=0;
    if (ver==2) for (size_t i=12;i<20;i++) {
        if (p[i]>=8 && p[i]!=255) return 0;
        if (p[i]!=255) active=1;
    }
    uint8_t seen[98304/8]={0};
    for (size_t i=at;i<n;i+=6) {
        const uint8_t *q=p+i;
        if(q[0]>=8||q[1]>=2||q[2]>=96||q[3]>=64||q[5]) return 0;
        unsigned k=(((unsigned)q[0]*2+q[1])*64+q[3])*96+q[2];
        if(seen[k/8] & (1u<<(k%8))) return 0;
        seen[k/8] |= 1u<<(k%8);
    }
    return active;
}
/* A v2 file must name the source explicitly. Legacy v1 and FF have
 * no fill; never invent a default or use the destination as its own source. */
static inline int ctme_fill(const uint8_t *p,size_t n,unsigned world) {
    if(world>=8 || !ctme_valid(p,n) || ctme_u32(p+4)!=2) return -1;
    unsigned src=p[12+world];
    return src<8 && src!=world ? (int)src : -1;
}
/* Validate before any cell is changed. The caller supplies original fill grids. */
static inline int ctme_apply(const uint8_t *p, size_t n, unsigned world, uint8_t grid[2][6144]) {
    if(world>=8 || !ctme_valid(p,n)) return 0;
    size_t at=ctme_u32(p+4)==2?20:12;
    for(size_t i=at;i<n;i+=6) {
        const uint8_t *q=p+i;
        if(q[0]==world) grid[q[1]][q[3]*96+q[2]]=q[4];
    }
    return 1;
}
#endif
