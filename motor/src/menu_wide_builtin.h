#ifndef CT_MENU_WIDE_BUILTIN_H
#define CT_MENU_WIDE_BUILTIN_H
/* The Y menu's own layout built into the engine (text, font, six icons), so the list-style menu exists with no mod. */
typedef struct { int w, h; unsigned char pal[768]; unsigned char idx[32 * 32]; } CtMenuBuiltinIcon;
extern const char kMenuBuiltinTxt[];
extern const unsigned char kMenuBuiltinFont[256 * 8];
extern const CtMenuBuiltinIcon kMenuBuiltinIcons[6];
#endif
