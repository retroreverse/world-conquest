/* Worldgroup 3.x NT compatibility wrappers for MajorBBS 6.2 / WG2 DOS games. */
#include "gcomm.h"
#include "majorbbs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Btrieve -> DFA wrappers for DOS modules compiled without LAYER.H */
DFAFILE *opnbtv(char *fn, int sz) { return dfaOpen(fn, sz, NULL); }
void setbtv(DFAFILE *fp) { dfaSetBlk(fp); }
void rstbtv(void) { dfaRstBlk(); }
long absbtv(void) { return dfaAbs(); }
int aabbtv(void *buf, long pos, int key) { return dfaAcqAbs(buf, pos, key); }
void updbtv(void *buf) { dfaUpdate(buf); }
void insbtv(void *buf) { dfaInsert(buf); }
void delbtv(void) { dfaDelete(); }
void clsbtv(DFAFILE *fp) { dfaClose(fp); }
int qeqbtv(void *key, int knum) { return dfaQueryEQ(key, knum); }
int qnxbtv(void) { return dfaQueryNX(); }
int qprbtv(void) { return dfaQueryPR(); }
int qlobtv(int knum) { return dfaQueryLO(knum); }
int qhibtv(int knum) { return dfaQueryHI(knum); }
void gcrbtv(void *buf, int knum) { dfaAbsRec(buf, knum); }
int acqbtv(void *buf, void *key, int knum) { return dfaAcqEQ(buf, key, knum); }
void geqbtv(void *buf, void *key, int knum) { dfaGetEQ(buf, key, knum); }
void gnxbtv(void *buf) { dfaGetNX(buf); }
void gprbtv(void *buf) { dfaGetPR(buf); }
void globtv(void *buf, int knum) { dfaGetLO(buf, knum); }
void ghibtv(void *buf, int knum) { dfaGetHI(buf, knum); }
void ggebtv(void *buf, void *key, int knum) { dfaGetGE(buf, key, knum); }
void ggtbtv(void *buf, void *key, int knum) { dfaGetGT(buf, key, knum); }
void glebtv(void *buf, void *key, int knum) { dfaGetLE(buf, key, knum); }
void gltbtv(void *buf, void *key, int knum) { dfaGetLT(buf, key, knum); }
int qgebtv(void *key, int knum) { return dfaQueryGE(key, knum); }
int qgtbtv(void *key, int knum) { return dfaQueryGT(key, knum); }
int qlebtv(void *key, int knum) { return dfaQueryLE(key, knum); }
int qltbtv(void *key, int knum) { return dfaQueryLT(key, knum); }
int anxbv(void *buf) { return dfaAcqNX(buf); }
int anxb(void *buf) { return dfaAcqNX(buf); }
int anxbtv(void *buf) { return dfaAcqNX(buf); }
int aprbtv(void *buf) { return dfaAcqPR(buf); }
int alobtv(void *buf, int knum) { return dfaAcqLO(buf, knum); }
int ahibtv(void *buf, int knum) { return dfaAcqHI(buf, knum); }
int agebtv(void *buf, void *key, int knum) { return dfaAcqGE(buf, key, knum); }
int agtbtv(void *buf, void *key, int knum) { return dfaAcqGT(buf, key, knum); }
int alebtv(void *buf, void *key, int knum) { return dfaAcqLE(buf, key, knum); }
int altbtv(void *buf, void *key, int knum) { return dfaAcqLT(buf, key, knum); }
void upvbtv(void *buf, int len) { dfaUpdateV(buf, len); }
void invbtv(void *buf, int len) { dfaInsertV(buf, len); }
void gabbtv(void *buf, long pos, int key) { dfaGetAbs(buf, pos, key); }
int slobtv(void *buf) { return dfaStepLO(buf); }
int shibtv(void *buf) { return dfaStepHI(buf); }
int snxbtv(void *buf) { return dfaStepNX(buf); }
int sprbtv(void *buf) { return dfaStepPR(buf); }
void dinsbtv(void *buf) { dfaInsert(buf); }
void dupdbtv(void *buf) { dfaUpdate(buf); }
void ddelbtv(void) { dfaDelete(); }

/* 18.2 Hz real-time interrupt handler compatibility for WG3 NT (uses 1-sec rtkick) */
static void (*_nt_rti_cb)(void) = NULL;
static void _nt_rti_thunk(void) {
    if (_nt_rti_cb) _nt_rti_cb();
    rtkick(1, _nt_rti_thunk);
}
void rtihdlr(void (*rouptr)(void)) {
    _nt_rti_cb = rouptr;
    if (rouptr) rtkick(1, _nt_rti_thunk);
}

#ifdef __cplusplus
}
#endif
