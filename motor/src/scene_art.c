// Generic two-layer mirrored horizon and side-image composition. Session parameters come from external profiles.
#include "scene_art.h"
#include "widext.h"
#include <string.h>
#include <math.h>


static CtSeqHorizon g_horizon;
static int g_horizonActive;
static uint8_t g_hzOrig[256][256];
static uint32_t g_hzKey = 0xFFFFFFFFu;

static int tilePixel(const CtSeqPic* p, unsigned chr, uint16_t e, int x, int y) {
  int row = (e & 0x8000) ? 7 - y : y, col = (e & 0x4000) ? x : 7 - x;
  unsigned base = chr + (unsigned)(e & 0x3FF) * 16;
  uint16_t a = p->vram[(base + row) & 0x7FFF], b = p->vram[(base + 8 + row) & 0x7FFF];
  return ((a >> col) & 1) | (((a >> (8 + col)) & 1) << 1) | (((b >> col) & 1) << 2) | (((b >> (8 + col)) & 1) << 3);
}

static void horizonPaletteMap(void);
static void horizonBuild(const CtSeqPic* p) {
  const unsigned map = (unsigned)(p->r[0x07] & 0xFC) << 8, chr = (unsigned)(p->r[0x0B] & 0x0F) << 12;
  uint32_t key = 2166136261u;
  for (unsigned i = 0; i < 0x400; i++) key = (key ^ p->vram[(map + i) & 0x7FFF]) * 16777619u;
  for (unsigned i = 0; i < 0x4000; i += 61) key = (key ^ p->vram[(chr + i) & 0x7FFF]) * 16777619u;
  if (key == g_hzKey) return;
  g_hzKey = key;
  for (int ty = 0; ty < 32; ty++)
    for (int tx = 0; tx < 32; tx++) {
      uint16_t e = p->vram[(map + ((ty * 32 + tx + g_horizon.tileShift) & 1023)) & 0x7FFF];
      for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++) {
          int c = tilePixel(p, chr, e, x, y);
          g_hzOrig[ty * 8 + y][tx * 8 + x] = (uint8_t)(c ? ((e >> 10) & 7) * 16 + c : 0);
        }
    }
  horizonPaletteMap();
}

