// overlay.cpp - the F1 options overlay: Dear ImGui (third_party/imgui, tools/get_imgui.ps1) over the paused game,
// on the SDL_Renderer the game presents with. See overlay.h. Edits settings.h's options; the host applies them.
#include "overlay.h"
#include "settings.h"
#include "idioma.h"
#include "widext.h"
#include "touchpad.h"
#include "imgui.h"
#include "backends/imgui_impl_sdl2.h"
#include "backends/imgui_impl_sdlrenderer2.h"
#include "backends/imgui_impl_opengl3.h"
#ifdef CT_HAVE_VULKAN
#include "backends/imgui_impl_vulkan.h"
#include "present_vk.h"
#endif
#include <stdio.h>
#include <string.h>

static SDL_Renderer* g_ren;
static int g_ok;
static int g_gl;                                           // the OpenGL backend (else SDL_Renderer)
static CtVk* g_vk;                                         // the Vulkan backend
#ifdef CT_HAVE_VULKAN
static PFN_vkVoidFunction vkLoader(const char* name, void* user) { return (PFN_vkVoidFunction)CtVkProc((CtVk*)user, name); }
#endif
static char g_backendName[160];
static char g_padName[128];
// a binding being captured: the button, and which slot (0 / 1 = keyboard keys, 2 = the controller)
static int g_capBtn = -1, g_capSlot = 0;
static int g_selTab = -1;                                  // CtOverlaySelectTab: the tab to open on
static ImFont* g_fontPt;                                   // idioma.h: a font with accents for Portuguese (or NULL)
// A label shown as `shown` but kept under the id `id` (a tab stays selected when the language changes).
static const char* comId(const char* shown, const char* id) {
  static char buf[8][160]; static int k;
  char* b = buf[k++ & 7];
  snprintf(b, sizeof buf[0], "%s###%s", shown, id);
  return b;
}
extern "C" void CtOverlaySelectTab(int tab) { g_selTab = tab; }

extern "C" int CtOverlayAvailable(void) { return g_ok; }

