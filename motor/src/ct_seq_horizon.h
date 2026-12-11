/* Bounded parameters for a two-layer mirrored horizon and palette compositor. */
#ifndef CT_SEQ_HORIZON_H
#define CT_SEQ_HORIZON_H
typedef struct {
  int loc,wingPlane,glowPlane,skySC,planetSC,lo,hi,moonEnd,tileShift,src,dst,delta;
} CtSeqHorizon;
static inline int CtSeqHorizonValid(const CtSeqHorizon* r) {
  return r && r->loc>=0 && r->loc<=511 && r->wingPlane>=0 && r->wingPlane<=4 &&
    r->glowPlane>=0 && r->glowPlane<=4 && r->skySC>=0 && r->skySC<=252 && !(r->skySC&3) &&
    r->planetSC>=0 && r->planetSC<=255 && r->lo>=0 && r->lo<r->hi && r->hi<=128 &&
    r->moonEnd>=0 && r->moonEnd<=256 && r->tileShift>=0 && r->tileShift<=31 &&
    r->src>=1 && r->src<=255 && r->dst>=1 && r->dst<=255 && r->delta>=0 && r->delta<=7;
}
#endif