static const CtWideExt* g_hzSteam;
static CtWideExt g_hzSteamExt;
static uint8_t g_hzWingMap[128];
static int steamPx(int plane, int x, int y, int dpage) {
  const CtWideExt* e = g_hzSteam;
  int c = (x >> 4) + (e->w - 16) / 2, r = y >> 4;
  if (c < 0 || c >= e->w || r < 0 || r >= e->h) return 0;
  unsigned v = e->planes[(size_t)plane * e->w * e->h + (size_t)r * e->w + c];
  if (!v) return 0;
  unsigned t = v - 1, page = (t >> 8) + (unsigned)(dpage & 0x7F), trow = ((t >> 4) & 15) + (dpage & 0x80 ? 1 : 0);
  if ((t >> 8) < 1 || page > 7 || !e->pageSheet[page] || trow > 15) return -1;
  return e->pageSheet[page][(trow * 16 + (y & 15)) * 256 + (t & 15) * 16 + (x & 15)];
}
static void horizonPaletteMap(void) {
  for (int i = 0; i < 128; i++) g_hzWingMap[i] = (uint8_t)i;
  const uint8_t* sp = g_hzSteam ? g_hzSteam->steamPal : NULL;
  if (!sp) return;
  static int votes[128][128]; memset(votes, 0, sizeof votes);
  for (int y = 0; y < 256; y++)
    for (int side = 0; side < 2; side++) {
      const int a = steamPx(g_horizon.wingPlane, side ? 256 : -1, y, 0), b = g_hzOrig[y][side ? 255 : 0];
      if (a > 0 && a < 128 && b && b < 128 && sp[2 * a] == sp[2 * b] && sp[2 * a + 1] == sp[2 * b + 1]) votes[a][b]++;
    }
  for (int i = 1; i < 128; i++) {
    int best = i;
    if (!votes[i][i])
      for (int j = 1; j < 128; j++) if (votes[i][j] > votes[i][best]) best = j;
    g_hzWingMap[i] = (uint8_t)best;
  }
}
static int bandRow(int x, int y) {
  int b = steamPx(g_horizon.glowPlane, x, y, g_horizon.delta);
  if (b <= 0 && y >= g_horizon.hi) b = steamPx(g_horizon.glowPlane, x, y - 16, 0x80 | g_horizon.delta);
  return b > 0 ? b : 0;
}
static int g_hzSkyVofs;
static unsigned g_hzPlanetSc;
static int g_hzPlanetVofs;
static int bg2Index(const CtSeqPic* p, unsigned sc, int mx, int my);
static int planetUnder(const CtSeqPic* p, int sky, int mx, int line, int my) {
  return sky ? bg2Index(p, g_hzPlanetSc, mx, (line + g_hzPlanetVofs) & 0x3FF) : bg2Index(p, p->r[0x08], mx, my);
}
static int g_hzClip[2];
static double g_hzQ2;
static int horizonIndex(int v) {
  return v==g_horizon.src ? g_horizon.dst : v;
}
static int skyMapPixel(const CtSeqPic* p, int col, int ys) {
  const unsigned chr = (unsigned)(p->r[0x0B] >> 4) << 12;
  uint16_t e = p->vram[(((unsigned)g_horizon.skySC << 8) + (unsigned)(ys >> 3) * 32 + (unsigned)((col >> 3) & 31)) & 0x7FFF];
  int c = tilePixel(p, chr, e, col & 7, ys & 7);
  return c ? (int)((e >> 10) & 7) * 16 + c : 0;
}
static int horizonPx(int x, int ys, int* band) {
  int xe = x, dy = 0;
  if (x < g_hzClip[0] || x > g_hzClip[1]) {
    xe = x < 0 ? g_hzClip[0] : g_hzClip[1];
    const double u = x - 127.5, ue = xe - 127.5;
    dy = (int)floor(g_hzQ2 * (u * u - ue * ue) + 0.5);
  }
  int v = steamPx(g_horizon.glowPlane, xe, ys - dy, 0);
  if (v < 0 && ys >= g_horizon.lo && ys - dy < g_horizon.lo) v = steamPx(g_horizon.glowPlane, xe, g_horizon.lo, 0);
  *band = bandRow(xe, ys - dy);
  if (v > 0 && *band && steamPx(g_horizon.glowPlane, xe, ys - dy + 1, 0) <= 0) v = 0;
  return v > 0 ? horizonIndex(v) : v;
}
static int bg2Index(const CtSeqPic* p, unsigned sc, int mx, int my) {
  const unsigned chr = (unsigned)(p->r[0x0B] >> 4) << 12;
  mx &= 0x3FF; my &= 0x3FF;
  unsigned ta = ((sc & 0xFC) << 8) + (unsigned)((my >> 3) & 31) * 32 + (unsigned)((mx >> 3) & 31);
  if ((mx & 256) && (sc & 1)) ta += 0x400;
  if ((my & 256) && (sc & 2)) ta += (sc & 1) ? 0x800 : 0x400;
  uint16_t e = p->vram[ta & 0x7FFF];
  int c = tilePixel(p, chr, e, mx & 7, my & 7);
  return c ? (int)((e >> 10) & 7) * 16 + c : 0;
}
static int bandOver(const CtSeqPic* p, int band, int under) {
  uint16_t a = p->cgram[band & 0xFF], b = p->cgram[under & 0xFF];
  int r = (a & 31) + (b & 31), g = ((a >> 5) & 31) + ((b >> 5) & 31), bl = ((a >> 10) & 31) + ((b >> 10) & 31);
  return 0x10000 | (r > 31 ? 31 : r) | (g > 31 ? 31 : g) << 5 | (bl > 31 ? 31 : bl) << 10;
}
static int glowBottom(int x) {
  int b = g_horizon.lo;
  for (int y = g_horizon.lo; y < g_horizon.hi; y++) if (steamPx(g_horizon.glowPlane, x, y, 0) > 0) b = y;
  return b;
}

