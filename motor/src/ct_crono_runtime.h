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
  /* Capítulo 1, aprovadas pelo produtor em 2026-12-13 (três cartões de decisão): provas em
   * docs/time-egg/TE27-CAPITULO1.md e tests/rainbow/te27_provar.py (uma caixa que aparece uma vez na rota; estado
   * inteiro igual ao de um jogador que espera na última página até o mesmo quadro). */
  /* C001: quarto, a mãe chama (loc 002, história 00) */
  {{UINT64_C(0x033a033ead77f342),2413,2,8,778,187,3604480,6,0},
   "0305b6b739d3d23fd391903d08798f9a73749daee3dde7e51e03966f176de150","C001",
   "1b03416936db0f1a299ffd814361e7daf09c7745fef06880b5271b915d0e99ba"},
  /* C004: cozinha, a mãe manda voltar antes do jantar (loc 001, história 03) */
  {{UINT64_C(0x764eb8318877eb22),1994,1,15,948,187,3604480,12,3},
   "e1b3b9cc775cd9ef6a6276c45818fce615b893f039052982bc8cc8a0f0f5c316","C004",
   "c85a1c1190b94ef5f5a4a563e67ac5780d500cc6cea783d161bd6d39bfb68678"},
  /* C005: Feira, o esbarrão com a Marle (loc 1B7, história 03) */
  {{UINT64_C(0x03aae3fc10fd30bf),2781,439,3,570,187,3979776,38,3},
   "af1b377d5cfe997225ffc708df1b798140d38274aa956ba10c131a59b87e7bf0","C005",
   "5c73dcc9adee249ea48d8e88b05fc06949c9022811dacc42a1cbbedc52bbf6ae"},
  /* C008: Feira, a Marle volta do doce (loc 1B7, história 08) */
  {{UINT64_C(0x03aae3fc10fd30bf),2781,439,14,1092,187,3979776,67,8},
   "af1b377d5cfe997225ffc708df1b798140d38274aa956ba10c131a59b87e7bf0","C008",
   "824eb2bc6454c90ca0c357e43ca544277748bc81acea0ae905451f31b2b51169"},
  /* C009: Telepod, a Lucca pede um voluntário (loc 008, história 0A) */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,887,187,3979776,86,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C009",
   "7f58f188478bd42cbff0a20991eea98635f983f11e37e67c4a2ede21f312d6f2"},
  /* C010: Telepod, a Lucca pergunta da Marle (loc 008, história 0A) */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,956,187,3979776,92,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C010",
   "8c4dfd2da6b17724a3d89b9c336a2c35b0d4b4ffc73c56049729eca0669d23d3"},
  /* C012: Telepod, a Lucca antes do portal (loc 008, história 0C) */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,1010,187,3979776,115,12},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C012",
   "6d4cb1e2d8b5abbb18a51545547f77b38cb983a78613ed05c9212b0c94f7a9e1"},
  /* C016: portão do castelo de 600 d.C. (loc 078, história 0C) */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,16,1514,193,3624736,1,12},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C016",
   "281195c31a9eb1f195ba8195293467686e2f1566337a992fd55aabb8d9fa885e"},
  /* C017: quarto da rainha, a Marle se revela (loc 07A, história 0F) */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,22,1229,187,3624736,27,15},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C017",
   "b3d39f2d1220eb273b85595a5dd760cd39f4f6deec480bbe0b188a14a3697573"},
  /* C019: quarto da rainha, a Marle some (loc 07A, história 0F) */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,23,1348,187,3624736,34,15},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C019",
   "120a66cf0bfb439550cdcebc96703fa7aae3a0cdb08daf76d472c7d5689a7982"},
  /* C020: salão do castelo, a Lucca chega (loc 078, história 10) */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,17,1680,193,3624736,86,16},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C020",
   "16c11c39c85a709c60476d6bfaf271d9dfaf7c2b1a2833f4ee36447458917afa"},
  /* C022: catedral, o grampo da rainha (loc 081, história 12) */
  {{UINT64_C(0x0cfd742f5f1b42e3),2342,129,3,212,187,3780608,6,18},
   "cbc9dede4b988ae7b48169b68aa0d7b30ef0ace10788be329a2d4899f0162527","C022",
   "8b201c96cc04a0b8d79a7fb9291ebb8ac2e41f741e9c90ba601014a4d492ab00"},
  /* C026: covil do Yakra, a Leene agradece (loc 0C6, história 15) */
  {{UINT64_C(0x1b39132a723016e2),1666,198,12,918,187,3780608,39,21},
   "349f46980e4a2370a97c45dde3c51fb08f77989ad312ca9fd3675fbfdfaee269","C026",
   "48db41bfad4e31b941ee04eaacdb0026f479f05984e95083d44d55e7a96c4cae"},
  /* C028: quarto da rainha, a Marle volta (loc 07A, história 1C) */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,24,1685,187,3624736,108,28},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C028",
   "ee58797bad34a07344eb47d72b38b0aebb20e4ceec10ef856bfa884a9d7da654"},
  /* C030: castelo de 1000 d.C., a prisão (loc 015, história 27) */
  {{UINT64_C(0x0da945016e97ee8c),5408,21,16,2635,187,3625224,5,39},
   "2c45e7506b334f242c0f62103306e02b7d7ef2c70aad145953a94b88e389566d","C030",
   "d21a8a744a5e5c533a82581b0fa0cc5e7a8c5db1e20496d950d9fd9f345afcc4"},
  /* C031: julgamento, o juiz (loc 01B, história 2A) */
  {{UINT64_C(0x1c6bb812eaa46638),2835,27,16,942,187,3979776,138,42},
   "23ea8d20b0e7e62fbf6574d5964cb9dc0eca0e960958c19001ec7e5e27a7a623","C031",
   "fb40426c3bc7a1815d487e87aa4a45b0489e5ce72ff339b91a846a4608b1fac8"},
  /* C032: cela, os guardas vêm buscar (loc 047, história 2D) */
  {{UINT64_C(0x53ea3fd94fef0222),4651,71,24,2651,187,3688016,25,45},
   "d85f024a0c92b1378a91aec1665f123585a3928ae70f2e0a469bdb7e7374c898","C032",
   "ed18d471ab67b877f18520c1bbee94a53061dbc6682f3acd4af408ea9ed15f20"},
  /* C034: cela, o Zonker-38 da Lucca (loc 01E, história 2D) */
  {{UINT64_C(0xf847ea1af052baca),834,30,3,223,187,3688016,33,45},
   "4984a816833653c551c357430ab7466eec14ff7c7d0e431ccea147669ff63650","C034",
   "af7f5ad2d0b837c6c220effba1b5042f2fb3b7f9432c5ac2adad1f1da7382c50"},
  /* C035: ponte, o Tanque Dragão (loc 01C, história 2E) */
  {{UINT64_C(0xcc8a2f64fd5d7f82),2396,28,5,724,187,3688016,40,46},
   "60ad80e1e45bfc5d7b625513d7a38769294cbeba76678d5690cdcb822cebb0a8","C035",
   "8a49fe6de9954a9e5004fa14218c75acc640bec9561caf69dce0c3ae930c805b"},
  /* C036: salão, a Marle deixa o rei e chama o Crono (loc 015, história 2E) */
  {{UINT64_C(0x0da945016e97ee8c),5408,21,15,2439,193,3625224,33,46},
   "2c45e7506b334f242c0f62103306e02b7d7ef2c70aad145953a94b88e389566d","C036",
   "ec63f01c2457ea2fba781d1066e13ba7bb7eba9f437a4500a4234a5eb1c5ea74"},
  /* C037: floresta, o portal para 2300 (loc 014, história 30) */
  {{UINT64_C(0xb5b523b6289be8e5),1601,20,3,509,187,2024192,10,48},
   "37fd012f40c561300fcebd63d5ff44f1ba502cce949d516faae1e7ec0ff49ea1","C037",
   "d9b391a5184963350759c87e12bb30a4dc1bc8163d8a4bbafe4cd49f031deecd"},
  {{0},NULL,NULL,NULL}
};
/* 2026-12-19: the same events and ids with the approved English texts (catalog crono_en.txt of the Idioma module, used
 * when the game is in English). A line is shown only if its text hash is in this table or in the Portuguese one. */
