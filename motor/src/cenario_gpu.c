// cenario_gpu.c -- see cenario_gpu.h. OpenGL 3.3 core; every function is loaded at run time (no GL headers, nothing linked).
#include "cenario_gpu.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef __APPLE__
const uint8_t* CtGpuDraw(const CtGpuFrame* f) { (void)f; return NULL; }
void* CtGpuMapBuild(const CtGpuSheet* s) { (void)s; return NULL; }
void CtGpuMapAdd(void* b) { (void)b; }
void CtGpuMapDrop(const uint8_t* c) { (void)c; }
void CtGpuMapForget(void* b) { (void)b; }
void CtGpuWarm(void) {}
int CtGpuMapDraw(const CtGpuMap* m) { (void)m; return 0; }
#else
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#define API __stdcall
#else
#include <dlfcn.h>
#define API
#endif

// ---- a context without a window --------------------------------------------------------------------------------------
typedef void* (API* GetProc)(const char*);
static GetProc g_proc;
#ifdef _WIN32
static HMODULE g_dll; static HDC g_dc;
static void* load(const char* n) { void* p = g_proc ? g_proc(n) : NULL; const intptr_t v = (intptr_t)p; return v >= -1 && v <= 3 ? (void*)GetProcAddress(g_dll, n) : p; }
static int context(int i) {
  if (i) return 0;
  // (user32 and gdi32 are looked up too: nothing new is linked)
  HMODULE u = LoadLibraryA("user32.dll"), g = LoadLibraryA("gdi32.dll"); g_dll = LoadLibraryA("opengl32.dll"); if (!u || !g || !g_dll) return 0;
  #define F(lib, ret, name, args) ret (WINAPI* p##name) args = (ret (WINAPI*) args)(void*)GetProcAddress(lib, #name); if (!p##name) return 0;
  F(u, HWND, CreateWindowExA, (DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID)) F(u, HDC, GetDC, (HWND))
  F(g, int, ChoosePixelFormat, (HDC, const PIXELFORMATDESCRIPTOR*)) F(g, BOOL, SetPixelFormat, (HDC, int, const PIXELFORMATDESCRIPTOR*))
  F(g_dll, HGLRC, wglCreateContext, (HDC)) F(g_dll, BOOL, wglMakeCurrent, (HDC, HGLRC)) F(g_dll, BOOL, wglDeleteContext, (HGLRC))
  F(g_dll, PROC, wglGetProcAddress, (LPCSTR))
  #undef F
  HWND w = pCreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 8, 8, NULL, NULL, GetModuleHandleA(NULL), NULL); if (!w) return 0;
  g_dc = pGetDC(w); PIXELFORMATDESCRIPTOR d; memset(&d, 0, sizeof d); d.nSize = sizeof d; d.nVersion = 1; d.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL; d.cColorBits = 24;
  const int pf = g_dc ? pChoosePixelFormat(g_dc, &d) : 0; if (!pf || !pSetPixelFormat(g_dc, pf, &d)) return 0;
  HGLRC c = pwglCreateContext(g_dc); if (!c || !pwglMakeCurrent(g_dc, c)) return 0;
  g_proc = (GetProc)(void*)pwglGetProcAddress;
  HGLRC (WINAPI* make)(HDC, HGLRC, const int*) = (HGLRC (WINAPI*)(HDC, HGLRC, const int*))(void*)pwglGetProcAddress("wglCreateContextAttribsARB");
  const int at[] = { 0x2091, 3, 0x2092, 3, 0x9126, 1, 0 }; HGLRC n = make ? make(g_dc, NULL, at) : NULL; if (!n) return 0;
  if (!pwglMakeCurrent(g_dc, n)) return 0;
  pwglDeleteContext(c); return 1;
}
#else
static void* load(const char* n) { return g_proc(n); }
static int context(int i) {                                    // the i-th way to a card; 0 = this one does not work, -1 = there are no more
  typedef void* P; typedef unsigned int E;
  static void* lib; if (!lib) lib = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_LOCAL); if (!lib) return -1;
  *(void**)&g_proc = dlsym(lib, "eglGetProcAddress"); if (!g_proc) return -1;
  #define F(ret, name, args) ret (*name) args; *(void**)&name = dlsym(lib, "egl" #name); if (!name) return -1;
  F(E, Initialize, (P, int*, int*)) F(E, BindAPI, (E)) F(E, ChooseConfig, (P, const int*, P*, int, int*)) F(P, CreateContext, (P, P, P, const int*))
  F(E, MakeCurrent, (P, P, P, P)) F(P, GetDisplay, (P)) F(E, DestroyContext, (P, P))
  #undef F
  P (*platform)(E, P, const int*); *(void**)&platform = g_proc("eglGetPlatformDisplayEXT");
  E (*devices)(int, P*, int*); *(void**)&devices = g_proc("eglQueryDevicesEXT");
  static P dev[8]; static int nd = -1; if (nd < 0) { nd = 0; if (devices && !devices(8, dev, &nd)) nd = 0; }
  P d = NULL;                                                  // (first Mesa without a screen, the user's own choice of card; then each card; then the screen's)
  if (i == 0) d = platform ? platform(0x31DD, NULL, NULL) : NULL;
  else if (i <= nd) d = platform ? platform(0x313F, dev[i - 1], NULL) : NULL;
  else if (i == nd + 1) d = GetDisplay(NULL);
  else return -1;
  int a, b, n = 0; if (!d || !Initialize(d, &a, &b) || !BindAPI(0x30A2)) return 0;
  const int ca[] = { 0x3033, 0, 0x3040, 8, 0x3038 }; P cfg = NULL; if (!ChooseConfig(d, ca, &cfg, 1, &n) || !n) cfg = NULL;
  const int at[] = { 0x3098, 3, 0x30FB, 3, 0x30FD, 1, 0x3038 }; P c = CreateContext(d, cfg, NULL, at); if (!c) return 0;
  if (!MakeCurrent(d, NULL, NULL, c)) { DestroyContext(d, c); return 0; }
  return 1;
}
#endif

// ---- the functions used ----------------------------------------------------------------------------------------------
typedef unsigned int U; typedef int I; typedef ptrdiff_t Z;
#define FUNCS(X) \
  X(const unsigned char*, GetString, (U)) X(void, GetIntegerv, (U, I*)) X(U, GetError, (void)) X(void, Enable, (U)) X(void, Disable, (U)) \
  X(void, GenTextures, (I, U*)) X(void, DeleteTextures, (I, const U*)) X(void, BindTexture, (U, U)) X(void, ActiveTexture, (U)) X(void, TexParameteri, (U, U, I)) \
  X(void, TexImage2D, (U, I, I, I, I, I, U, U, const void*)) X(void, TexSubImage2D, (U, I, I, I, I, I, U, U, const void*)) X(void, PixelStorei, (U, I)) \
  X(void, GenFramebuffers, (I, U*)) X(void, BindFramebuffer, (U, U)) X(void, FramebufferTexture2D, (U, U, U, U, I)) X(U, CheckFramebufferStatus, (U)) \
  X(void, Finish, (void)) X(void, BlitFramebuffer, (I, I, I, I, I, I, I, I, U, U)) X(void, ClearColor, (float, float, float, float)) X(void, ClearDepth, (double)) X(void, Clear, (U)) \
  X(void, Viewport, (I, I, I, I)) X(void, DepthFunc, (U)) X(void, DepthMask, (unsigned char)) X(void, BlendFunc, (U, U)) X(void, ReadPixels, (I, I, I, I, U, U, void*)) \
  X(void, GenVertexArrays, (I, U*)) X(void, BindVertexArray, (U)) X(void, GenBuffers, (I, U*)) X(void, DeleteBuffers, (I, const U*)) X(void, BindBuffer, (U, U)) \
  X(void, BufferData, (U, Z, const void*, U)) X(void*, MapBufferRange, (U, Z, Z, U)) X(unsigned char, UnmapBuffer, (U)) \
  X(void, VertexAttribPointer, (U, I, U, unsigned char, I, const void*)) X(void, EnableVertexAttribArray, (U)) X(void, DrawArrays, (U, I, I)) \
  X(U, CreateShader, (U)) X(void, ShaderSource, (U, I, const char* const*, const I*)) X(void, CompileShader, (U)) X(void, GetShaderiv, (U, U, I*)) X(void, GetShaderInfoLog, (U, I, I*, char*)) \
  X(U, CreateProgram, (void)) X(void, AttachShader, (U, U)) X(void, LinkProgram, (U)) X(void, GetProgramiv, (U, U, I*)) X(void, UseProgram, (U)) \
  X(I, GetUniformLocation, (U, const char*)) X(void, Uniform1i, (I, I)) X(void, Uniform1fv, (I, I, const float*)) X(void, Uniform3iv, (I, I, const I*)) \
  X(void, Uniform2f, (I, float, float)) X(void, Uniform1uiv, (I, I, const U*)) X(void, VertexAttribDivisor, (U, U)) X(void, DrawArraysInstanced, (U, I, I, I))
