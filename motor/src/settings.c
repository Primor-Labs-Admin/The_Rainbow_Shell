// settings.c - see settings.h. A plain INI: `[section]` lines and `key=value` lines; keys and buttons by SDL's own
// names (SDL_GetScancodeName / SDL_GameControllerGetStringForButton), so the file stays readable and editable by hand.
#include "settings.h"
#include "SDL.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CtSettings g_set;
static int g_setInit;
static char g_path[1024];

static const char* const BTN_NAME[CT_BTN_COUNT] = {
  "Up", "Down", "Left", "Right", "A", "B", "X", "Y", "L", "R", "Select", "Start"
};
static const char* const BTN_KEY[CT_BTN_COUNT] = {     // the INI key stem
  "up", "down", "left", "right", "a", "b", "x", "y", "l", "r", "select", "start"
};
const char* CtSettingsButtonName(int btn) { return (btn >= 0 && btn < CT_BTN_COUNT) ? BTN_NAME[btn] : "?"; }

void CtSettingsDefaults(CtSettings* s) {
  memset(s, 0, sizeof *s);
  s->fullscreen = 0; s->windowScale = 2; s->scaleMode = CT_SCALE_FIT; s->aspect = CT_ASPECT_PIXEL;
  s->linearFilter = 0; s->renderScale = 1; s->vsync = 1; s->renderDriver[0] = 0; s->backend = 0;
  s->volume = 100; s->mute = 0; s->vozes = 0;
  s->musicExternalVolume = s->effectsExternalVolume = s->voiceVolume = 100;
  // the default keyboard (field.c fieldKeyPad): the arrows; A = Z, B = X, X = A, Y = S, L = D, R = C,
  // Select = Backspace, Start = Enter (and the keypad's Enter)
  static const int k0[CT_BTN_COUNT] = {
    SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT,
    SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_C,
    SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_RETURN };
  for (int b = 0; b < CT_BTN_COUNT; b++) { s->keys[b][0] = k0[b]; s->keys[b][1] = 0; }
  s->keys[CT_BTN_START][1] = SDL_SCANCODE_KP_ENTER;
  // a controller by position, as the SNES pad's face buttons sit: bottom = B, right = A, left = Y, top = X
  static const int p0[CT_BTN_COUNT] = {
    SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT,
    SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
    SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_Y, SDL_CONTROLLER_BUTTON_X,
    SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,
    SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START };
  for (int b = 0; b < CT_BTN_COUNT; b++) s->pad[b] = p0[b];
  s->padStick = 1;
#ifdef __ANDROID__
  s->touchPad = 1; s->fullscreen = 1;               // a phone: the whole screen, the fingers as the pad
#else
  s->touchPad = 0;
#endif
  s->touchOpacity = 45; s->touchScale = 100;
  s->sync = CT_SYNC_FRAME_PERFECT;
  s->instantUploads = 0;
}

CtSettings* CtSettingsGet(void) {
  if (!g_setInit) { CtSettingsDefaults(&g_set); g_setInit = 1; }
  return &g_set;
}

const char* CtSettingsPath(void) {
  if (!g_path[0]) {
    const char* e = getenv("CT_SETTINGS");
    if (e && *e) snprintf(g_path, sizeof g_path, "%s", e);
    else {
      char* base = SDL_GetBasePath();                  // the executable's folder: the file travels with the game
      snprintf(g_path, sizeof g_path, "%sct_settings.ini", base ? base : "");
      SDL_free(base);
    }
  }
  return g_path;
}