extern "C" int CtOverlayInit(CtPresenter* pr) {
  if (g_ok) return 1;
  SDL_Window* win = CtPresentWindow(pr);
  SDL_Renderer* ren = CtPresentSdlRenderer(pr);
  void* glc = CtPresentGlContext(pr);
  CtVk* vk = CtPresentVk(pr);
  if (!win || (!ren && !glc && !vk)) return 0;
  snprintf(g_backendName, sizeof g_backendName, "%s", CtPresentName(pr));
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = NULL;                                   // the options live in ct_settings.ini, not imgui.ini
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
  // The built-in bitmap font at a whole multiple of its 13 px, from the window's height: sharp at 2x on a 1080p
  // fullscreen, 1x in the default 512x448 window.
  { int ow = 0, oh = 0; CtPresentOutputSize(pr, &ow, &oh);
#ifdef __ANDROID__
    int k = (oh + 180) / 360; if (k < 1) k = 1; if (k > 4) k = 4;   // a phone's screen: big enough for a finger
#else
    int k = (oh + 270) / 540; if (k < 1) k = 1; if (k > 4) k = 4;
#endif
    ImFontConfig fc; fc.SizePixels = 13.0f * (float)k; io.Fonts->AddFontDefault(&fc);
    // idioma.h: the built-in font has no accented letters; Portuguese uses a system font that has them (DejaVu, Noto,
    // Segoe UI, Arial), at the same size. None found: the Portuguese text goes without accents. English: unchanged.
    static const char* const comAcento[] = {
      "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf", "/usr/share/fonts/TTF/DejaVuSans.ttf",
      "/usr/share/fonts/dejavu/DejaVuSans.ttf", "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
      "/usr/share/fonts/noto/NotoSans-Regular.ttf", "C:\\Windows\\Fonts\\segoeui.ttf",
      "/System/Library/Fonts/Supplemental/Arial.ttf", "/Library/Fonts/Arial.ttf", NULL };
    g_fontPt = NULL;
    for (int i = 0; comAcento[i] && !g_fontPt; i++) {
      FILE* ff = fopen(comAcento[i], "rb");
      if (!ff) continue;
      fclose(ff);
      ImFontConfig fp; fp.OversampleH = 2; fp.OversampleV = 2;
      g_fontPt = io.Fonts->AddFontFromFileTTF(comAcento[i], 13.0f * (float)k, &fp, io.Fonts->GetGlyphRangesDefault());
    }
    io.FontDefault = io.Fonts->Fonts[0];
    ImGui::GetStyle().ScaleAllSizes((float)k); }
  ImGui::StyleColorsDark();
  ImGuiStyle& st = ImGui::GetStyle();
  st.WindowRounding = 6.0f; st.FrameRounding = 4.0f; st.GrabRounding = 4.0f;
  bool ok;
#ifdef CT_HAVE_VULKAN
  if (vk) {
    CtVkInfo vi; CtVkInfoGet(vk, &vi);
    ImGui_ImplVulkan_InitInfo ii = {};
    ii.Instance = (VkInstance)vi.instance; ii.PhysicalDevice = (VkPhysicalDevice)vi.physicalDevice;
    ii.Device = (VkDevice)vi.device; ii.QueueFamily = vi.queueFamily; ii.Queue = (VkQueue)vi.queue;
    ii.DescriptorPool = (VkDescriptorPool)vi.descriptorPool; ii.RenderPass = (VkRenderPass)vi.renderPass;
    ii.MinImageCount = vi.minImageCount; ii.ImageCount = vi.imageCount; ii.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
    ok = ImGui_ImplSDL2_InitForVulkan(win) && ImGui_ImplVulkan_LoadFunctions(vkLoader, vk) && ImGui_ImplVulkan_Init(&ii);
  } else
#endif
  ok = glc ? (ImGui_ImplSDL2_InitForOpenGL(win, glc) && ImGui_ImplOpenGL3_Init("#version 330 core"))
           : (ImGui_ImplSDL2_InitForSDLRenderer(win, ren) && ImGui_ImplSDLRenderer2_Init(ren));
  if (!ok) { ImGui::DestroyContext(); return 0; }
  g_ren = ren; g_gl = glc != NULL; g_vk = vk; g_ok = 1;
  return 1;
}

extern "C" void CtOverlayShutdown(void) {
  if (!g_ok) return;
#ifdef CT_HAVE_VULKAN
  if (g_vk) ImGui_ImplVulkan_Shutdown(); else
#endif
  if (g_gl) ImGui_ImplOpenGL3_Shutdown(); else ImGui_ImplSDLRenderer2_Shutdown();
  ImGui_ImplSDL2_Shutdown(); ImGui::DestroyContext();
  g_ok = 0;
}

extern "C" void CtOverlaySetPadName(const char* name) {
  snprintf(g_padName, sizeof g_padName, "%s", name ? name : "");
}

extern "C" int CtOverlayProcessEvent(const SDL_Event* e) {
  if (!g_ok) return 0;
  if (g_capBtn >= 0) {                                     // binding: the next key / controller button is the answer
    CtSettings* s = CtSettingsGet();
    if (e->type == SDL_KEYDOWN && !e->key.repeat) {
      if (e->key.keysym.scancode == SDL_SCANCODE_ESCAPE) { g_capBtn = -1; return 1; }   // cancel
      if (g_capSlot < 2) s->keys[g_capBtn][g_capSlot] = (int)e->key.keysym.scancode;
      g_capBtn = -1;
      return 1;
    }
    if (e->type == SDL_CONTROLLERBUTTONDOWN && g_capSlot == 2) {
      s->pad[g_capBtn] = e->cbutton.button;
      g_capBtn = -1;
      return 1;
    }
    if (e->type == SDL_KEYUP || e->type == SDL_CONTROLLERBUTTONUP) return 1;
  }
  ImGui_ImplSDL2_ProcessEvent(e);
  const ImGuiIO& io = ImGui::GetIO();
  if ((e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) && io.WantTextInput) return 1;
  return 0;
}

