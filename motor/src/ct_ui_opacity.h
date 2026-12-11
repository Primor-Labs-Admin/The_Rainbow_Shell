/* Generic compositing hook: opacity of UI backgrounds, not glyphs.
 * Default is exactly opaque. External session selection supplies the value. */
#ifndef CT_UI_OPACITY_H
#define CT_UI_OPACITY_H
#include <stdint.h>
#include "ct_mod_selection.h"
static inline int CtUiOpacity(const char *selection,const char *profile) {
  if (!selection || !*selection || !profile || !*profile || !CtModSelectionValid(selection) || strchr(selection,',')) return 100;
  if (!strcmp(profile,"75")) return 75;
  if (!strcmp(profile,"50")) return 50;
  if (!strcmp(profile,"25")) return 25;
  return 100;
}
static inline uint8_t CtUiBlendChannel(uint8_t background,uint8_t foreground,int opacity) {
  if (opacity >= 100 || opacity < 0) return foreground;
  return (uint8_t)((background*(100-opacity)+foreground*opacity+50)/100);
}
static inline int CtUiBodyOpacity(int x,int y,int w,int h,int opacity) {
  return x>=4 && x<w-4 && y>=4 && y<h-4 ? opacity : 100;
}
static inline void CtUiBlend(uint8_t *dst,const uint8_t *src,int opacity) {
  for (int c=0;c<3;c++) dst[c]=CtUiBlendChannel(dst[c],src[c],opacity);
}
#endif