#define X(ret, name, args) ret (API* name) args;
static struct { FUNCS(X) } gl;
#undef X
static int functions(void) {
  #define X(ret, name, args) if (!(*(void**)&gl.name = load("gl" #name))) return 0;
  FUNCS(X)
  #undef X
  return 1;
}

// ---- the shaders: the sums of cenario_25d.c ----------------------------------------------------------------------------
#define HEAD "#version 330 core\nprecision highp float; precision highp int;\n"
static const char* const TEXEL =                               // the texel under u, its edges softened over one screen pixel only
  "uniform sampler2D art; uniform sampler2D dummy;\n"
  "ivec4 at(ivec2 p) { return ivec4(texelFetch(art, p, 0) * 255. + .5); }\n"
  "ivec4 texel(ivec2 base, vec2 u, vec2 s) {\n"
  "  ivec2 size = textureSize(art, 0), i = base + ivec2(floor(u)); if (any(lessThan(i, ivec2(0))) || any(greaterThanEqual(i, size))) return ivec4(0);\n"
  "  ivec4 n = at(i); if (n.a == 0) return ivec4(0);\n"
  "  vec2 f = u - floor(u) - .5, w = max(vec2(0.), .5 - (.5 - abs(f)) / s); ivec2 j = i + ivec2(f.x < 0. ? -1 : 1, f.y < 0. ? -1 : 1);\n"
  "  vec3 c = vec3(n.rgb) * (1. - w.x) * (1. - w.y); float W = (1. - w.x) * (1. - w.y);\n"
  "  for (int e = 1; e < 4; e++) { float q = ((e & 1) != 0 ? w.x : 1. - w.x) * ((e & 2) != 0 ? w.y : 1. - w.y); if (q <= 0.) continue;\n"
  "    ivec2 p = ivec2((e & 1) != 0 ? j.x : i.x, (e & 2) != 0 ? j.y : i.y); if (any(lessThan(p, ivec2(0))) || any(greaterThanEqual(p, size))) continue;\n"
  "    ivec4 t = at(p); if (t.a != n.a) continue; c += vec3(t.rgb) * q; W += q; }\n"
  "  return ivec4(ivec3(c / W + .5), n.a); }\n"
  "vec2 soft(vec2 a, float iz, vec2 u, float z) { vec2 gx = dFdx(a), gy = dFdy(a); float zx = dFdx(iz), zy = dFdy(iz);\n"
  "  return clamp(abs((gx - u * zx) * z) + abs((gy - u * zy) * z), 1e-3, 1.); }\n";
static const char* const ROOM_V = HEAD
  "layout(location=0) in vec3 p; layout(location=1) in vec4 uv; layout(location=2) in vec4 m; uniform float cam[14]; uniform vec2 size; uniform uint on[4];\n"
  "noperspective out vec3 a; noperspective out vec2 b; flat out ivec2 bu; flat out ivec2 bx; flat out int lum;\n"
  "void main() { int c = int(m.w); bu = ivec2(uv.zw); bx = ivec2(m.xy); lum = int(m.z);\n"
  "  if ((on[c >> 5] >> uint(c & 31) & 1u) == 0u) { gl_Position = vec4(9., 9., 9., 1.); a = vec3(1.); b = vec2(0.); return; }\n"
  "  float x = p.x - cam[0], d = (p.y - cam[1]) * 1.41421356237, h = p.z * 1.41421356237, z = max(32., cam[13] + x * cam[7] + d * cam[8] + h * cam[9]), iz = 1. / z;\n"
  "  float X = cam[10] + cam[12] * (x * cam[2] + d * cam[3]) * iz, Y = cam[11] - cam[12] * (x * cam[4] + d * cam[5] + h * cam[6]) * iz;\n"
  "  a = vec3(uv.xy * iz, iz); b = (vec2(p.x, p.y - p.z) - m.xy) * iz; gl_Position = vec4(2. * X / size.x - 1., 2. * Y / size.y - 1., iz * 64. - 1., 1.); }\n";
static const char* const ROOM_F =
  "noperspective in vec3 a; noperspective in vec2 b; flat in ivec2 bu; flat in ivec2 bx; flat in int lum; uniform isampler2D light; uniform int lit; uniform sampler2D sun; uniform float sunPos[3]; uniform int sunOn; out vec4 o;\n"
  "void main() { float z = 1. / a.z; vec2 u = a.xy * z; vec2 s = soft(a.xy, a.z, u, z); ivec4 c = texel(bu, u, s); if (c.a < 128) discard;\n"
  "  if (lum != 256) c.rgb = min(c.rgb * lum >> 8, 255);\n"
  "  if (lit != 0) { ivec2 l = bx + ivec2(floor(b * z)); if (all(greaterThanEqual(l, ivec2(0))) && all(lessThan(l, textureSize(light, 0)))) c.rgb = clamp(c.rgb + texelFetch(light, l, 0).rgb, 0, 255); }\n"
  "  if (sunOn != 0) { vec2 f = (vec2(bx) + b * z - vec2(sunPos[0], sunPos[1])) * sunPos[2] / vec2(textureSize(sun, 0)); c.rgb = min(ivec3(vec3(c.rgb) * texture(sun, f).rgb * (255. / 128.) + .5), 255); }\n"
  "  o = vec4(vec3(c.rgb) / 255., 1.); gl_FragDepth = floor(a.z * 8388608. + .5) / 262144.; }\n";   // (two faces in one plane come out equal, and the first stays, as in cenario_25d.c)
static const char* const BODY_V = HEAD
  "layout(location=0) in vec3 p; layout(location=1) in vec4 q; uniform vec2 size; noperspective out vec3 a;\n"
  "void main() { a = vec3(q.xy * q.z, q.z); gl_Position = vec4(2. * p.x / size.x - 1., 2. * p.y / size.y - 1., p.z, 1.); }\n";
static const char* const BODY_F =
  "noperspective in vec3 a; uniform int row[4]; uniform uint rows[8]; uniform ivec3 gain[3]; out vec4 o;\n"   // row: is there, row0, rowE, how many; gain: the three, (sat, tinted, flat), the flat colour
  "void main() { float z = 1. / a.z; vec2 u = a.xy * z; vec2 s = soft(a.xy, a.z, u, z);\n"
  "  if (row[0] != 0) { int r = clamp(row[1] + int(floor(u.y / float(row[2]))), 0, row[3] - 1); if ((rows[r >> 5] >> uint(r & 31) & 1u) == 0u) discard; }\n"
  "  ivec4 c = texel(ivec2(0), u, s); if (c.a == 0 || (c.a < 128 && row[0] == 0)) discard;\n"
  "  if (gain[1].z != 0) c.rgb = gain[2];\n"
  "  else if (gain[1].y != 0) { if (gain[1].x != 256) { int g = (c.r * 77 + c.g * 150 + c.b * 29) >> 8; c.rgb = g + (c.rgb - g) * gain[1].x / 256; } c.rgb = min(c.rgb * gain[0] >> 8, 255); }\n"
  "  o = vec4(vec3(c.rgb), float(c.a)) / 255.; }\n";
static const char* const FULL_V = HEAD "void main() { gl_Position = vec4(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1., 0., 1.); }\n";
static const char* const TONE_F = HEAD                        // the room under a fight's wash
  "uniform sampler2D art; uniform isampler2D light; uniform int lit; uniform ivec3 gain[3]; out vec4 o;\n"   // gain: mul, add, (k, 0, 0)
  "void main() { ivec2 p = ivec2(gl_FragCoord.xy); ivec3 c = ivec3(texelFetch(art, p, 0).rgb * 255. + .5); c = (c * gain[0] >> 8) + gain[1]; if (lit != 0) c += texelFetch(light, p / gain[2].x, 0).rgb;\n"
  "  o = vec4(vec3(clamp(c, 0, 255)) / 255., 1.); }\n";
static const char* const PACK_F = HEAD                        // the picture as its own bytes, three a pixel, four to each point; with the screen's brightness
  "uniform sampler2D art; uniform int lit; out vec4 o;\n"
  "void main() { ivec2 p = ivec2(gl_FragCoord.xy); for (int i = 0; i < 4; i++) { int b = p.x * 4 + i; int v = int(texelFetch(art, ivec2(b / 3, p.y), 0)[b % 3] * 255. + .5); o[i] = float(lit >= 15 ? v : lit <= 0 ? 0 : v * lit / 15) / 255.; } }\n";

