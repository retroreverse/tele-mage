/* Worldgroup 3.x NT compatibility declarations for Tele-Mage (NFOTM.DLL). */
#ifndef __WG3_COMPAT_H
#define __WG3_COMPAT_H

#include <dir.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (*THOOK)(int code);

#define TH_INPUT   0
#define TH_JOIN    1
#define TH_ENTER   2
#define TH_EXIT    3
#define TH_CYCLE   4
#define TH_INFO    5
#define TH_SHTDWN  6

#define CHTING     2

extern int tlcstt;

int addhook(char *keywd, THOOK hookfn);
int delhook(int hook);
void tlcpmt(void);
int nt_tlc_in_channel(int who, const char *mage_channel, int private_channels);

/* Btrieve -> DFA wrappers */
DFAFILE *opnbtv(char *fn, int sz);
DFAFILE *omdbtv(char *fn, int sz, int mode);
void setbtv(DFAFILE *fp);
void rstbtv(void);
long absbtv(void);
int aabbtv(void *buf, long pos, int key);
void updbtv(void *buf);
void insbtv(void *buf);
void delbtv(void);
void clsbtv(DFAFILE *fp);
int qrybtv(void *key, int knum, int opt);
int obtbtv(void *recptr, void *key, int keynum, int obtopt);
int qnpbtv(int getopt);
int qeqbtv(void *key, int knum);
int qnxbtv(void);
int qprbtv(void);
int qlobtv(int knum);
int qhibtv(int knum);
void gcrbtv(void *buf, int knum);
int acqbtv(void *buf, void *key, int knum);
void geqbtv(void *buf, void *key, int knum);
void gnxbtv(void *buf);
void gprbtv(void *buf);
void globtv(void *buf, int knum);
void ghibtv(void *buf, int knum);
void ggebtv(void *buf, void *key, int knum);
void ggtbtv(void *buf, void *key, int knum);
void glebtv(void *buf, void *key, int knum);
void gltbtv(void *buf, void *key, int knum);
int qgebtv(void *key, int knum);
int qgtbtv(void *key, int knum);
int qlebtv(void *key, int knum);
int qltbtv(void *key, int knum);
int anxbtv(void *buf);
int aprbtv(void *buf);
int alobtv(void *buf, int knum);
int ahibtv(void *buf, int knum);
int agebtv(void *buf, void *key, int knum);
int agtbtv(void *buf, void *key, int knum);
int alebtv(void *buf, void *key, int knum);
int altbtv(void *buf, void *key, int knum);
void upvbtv(void *buf, int len);
void invbtv(void *buf, int len);
void gabbtv(void *buf, long pos, int key);
int slobtv(void *buf);
int shibtv(void *buf);
int snxbtv(void *buf);
int sprbtv(void *buf);
void dinsbtv(void *buf);
void dupdbtv(void *buf);
void ddelbtv(void);

#ifdef __cplusplus
}
#endif

#endif /* __WG3_COMPAT_H */