static const CtCronoProof ct_crono_proofs_en[] = {
  /* C003: I didn't forget. I'm on my way. */
  {{UINT64_C(0x764eb8318877eb22),1994,1,15,946,187,3604480,11,3},
   "e1b3b9cc775cd9ef6a6276c45818fce615b893f039052982bc8cc8a0f0f5c316","C003",
   "c81a714dbf29f1cd350503b5497adbc04c69a636145c5488030722c12e04e8e7"},
  /* C011: I'll go get her. */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,992,187,3979776,110,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C011",
   "633d06f1056ffbe482b5c5ab449bb262c2e91a0124881cbcd9097524b93e4836"},
  /* C018: Then we'll find the queen. */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,17,1641,193,3624736,93,16},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C018",
   "c6cd3181ecd416c69e441dc7f0fd09a9a7ca25e59f13a87ed53fc9d1d2afefab"},
  /* C001: I'm up. I swear. */
  {{UINT64_C(0x033a033ead77f342),2413,2,8,778,187,3604480,6,0},
   "0305b6b739d3d23fd391903d08798f9a73749daee3dde7e51e03966f176de150","C001",
   "51b92505077e86b9b942f8dfe4106c7ad09a5c9c8408f793b0954f893684c516"},
  /* C004: Back before long. */
  {{UINT64_C(0x764eb8318877eb22),1994,1,15,948,187,3604480,12,3},
   "e1b3b9cc775cd9ef6a6276c45818fce615b893f039052982bc8cc8a0f0f5c316","C004",
   "ed4cd6f5976ace2aec8e490dfe7740898e8e349c95e95fbee30e5fd344a268f8"},
  /* C005: I'm in one piece. */
  {{UINT64_C(0x03aae3fc10fd30bf),2781,439,3,570,187,3979776,38,3},
   "af1b377d5cfe997225ffc708df1b798140d38274aa956ba10c131a59b87e7bf0","C005",
   "38dbcbb9391217ae5484d754fce90f1d941f3d0dd0c95a3b9ab9adcf56a93eb4"},
  /* C008: I should've had some coffee. */
  {{UINT64_C(0x03aae3fc10fd30bf),2781,439,14,1092,187,3979776,67,8},
   "af1b377d5cfe997225ffc708df1b798140d38274aa956ba10c131a59b87e7bf0","C008",
   "5c28f26ada7f5394943ebf6025c490f8bacefb7c91e9fad8460570750b564d29"},
  /* C009: Fine. I'll test it. */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,887,187,3979776,86,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C009",
   "4862dd989882efabf2e972a15f451190de0107bbb1e2da247f2d9f16a3856138"},
  /* C010: She bumped into me. */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,956,187,3979776,92,10},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C010",
   "2af6ee20b4c949fa8d780f04982a61227cfe60eaebd3be0fb0e01ea795071f01"},
  /* C012: Leave it to me. */
  {{UINT64_C(0xa02fdc395f3b5d45),3145,8,13,1010,187,3979776,115,12},
   "96b629cfdee29ae80fbfe1c1e3261de820d7f6ae2cc7dcb153ff462d3616eaea","C012",
   "2787e327622e4cf1fdb8f8cf325ca0eec942580feba87fae2fa0539682b1c2c7"},
  /* C016: I just want to find a friend. */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,16,1514,193,3624736,1,12},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C016",
   "0c1a0ecb414fa88ad249a2d9b8b3b98e3b704029e18a451be731c20e0a96cb63"},
  /* C017: Sort of. */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,22,1229,187,3624736,27,15},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C017",
   "31a87e6dd59eef898c7d51ccda47d031116a20e2e7c3293d6646ba4f29facf7a"},
  /* C019: Marle! */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,23,1348,187,3624736,34,15},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C019",
   "120a66cf0bfb439550cdcebc96703fa7aae3a0cdb08daf76d472c7d5689a7982"},
  /* C020: Found it. Then she vanished. */
  {{UINT64_C(0xfecdeb1eecb6b7b1),3768,120,17,1680,193,3624736,86,16},
   "16a522c5dea543d573bdc214f404b3d97e5610869daa4d0b049618e6a115a536","C020",
   "cfa77752f6ffb386a7541581fd9d5b042eb8a465cda7fde4a45e4c54821b5a47"},
  /* C022: So the queen came through here. */
  {{UINT64_C(0x0cfd742f5f1b42e3),2342,129,3,212,187,3780608,6,18},
   "cbc9dede4b988ae7b48169b68aa0d7b30ef0ace10788be329a2d4899f0162527","C022",
   "639b1db53a59e3a978d2463439e5c36df408a60de2e64c67e7e670716a76a801"},
  /* C026: We made it in time. */
  {{UINT64_C(0x1b39132a723016e2),1666,198,12,918,187,3780608,39,21},
   "349f46980e4a2370a97c45dde3c51fb08f77989ad312ca9fd3675fbfdfaee269","C026",
   "0bd62e7b1923a5967c45adb34d311b3b5578b9f1bafff8f135b9807909c385b6"},
  /* C028: Princess or not, you pay your share. */
  {{UINT64_C(0xe098eb96bba14ea9),2640,122,24,1685,187,3624736,108,28},
   "2c1fa46bd039caa23bc8222071291f4dd1cb8352fc44dae5aadc5d933c54c07f","C028",
   "c18cb9b1894bbb26d86c16187e9aec085a3a7cdea5287b06b9abb29c4d4c4885"},
  /* C030: I only brought her back. */
  {{UINT64_C(0x0da945016e97ee8c),5408,21,16,2635,187,3625224,5,39},
   "2c45e7506b334f242c0f62103306e02b7d7ef2c70aad145953a94b88e389566d","C030",
   "0c09481ed05975006eae8cf4eec1c1e2415ec313fda0b9b9cdc8bc98d19bd749"},
  /* C031: I didn't kidnap anyone. */
  {{UINT64_C(0x1c6bb812eaa46638),2835,27,16,942,187,3979776,138,42},
   "23ea8d20b0e7e62fbf6574d5964cb9dc0eca0e960958c19001ec7e5e27a7a623","C031",
   "f53fa227547f20fe2e6c4cf2593888b4d321b6ff4d60f6ac2b485b8a5fbd4652"},
  /* C032: Seriously? */
  {{UINT64_C(0x53ea3fd94fef0222),4651,71,24,2651,187,3688016,25,45},
   "d85f024a0c92b1378a91aec1665f123585a3928ae70f2e0a469bdb7e7374c898","C032",
   "335e842867d9618cd6eba384b21a9a8c9ffa93ac351f16fcf36672cb397bf23c"},
  /* C034: Not bad. */
  {{UINT64_C(0xf847ea1af052baca),834,30,3,223,187,3688016,33,45},
   "4984a816833653c551c357430ab7466eec14ff7c7d0e431ccea147669ff63650","C034",
   "943955585fadb900a1482ca0b48eae8f78c9b1185ee85e29e2e145fbc29477f1"},
  /* C035: A tank with a dragon head. Of course. */
  {{UINT64_C(0xcc8a2f64fd5d7f82),2396,28,5,724,187,3688016,40,46},
   "60ad80e1e45bfc5d7b625513d7a38769294cbeba76678d5690cdcb822cebb0a8","C035",
   "c5b3a81b805a08e5b7b288c03209e8e37d55ab5e445057923c9d50413502d3d9"},
  /* C036: Are you sure? */
  {{UINT64_C(0x0da945016e97ee8c),5408,21,15,2439,193,3625224,33,46},
   "2c45e7506b334f242c0f62103306e02b7d7ef2c70aad145953a94b88e389566d","C036",
   "f0762c4f3bfcd695e32e7fcd087dc2a60bc26cda108b4fc0a643445b397168c7"},
  /* C037: Agreed. */
  {{UINT64_C(0xb5b523b6289be8e5),1601,20,3,509,187,2024192,10,48},
   "37fd012f40c561300fcebd63d5ff44f1ba502cce949d516faae1e7ec0ff49ea1","C037",
   "49721faa8421febb20dcbfb1501817c14af322c3323990fead880c2c9b360363"},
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
  for(size_t i=0;i<sizeof ct_crono_proofs_en/sizeof *ct_crono_proofs_en;i++)
    if(CtCronoProofMatches(line,&ct_crono_proofs_en[i]))return 1;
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
