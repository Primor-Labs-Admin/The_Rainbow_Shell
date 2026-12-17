#!/usr/bin/env python3
"""Compile the exact menu iterator with generated synthetic tables (no ROM)."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "motor/src/menu.c").read_text()
func = src.split("int CtMenuTechList(", 1)[1].split("// The hand's nav cell", 1)[0]
fixture = r'''
#include <stdint.h>
#include <stddef.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef struct { uint8_t *mem; } CtMenuHost;
static uint8_t ctTechBound[38],ctTechTabWin[6]={0,7,7,25,32,5},ctTechGroupMask[37];
static uint8_t learned[37], next[7], mem[0x2800];
static void CtMenuTechBits(const uint8_t *m,uint8_t *b,uint8_t *n){
  (void)m;memcpy(b,learned,37);memcpy(n,next,7);
}
static int CtMenuTechMp(int c,int id,int tab,int acc){return c+id+tab+acc;}
'''
fixture += "int CtMenuTechList(" + func
fixture += r'''
int main(void){
  CtMenuHost h={mem};
  unsigned checks=0;
  for(int i=0;i<37;i++){ctTechBound[i]=(uint8_t)(1+i*3);ctTechGroupMask[i]=0xfe;}
  ctTechBound[37]=0;
  for(int pat=0;pat<256;pat++){
    memset(learned,pat,sizeof learned);
    for(int c=0;c<7;c++)for(int tab=0;tab<3;tab++){
      next[c]=ctTechBound[ctTechTabWin[tab*2]];
      for(int cap=1;cap<=64;cap+=21){
        int id[65],mp[65],grp[65],dim[65];
        for(int i=0;i<65;i++)id[i]=mp[i]=grp[i]=dim[i]=-1;
        int n=CtMenuTechList(&h,c,tab,id,mp,grp,dim,cap),expect=0;
        for(int g=ctTechTabWin[tab*2];g<ctTechTabWin[tab*2]+ctTechTabWin[tab*2+1];g++){
          for(int b=0;b<(g==36?1:3);b++){
            if(!(pat&(0x80>>b))||expect>=cap)continue;
            assert(id[expect]==ctTechBound[g]+b && grp[expect]==g);
            assert(mp[expect]==c+id[expect]+tab);
            assert(dim[expect]==(next[c]==id[expect]));
            expect++;
          }
        }
        assert(n==expect && id[n]==-1 && grp[n]==-1 && mp[n]==-1 && dim[n]==-1);
        assert(CtMenuTechList(&h,c,tab,NULL,NULL,NULL,NULL,cap)==n);
        checks++;
      }
    }
  }
  assert(CtMenuTechList(&h,-1,2,NULL,NULL,NULL,NULL,1)==0);
  assert(CtMenuTechList(&h,7,2,NULL,NULL,NULL,NULL,1)==0);
  assert(CtMenuTechList(&h,1,2,NULL,NULL,NULL,NULL,0)==0);
  assert(CtMenuTechList(NULL,1,2,NULL,NULL,NULL,NULL,1)==0);
  memset(learned,0,sizeof learned);learned[36]=0xff;
  int id=-1;
  assert(CtMenuTechList(&h,1,2,&id,NULL,NULL,NULL,1)==1&&id==ctTechBound[36]);
  printf("menu tech iterator: %u synthetic cases plus invalid/final group checks\n",checks);
}
'''
with tempfile.TemporaryDirectory() as td:
    p = Path(td)/"fixture.c"; p.write_text(fixture)
    exe = Path(td)/"fixture"
    subprocess.run([os.environ.get("CC","cc"),"-std=c11","-O1","-g",
                    "-fsanitize=undefined","-fno-sanitize-recover=all",
                    str(p),"-o",str(exe)],check=True)
    subprocess.run([str(exe)],check=True,timeout=10)
