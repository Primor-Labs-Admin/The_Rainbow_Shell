#ifndef CT_ABALONE_WINDOW_H
#define CT_ABALONE_WINDOW_H
#include "ct_ui_opacity.h"
/* Original pearlescent glass UI. Known background pixels only. */
static inline int CtAbaloneEnabled(const char *selection,const char *profile) {
  return selection && *selection && profile && !strcmp(profile,"abalone") &&
    CtModSelectionValid(selection) && !strchr(selection,',');
}
static inline int CtAbalonePixel(uint8_t out[3],int x,int y,int w,int h) {
  if (w<6 || h<6 || x<0 || y<0 || x>=w || y>=h) return 0;
  int ex=x<w-1-x?x:w-1-x, ey=y<h-1-y?y:h-1-y;
  int edge=ex<ey?ex:ey;
  if (ex+ey<2) return 0;
  if (edge==0) { out[0]=9;out[1]=19;out[2]=24;return 100; }
  if (edge==1) {
    int t=x*100/(w-1);
    out[0]=(uint8_t)(108+55*t/100);
    out[1]=(uint8_t)(170-30*t/100);
    out[2]=(uint8_t)(163+29*t/100);
    return 100;
  }
  out[0]=(uint8_t)(13+8*y/(h-1));
  out[1]=(uint8_t)(27-8*y/(h-1));
  out[2]=(uint8_t)(32+9*y/(h-1));
  return 86;
}
/* Recolor only known chrome, not text/icons. Luminance preserves the original
 * frame relief and selected/dimmed states. Full-screen menus have no live
 * scene underneath, so their background is intentionally opaque. */
static inline void CtAbaloneChrome(uint8_t rgb[3],int r,int g,int b,int x,int width,int frame) {
  int l=(54*r+183*g+19*b+128)/256;
  int t=width>1 ? x*100/(width-1) : 0;
  if (t<0) t=0;
  if (t>100) t=100;
  if (frame && l>=96) {
    // Preserve the original selection/dimming luminance while raising
    // the contrast of pearlescent bevels shared by native menus and shops.
    rgb[0]=(uint8_t)(l*(148+61*t/100)/255);
    rgb[1]=(uint8_t)(l*(210-30*t/100)/255);
    rgb[2]=(uint8_t)(l*(203+34*t/100)/255);
  } else {
    rgb[0]=(uint8_t)(l*(24+12*t/100)/255);
    rgb[1]=(uint8_t)(l*(48-12*t/100)/255);
    rgb[2]=(uint8_t)(l*(56+6*t/100)/255);
  }
}
#endif