static char* trim(char* p) {
  while (*p == ' ' || *p == '\t') p++;
  char* e = p + strlen(p);
  while (e > p && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n')) *--e = 0;
  return p;
}
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static void setKey(CtSettings* s, const char* sec, const char* key, const char* val) {
  int iv = atoi(val);
  if (!strcmp(sec, "video")) {
    if (!strcmp(key, "fullscreen")) s->fullscreen = iv != 0;
    else if (!strcmp(key, "window_scale")) s->windowScale = clampi(iv, 1, 8);
    else if (!strcmp(key, "scale")) s->scaleMode = !strcmp(val, "integer") ? CT_SCALE_INTEGER : !strcmp(val, "stretch") ? CT_SCALE_STRETCH
                                                 : CT_SCALE_FIT;
    else if (!strcmp(key, "aspect")) s->aspect = !strcmp(val, "4:3") ? CT_ASPECT_4_3 : CT_ASPECT_PIXEL;
    else if (!strcmp(key, "filter") || !strcmp(key, "render_scale") || !strcmp(key, "interpolation")) {} // session effects only
    else if (!strcmp(key, "wide_room_wrap")) {}                       // (a retired option: read, ignored)
    else if (!strcmp(key, "steam_margins")) {} // legacy INI cannot select external resources
    else if (!strcmp(key, "fill_bottom_lines") || !strcmp(key, "scene_adjustments") ||
             !strcmp(key, "widescreen")) {} // external presentation; legacy keys are ignored
    else if (!strcmp(key, "vsync")) s->vsync = iv != 0;
    else if (!strcmp(key, "render_driver")) snprintf(s->renderDriver, sizeof s->renderDriver, "%s", val);
    else if (!strcmp(key, "backend")) s->backend = !strcmp(val, "opengl") ? 1 : !strcmp(val, "vulkan") ? 2 : 0;
  } else if (!strcmp(sec, "sound")) {
    if (!strcmp(key, "volume")) s->volume = clampi(iv, 0, 100);
    else if (!strcmp(key, "music_external_volume")) s->musicExternalVolume = clampi(iv,0,100);
    else if (!strcmp(key, "effects_external_volume")) s->effectsExternalVolume = clampi(iv,0,100);
    else if (!strcmp(key, "voice_volume")) s->voiceVolume = clampi(iv,0,100);
    else if (!strcmp(key, "mute")) s->mute = iv != 0;
    else if (!strcmp(key, "vozes")) s->vozes = iv != 0;
  } else if (!strcmp(sec, "controls")) {
    if (!strcmp(key, "pad_stick")) { s->padStick = iv != 0; return; }
    for (int b = 0; b < CT_BTN_COUNT; b++) {
      char k1[32], k2[32], kp[32];
      snprintf(k1, sizeof k1, "key_%s", BTN_KEY[b]); snprintf(k2, sizeof k2, "key2_%s", BTN_KEY[b]);
      snprintf(kp, sizeof kp, "pad_%s", BTN_KEY[b]);
      if (!strcmp(key, k1)) s->keys[b][0] = *val ? (int)SDL_GetScancodeFromName(val) : 0;
      else if (!strcmp(key, k2)) s->keys[b][1] = *val ? (int)SDL_GetScancodeFromName(val) : 0;
      else if (!strcmp(key, kp)) s->pad[b] = *val ? (int)SDL_GameControllerGetButtonFromString(val) : -1;
    }
  } else if (!strcmp(sec, "touch")) {
    if (!strcmp(key, "virtual_pad")) s->touchPad = iv != 0;
    else if (!strcmp(key, "opacity")) s->touchOpacity = clampi(iv, 10, 100);
    else if (!strcmp(key, "size")) s->touchScale = clampi(iv, 50, 150);
  } else if (!strcmp(sec, "interface")) {
    if (!strcmp(key, "idioma")) s->idioma = !strncmp(val, "pt", 2) ? 1 : 0;
  } else if (!strcmp(sec, "timing")) {
    // Timing changes are session-only; legacy INI values have no effect.
  }
}

int CtSettingsApplyVideoEffects(CtSettings* s, const char* token) {
  if (!s) return 0;
  if (s->scaleMode == CT_SCALE_OVERSCAN) s->scaleMode = s->baseScaleMode;
  s->linearFilter = 0; s->renderScale = 1; s->interpolate = 0; s->scanlines = 0;
  if (!token || !*token) return 1;
  size_t len = strlen(token);
  if ((len != 7 && len != 9) || (len == 9 && (token[7] != ',' || (token[8] < '1' || token[8] > '3'))) || token[1] != ',' || token[3] != ',' || token[5] != ',' ||
      token[0] < '0' || token[0] > '1' || token[2] < '1' || token[2] > '4' ||
      token[4] < '0' || token[4] > '1' || token[6] < '0' || token[6] > '1') return 0;
  if (!strcmp(token, "0,1,0,0")) return 0;
  s->linearFilter = token[0] - '0'; s->renderScale = token[2] - '0';
  s->interpolate = token[4] - '0'; s->scanlines = len == 9 ? token[8]-'0' : 0;
  if (token[6] == '1') { s->baseScaleMode = s->scaleMode; s->scaleMode = CT_SCALE_OVERSCAN; }
  return 1;
}

static void loadVideoEffects(CtSettings* s) {
  const char* selected = getenv("CT_EFFECT_MOD");
  const char* profile = getenv("CT_EFFECT_PROFILE");
  if ((selected && *selected) != (profile && *profile) ||
      !CtSettingsApplyVideoEffects(s, profile)) {
    CtSettingsApplyVideoEffects(s, NULL);
    fprintf(stderr, "[video effects] invalid selection; neutral settings\n");
  } else if (selected && *selected) {
    fprintf(stderr, "[video effects] profile accepted: %s (rendering not confirmed)\n", profile);
  }
}

int CtSettingsApplyTiming(CtSettings* s, const char* token) {
  if (!s) return 0;
  s->sync = CT_SYNC_FRAME_PERFECT;
  s->instantUploads = 0;
  if (!token || !*token) return 1;
  if (!strcmp(token,"instant")) { s->instantUploads = 1; return 1; }
  if (!strcmp(token,"free")) { s->sync = CT_SYNC_FREE; return 1; }
  return 0;
}

static void loadTiming(CtSettings* s) {
  const char* selected = getenv("CT_TIMING_MOD");
  const char* profile = getenv("CT_TIMING_PROFILE");
  if ((selected && *selected) != (profile && *profile) || !CtSettingsApplyTiming(s,profile)) {
    CtSettingsApplyTiming(s,NULL);
    fprintf(stderr,"[timing] invalid selection; original timing\n");
  } else if (selected && *selected) {
    fprintf(stderr,"[timing] profile accepted: %s (gameplay not confirmed)\n",profile);
  }
}

int CtSettingsApplyAudioGains(CtSettings* s,const char* token) {
  if (!s || !token) return 0;
  if (!*token) return 1;
  unsigned v[3]={0};
  const char* p=token;
  for(int i=0;i<3;i++) {
    const char* start=p;
    while(*p>='0' && *p<='9') {
      if(p-start>=3) return 0;
      v[i]=v[i]*10+(unsigned)(*p++-'0');
    }
    if(p==start || v[i]>100 || (i<2 ? *p!=',' : *p!=0)) return 0;
    if(i<2) p++;
  }
  s->musicExternalVolume=(int)v[0];s->effectsExternalVolume=(int)v[1];s->voiceVolume=(int)v[2];
  return 1;
}
int CtSettingsLoad(int interactive) {
  CtSettings* s = CtSettingsGet();
  CtSettingsApplyVideoEffects(s, NULL);
  loadTiming(s);
  const char* e = getenv("CT_SETTINGS");
  if (!interactive && !(e && *e)) { loadVideoEffects(s); return 0; }            // headless: the defaults, whatever a player saved
  FILE* f = fopen(CtSettingsPath(), "r");
  if (!f) { loadVideoEffects(s); return 0; }
  char line[512], sec[32] = "";
  while (fgets(line, sizeof line, f)) {
    char* p = trim(line);
    if (!*p || *p == ';' || *p == '#') continue;
    if (*p == '[') { char* q = strchr(p, ']'); if (q) { *q = 0; snprintf(sec, sizeof sec, "%s", p + 1); } continue; }
    char* eq = strchr(p, '=');
    if (!eq) continue;
    *eq = 0;
    setKey(s, sec, trim(p), trim(eq + 1));
  }
  fclose(f);
  loadVideoEffects(s);
  return 1;
}

// Generic bounded scene rules; no default location-specific adjustments.
int CtSettingsApplySceneRules(CtSettings* s, const char* token) {
  if (!s) return 0;
  s->sceneRuleCount = 0;
  if (!token || !*token) return 1;
  if (!s->widescreen || strlen(token) > 4096) return 0;
  CtSceneRule staged[128];
  int count = 0;
  const char* p = token;
  while (*p) {
    int loc, kind, value, n = 0;
    if (count == 128 || sscanf(p, "%4d,%1d,%5d%n", &loc, &kind, &value, &n) != 3 ||
        n <= 0 || (p[n] && p[n] != ';') || loc < 0 || loc > 1023 || kind < 0 || kind > 3 ||
        (kind == 0 && value != 0) || ((kind == 1 || kind == 2) && (value < 0 || value > 4096)) ||
        (kind == 3 && (value < -128 || value > 128 || !value))) return 0;
    char canonical[32];
    int len = snprintf(canonical, sizeof canonical, "%d,%d,%d", loc, kind, value);
    if (len != n || memcmp(p, canonical, (size_t)n)) return 0;
    for (int i=0; i<count; ++i)
      if (staged[i].loc == loc && staged[i].kind == kind) return 0;
    staged[count++] = (CtSceneRule){loc, kind, value};
    p += n;
    if (*p == ';' && !*++p) return 0;
  }
  memcpy(s->sceneRules, staged, (size_t)count * sizeof staged[0]);
  s->sceneRuleCount = count;
  return 1;
}

int CtSettingsSceneRule(const CtSettings* s, int loc, int kind, int* value) {
  if (!s || !s->widescreen || !value) return 0;
  for (int i=0;i<s->sceneRuleCount;++i)
    if (s->sceneRules[i].loc==loc && s->sceneRules[i].kind==kind) {
      *value=s->sceneRules[i].value;
      return 1;
    }
  return 0;
}

int CtSettingsApplySideObjects(CtSettings* s,const char* selected,const char* token) {
  if (!s) return 0;
  s->sideObjects=0;
  if ((!selected || !*selected) && (!token || !*token)) return 1;
  if (!s->widescreen || !selected || !*selected || !token || strcmp(token,"visual")) return 0;
  s->sideObjects=1; return 1;
}

int CtSettingsApplyPresentation(CtSettings* s, const char* profile, int margins) {
  if (!s) return 0;
  s->sceneRuleCount = 0;
  s->sideObjects = 0;
  s->widescreen = CT_WIDE_OFF;
  s->sceneAdjust = 0;
  s->fillBottomLines = 0;
  s->wideSteamMargins = 0;
  if (!profile || !*profile) {
    if (margins) { s->widescreen = CT_WIDE_16_9; s->wideSteamMargins = 1; }
    return 1;
  }
  const char* comma = strchr(profile, ',');
  if (!comma || strlen(comma) != 4 || comma[2] != ',' ||
      (comma[1] != '0' && comma[1] != '1') ||
      (comma[3] != '0' && comma[3] != '1')) return 0;
  int wide = CT_WIDE_OFF;
  size_t n = (size_t)(comma - profile);
  if (n == 4 && !memcmp(profile, "16:9", n)) wide = CT_WIDE_16_9;
  else if (n == 5 && !memcmp(profile, "16:10", n)) wide = CT_WIDE_16_10;
  else if (n == 4 && !memcmp(profile, "21:9", n)) wide = CT_WIDE_21_9;
  else if (!(n == 3 && !memcmp(profile, "off", n))) return 0;
  if (wide == CT_WIDE_OFF && (comma[1] == '1' || margins || comma[3] == '0')) return 0;
  s->widescreen = wide;
  s->sceneAdjust = comma[1] == '1';
  s->fillBottomLines = comma[3] == '1';
  s->wideSteamMargins = margins != 0;
  return 1;
}

int CtSettingsSave(void) {
  const CtSettings* s = CtSettingsGet();
  FILE* f = fopen(CtSettingsPath(), "w");
  if (!f) return 0;
  fprintf(f, "; TheRainbowShell -- options. Edited by the F1 overlay; safe to edit by hand.\n\n");
  int scale = s->scaleMode == CT_SCALE_OVERSCAN ? s->baseScaleMode : s->scaleMode;
  fprintf(f, "[video]\nbackend=%s\nfullscreen=%d\nwindow_scale=%d\nscale=%s\naspect=%s\nvsync=%d\nrender_driver=%s\n\n",
          s->backend == 1 ? "opengl" : s->backend == 2 ? "vulkan" : "sdl", s->fullscreen, s->windowScale,
          scale == CT_SCALE_INTEGER ? "integer" : scale == CT_SCALE_STRETCH ? "stretch" : "fit",
          s->aspect == CT_ASPECT_4_3 ? "4:3" : "pixel", s->vsync,
          s->renderDriver);
  fprintf(f, "[sound]\nvolume=%d\nmute=%d\nvozes=%d\nmusic_external_volume=%d\neffects_external_volume=%d\nvoice_volume=%d\n\n", s->volume, s->mute, s->vozes, s->musicExternalVolume, s->effectsExternalVolume, s->voiceVolume);
  fprintf(f, "[controls]\npad_stick=%d\n", s->padStick);
  for (int b = 0; b < CT_BTN_COUNT; b++) {
    fprintf(f, "key_%s=%s\n", BTN_KEY[b], s->keys[b][0] ? SDL_GetScancodeName((SDL_Scancode)s->keys[b][0]) : "");
    fprintf(f, "key2_%s=%s\n", BTN_KEY[b], s->keys[b][1] ? SDL_GetScancodeName((SDL_Scancode)s->keys[b][1]) : "");
    const char* pn = s->pad[b] >= 0 ? SDL_GameControllerGetStringForButton((SDL_GameControllerButton)s->pad[b]) : NULL;
    fprintf(f, "pad_%s=%s\n", BTN_KEY[b], pn ? pn : "");
  }
  fprintf(f, "\n[touch]\nvirtual_pad=%d\nopacity=%d\nsize=%d\n", s->touchPad, s->touchOpacity, s->touchScale);
  if (s->idioma) fprintf(f, "\n[interface]\nidioma=pt\n");   // (only when chosen: an English file stays as it was)
  fclose(f);
  return 1;
}