static const char* keyName(int sc) {
  if (!sc) return "-";
  const char* n = SDL_GetScancodeName((SDL_Scancode)sc);
  return (n && *n) ? n : "?";
}
static const char* padName(int b) {
  if (b < 0) return "-";
  const char* n = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)b);
  return n ? n : "?";
}
// One binding cell: shows the binding; left click captures a new one, right click clears it.
static void bindCell(int btn, int slot, const char* label) {
  CtSettings* s = CtSettingsGet();
  char id[64];
  int capturing = g_capBtn == btn && g_capSlot == slot;
  snprintf(id, sizeof id, "%s##b%d_%d", capturing ? TR("...press...") : label, btn, slot);
  if (ImGui::Button(id, ImVec2(-1, 0))) { g_capBtn = btn; g_capSlot = slot; }
  if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
    if (slot < 2) s->keys[btn][slot] = 0; else s->pad[btn] = -1;
    if (capturing) g_capBtn = -1;
  }
}

extern "C" int CtOverlayFrame(void) {
  if (!g_ok) return CT_OVL_CLOSE;
  int ch = 0;
  CtSettings* s = CtSettingsGet();
#ifdef CT_HAVE_VULKAN
  if (g_vk) ImGui_ImplVulkan_NewFrame(); else
#endif
  if (g_gl) ImGui_ImplOpenGL3_NewFrame(); else ImGui_ImplSDLRenderer2_NewFrame();
  ImGui::GetIO().ConfigFlags &= ~ImGuiConfigFlags_NoMouseCursorChange;   // the options are clicked: the cursor is ImGui's
  ImGui_ImplSDL2_NewFrame();
  ImGui::NewFrame();
  const int pt = CtIdioma() == CT_IDIOMA_PT;
  CtIdiomaSemAcento(pt && !g_fontPt);
  if (pt && g_fontPt) ImGui::PushFont(g_fontPt);
  const ImGuiViewport* vp = ImGui::GetMainViewport();
  ImVec2 size(vp->WorkSize.x * 0.8f, vp->WorkSize.y * 0.85f);
  if (size.x < 420) size.x = vp->WorkSize.x; if (size.y < 320) size.y = vp->WorkSize.y;
  ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f, vp->WorkPos.y + vp->WorkSize.y * 0.5f),
                          ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(size, ImGuiCond_Always);
  bool open = true;
#ifdef __ANDROID__
  const char* title = comId(TR("Options  (Back closes)"), "opcoes");
#else
  const char* title = comId(TR("Options  (F1 / Esc closes)"), "opcoes");