enum { T2D = 0x0DE1, FB = 0x8D40, RFB = 0x8CA8, DFB = 0x8CA9, ABUF = 0x8892, PBUF = 0x88EB, BYTE_ = 0x1401, SHORT_ = 0x1402, FLOAT_ = 0x1406, RGBA_ = 0x1908, COLOR = 0x4000, DEPTH = 0x0100, NEAREST = 0x2600 };
typedef struct { U id; I cam, size, on, art, light, lit, row, rows, gain; } Prog;
static Prog g_room, g_body, g_tone, g_pack;
static int program(Prog* p, const char* v, const char* f0, const char* f1, const char* f2) {
  const U s[2] = { gl.CreateShader(0x8B31), gl.CreateShader(0x8B30) }; const char* f[3] = { f0, f1, f2 }; I ok = 0; char log[600];
  gl.ShaderSource(s[0], 1, &v, NULL); gl.ShaderSource(s[1], f2 ? 3 : f1 ? 2 : 1, f, NULL); p->id = gl.CreateProgram();
  for (int i = 0; i < 2; i++) { gl.CompileShader(s[i]); gl.GetShaderiv(s[i], 0x8B81, &ok); if (!ok) { gl.GetShaderInfoLog(s[i], sizeof log, NULL, log); fprintf(stderr, "[placa] programa recusado: %s\n", log); return 0; } gl.AttachShader(p->id, s[i]); }
  gl.LinkProgram(p->id); gl.GetProgramiv(p->id, 0x8B82, &ok); if (!ok) return 0;
  #define N(m) p->m = gl.GetUniformLocation(p->id, #m);
  N(cam) N(size) N(on) N(art) N(light) N(lit) N(row) N(rows) N(gain)
  #undef N
  gl.UseProgram(p->id); gl.Uniform1i(p->art, 0); gl.Uniform1i(p->light, 1); return 1;
}

