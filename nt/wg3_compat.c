/* Worldgroup 3.x NT compatibility wrappers for Tele-Mage (NFOTM.DLL). */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "gcomm.h"
#include "majorbbs.h"
#include "mage.h"
#include "wg3_compat.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Compile-time verification of packed on-disk Btrieve record sizes. */
typedef char check_record_size[sizeof(struct record) == RECORD_SIZE ? 1 : -1];
typedef char check_old_record_size[sizeof(struct old_record) == OLD_RECORD_SIZE ? 1 : -1];

static char gcr_scratch[4096];

#define BTVBUF(p) ((p) != NULL ? (p) : (void *)gcr_scratch)

/* Btrieve -> DFA wrappers for DOS modules compiled without LAYER.H */
DFAFILE *opnbtv(char *fn, int sz) { return dfaOpen(fn, sz, NULL); }
DFAFILE *omdbtv(char *fn, int sz, int mode) { (void)mode; return dfaOpen(fn, sz, NULL); }
void setbtv(DFAFILE *fp) { dfaSetBlk(fp); }
void rstbtv(void) { dfaRstBlk(); }
long absbtv(void) { return dfaAbs(); }
int aabbtv(void *buf, long pos, int key) { return dfaAcqAbs(BTVBUF(buf), pos, key); }
void updbtv(void *buf) { dfaUpdate(buf); }
void insbtv(void *buf) { dfaInsert(buf); }
void delbtv(void) { dfaDelete(); }
void clsbtv(DFAFILE *fp) { dfaClose(fp); }
int qrybtv(void *key, int knum, int opt) {
    return dfaQuery(key, (SHORT)knum, (USHORT)opt);
}
int obtbtv(void *recptr, void *key, int keynum, int obtopt) {
    return dfaAcqLock(BTVBUF(recptr), key, (SHORT)keynum, (USHORT)obtopt, 0);
}
int qnpbtv(int getopt) {
    return dfaQueryNP((USHORT)getopt);
}
int qeqbtv(void *key, int knum) { return dfaQueryEQ(key, knum); }
int qnxbtv(void) { return dfaQueryNX(); }
int qprbtv(void) { return dfaQueryPR(); }
int qlobtv(int knum) { return dfaQueryLO(knum); }
int qhibtv(int knum) { return dfaQueryHI(knum); }
void gcrbtv(void *buf, int knum) { dfaAbsRec(BTVBUF(buf), knum); }
int acqbtv(void *buf, void *key, int knum) { return dfaAcqEQ(BTVBUF(buf), key, knum); }
void geqbtv(void *buf, void *key, int knum) { dfaGetEQ(BTVBUF(buf), key, knum); }
void gnxbtv(void *buf) { dfaGetNX(BTVBUF(buf)); }
void gprbtv(void *buf) { dfaGetPR(BTVBUF(buf)); }
void globtv(void *buf, int knum) { dfaGetLO(BTVBUF(buf), knum); }
void ghibtv(void *buf, int knum) { dfaGetHI(BTVBUF(buf), knum); }
void ggebtv(void *buf, void *key, int knum) { dfaGetGE(BTVBUF(buf), key, knum); }
void ggtbtv(void *buf, void *key, int knum) { dfaGetGT(BTVBUF(buf), key, knum); }
void glebtv(void *buf, void *key, int knum) { dfaGetLE(BTVBUF(buf), key, knum); }
void gltbtv(void *buf, void *key, int knum) { dfaGetLT(BTVBUF(buf), key, knum); }
int qgebtv(void *key, int knum) { return dfaQueryGE(key, knum); }
int qgtbtv(void *key, int knum) { return dfaQueryGT(key, knum); }
int qlebtv(void *key, int knum) { return dfaQueryLE(key, knum); }
int qltbtv(void *key, int knum) { return dfaQueryLT(key, knum); }
int anxbtv(void *buf) { return dfaAcqNX(BTVBUF(buf)); }
int aprbtv(void *buf) { return dfaAcqPR(BTVBUF(buf)); }
int alobtv(void *buf, int knum) { return dfaAcqLO(BTVBUF(buf), knum); }
int ahibtv(void *buf, int knum) { return dfaAcqHI(BTVBUF(buf), knum); }
int agebtv(void *buf, void *key, int knum) { return dfaAcqGE(BTVBUF(buf), key, knum); }
int agtbtv(void *buf, void *key, int knum) { return dfaAcqGT(BTVBUF(buf), key, knum); }
int alebtv(void *buf, void *key, int knum) { return dfaAcqLE(BTVBUF(buf), key, knum); }
int altbtv(void *buf, void *key, int knum) { return dfaAcqLT(BTVBUF(buf), key, knum); }
void upvbtv(void *buf, int len) { dfaUpdateV(buf, len); }
void invbtv(void *buf, int len) { dfaInsertV(buf, len); }
void gabbtv(void *buf, long pos, int key) { dfaGetAbs(BTVBUF(buf), pos, key); }
int slobtv(void *buf) { return dfaStepLO(BTVBUF(buf)); }
int shibtv(void *buf) { return dfaStepHI(BTVBUF(buf)); }
int snxbtv(void *buf) { return dfaStepNX(BTVBUF(buf)); }
int sprbtv(void *buf) { return dfaStepPR(BTVBUF(buf)); }
void dinsbtv(void *buf) { dfaInsert(buf); }
void dupdbtv(void *buf) { dfaUpdate(buf); }
void ddelbtv(void) { dfaDelete(); }

/*
 * Worldgroup 3.x NT Teleconference (GALTELE.DLL) hook bridge.
 *
 * DOS Tele-Mage used GALETL's addhook()/tlcpmt()/tlcoff() API. On Worldgroup
 * 3.x NT, GALTELE.DLL replaces GALETL and exposes its C API dynamically. We
 * resolve GALTELE.DLL at runtime via GetModuleHandleA/GetProcAddress and hook
 * module[tlcstt]->sttrou (chaining unhandled input back to GALTELE).
 */