#endif
  ImGui::Begin(title, &open, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
               ImGuiWindowFlags_NoCollapse);
  if (!open) ch |= CT_OVL_CLOSE;
  if (ImGui::BeginTabBar("tabs")) {
    if (ImGui::BeginTabItem(comId(TR("Video"), "aba0"), NULL, g_selTab == 0 ? ImGuiTabItemFlags_SetSelected : 0)) {
#ifndef __ANDROID__                                        // (a phone's window is always the whole screen)
      bool fs = s->fullscreen != 0;
      if (ImGui::Checkbox(TR("Fullscreen"), &fs)) { s->fullscreen = fs; ch |= CT_OVL_VIDEO; }
#endif
      const char* scales[] = { TR("Fit to window"), TR("Integer scale (sharp pixels)"), TR("Stretch") };
      if (s->scaleMode == CT_SCALE_OVERSCAN)
        ImGui::TextUnformatted("External overscan selected");
      else if (ImGui::Combo(TR("Scale"), &s->scaleMode, scales, 3)) ch |= CT_OVL_VIDEO;
      const char* aspects[] = { TR("Square pixels (8:7)"), TR("TV 4:3 (as on the console)") };
      if (ImGui::Combo(TR("Aspect ratio"), &s->aspect, aspects, 2)) ch |= CT_OVL_VIDEO;
      if (s->widescreen != CT_WIDE_OFF || s->sceneAdjust || s->fillBottomLines || s->wideSteamMargins)
        ImGui::TextUnformatted(TR("External presentation selected"));
      if (s->linearFilter || s->renderScale != 1 || s->interpolate || s->scaleMode == CT_SCALE_OVERSCAN)
        ImGui::TextUnformatted("External video effects selected");
      bool vs = s->vsync != 0;
      if (ImGui::Checkbox("VSync", &vs)) { s->vsync = vs; ch |= CT_OVL_VIDEO; }
#ifndef __ANDROID__                                        // (Android: SDL_Renderer on OpenGL ES, the only backend)
      if (!s->fullscreen && ImGui::SliderInt(TR("Window size"), &s->windowScale, 1, 8, "%dx")) ch |= CT_OVL_VIDEO;
      ImGui::Separator();
#ifdef __APPLE__
      const char* bk[] = { TR("SDL (automatic)"), "OpenGL 4.1", "Vulkan" };
#else
      const char* bk[] = { TR("SDL (automatic)"), "OpenGL 3.3", "Vulkan" };
#endif
      if (ImGui::Combo(TR("Video backend"), &s->backend, bk, 3)) ch |= CT_OVL_RESTART;
      if (s->backend == CT_BACKEND_SDL) {
        const char* current = s->renderDriver[0] ? s->renderDriver : TR("Automatic");
        if (ImGui::BeginCombo(TR("SDL driver"), current)) {
          if (ImGui::Selectable(TR("Automatic"), !s->renderDriver[0])) {
            s->renderDriver[0] = 0;
            ch |= CT_OVL_RESTART;
          }
          for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
            SDL_RendererInfo info;
            if (SDL_GetRenderDriverInfo(i, &info) != 0) continue;
            if (ImGui::Selectable(info.name, !strcmp(s->renderDriver, info.name))) {
              snprintf(s->renderDriver, sizeof s->renderDriver, "%s", info.name);
              ch |= CT_OVL_RESTART;
            }
          }
          ImGui::EndCombo();
        }
      }
      ImGui::TextDisabled(TR("In use: %s"), g_backendName);
      ImGui::TextDisabled("%s", TR("The backend and the driver take effect the next time the game starts."));
#else
      ImGui::TextDisabled(TR("In use: %s"), g_backendName);
#endif
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(comId(TR("Audio"), "aba1"), NULL, g_selTab == 1 ? ImGuiTabItemFlags_SetSelected : 0)) {
      ImGui::SliderInt("Volume", &s->volume, 0, 100, "%d%%");
      ImGui::SliderInt("External music", &s->musicExternalVolume, 0, 100, "%d%%");
      ImGui::SliderInt("External effects", &s->effectsExternalVolume, 0, 100, "%d%%");
      ImGui::SliderInt("Battle voices", &s->voiceVolume, 0, 100, "%d%%");
      ImGui::TextDisabled("Original SPC music/effects remain combined.");
      bool m = s->mute != 0;
      if (ImGui::Checkbox(TR("Mute"), &m)) s->mute = m;
      // Optional external audio is selected by the mod manager, not by the host overlay.
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(comId(TR("Controls"), "aba2"), NULL, g_selTab == 2 ? ImGuiTabItemFlags_SetSelected : 0)) {
#ifdef __ANDROID__                                        // (first: a finger cannot scroll the list below)
      bool tp = s->touchPad != 0;
      if (ImGui::Checkbox(TR("On-screen gamepad"), &tp)) s->touchPad = tp;
      if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", TR("Touch controls drawn at the screen's sides. They hide when a controller is used and come back\n"
                          "at the next touch."));
      ImGui::SliderInt(TR("Gamepad opacity"), &s->touchOpacity, 10, 100, "%d%%");
      ImGui::SliderInt(TR("Gamepad size"), &s->touchScale, 50, 150, "%d%%");
      ImGui::Separator();