static uint8_t g_hzProf[2][8];
static int g_hzProfN[2];
static int8_t g_hzMidGb[256];
static int g_hzThick[2];
static void bandProfile(int side, int x) {
  int gb = glowBottom(x), n = 0, top = g_horizon.lo;
  const int sky = steamPx(g_horizon.glowPlane, x, g_horizon.lo, 0);
  while (top < gb && steamPx(g_horizon.glowPlane, x, top, 0) == sky) top++;
  g_hzThick[side] = gb - top + 1;
  while (n < 8 && bandRow(x, gb + n)) { g_hzProf[side][n] = (uint8_t)bandRow(x, gb + n); n++; }
  g_hzProfN[side] = n;
}
static void midGlowBottoms(const CtSeqPic* p) {
  double n = 0, su = 0, sg = 0, suu = 0, sug = 0;
  for (int x = 0; x < 256; x++) {
    int b = -1;
    for (int y = g_horizon.lo; y < g_horizon.hi; y++) if (skyMapPixel(p, x, y)) b = y;
    g_hzMidGb[x] = (int8_t)b;
    if (b >= 0) { double u = (x - 127.5) * (x - 127.5); n++; su += u; sg += b; suu += u * u; sug += u * b; }
  }
  for (int x = g_hzClip[0]; x < 0; x++) {
    double u = (x - 127.5) * (x - 127.5), b = glowBottom(x); n++; su += u; sg += b; suu += u * u; sug += u * b;
  }
  for (int x = 256; x <= g_hzClip[1]; x++) {
    double u = (x - 127.5) * (x - 127.5), b = glowBottom(x); n++; su += u; sg += b; suu += u * u; sug += u * b;
  }
  const double det = n * suu - su * su;
  if (det > 0) { g_hzQ2 = (n * sug - su * sg) / det; }
  if (g_hzQ2 < 0) g_hzQ2 = 0;
}

void CtSceneHorizonSet(const CtSeqHorizon* rule,int useResource) {
  g_horizonActive=CtSeqHorizonValid(rule);
  if(!g_horizonActive) { g_hzSteam=NULL; return; }
  if(memcmp(&g_horizon,rule,sizeof *rule)) {
    g_horizon=*rule;
    g_hzPlanetSc=(unsigned)rule->planetSC;
    g_hzSkyVofs=g_hzPlanetVofs=0;
    g_hzQ2=0;
  }
  g_hzSteam=useResource && CtWideExtGet(rule->loc,&g_hzSteamExt) ? &g_hzSteamExt : NULL;
  g_hzKey = 0xFFFFFFFFu;
  if (g_hzSteam) {
    const int ew = (g_hzSteam->w - 16) / 2 * 16;
    g_hzClip[0] = -1; g_hzClip[1] = 256;
  while (g_hzClip[0] > -ew && glowBottom(g_hzClip[0] - 1) < g_horizon.hi-1) g_hzClip[0]--;
    while (g_hzClip[1] < 255 + ew && glowBottom(g_hzClip[1] + 1) < g_horizon.hi-1) g_hzClip[1]++;
    bandProfile(0, -1); bandProfile(1, 256);
  }
}