// ---- the thread that owns the card -----------------------------------------------------------------------------------
static struct { int on; I max; U vao[3], vbo, pbo; Z pboN; U own; const void* ownAt; Z ownN; } g; static int g_state;   // g_state: 0 not tried, 1 works, -1 no
static U texture(void) { U t; gl.GenTextures(1, &t); gl.BindTexture(T2D, t); gl.TexParameteri(T2D, 0x2801, NEAREST); gl.TexParameteri(T2D, 0x2800, NEAREST); gl.TexParameteri(T2D, 0x2802, 0x812F); gl.TexParameteri(T2D, 0x2803, 0x812F); return t; }
static int start(void) {
  const char* e = getenv("CT_GPU"); if (e && !strcmp(e, "0")) return 0; const int any = e && !strcmp(e, "forca");
  for (int i = 0; i < 12; i++) { const int r = context(i); if (r < 0) break; if (!r) continue;
    if (!functions()) continue;
    const char* n = (const char*)gl.GetString(0x1F01); if (!n) continue;
    if (!any && (strstr(n, "llvmpipe") || strstr(n, "softpipe") || strstr(n, "SwiftShader") || strstr(n, "GDI Generic") || strstr(n, "Basic Render"))) continue;
    gl.GetIntegerv(0x0D33, &g.max); g.on = 1; fprintf(stderr, "[placa] %s\n", n); break; }
  if (!g.on) { fprintf(stderr, "[placa] nenhuma placa de video com OpenGL 3.3: o desenho fica com o processador\n"); return 0; }
  gl.GenVertexArrays(3, g.vao); gl.GenBuffers(1, &g.vbo); gl.GenBuffers(1, &g.pbo);
  gl.PixelStorei(0x0CF5, 1); gl.PixelStorei(0x0D05, 1); gl.Disable(0x0BD0);   // (no dithering)
  gl.BindVertexArray(g.vao[1]); gl.BindBuffer(ABUF, g.vbo); gl.EnableVertexAttribArray(0); gl.EnableVertexAttribArray(1);
  gl.VertexAttribPointer(0, 3, FLOAT_, 0, 28, (void*)0); gl.VertexAttribPointer(1, 4, FLOAT_, 0, 28, (void*)12);
  return program(&g_room, ROOM_V, HEAD, TEXEL, ROOM_F) && program(&g_body, BODY_V, HEAD, TEXEL, BODY_F) && program(&g_tone, FULL_V, TONE_F, NULL, NULL) && program(&g_pack, FULL_V, PACK_F, NULL, NULL);
}
// three pictures: the room and its depth, the frame and its depth, the bytes to read
static struct { int W, H; U fb[3], tex[3], z[2]; } g_t;
static int targets(int W, int H) {
  if (g_t.W == W && g_t.H == H) return 1;
  if (!g_t.fb[0]) { gl.GenFramebuffers(3, g_t.fb); for (int i = 0; i < 3; i++) g_t.tex[i] = texture(); g_t.z[0] = texture(); g_t.z[1] = texture(); }
  g_t.W = 0;
  for (int i = 0; i < 3; i++) {
    gl.BindTexture(T2D, g_t.tex[i]); gl.TexImage2D(T2D, 0, 0x8058, i == 2 ? W * 3 / 4 : W, H, 0, RGBA_, BYTE_, NULL);
    gl.BindFramebuffer(FB, g_t.fb[i]); gl.FramebufferTexture2D(FB, 0x8CE0, T2D, g_t.tex[i], 0);
    if (i < 2) { gl.BindTexture(T2D, g_t.z[i]); gl.TexImage2D(T2D, 0, 0x8CAC, W, H, 0, 0x1902, FLOAT_, NULL); gl.FramebufferTexture2D(FB, 0x8D00, T2D, g_t.z[i], 0); }
    if (gl.CheckFramebufferStatus(FB) != 0x8CD5) return 0; }
  gl.BindBuffer(PBUF, g.pbo); gl.BufferData(PBUF, (Z)W * 3 * H, NULL, 0x88E1); gl.BindBuffer(PBUF, 0);
  g_t.W = W; g_t.H = H; return 1;
}
// The room now on the card (one at a time: a fair's art is over a hundred megabytes), and the characters' cells.
static struct { int set, n; U tex, vbo, sun; float sunPos[3]; } g_set; static U g_light; static int g_lw, g_lh; static uint64_t g_lightKey; static U g_dif;
enum { CELLS = 160 }; static struct { const uint8_t* px; int w, h, stride; uint64_t key; uint32_t used; U tex; } g_cell[CELLS]; static uint32_t g_now;
static void mapaFree(void);
static int g_fresh;                                            // a room that came while nothing was drawn
static int room(const CtGpuFrame* f) {
  if (g_set.set == f->set) return 1;
  mapaFree();
  int n = 0, w = 0, h = 0; const CtGpuVert* v = f->verts(f->set, &n); const uint8_t* px = f->atlas(f->set, &w, &h); if (!v || !px || w > g.max || h > g.max) return 0;
  if (g_set.tex) { gl.DeleteTextures(1, &g_set.tex); gl.DeleteBuffers(1, &g_set.vbo); } g_set.set = 0;
  g_set.tex = texture(); gl.TexImage2D(T2D, 0, 0x8058, w, h, 0, RGBA_, BYTE_, px);
  if (g_set.sun) { gl.DeleteTextures(1, &g_set.sun); g_set.sun = 0; }
  int sw = 0, sh = 0; const uint8_t* sun = f->sol ? f->sol(f->set, &sw, &sh, g_set.sunPos) : NULL;
  if (sun && sw <= g.max && sh <= g.max) { g_set.sun = texture(); gl.TexParameteri(T2D, 0x2801, 0x2601); gl.TexParameteri(T2D, 0x2800, 0x2601); gl.TexImage2D(T2D, 0, 0x8058, sw, sh, 0, RGBA_, BYTE_, sun); }   // (smooth: a shadow's edge)
  gl.GenBuffers(1, &g_set.vbo); gl.BindVertexArray(g.vao[0]); gl.BindBuffer(ABUF, g_set.vbo); gl.BufferData(ABUF, (Z)n * (Z)sizeof *v, v, 0x88E4);
  const I s = sizeof *v; gl.VertexAttribPointer(0, 3, FLOAT_, 0, s, (void*)0); gl.VertexAttribPointer(1, 4, FLOAT_, 0, s, (void*)12); gl.VertexAttribPointer(2, 4, FLOAT_, 0, s, (void*)28);
  for (U i = 0; i < 3; i++) gl.EnableVertexAttribArray(i);
  while (gl.GetError()) w = 0;                                  // (out of the card's memory, mostly)
  if (!w) return 0;
  g_set.set = f->set; g_set.n = n; return 2;
}
static U cell(const CtGpuBody* b) {
  uint64_t key = 0; if (!b->fixed) { key = 1469598103934665603ull; for (int y = 0; y < b->h; y++) for (int x = 0; x + 2 <= b->w; x += 2) { uint64_t v; memcpy(&v, b->px + ((size_t)y * b->stride + x) * 4, 8); key = (key ^ v) * 1099511628211ull; key ^= key >> 29; } }
  int at = 0; g_now++;
  for (int i = 0; i < CELLS; i++) { if (g_cell[i].px == b->px && g_cell[i].key == key && g_cell[i].w == b->w && g_cell[i].h == b->h && g_cell[i].stride == b->stride && !(b->w & 1 && key)) { g_cell[i].used = g_now; return g_cell[i].tex; } if (g_cell[i].used < g_cell[at].used) at = i; }
  if (!g_cell[at].tex) g_cell[at].tex = texture(); else gl.BindTexture(T2D, g_cell[at].tex);
  gl.PixelStorei(0x0CF2, b->stride); gl.TexImage2D(T2D, 0, 0x8058, b->w, b->h, 0, RGBA_, BYTE_, b->px); gl.PixelStorei(0x0CF2, 0);
  g_cell[at].px = b->px; g_cell[at].w = b->w; g_cell[at].h = b->h; g_cell[at].stride = b->stride; g_cell[at].key = key; g_cell[at].used = g_now; return g_cell[at].tex;
}
static void shorts(U* t, const int16_t* px, int w, int h) {
  gl.ActiveTexture(0x84C1); if (!*t) *t = texture(); else gl.BindTexture(T2D, *t); gl.TexImage2D(T2D, 0, 0x8D89, w, h, 0, 0x8D98, SHORT_, px); gl.ActiveTexture(0x84C0);
}
// CT_GPU_LOG=1: what each part of a hundred frames took (the card is waited for at each part: only to find the slow one)
static double g_ms[4]; static int g_log = -1; static uint64_t g_tick;
static void part(int i) { if (!g_log) return; gl.Finish(); const uint64_t t = SDL_GetPerformanceCounter(); if (i >= 0) g_ms[i] += (double)(t - g_tick) * 1e3 / (double)SDL_GetPerformanceFrequency(); g_tick = t; }
// A third way back: the vertex stage reads the picture, four points at a time, and its output goes straight into a buffer kept in the
// computer's memory (transform feedback; GL 4.4 or ARB_buffer_storage for the buffer; without them the older ways stand). Measured on an
// Arc B570 with Mesa 26.3: ReadPixels 7 to 23 ms a picture, a compute shader 5 to 23, this 1.2, the same bytes.
static struct { U prog; I wide; void (API* storage)(U, Z, const void*, U); void (API* base)(U, U, U); void (API* begin)(U); void (API* end)(void); void (API* vary)(U, I, const char* const*, U); } g_copy;
static int copyProgram(void) {
  static int st; if (st) return st > 0; st = -1;
  static const char* const src = HEAD "uniform sampler2D art; uniform int wide; flat out uvec4 k;\n"
    "void main() { int b = gl_VertexID * 4; for (int i = 0; i < 4; i++) { uvec4 c = uvec4(texelFetch(art, ivec2((b + i) % wide, (b + i) / wide), 0) * 255. + .5); k[i] = c.r | c.g << 8 | c.b << 16 | c.a << 24; } gl_Position = vec4(0.); }\n";
  *(void**)&g_copy.storage = load("glBufferStorage"); if (!g_copy.storage) *(void**)&g_copy.storage = load("glBufferStorageARB"); *(void**)&g_copy.base = load("glBindBufferBase");
  *(void**)&g_copy.begin = load("glBeginTransformFeedback"); *(void**)&g_copy.end = load("glEndTransformFeedback"); *(void**)&g_copy.vary = load("glTransformFeedbackVaryings");
  if (!g_copy.storage || !g_copy.base || !g_copy.begin || !g_copy.end || !g_copy.vary) return 0;
  I ok = 0; const U v = gl.CreateShader(0x8B31); gl.ShaderSource(v, 1, &src, NULL); gl.CompileShader(v); gl.GetShaderiv(v, 0x8B81, &ok); if (!ok) return 0;
  static const char* const out = "k"; g_copy.prog = gl.CreateProgram(); gl.AttachShader(g_copy.prog, v); g_copy.vary(g_copy.prog, 1, &out, 0x8C8C); gl.LinkProgram(g_copy.prog); gl.GetProgramiv(g_copy.prog, 0x8B82, &ok); if (!ok || gl.GetError()) return 0;
  gl.UseProgram(g_copy.prog); gl.Uniform1i(gl.GetUniformLocation(g_copy.prog, "art"), 0); g_copy.wide = gl.GetUniformLocation(g_copy.prog, "wide"); st = 1; return 1;
}
static int ownBuffer(Z bytes) {
  if (g.ownN >= bytes) return g.ownAt != NULL;
  if (g.own) { gl.DeleteBuffers(1, &g.own); g.own = 0; } g.ownAt = NULL; g.ownN = bytes; while (gl.GetError()) {} if (!copyProgram()) { while (gl.GetError()) {} return 0; }
  gl.GenBuffers(1, &g.own); gl.BindBuffer(PBUF, g.own); g_copy.storage(PBUF, bytes, NULL, 0x2C1); if (!gl.GetError()) g.ownAt = gl.MapBufferRange(PBUF, 0, bytes, 0xC1);   // (read, persistent, coherent; the client's side)
  while (gl.GetError()) g.ownAt = NULL; gl.BindBuffer(PBUF, 0); return g.ownAt != NULL;
}
static int back(int W, int H, int bright, uint8_t* out) {
  gl.Disable(0x0B71); gl.BindFramebuffer(FB, g_t.fb[2]); gl.Viewport(0, 0, W * 3 / 4, H); gl.UseProgram(g_pack.id); gl.Uniform1i(g_pack.lit, bright); gl.BindTexture(T2D, g_t.tex[1]);
  gl.BindVertexArray(g.vao[2]); gl.DrawArrays(4, 0, 3);
  // the bytes come back by the quickest of three ways, tried ten frames each: where a mapped buffer lies is the driver's choice
  const Z bytes = (Z)W * 3 * H; static double way[3]; static int tried; const int own = bytes % 16 == 0 && ownBuffer(bytes); int ok = 1, by = tried < 30 ? tried % 3 : way[1] < way[0]; if (tried >= 30 && own && way[2] < way[by]) by = 2;
  const int real = by == 2 && !own ? 0 : by; gl.Finish(); const uint64_t t0 = SDL_GetPerformanceCounter();
  if (real == 2) { gl.UseProgram(g_copy.prog); gl.Uniform1i(g_copy.wide, W * 3 / 4); gl.BindTexture(T2D, g_t.tex[2]); g_copy.base(0x8C8E, 0, g.own); gl.Enable(0x8C89);
    g_copy.begin(0); gl.DrawArrays(0, 0, W * 3 / 4 * H / 4); g_copy.end(); gl.Disable(0x8C89); g_copy.base(0x8C8E, 0, 0); gl.Finish(); memcpy(out, g.ownAt, (size_t)bytes); }
  else if (real) { gl.BindBuffer(PBUF, g.pbo); gl.ReadPixels(0, 0, W * 3 / 4, H, RGBA_, BYTE_, NULL);
    const void* m = gl.MapBufferRange(PBUF, 0, bytes, 1); if (m) { memcpy(out, m, (size_t)bytes); gl.UnmapBuffer(PBUF); } else ok = 0; gl.BindBuffer(PBUF, 0); }
  else gl.ReadPixels(0, 0, W * 3 / 4, H, RGBA_, BYTE_, out);
  if (tried < 30) { if (tried++ > 2) way[by] += (double)(SDL_GetPerformanceCounter() - t0); const double u = 9e-3 * (double)SDL_GetPerformanceFrequency();
    if (tried == 30 && g_log) fprintf(stderr, "[placa] volta da imagem: direta %.2f ms, por memoria mapeada %.2f ms, pelo programa proprio %.2f ms\n", way[0] / u, way[1] / u, own ? way[2] / u : -1.0); }
  part(2);
  return ok && !gl.GetError();
}
// ---- the world map in blocks: the sums of mapa_25d.c, point by point -------------------------------------------------
// A sheet's points stay on the card. Where a point and its four neighbours are of one height they are drawn as rectangles, and
// each pixel finds its own point; the others one by one, reaching what stands beside them, as mapa_25d.c does.
static const char* const MAPA_V = HEAD
  "layout(location=0) in vec4 r; layout(location=1) in vec4 a; layout(location=2) in vec4 g;\n"            // r: point, how many; a: height, kind, which neighbours are there; g: their heights (right, left, up, down)
  "uniform float cam[14]; uniform sampler2D okt;\n"
  "flat out vec4 f; flat out vec4 n; flat out float kind; flat out float hz;\n"
  "float ha(float v) { return cam[3] < 0. ? 0. : (v - cam[3]) * .125; }\n"
  "float zf(float j, float h) { return cam[7] - (cam[1] + j * cam[2]) - 2. * h; }\n"
  "float X(float i, float z) { return cam[4] * .5 + (cam[0] + i * cam[2]) * cam[6] / z; }\n"
  "float Y(float j, float z) { return cam[5] * .5 + (cam[1] + j * cam[2]) * cam[6] / z; }\n"
  "bool held(vec2 p) { return texelFetch(okt, ivec2(p) >> int(cam[9]), 0).r > 0.; }\n"
  "void main() { gl_Position = vec4(9., 9., 9., 1.); f = r; n = vec4(0.); kind = a.y; float h = ha(a.x), z = zf(r.y, h), x0, x1, y0, y1, lim = cam[8]; hz = h; if (!held(r.xy)) return;\n"
  "  if (kind == 0.) { float z1 = zf(r.y + r.w, h), l = min(X(r.x, z), X(r.x, z1)), m = max(X(r.x + r.z, z), X(r.x + r.z, z1)); x0 = floor(l) - 1.; x1 = ceil(m) + 1.; y0 = floor(Y(r.y, z)) - 1.; y1 = ceil(Y(r.y + r.w, z1)) + 1.; }\n"
  "  else { int on = int(a.z); vec4 G = vec4(ha(g.x), ha(g.y), ha(g.z), ha(g.w)); float tall = cam[3] > 0. ? 4. : 1e9, q = cam[2], t, gr = 0., ge = 0., gu = 0., gd = 0.;\n"
  "    bool R = (on & 1) != 0 && held(r.xy + vec2(1., 0.)), L = (on & 2) != 0 && held(r.xy - vec2(1., 0.)), T = (on & 4) != 0 && held(r.xy - vec2(0., 1.)), B = (on & 8) != 0 && held(r.xy + vec2(0., 1.));\n"
  "    y0 = Y(r.y, z); y1 = Y(r.y + 1., B ? z : z - q); x0 = X(r.x, z); x1 = X(r.x + 1., z);\n"
  "    if (B) { t = Y(r.y + 1., zf(r.y + 1., G.w)); if (abs(G.w - h) <= tall) { if (t > y1 && t < y1 + lim) y1 = t; } else if (G.w > h && t > y1 && t < y1 + lim) gd = t; }\n"
  "    if (T && G.z - h > tall) { t = Y(r.y, zf(r.y, G.z)); if (t < y0 && t > y0 - lim) gu = t; }\n"
  "    if (R && G.x != h) { t = X(r.x + 1., zf(r.y, G.x)); if (abs(G.x - h) <= tall) { if (t > x1 && t < x1 + lim) x1 = t; } else if (G.x > h && t > x1 && t < x1 + lim) gr = t; }\n"
  "    if (L && G.y != h) { t = X(r.x, zf(r.y, G.y)); if (abs(G.y - h) <= tall) { if (t < x0 && t > x0 - lim) x0 = t; } else if (G.y > h && t < x0 && t > x0 - lim) ge = t; }\n"
  "    float step = q * cam[6] / z;\n"
  "    if (kind == 2.) { if (gr == 0.) return; n = vec4(-1., 0., x1, step); x0 = x1; x1 = gr; } else if (kind == 3.) { if (ge == 0.) return; n = vec4(1., 0., x0, step); x1 = x0; x0 = ge; }\n"
  "    else if (kind == 4.) { if (gd == 0.) return; n = vec4(0., -1., y1, step); y0 = y1; y1 = gd; } else if (kind == 5.) { if (gu == 0.) return; n = vec4(0., 1., y0, step); y1 = y0; y0 = gu; }\n"
  "    x0 = ceil(x0 - .5); x1 = ceil(x1 - .5); y0 = ceil(y0 - .5); y1 = ceil(y1 - .5); if (x1 <= x0 || y1 <= y0) return; hz = z; }\n"
  "  vec2 p = vec2((gl_VertexID & 1) != 0 ? x1 : x0, (gl_VertexID & 2) != 0 ? y1 : y0); gl_Position = vec4(2. * p.x / cam[4] - 1., 2. * p.y / cam[5] - 1., 0., 1.); }\n";