#endif
      ImGui::Text(TR("Controller: %s"), g_padName[0] ? g_padName : TR("none connected"));
      bool st = s->padStick != 0;
      if (ImGui::Checkbox(TR("Left stick moves like the d-pad"), &st)) s->padStick = st;
      ImGui::TextDisabled("%s", TR("Click to change (Esc cancels); right click clears."));
      if (ImGui::BeginTable("binds", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
        ImGui::TableSetupColumn(TR("SNES button"), ImGuiTableColumnFlags_WidthFixed, 110.0f);
        ImGui::TableSetupColumn(TR("Key"));
        ImGui::TableSetupColumn(TR("Key 2"));
        ImGui::TableSetupColumn(TR("Controller"));
        ImGui::TableHeadersRow();
        for (int b = 0; b < CT_BTN_COUNT; b++) {
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0); ImGui::TextUnformatted(TR(CtSettingsButtonName(b)));
          ImGui::TableSetColumnIndex(1); bindCell(b, 0, keyName(s->keys[b][0]));
          ImGui::TableSetColumnIndex(2); bindCell(b, 1, keyName(s->keys[b][1]));
          ImGui::TableSetColumnIndex(3); bindCell(b, 2, padName(s->pad[b]));
        }
        ImGui::EndTable();
      }
      if (ImGui::Button(TR("Restore defaults"))) {
        CtSettings d; CtSettingsDefaults(&d);
        memcpy(s->keys, d.keys, sizeof s->keys); memcpy(s->pad, d.pad, sizeof s->pad); s->padStick = d.padStick;
#ifdef __ANDROID__
        s->touchPad = d.touchPad; s->touchOpacity = d.touchOpacity; s->touchScale = d.touchScale;
#endif
      }
      ImGui::EndTabItem();
    }
    if (ImGui::BeginTabItem(comId(TR("Sync"), "aba3"), NULL, g_selTab == 3 ? ImGuiTabItemFlags_SetSelected : 0)) {
      ImGui::TextUnformatted(TR("Timing profile selected by external mods"));
      ImGui::TextWrapped("%s", TR(s->sync == CT_SYNC_FREE ? "Free" : s->instantUploads ? "Instant sound uploads" : "Frame-perfect"));
      ImGui::TextDisabled("%s", TR("Change timing extensions in the launcher before starting a session."));
      ImGui::EndTabItem();
    }
    ImGui::EndTabBar();
    g_selTab = -1;
  }
  ImGui::Separator();
  if (ImGui::Button(TR("Back to the game"))) ch |= CT_OVL_CLOSE;
  ImGui::SameLine();
  if (ImGui::Button(TR("Quit the game"))) ch |= CT_OVL_QUIT;
  // The language option is only available with an external catalog.
  if (CtIdiomaDisponivel()) {
    ImGui::SameLine();
    static const char* const nomes[] = { "English", "Português (Brasil)" };
    static const char* const nomesSem[] = { "English", "Portugues (Brasil)" };   // (the built-in font has no "ê")
    const char* const* lista = (pt && g_fontPt) ? nomes : nomesSem;
    int id = pt ? 1 : 0;                                   // (CT_IDIOMA, when set, wins over the option)
    ImGui::SetNextItemWidth(ImGui::CalcTextSize(lista[1]).x + ImGui::GetFrameHeight() * 2);
    if (ImGui::Combo("##idioma", &id, lista, 2)) s->idioma = id;
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Language / Idioma");
  }
  ImGui::End();
  if (pt && g_fontPt) ImGui::PopFont();
  ImGui::Render();
  return ch;
}

