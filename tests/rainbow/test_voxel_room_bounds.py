#!/usr/bin/env python3
"""Compile the actual fieldVoxelRoom function with synthetic independent grids."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
src = (root / "motor/src/field.c").read_text()
func = src.split("static int fieldVoxelRoom(", 1)[1].split("/* V5: the bands", 1)[0]
fixture = r'''
#include <assert.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#define CT_DIO_CELLS 80
typedef struct { int cw,ch; uint8_t *shp; } Collision;
typedef struct { void *sd,*vm; uint8_t *base,*prio; Collision C;
                 int W,H,mx0,my0,mx1,my1; } Field;
typedef struct { const uint8_t *rgb,*prio,*shape; int cols,rows,ox,oy; } CtDioFrameIn;
'''
fixture += "static int fieldVoxelRoom(" + func
fixture += r'''
static uint8_t rgb[96*80*3],prio[96*80],shape[6*5];
static void check(Field *f){
  CtDioFrameIn in={0}; assert(fieldVoxelRoom(f,&in));
  int w=f->mx1-f->mx0,h=f->my1-f->my0;
  assert(in.cols==w/16 && in.rows==h/16);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    size_t i=(size_t)(f->my0+y)*f->W+f->mx0+x,j=(size_t)y*w+x;
    assert(!memcmp(in.rgb+j*3,rgb+i*3,3));
    assert(in.prio[j]==prio[i]);
  }
  for(int y=0;y<h/16;y++)for(int x=0;x<w/16;x++)
    assert(in.shape[y*in.cols+x]==shape[(f->my0/16+y)*f->C.cw+f->mx0/16+x]);
}
int main(void){
  for(size_t i=0;i<sizeof rgb;i++)rgb[i]=(uint8_t)(i*17+i/31);
  for(size_t i=0;i<sizeof prio;i++)prio[i]=(uint8_t)(i*7+i/17);
  for(size_t i=0;i<sizeof shape;i++)shape[i]=(uint8_t)i;
  Field f={&f,&f,rgb,prio,{4,3,shape},96,80,16,16,64,48};
  check(&f); f.mx0=f.my0=0; check(&f);
  CtDioFrameIn in={0};
  f.mx1=80;assert(!fieldVoxelRoom(&f,&in)); f.mx1=64;
  f.my1=64;assert(!fieldVoxelRoom(&f,&in)); f.my1=48;
  f.mx0=1;assert(!fieldVoxelRoom(&f,&in));f.mx0=0;
  f.W=64;f.H=48;check(&f);
  f.C.cw=6;f.C.ch=5;check(&f);
  f.mx1=80;assert(!fieldVoxelRoom(&f,&in));
  f.mx1=0;assert(!fieldVoxelRoom(&f,&in));
  puts("voxel room: independent strides, zero-copy, invalid masks OK");
}
'''
with tempfile.TemporaryDirectory() as td:
    p = Path(td) / "fixture.c"
    p.write_text(fixture)
    exe = Path(td) / "fixture"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O1", "-g",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all",
                    str(p), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
