#include "../src/ct_mapedits.h"
#include <assert.h>
#include <stdio.h>
int main(int argc, char **argv) {
    assert(argc==2);
    uint8_t data[2241], grid[2][6144], saved[2][6144];
    FILE *f=fopen(argv[1],"rb"); assert(f);
    size_t n=fread(data,1,sizeof data,f); fclose(f);
    assert(n==2240 && ctme_u32(data+8)==370 && ctme_valid(data,n));
    assert(ctme_fill(NULL,0,7)==-1);
    assert(ctme_fill(data,n-1,7)==-1);
    assert(ctme_fill(data,n,8)==-1);
    assert(ctme_fill(data,n,0)==-1);
    assert(ctme_fill(data,n,7)==1);
    uint8_t fill=data[19];
    data[19]=255; assert(ctme_fill(data,n,7)==-1);
    data[19]=7; assert(ctme_fill(data,n,7)==-1);
    data[19]=8; assert(ctme_fill(data,n,7)==-1);
    data[19]=fill;
    uint8_t v1[2232]; memcpy(v1,data,12); v1[4]=1;
    memcpy(v1+12,data+20,n-20);
    assert(ctme_valid(v1,sizeof v1) && ctme_fill(v1,sizeof v1,7)==-1);
    memset(grid,0xA5,sizeof grid); memcpy(saved,grid,sizeof grid);
    assert(!ctme_apply(data,n-1,7,grid) && !memcmp(grid,saved,sizeof grid));
    data[n]=0; assert(!ctme_valid(data,n+1));
    uint8_t old=data[4]; data[4]=3; assert(!ctme_valid(data,n)); data[4]=old;
    old=data[20]; data[20]=8; assert(!ctme_valid(data,n)); data[20]=old;
    uint8_t row[6]; memcpy(row,data+26,6); memcpy(data+26,data+20,6);
    assert(!ctme_valid(data,n)); memcpy(data+26,row,6);
    unsigned applied=0;
    for(unsigned w=0;w<8;w++){
        memset(grid,0xA5,sizeof grid); assert(ctme_apply(data,n,w,grid));
        for(size_t i=20;i<n;i+=6) if(data[i]==w) {
            assert(grid[data[i+1]][data[i+3]*96+data[i+2]]==data[i+4]); applied++;
        }
    }
    assert(applied==370);
    printf("CTME native: %u historical cells verified; 9 explicit fill controls; malformed data rejected atomically\n",applied);
    return 0;
}