// The virtual gamepad: a frame of ImGui of its own (no window, only the foreground draw list), drawn over the picture.
extern "C" void CtOverlayTouchDraw(const CtTouchDraw* d) {
  if (!g_ok || !d || d->n <= 0) return;
#ifdef CT_HAVE_VULKAN
  if (g_vk) ImGui_ImplVulkan_NewFrame(); else
#endif
  if (g_gl) ImGui_ImplOpenGL3_NewFrame(); else ImGui_ImplSDLRenderer2_NewFrame();
  // the pad's frame leaves the cursor alone: the host hides it during play (field.c, hostCursorUpdate), and the SDL
  // backend's NewFrame would show it again every frame
  ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
  ImGui_ImplSDL2_NewFrame();
  ImGui::NewFrame();
  ImDrawList* dl = ImGui::GetForegroundDrawList();
  float a = d->alpha;
  ImU32 fill = IM_COL32(40, 40, 48, (int)(170 * a)), fillOn = IM_COL32(230, 230, 240, (int)(200 * a));
  ImU32 edge = IM_COL32(255, 255, 255, (int)(220 * a)), text = IM_COL32(255, 255, 255, (int)(255 * a));
  ImU32 textOn = IM_COL32(20, 20, 24, (int)(255 * a));
  ImFont* font = ImGui::GetFont();
  // the layout is in drawable pixels; ImGui draws in the window's units (the same on Android, not on a high-DPI desktop)
  const ImGuiIO& io = ImGui::GetIO();
  float sx = d->outW > 0 ? io.DisplaySize.x / d->outW : 1.0f, sy = d->outH > 0 ? io.DisplaySize.y / d->outH : 1.0f;
  for (int i = 0; i < d->n; i++) {
    CtTouchControl sc = d->c[i];
    sc.x *= sx; sc.y *= sy; sc.w *= sx; sc.h *= sy;
    const CtTouchControl* c = &sc;
    ImVec2 ctr(c->x, c->y);
    if (c->shape == CT_TOUCH_SHAPE_DPAD) {                 // a plus: four arms, each lit while its direction is held
      float r = c->w / 2, t = r / 3;
      dl->AddCircleFilled(ctr, r, IM_COL32(40, 40, 48, (int)(70 * a)), 48);
      struct { int btn; float x0, y0, x1, y1; } arm[4] = {
        { CT_BTN_UP, -t, -r, t, -t }, { CT_BTN_DOWN, -t, t, t, r }, { CT_BTN_LEFT, -r, -t, -t, t }, { CT_BTN_RIGHT, t, -t, r, t } };
      dl->AddRectFilled(ImVec2(ctr.x - t, ctr.y - t), ImVec2(ctr.x + t, ctr.y + t), fill);
      for (int k = 0; k < 4; k++) {
        int on = (d->dpadDirs >> arm[k].btn) & 1;
        ImVec2 p0(ctr.x + arm[k].x0, ctr.y + arm[k].y0), p1(ctr.x + arm[k].x1, ctr.y + arm[k].y1);
        dl->AddRectFilled(p0, p1, on ? fillOn : fill, t * 0.25f);
        dl->AddRect(p0, p1, edge, t * 0.25f, 0, 2.0f);
      }
      continue;
    }
    float fs = (c->shape == CT_TOUCH_SHAPE_CIRCLE ? c->w * 0.45f : c->h * 0.5f);
    if (c->shape == CT_TOUCH_SHAPE_CIRCLE) {
      dl->AddCircleFilled(ctr, c->w / 2, c->pressed ? fillOn : fill, 40);
      dl->AddCircle(ctr, c->w / 2, edge, 40, 2.0f);
    } else {
      ImVec2 p0(c->x - c->w / 2, c->y - c->h / 2), p1(c->x + c->w / 2, c->y + c->h / 2);
      dl->AddRectFilled(p0, p1, c->pressed ? fillOn : fill, c->h / 2);
      dl->AddRect(p0, p1, edge, c->h / 2, 0, 2.0f);
    }
    ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0.0f, c->label);
    dl->AddText(font, fs, ImVec2(ctr.x - ts.x / 2, ctr.y - ts.y / 2), c->pressed ? textOn : text, c->label);
  }
  ImGui::Render();
  CtOverlayRender();
}

extern "C" void CtOverlayRender(void) {
  if (!g_ok) return;
#ifdef CT_HAVE_VULKAN
  if (g_vk) { VkCommandBuffer c = (VkCommandBuffer)CtVkCommandBuffer(g_vk);
             if (c) ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), c); return; }
#endif
  if (g_gl) ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  else ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), g_ren);
}