typedef int (*tlc_get_state_fn)(void);
typedef const char *(*tlc_chan_first_fn)(void);
typedef const char *(*tlc_chan_next_fn)(void);
typedef int (*tlc_user_in_chan_fn)(const char *userid, const char *channel);
typedef const char *(*tlc_chat_user_fn)(const char *userid);
typedef char *(*tlc_priv_from_fn)(const char *userid);

int tlcstt = -1;

static tlc_get_state_fn p_get_tele_state = NULL;
static tlc_chan_first_fn p_tlc_first = NULL;
static tlc_chan_next_fn p_tlc_next = NULL;
static tlc_user_in_chan_fn p_tlc_in_chan = NULL;
static tlc_chat_user_fn p_tlc_chat_user = NULL;
static tlc_priv_from_fn p_tlc_priv_from = NULL;
static int tlc_resolved = 0;

static THOOK saved_hook = NULL;
static GBOOL (*orig_tlc_sttrou)(VOID) = NULL;
static int hooked_state = -1;

static void resolve_galtele(void)
{
    HMODULE hmod;

    if (tlc_resolved) {
        return;
    }
    hmod = GetModuleHandleA("GALTELE.DLL");
    if (hmod != NULL) {
        p_get_tele_state = (tlc_get_state_fn)GetProcAddress(hmod, "_GetTeleState");
        p_tlc_first = (tlc_chan_first_fn)GetProcAddress(hmod, "_tlcChannelGetFirst");
        p_tlc_next = (tlc_chan_next_fn)GetProcAddress(hmod, "_tlcChannelGetNext");
        p_tlc_in_chan = (tlc_user_in_chan_fn)GetProcAddress(hmod, "_tlcUserInChannel");
        p_tlc_chat_user = (tlc_chat_user_fn)GetProcAddress(hmod, "_tlcUserGetChatUser");
        p_tlc_priv_from = (tlc_priv_from_fn)GetProcAddress(hmod, "_tlcPrivateFromUser");
    }
    tlc_resolved = 1;
}

static int find_tlc_state(void)
{
    static const char *mdfs[] = { "GALTELE.MDF", "GALETL.MDF", "GALTLC.MDF", NULL };
    int i;
    int st;

    resolve_galtele();
    if (p_get_tele_state != NULL) {
        st = p_get_tele_state();
        if (st >= 0 && st < nmods) {
            return st;
        }
    }
    for (i = 0; mdfs[i] != NULL; i++) {
        char *name = gmdnam((char *)mdfs[i]);
        if (name != NULL && name[0] != '\0') {
            st = findmod(name);
            if (st >= 0 && st < nmods) {
                return st;
            }
        }
    }
    st = findmod("Teleconference");
    if (st >= 0 && st < nmods) {
        return st;
    }
    return -1;
}

static GBOOL nt_tlc_sttrou(VOID)
{
    if (saved_hook != NULL && usrptr != NULL && usrptr->state == tlcstt
        && usrptr->substt != CHTING) {
        const char *chat = NULL;
        if (p_tlc_chat_user != NULL && usaptr != NULL) {
            chat = p_tlc_chat_user(usaptr->userid);
        }
        if (chat == NULL || chat[0] == '\0') {
            if (saved_hook(TH_INPUT)) {
                return TRUE;
            }
        }
    }
    if (orig_tlc_sttrou != NULL) {
        return orig_tlc_sttrou();
    }
    return FALSE;
}

int addhook(char *keywd, THOOK hookfn)
{
    (void)keywd;
    saved_hook = hookfn;
    tlcstt = find_tlc_state();
    if (tlcstt >= 0 && tlcstt < nmods && module[tlcstt] != NULL) {
        if (hooked_state != tlcstt) {
            orig_tlc_sttrou = module[tlcstt]->sttrou;
            module[tlcstt]->sttrou = nt_tlc_sttrou;
            hooked_state = tlcstt;
        }
        return 0;
    }
    return -1;
}

int delhook(int hook)
{
    (void)hook;
    if (hooked_state >= 0 && hooked_state < nmods && module[hooked_state] != NULL) {
        module[hooked_state]->sttrou = orig_tlc_sttrou;
    }
    hooked_state = -1;
    orig_tlc_sttrou = NULL;
    saved_hook = NULL;
    return 0;
}

void tlcpmt(void)
{
    pmlt("\r");
}

int nt_tlc_in_channel(int who, const char *mage_channel, int private_channels)
{
    const char *uid;

    if (who < 0 || who >= nterms) {
        return 0;
    }
    if (usroff(who)->usrcls != ACTUSR) {
        return 1;
    }
    resolve_galtele();
    if (p_tlc_in_chan == NULL) {
        return 1;
    }
    uid = uacoff(who)->userid;
    if (mage_channel != NULL && mage_channel[0] != '\0' && p_tlc_in_chan(uid, mage_channel)) {
        return 1;
    }
    if (private_channels) {
        if (p_tlc_priv_from != NULL) {
            char *pchan = p_tlc_priv_from(uid);
            if (pchan != NULL && pchan[0] != '\0' && p_tlc_in_chan(uid, pchan)) {
                return 1;
            }
        }
        if (p_tlc_first != NULL && p_tlc_next != NULL) {
            const char *ch;
            for (ch = p_tlc_first(); ch != NULL; ch = p_tlc_next()) {
                if (p_tlc_in_chan(uid, ch) && ch[0] == '/') {
                    return 1;
                }
            }
        }
    }
    return 0;
}

#ifdef __cplusplus
}
#endif
