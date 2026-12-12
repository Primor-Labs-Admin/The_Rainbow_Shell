#ifndef CT_CRONO_RUNTIME_H
#define CT_CRONO_RUNTIME_H
#include "ct_path_abs.h"
#include "ct_crono_page.h"
#include "ct_te_sha256.h"
#include <stdio.h>
#include <stdlib.h>
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
/* Review metadata belongs in the engine; text remains in the Idioma module.
 * An entry binds one proven event (key + live script SHA-256) to one reviewed
 * text (SHA-256 of its UTF-8 bytes) and its id. A catalog line is used only if
 * all of them match. Entries are added only after real traces, the unique-event
 * proof, the timing/save equivalence proof and the producer's approval of the
 * text (docs/time-egg/TE27-FALAS.md). Sentinel is never an approved entry. */
typedef struct { CtTe27Key key; const char *sha256, *id, *text_sha256; } CtCronoProof;
/* Approved 2026-12-11 by the producer (decision card); proofs in docs/time-egg/ORDEM2-HOMOLOGACAO.md and
 * tests/rainbow/te27_homologacao.py (one event each, full-state equivalence with a player who waits, 12 negative
 * controls, reload from a save). */
static const CtCronoProof ct_crono_proofs[] = {
  /* C003: casa do Crono, a mãe lembra da invenção (loc 001, história 03) */
  {{UINT64_C(0x764eb8318877eb22),1994,1,15,946,187,3604480,11,3},
   "e1b3b9cc775cd9ef6a6276c45818fce615b893f039052982bc8cc8a0f0f5c316","C003",
   "6f8249ae445ac12b535431a3bdc5daf61010ae425a2c32e67c36ac158c16fb9a"},
  /* C011: portal da Feira, depois que a Marle some (loc 008, história 0A) */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,992,187,3979776,110,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C011",
   "72633155bf2b5146f9029f93c59e90e417487847851b51173f776181b1172c04"},
  /* C018: salão do castelo de 600 d.C., a Lucca explica a mudança (loc 078, história 10) */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,17,1641,193,3624736,93,16},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C018",
   "3b99eec0b93c59ebfc133383dcf03fca7120f6e7949478383826c4cb92dd5c7e"},
  {{0},NULL,NULL,NULL}
};
static inline int CtCronoProofMatches(const CtCronoLine *line,const CtCronoProof *p){
  if(!line||!p||!p->id||!p->sha256||!p->text_sha256)return 0;
  char text_sha[65];
  CtTeSha256Hex((const uint8_t*)line->text,strlen(line->text),text_sha);
  return CtTe27ContextMatches(&line->key,&p->key,1,1,0)&&
         !strcmp(line->id,p->id)&&!strcmp(line->sha256,p->sha256)&&!strcmp(text_sha,p->text_sha256);
}
static inline int CtCronoLineReviewed(const CtCronoLine *line){
  if(!line)return 0;
  for(size_t i=0;i<sizeof ct_crono_proofs/sizeof *ct_crono_proofs;i++)
    if(CtCronoProofMatches(line,&ct_crono_proofs[i]))return 1;
  return 0;
}
static inline const char *CtCronoReviewedFind(const CtCronoCatalog *cat,const CtTe27Key *key,const char *live_sha256){
  if(!cat||!live_sha256||cat->count>CT_CRONO_MAX)return NULL;
  for(size_t i=0;i<cat->count;i++)
    if(CtTe27ContextMatches(key,&cat->lines[i].key,1,1,0)&&!strcmp(live_sha256,cat->lines[i].sha256)&&CtCronoLineReviewed(&cat->lines[i]))
      return cat->lines[i].text;
  return NULL;
}
static inline int CtCronoEnvOn(const char *option,int ui){
  return ui==1&&option&&!strcmp(option,"1");
}
/* Read-only, bounded, regular file only. Final symlinks and FIFOs refused.
 * The launcher validates the installed module path, never a raw ROM. */
static inline int CtCronoLoadCatalog(CtCronoCatalog *cat,const char *path){
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  if(!cat||!path||!CT_PATH_IS_ABS(path))return 0;
  int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0)return 0;
  struct stat st;
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<1||st.st_size>CT_CRONO_CATALOG_BYTES){close(fd);return 0;}
  size_t n=(size_t)st.st_size;
  char *bytes=(char*)malloc(n);
  if(!bytes){close(fd);return 0;}
  FILE *f=fdopen(fd,"rb");
  if(!f){free(bytes);close(fd);return 0;}
  int ok=fread(bytes,1,n,f)==n&&fgetc(f)==EOF&&!ferror(f);
  if(fclose(f))ok=0;
  if(ok)ok=CtCronoCatalogRead(cat,bytes,n);
  free(bytes);return ok;
#else
  (void)cat;(void)path;return 0;
#endif
}
#endif