int CtSceneHorizon(const CtSeqPic* p, int layer, int* pmx, int my, int pri) {
  if (!g_horizonActive) return -1;
  const int mx = *pmx;
  if (layer == -1) {
    horizonBuild(p);
    if (g_hzSteam) midGlowBottoms(p);
    return -1;
  }
  if (layer == -2) {
    if ((p->r[0x08] & 0xFC) == g_horizon.skySC) g_hzSkyVofs = p->vofs[1];
    else { g_hzPlanetSc = p->r[0x08]; g_hzPlanetVofs = p->vofs[1]; }
    return -1;
  }
  if (layer == 1) {
    int hs = p->hofs[1] & 0x3FF;
    if (hs >= 512) hs -= 1024;
    const int x = mx - hs, sky = (p->r[0x08] & 0xFC) == g_horizon.skySC;
    const int line = (my - p->vofs[1]) & 0x3FF, ys = (line + g_hzSkyVofs) & 255;
    if (g_hzSteam && x >= 0 && x < 256 && g_hzMidGb[x] >= 0 && ys >= g_horizon.lo &&
        ys <= g_hzMidGb[x] - g_hzThick[x >= 128])
      return pri ? 0 : horizonIndex(g_horizon.src);
    if (g_hzSteam && x >= 0 && x < 256 && g_hzMidGb[x] >= 0) {
      const int side = x >= 128, k = ys - g_hzMidGb[x];
      if (k >= 0 && k < g_hzProfN[side]) {
        if (pri) return 0;
        return bandOver(p, g_hzProf[side][k], planetUnder(p, sky, mx, line, my));
      }
    }
    if (g_hzSteam && (x < 0 || x >= 256)) {
      int band, h = horizonPx(x, ys, &band);
      if (h > 0) return pri ? 0 : h;
      if (h < 0 && !sky) { int c = skyMapPixel(p, 0, ys); return pri ? 0 : c; }
      if (band) {
        if (pri) return 0;
        return bandOver(p, band, planetUnder(p, sky, (x < 0 ? -1 - x : 511 - x) + hs, line, my));
      }
    } else if (!sky && ys >= g_horizon.lo && ys < g_horizon.hi) {
      int c = skyMapPixel(p, x < 0 ? -1 - x : x >= 256 ? 511 - x : x, ys);
      if (c) return pri ? 0 : c;
    }
    if (x >= 0 && x < 256) return -1;
    if (sky && (my & 255) < g_horizon.moonEnd) { *pmx = mx & 7; return -1; }
    *pmx = (x < 0 ? -1 - x : 511 - x) + hs;
    return -1;
  }
  if (layer != 0 || (mx >= g_horizon.tileShift*8 && mx < 256)) return -1;
  if (pri != 0) return 0;
  int u = mx - g_horizon.tileShift*8, y = my & 255;
  if (g_hzSteam && (u < 0 || u >= 256)) {
    int v = steamPx(g_horizon.wingPlane, u, y, 0);
    if (v > 0) return v < 128 ? g_hzWingMap[v] : v;
  }
  if (u >= 128) u = 255 - u;
  if (u >= 0) return g_hzOrig[y][u];
  return 0;
}

// Generic image composition. Selection, placement and local CTWD key are external.
static const uint8_t* g_seqImage;
static CtSeqImage g_seqImageRule;
static int g_seqImageW, g_seqImageH, g_seqImageActive;
void CtSceneImageSet(const CtSeqImage* rule,int useResource) {
  g_seqImage=NULL; g_seqImageW=g_seqImageH=0;
  g_seqImageActive=CtSeqImageValid(rule);
  if(!g_seqImageActive) return;
  g_seqImageRule=*rule;
  if(useResource) g_seqImage=CtWideExtImage(rule->name,&g_seqImageW,&g_seqImageH);
}
int CtSceneImage(const CtSeqPic* p,int layer,int* pmx,int my,int pri) {
  (void)pri;
  if(!g_seqImageActive || layer!=g_seqImageRule.layer) return -1;
  int hs=p->hofs[layer]&0x3FF;
  if(hs>=512) hs-=1024;
  int used=0;
  int color=CtSeqImageSample(&g_seqImageRule,g_seqImage,g_seqImageW,g_seqImageH,layer,*pmx-hs,(my-p->vofs[layer])&0x3FF,&used);
  if(used) CtWideExtReportUse(2);
  return color;
}