static const char* const MAPA_F = HEAD
  "uniform float cam[14]; uniform sampler2D art, ag, okt; uniform isampler2D light; uniform int lit;\n"
  "flat in vec4 f; flat in vec4 n; flat in float kind; flat in float hz; out vec4 o;\n"
  "float zf(float j, float h) { return cam[7] - (cam[1] + j * cam[2]) - 2. * h; }\n"
  "float X(float i, float z) { return cam[4] * .5 + (cam[0] + i * cam[2]) * cam[6] / z; }\n"
  "float Y(float j, float h) { return cam[5] * .5 + (cam[1] + j * cam[2]) * cam[6] / zf(j, h); }\n"
  "bool there(ivec2 p) { return all(greaterThanEqual(p, ivec2(0))) && all(lessThan(p, textureSize(art, 0))) && texelFetch(okt, p >> int(cam[9]), 0).r > 0. && (cam[3] == 0. || texelFetch(art, p, 0).a > 0.); }\n"
  "void main() { vec2 c = gl_FragCoord.xy; ivec2 p; float z;\n"
  "  if (kind == 0.) { float v = c.y - cam[5] * .5, y = v * (cam[7] - 2. * hz) / (cam[6] + v), j = floor((y - cam[1]) / cam[2]);\n"
  "    if (Y(j, hz) > c.y) j -= 1.; else if (Y(j + 1., hz) <= c.y) j += 1.; if (j < f.y || j >= f.y + f.w) discard;\n"
  "    z = zf(j, hz); float i = floor(((c.x - cam[4] * .5) * z / cam[6] - cam[0]) / cam[2]); if (X(i, z) > c.x) i -= 1.; else if (X(i + 1., z) <= c.x) i += 1.; if (i < f.x || i >= f.x + f.z) discard;\n"
  "    p = ivec2(i, j); }\n"
  "  else { p = ivec2(f.xy); z = hz; if (kind > 1.) { ivec2 d = ivec2(n.xy), b = p; float a = texelFetch(art, b, 0).a * 255.; int m = min(int(abs((d.x != 0 ? c.x : c.y) - n.z) / n.w), int(20. / cam[2]));\n"
  "      for (; m > 0; m--) { p = b + d * m; if (there(p) && abs(texelFetch(art, p, 0).a * 255. - a) <= 32.5) break; } p = b + d * m; } }\n"
  "  vec4 t = texelFetch(art, p, 0); if (cam[3] < 0. && t.a == 0.) discard; ivec3 q = ivec3(t.rgb * 255. + .5);\n"
  "  if (lit != 0) { int w = int(texelFetch(ag, p, 0).r * 255. + .5); if (w != 0) q = clamp(q + texelFetch(light, ivec2(w, 0), 0).rgb, 0, 255); }\n"
  "  o = vec4(vec3(q) / 255., 1.); gl_FragDepth = 64. / z; }\n";
static const char* const FURO_F = HEAD                        // a pinhole between four heights, and the ground seen through one dot of a roof
  "uniform sampler2D art, light; out vec4 o;\n"
  "float d(ivec2 p) { return texelFetch(light, p, 0).r; }\n"
  "void main() { ivec2 p = ivec2(gl_FragCoord.xy), s = textureSize(art, 0); float v = d(p); int e = 0;\n"
  "  if (v == 0.) { while (p.x > 0 && v == 0. && e++ < 400) { p.x--; v = d(p); } }\n"
  "  else if (p.x > 0 && p.x < s.x - 1) { float t = v + 7.04e-4; if (d(p - ivec2(1, 0)) > t && d(p + ivec2(1, 0)) > t && (p.y == 0 || d(p - ivec2(0, 1)) > t) && (p.y == s.y - 1 || d(p + ivec2(0, 1)) > t)) { p.x--; v = d(p); } }\n"
  "  o = vec4(texelFetch(art, p, 0).rgb, 1.); gl_FragDepth = v; }\n";
static const char* const FIG_V = HEAD "uniform float cam[14]; uniform vec2 size;\n"
  "void main() { vec2 a = vec2(cam[0], cam[1]), b = a + vec2(cam[3], cam[4]) * cam[2]; vec2 p = vec2((gl_VertexID & 1) != 0 ? ceil(b.x) : floor(a.x), (gl_VertexID & 2) != 0 ? ceil(b.y) : floor(a.y)); gl_Position = vec4(2. * p / size - 1., 0., 1.); }\n";
static const char* const FIG_F = HEAD "uniform float cam[14]; uniform sampler2D art; uniform int lit; out vec4 o;\n"   // cam: X0 Y0 q w h, how far at its top row, less this a row, above it all
  "void main() { vec2 u = (gl_FragCoord.xy - vec2(cam[0], cam[1])) / cam[2]; if (u.x < 0. || u.y < 0. || u.x >= cam[3] || u.y >= cam[4]) discard; ivec2 p = ivec2(u); vec4 c = texelFetch(art, p, 0);\n"
  "  if (c.a == 0. || (c.a * 255. > 127.5) != (lit != 0)) discard; o = c; gl_FragDepth = cam[7] != 0. ? 1. : 64. / (cam[5] + float(p.y) * cam[6]); }\n";
typedef struct { int16_t x, y, w, h; uint8_t a, kind, on, z0, r, l, u, d; } Quad;
enum { FOLHAS = 72 };
typedef struct { const uint8_t* c; Quad* q; int n, cw, ch, S; int* at; U tex, ag, ok, vbo; uint8_t* okNow; } Mesh;
static Mesh g_mesh[FOLHAS]; static int g_nMesh; static U g_gone[FOLHAS * 4][4]; static int g_nGone;   // g_gone: names of the card's whose sheet left (only its own thread may free them)
static Prog g_mapa, g_furo, g_fig; static int g_mapaOn; static U g_chao, g_chaoOk, g_chaoVbo, g_mv, g_mapaVao;
void* CtGpuMapBuild(const CtGpuSheet* s) {
  if (s->w > 32000 || s->h > 32000) return NULL;
  const int S = 16 * s->e, w = s->w, h = s->h, cw = (w + S - 1) / S, ch = (h + S - 1) / S; const uint8_t* c = s->c; size_t cap = 1 << 16, n = 0; Quad* q = malloc(cap * sizeof *q); int* at = malloc((size_t)(cw * ch + 1) * sizeof *at); uint8_t* flat = malloc((size_t)S * S);
  if (!q || !at || !flat) { free(q); free(at); free(flat); return NULL; }
  #define A(i, j) c[((size_t)(j) * w + (i)) * 4 + 3]
  #define ON(i, j) ((i) >= 0 && (j) >= 0 && (i) < w && (j) < h && (!s->sub || A(i, j)))
  for (int b = 0; b < cw * ch; b++) { at[b] = (int)n; const int X = b % cw * S, Y = b / cw * S; memset(flat, 0, (size_t)S * S);
    if (n + (size_t)S * S * 5 > cap) { cap = cap * 2 + (size_t)S * S * 5; Quad* m = realloc(q, cap * sizeof *q); if (!m) { free(q); free(at); free(flat); return NULL; } q = m; }
    for (int j = Y; j < Y + S && j < h; j++) for (int i = X; i < X + S && i < w; i++) { if (!ON(i, j)) continue;
      const int a = A(i, j), di[4] = { 1, -1, 0, 0 }, dj[4] = { 0, 0, -1, 1 }; int on = 0, edge = 0, more = 0; uint8_t g[4] = { 0 };
      for (int e = 0; e < 4; e++) { if (!ON(i + di[e], j + dj[e])) { edge |= e == 3; continue; }
        on |= 1 << e; g[e] = A(i + di[e], j + dj[e]); const int d = g[e] - a, tall = s->sub && (d > 32 || d < -32); if (d && !tall) edge = 1; if (tall && d > 0) more |= 1 << e; }
      if (!edge && !more) { flat[(j - Y) * S + i - X] = 1; continue; }
      const Quad o = { (int16_t)i, (int16_t)j, 1, 1, (uint8_t)a, 1, (uint8_t)on, 0, g[0], g[1], g[2], g[3] }; q[n++] = o;
      static const uint8_t kind[4] = { 2, 3, 5, 4 }; for (int e = 0; e < 4; e++) if (more >> e & 1) { q[n] = o; q[n++].kind = kind[e]; } }
    for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { if (!flat[j * S + i]) continue;       // (what is left, in rectangles of one height)
      const int a = A(X + i, Y + j); int r = i, d = j + 1; while (r < S && flat[j * S + r] && A(X + r, Y + j) == a) r++;
      for (; d < S; d++) { int e = i; while (e < r && flat[d * S + e] && A(X + e, Y + d) == a) e++; if (e < r) break; }
      for (int y = j; y < d; y++) memset(flat + y * S + i, 0, (size_t)(r - i));
      q[n++] = (Quad){ (int16_t)(X + i), (int16_t)(Y + j), (int16_t)(r - i), (int16_t)(d - j), (uint8_t)a, 0, 15, 0, 0, 0, 0, 0 }; } }
  #undef A
  #undef ON
  at[cw * ch] = (int)n; free(flat); Quad* m = realloc(q, (n ? n : 1) * sizeof *q); if (m) q = m;
  Mesh* o = calloc(1, sizeof *o); if (!o) { free(q); free(at); return NULL; }
  o->c = c; o->q = q; o->n = (int)n; o->at = at; o->cw = cw; o->ch = ch; o->S = S; return o;
}
static int home(int wait);
void CtGpuMapForget(void* b) { Mesh* m = b; if (m) { free(m->q); free(m->at); free(m); } }
void CtGpuMapAdd(void* b) { if (!b) return; home(1); if (g_nMesh >= FOLHAS) { CtGpuMapForget(b); return; } g_mesh[g_nMesh++] = *(Mesh*)b; free(b); }
void CtGpuMapDrop(const uint8_t* c) {
  home(1); for (int i = 0; i < g_nMesh; i++) { Mesh* m = &g_mesh[i]; if (m->c != c) continue;
    if (m->tex && g_nGone < FOLHAS * 4) { const U t[4] = { m->tex, m->ag, m->ok, m->vbo }; memcpy(g_gone[g_nGone++], t, sizeof t); }
    free(m->q); free(m->at); free(m->okNow); *m = g_mesh[--g_nMesh]; memset(&g_mesh[g_nMesh], 0, sizeof(Mesh)); return; }
}
static void tex8(U* t, const uint8_t* px, int w, int h) { if (!*t) *t = texture(); else gl.BindTexture(T2D, *t); gl.TexImage2D(T2D, 0, 0x8229, w, h, 0, 0x1903, BYTE_, px); }
static void quads(size_t at) { const I z = sizeof(Quad); gl.VertexAttribPointer(0, 4, SHORT_, 0, z, (void*)at); gl.VertexAttribPointer(1, 4, BYTE_, 0, z, (void*)(at + 8)); gl.VertexAttribPointer(2, 4, BYTE_, 0, z, (void*)(at + 12)); }
static void gone(void) { while (g_nGone > 0) { U* t = g_gone[--g_nGone]; gl.DeleteTextures(3, t); if (t[3]) gl.DeleteBuffers(1, &t[3]); } }
static void mapaFree(void) {                                   // (a room's art and the map's are not kept together: either may be over a hundred megabytes)
  gone(); if (!g_mapaOn) return; g_mapaOn = 0;
  for (int i = 0; i < g_nMesh; i++) { U t[3] = { g_mesh[i].tex, g_mesh[i].ag, g_mesh[i].ok }; gl.DeleteTextures(3, t); if (g_mesh[i].vbo) gl.DeleteBuffers(1, &g_mesh[i].vbo); g_mesh[i].tex = g_mesh[i].ag = g_mesh[i].ok = g_mesh[i].vbo = 0; free(g_mesh[i].okNow); g_mesh[i].okNow = NULL; }
}
static int mapa(const CtGpuMap* f) {
  static int ready; if (!ready) { ready = program(&g_mapa, MAPA_V, MAPA_F, NULL, NULL) && program(&g_furo, FULL_V, FURO_F, NULL, NULL) && program(&g_fig, FIG_V, FIG_F, NULL, NULL) ? 1 : -1; if (ready < 0) return 0;
    gl.UseProgram(g_mapa.id); gl.Uniform1i(gl.GetUniformLocation(g_mapa.id, "ag"), 2); gl.Uniform1i(gl.GetUniformLocation(g_mapa.id, "okt"), 3);
    gl.GenVertexArrays(1, &g_mapaVao); gl.BindVertexArray(g_mapaVao); for (U i = 0; i < 3; i++) { gl.EnableVertexAttribArray(i); gl.VertexAttribDivisor(i, 1); } }
  if (ready < 0 || !targets(f->W, f->H)) return 0;
  gone(); gl.ActiveTexture(0x84C0); if (g_set.tex) { gl.DeleteTextures(1, &g_set.tex); gl.DeleteBuffers(1, &g_set.vbo); g_set.tex = 0; } g_set.set = 0; g_mapaOn = 1;
  static int shots; if (g_log < 0) g_log = getenv("CT_GPU_LOG") != NULL;
  if (g_log && ++shots == 100) { fprintf(stderr, "[placa] mapa %.2f ms, personagens %.2f, leitura %.2f\n", g_ms[0] / shots, g_ms[1] / shots, g_ms[2] / shots); g_ms[0] = g_ms[1] = g_ms[2] = 0; shots = 0; }
  part(-1);
  gl.Viewport(0, 0, f->W, f->H); gl.Enable(0x0B71); gl.DepthFunc(0x0204); gl.DepthMask(1); gl.Disable(0x0BE2);
  gl.BindFramebuffer(FB, g_t.fb[0]); gl.ClearColor(0, 0, 0, 1); gl.ClearDepth(0); gl.Clear(COLOR | DEPTH);
  shorts(&g_mv, &f->mv[0][0], 256, 1); gl.UseProgram(g_mapa.id); gl.BindVertexArray(g_mapaVao);
  const double D = f->dist, F = D * f->k, lim = 20.0 * f->k;
  for (int i = 0; i < f->ns; i++) { const CtGpuSheet* s = &f->s[i]; int m = -1, sh = 0; const double q = 1.0 / s->e; while ((1 << sh) < 16 * s->e) sh++;
    if (i) { for (m = 0; m < g_nMesh && g_mesh[m].c != s->c; m++) {} if (m == g_nMesh || s->w > g.max || s->h > g.max) return 0; }
    const float cam[14] = { (float)s->x0, (float)s->y0, (float)q, (float)s->sub, (float)f->W, (float)f->H, (float)F, (float)D, (float)lim, (float)(i ? sh : 15) };
    gl.Uniform1fv(g_mapa.cam, 14, cam);
    if (!i) {                                                   // the game's own ground: one rectangle, the points it lacks left out
      if (!s->c) continue;
      if (!g_chao) { g_chao = texture(); const uint8_t one = 255; tex8(&g_chaoOk, &one, 1, 1); gl.GenBuffers(1, &g_chaoVbo); }
      const Quad all = { 0, 0, (int16_t)s->w, (int16_t)s->h, 0, 0, 15, 0, 0, 0, 0, 0 }; gl.BindBuffer(ABUF, g_chaoVbo); gl.BufferData(ABUF, sizeof all, &all, 0x88E0); quads(0);
      gl.ActiveTexture(0x84C3); gl.BindTexture(T2D, g_chaoOk); gl.ActiveTexture(0x84C0); gl.BindTexture(T2D, g_chao); gl.TexImage2D(T2D, 0, 0x8058, s->w, s->h, 0, RGBA_, BYTE_, s->c);
      gl.Uniform1i(g_mapa.lit, 0); gl.DrawArraysInstanced(5, 0, 4, 1); continue; }
    const int cw = g_mesh[m].cw, ch = g_mesh[m].ch, S = g_mesh[m].S;
    if (!g_mesh[m].tex) {
      g_mesh[m].tex = texture(); gl.TexImage2D(T2D, 0, 0x8058, s->w, s->h, 0, RGBA_, BYTE_, s->c);
      if (s->ag) tex8(&g_mesh[m].ag, s->ag, s->w, s->h);
      gl.GenBuffers(1, &g_mesh[m].vbo); gl.BindBuffer(ABUF, g_mesh[m].vbo); gl.BufferData(ABUF, (Z)g_mesh[m].n * (Z)sizeof(Quad), g_mesh[m].q, 0x88E4);
      if (!(g_mesh[m].okNow = malloc((size_t)cw * ch)) || gl.GetError()) return 0;
      g_mesh[m].okNow[0] = (uint8_t)(s->ok[0] + 1); }
    gl.ActiveTexture(0x84C3); if (memcmp(g_mesh[m].okNow, s->ok, (size_t)cw * ch)) { memcpy(g_mesh[m].okNow, s->ok, (size_t)cw * ch); tex8(&g_mesh[m].ok, s->ok, cw, ch); } else gl.BindTexture(T2D, g_mesh[m].ok);
    if (s->ag) { gl.ActiveTexture(0x84C2); gl.BindTexture(T2D, g_mesh[m].ag); }
    gl.ActiveTexture(0x84C0); gl.BindTexture(T2D, g_mesh[m].tex); gl.Uniform1i(g_mapa.lit, s->ag != NULL); gl.BindBuffer(ABUF, g_mesh[m].vbo);
    const double H = s->hmax * .125, cx = f->W / 2.0, cy = f->H / 2.0;
    for (int b = 0; b < ch; b++) { const double y0 = s->y0 + b * S * q, y1 = y0 + S * q; double lo = 1e9, hi = -1e9;   // (the blocks that can reach the picture)
      for (int e = 0; e < 4; e++) { const double y = e & 1 ? y1 : y0, z = D - y - (e & 2 ? 2 * H : 0); if (z < 1) { hi = 1e9; lo = -1e9; continue; } const double v = cy + y * F / z; if (v < lo) lo = v; if (v > hi) hi = v; }
      if (hi < -lim || lo > f->H + lim) continue;
      const double reach = (cx + lim) / (F / (D - y0)); int a0 = (int)floor((-reach - s->x0) / (S * q)), a1 = (int)floor((reach - s->x0) / (S * q)); if (a0 < 0) a0 = 0; if (a1 >= cw) a1 = cw - 1; if (a0 > a1) continue;
      const int n0 = g_mesh[m].at[b * cw + a0], n1 = g_mesh[m].at[b * cw + a1 + 1]; if (n1 > n0) { quads((size_t)n0 * sizeof(Quad)); gl.DrawArraysInstanced(5, 0, 4, n1 - n0); } } }
  gl.BindFramebuffer(FB, g_t.fb[1]); gl.DepthFunc(0x0207); gl.UseProgram(g_furo.id); gl.ActiveTexture(0x84C1); gl.BindTexture(T2D, g_t.z[0]); gl.ActiveTexture(0x84C0); gl.BindTexture(T2D, g_t.tex[0]);
  gl.BindVertexArray(g.vao[2]); gl.DrawArrays(4, 0, 3); gl.DepthFunc(0x0204); part(0);
  gl.UseProgram(g_fig.id); gl.Uniform2f(g_fig.size, (float)f->W, (float)f->H); gl.Enable(0x0BE2); gl.BlendFunc(0x0302, 0x0303);
  for (int i = 0; i < f->nb; i++) { const CtGpuFig* b = &f->b[i]; const CtGpuBody c = { .px = b->rgba, .w = b->w, .h = b->h, .stride = b->stride }; const U t = cell(&c); gl.BindTexture(T2D, t);
    const float cam[14] = { (float)b->X0, (float)b->Y0, (float)b->q, (float)b->w, (float)b->h, (float)(b->z - b->up), (float)(1.0 / b->scale), (float)b->over }; gl.Uniform1fv(g_fig.cam, 14, cam);
    for (int e = 1; e >= 0; e--) { gl.Uniform1i(g_fig.lit, e); gl.DepthMask((unsigned char)e); gl.DrawArrays(5, 0, 4); } }
  gl.DepthMask(1); gl.Disable(0x0BE2); part(1);
  return back(f->W, f->H, 15, f->out);
}
static int draw(const CtGpuFrame* f, uint8_t* out) {
  static int shots; if (g_log < 0) g_log = getenv("CT_GPU_LOG") != NULL;
  if (g_log && ++shots == 100) { fprintf(stderr, "[placa] sala %.2f ms, personagens %.2f, leitura %.2f\n", g_ms[0] / shots, g_ms[1] / shots, g_ms[2] / shots); g_ms[0] = g_ms[1] = g_ms[2] = 0; shots = 0; }
  part(-1);
  if (!targets(f->W, f->H)) return 0;
  gl.ActiveTexture(0x84C0); const int r = room(f); if (!r) return 0;
  gl.Viewport(0, 0, f->W, f->H); gl.Enable(0x0B71); gl.DepthFunc(0x0204); gl.DepthMask(1); gl.Disable(0x0BE2);
  if (!f->same || r == 2 || g_fresh) { g_fresh = 0;
    if (f->light && (f->lightKey != g_lightKey || f->lw != g_lw || f->lh != g_lh)) { shorts(&g_light, f->light, f->lw, f->lh); g_lightKey = f->lightKey; g_lw = f->lw; g_lh = f->lh; }
    gl.BindFramebuffer(FB, g_t.fb[0]); gl.ClearColor(24 / 255.f, 8 / 255.f, 8 / 255.f, 1); gl.ClearDepth(0); gl.Clear(COLOR | DEPTH);
    U on[4] = { 0 }; for (int i = 0; i < f->nOn && i < 128; i++) if (f->on[i]) on[i >> 5] |= 1u << (i & 31);
    gl.UseProgram(g_room.id); gl.Uniform1fv(g_room.cam, 14, f->cam); gl.Uniform2f(g_room.size, (float)f->W, (float)f->H); gl.Uniform1uiv(g_room.on, 4, on); gl.Uniform1i(g_room.lit, f->light != NULL);
    gl.Uniform1i(gl.GetUniformLocation(g_room.id, "sun"), 4); gl.Uniform1i(gl.GetUniformLocation(g_room.id, "sunOn"), g_set.sun != 0);
    if (g_set.sun) { gl.Uniform1fv(gl.GetUniformLocation(g_room.id, "sunPos"), 3, g_set.sunPos);
      gl.ActiveTexture(0x84C4); gl.BindTexture(T2D, g_set.sun); gl.ActiveTexture(0x84C0); }
    if (f->light) { gl.ActiveTexture(0x84C1); gl.BindTexture(T2D, g_light); gl.ActiveTexture(0x84C0); }
    gl.BindTexture(T2D, g_set.tex); gl.BindVertexArray(g.vao[0]); gl.DrawArrays(4, 0, g_set.n); }
  part(0);
  gl.BindFramebuffer(RFB, g_t.fb[0]); gl.BindFramebuffer(DFB, g_t.fb[1]);
  gl.BlitFramebuffer(0, 0, f->W, f->H, 0, 0, f->W, f->H, f->mul ? DEPTH : COLOR | DEPTH, NEAREST); gl.BindFramebuffer(FB, g_t.fb[1]);
  if (f->mul) { gl.Disable(0x0B71); if (f->dif) shorts(&g_dif, f->dif, f->w, f->H / f->k);
    const I t[9] = { f->mul[0], f->mul[1], f->mul[2], f->add[0], f->add[1], f->add[2], f->k, 0, 0 };
    gl.UseProgram(g_tone.id); gl.Uniform3iv(g_tone.gain, 3, t); gl.Uniform1i(g_tone.lit, f->dif != NULL); gl.BindTexture(T2D, g_t.tex[0]);
    if (f->dif) { gl.ActiveTexture(0x84C1); gl.BindTexture(T2D, g_dif); gl.ActiveTexture(0x84C0); }
    gl.BindVertexArray(g.vao[2]); gl.DrawArrays(4, 0, 3); gl.Enable(0x0B71); }
  if (f->nb) {
    static float v[128 * 12 * 7]; int n = 0; static const int turn[6] = { 0, 1, 2, 0, 2, 3 }; const int nb = f->nb < 128 ? f->nb : 128;
    for (int i = 0; i < nb; i++) for (int e = 1; e >= 0; e--) for (int t = 0; t < 6; t++) { const CtGpuPt* p = &f->b[i].p[e][turn[t]]; float* o = v + n++ * 7;
      o[0] = p->x; o[1] = p->y; o[2] = f->b[i].over ? f->b[i].bias : (p->iz + f->b[i].bias) * 64 - 1; o[3] = p->u; o[4] = p->v; o[5] = p->iz; o[6] = 0; }
    gl.BindVertexArray(g.vao[1]); gl.BindBuffer(ABUF, g.vbo); gl.BufferData(ABUF, (Z)n * 28, v, 0x88E0);
    gl.UseProgram(g_body.id); gl.Uniform2f(g_body.size, (float)f->W, (float)f->H); gl.Enable(0x0BE2); gl.BlendFunc(0x0302, 0x0303);
    for (int i = 0; i < nb; i++) { const CtGpuBody* b = &f->b[i]; const U t = cell(b); gl.BindTexture(T2D, t);
      const I row[4] = { b->row != NULL, b->row0, b->rowE, b->rows }; U rows[8] = { 0 }; if (b->row) for (int e = 0; e < b->rows && e < 256; e++) if (b->row[e]) rows[e >> 5] |= 1u << (e & 31);
      const I c[9] = { b->gain ? b->gain[0] : 256, b->gain ? b->gain[1] : 256, b->gain ? b->gain[2] : 256, b->sat, b->gain != NULL, b->flat != NULL, b->flat ? b->flat[0] : 0, b->flat ? b->flat[1] : 0, b->flat ? b->flat[2] : 0 };
      for (int e = 0; e < 4; e++) gl.Uniform1i(g_body.row + e, row[e]);
      gl.Uniform1uiv(g_body.rows, 8, rows); gl.Uniform3iv(g_body.gain, 3, c); gl.DepthMask(b->under ? 0 : 1); gl.DrawArrays(4, i * 12, 12); }
    gl.DepthMask(1); gl.Disable(0x0BE2); }
  part(1);
  return back(f->W, f->H, f->bright, out);
}
static SDL_sem *g_go, *g_done; static const CtGpuFrame* g_job; static const CtGpuMap* g_jobMap; static int g_okMap;
static CtGpuFrame g_jobRoom; static int g_roomGo, g_away;   /* a room sent to the card while the screen is black: the game does not wait for it (its sound would) */
 static uint8_t* g_out; static size_t g_cap; static int g_ok;
static int SDLCALL worker(void* v) { (void)v;
  g_ok = start(); SDL_SemPost(g_done);
  while (g_ok) { SDL_SemWait(g_go); if (g_roomGo) { gl.ActiveTexture(0x84C0); g_ok = room(&g_jobRoom) != 0; gl.Finish(); g_roomGo = 0; g_fresh = 1; } else if (g_jobMap) { if (!(g_okMap = mapa(g_jobMap))) { while (gl.GetError()) {} fprintf(stderr, "[placa] o mapa fica com o processador\n"); } } else g_ok = draw(g_job, g_out); if (!g_ok) fprintf(stderr, "[placa] falhou: o desenho volta para o processador\n"); SDL_SemPost(g_done); }
  return 0;
}
static int awake(int wait) {                                   // 1 = the card is ready, 0 = there is none, -1 = still opening (only without the wait)
  static int opening;
  if (!g_state && !opening) { g_go = SDL_CreateSemaphore(0); g_done = SDL_CreateSemaphore(0); SDL_Thread* t = g_go && g_done ? SDL_CreateThread(worker, "placa", NULL) : NULL; if (t) { SDL_DetachThread(t); opening = 1; } else g_state = -1; }
  if (opening) { if (wait) SDL_SemWait(g_done); else if (SDL_SemTryWait(g_done)) return -1; opening = 0; g_state = g_ok ? 1 : -1; }
  return g_state > 0;
}
static int home(int wait) {                                    // the room sent ahead is there (1), or still on its way (0)
  if (!g_away) return 1;
  if (wait) SDL_SemWait(g_done); else if (SDL_SemTryWait(g_done)) return 0;
  g_away = 0; return 1;
}
void CtGpuWarm(void) { if (!g_state) awake(0); }
int CtGpuMapDraw(const CtGpuMap* m) {
  if (g_state < 0 || m->W % 4 || !awake(1)) return 0;
  home(1); if (!g_ok) { g_state = -1; return 0; }
  g_jobMap = m; SDL_SemPost(g_go); SDL_SemWait(g_done); g_jobMap = NULL; return g_okMap;
}
const uint8_t* CtGpuDraw(const CtGpuFrame* f) {
  if (g_state < 0 || f->W % 4) return NULL;
  const int up = awake(f->bright != 0); if (!up) return NULL;
  const size_t n = (size_t)f->W * f->H * 3; if (g_cap < n) { free(g_out); g_out = (uint8_t*)malloc(n); g_cap = g_out ? n : 0; if (!g_out) return NULL; }
  if (!f->bright) {                                            // (a black screen: nothing of the card is needed to draw it)
    if (up < 0) { uint8_t* o = f->out ? f->out : g_out; memset(o, 0, n); return o; }
    if (home(0)) { if (!g_ok) { g_state = -1; return NULL; } if (g_set.set != f->set) { g_jobRoom = *f; g_roomGo = 1; g_away = 1; SDL_SemPost(g_go); } }
    if (g_away) { uint8_t* o = f->out ? f->out : g_out; memset(o, 0, n); return o; } }
  home(1); if (!g_ok) { g_state = -1; return NULL; }
  uint8_t* own = g_out; if (f->out) g_out = f->out;
  g_job = f; SDL_SemPost(g_go); SDL_SemWait(g_done); g_out = own; if (!g_ok) { g_state = -1; return NULL; }
  return f->out ? f->out : g_out;
}
#endif
