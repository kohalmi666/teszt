// hang_logika.h - a bemondasok utemezese (tiszta logika: a hangd.c es a tests/hangd teszt hasznalja)
//
// Esemenyek: tuz > riasztas > ablak (a sorszam a prioritas, kisebb = fontosabb), plusz az egyszeri bemondas
// (/mondd), ami a legkevesbe fontos. Mindig csak a legfontosabb aktiv esemeny szol; amig aktiv, az elozo
// lejatszas VEGETOL szamitott `ismetles_ms` utan ujra. Fontosabb esemeny megszakitja a kevesbe fontosat
// (az a fontosabb vege utan, ha meg aktiv, ismetles_ms mulva jon). A kikapcsolt esemeny lejatszasa megszakad.
// Eletjel: a kuldo (fo panel) aktiv esemenyt `eletjel_ms`-en belul ujrakuld; ha nem, az esemeny magatol
// lejar (az elveszett "vege" uzenet miatt ne szoljon orokke). eletjel_ms <= 0: nincs lejarat.
#ifndef HANG_LOGIKA_H
#define HANG_LOGIKA_H
#include <string.h>

enum { EV_TUZ = 0, EV_RIASZTAS, EV_ABLAK, EV_DB };
#define EV_MONDD EV_DB

typedef struct {
  int aktiv[EV_DB];
  long long frissitve[EV_DB];   // az utolso be-uzenet ideje (ms)
  long long utolso[EV_DB];      // az utolso lejatszas vege (ms)
  int mondd_var;                // van-e varakozo egyszeri bemondas
  int mondd_eldob;              // 0.5: az AI-bemondas nem var: ha esemeny aktiv, elveszik (ha_mondd_eldob)
  long long ismetles_ms, eletjel_ms;
} HangAllapot;

static inline void ha_init(HangAllapot *a, long long ismetles_ms, long long eletjel_ms) {
  memset(a, 0, sizeof *a);
  a->ismetles_ms = ismetles_ms;
  a->eletjel_ms = eletjel_ms;
}

// be=1: bekapcsol / frissit; be=0: kikapcsol. Visszateres: 1 = most lett aktiv, 2 = most szunt meg, 0 = nem valtozott,
// -1 = hibas esemeny.
static inline int ha_esemeny(HangAllapot *a, int ev, int be, long long most) {
  if (ev < 0 || ev >= EV_DB) return -1;
  if (be) {
    int uj = !a->aktiv[ev];
    if (uj) { a->aktiv[ev] = 1; a->utolso[ev] = most - a->ismetles_ms; }   // uj esemeny: azonnal szol
    a->frissitve[ev] = most;
    return uj;
  }
  int volt = a->aktiv[ev];
  a->aktiv[ev] = 0;
  return volt ? 2 : 0;
}

// A lejart (eletjel nelkul maradt) esemenyek kikapcsolasa; visszateres: a lejartak bitmaszkja.
static inline int ha_lejar(HangAllapot *a, long long most) {
  int m = 0;
  if (a->eletjel_ms <= 0) return 0;
  for (int ev = 0; ev < EV_DB; ev++)
    if (a->aktiv[ev] && most - a->frissitve[ev] > a->eletjel_ms) { a->aktiv[ev] = 0; m |= 1 << ev; }
  return m;
}

static inline int ha_legfontosabb(const HangAllapot *a) {
  for (int ev = 0; ev < EV_DB; ev++) if (a->aktiv[ev]) return ev;
  return -1;
}

// jatszik: a most szolo (EV_... / EV_MONDD) vagy -1. Visszateres: mit kell most inditani (-1: semmit).
// *megszakit = 1: a mostanit le kell allitani (a kovetkezo inditasa a leallas utani hivasban jon).
static inline int ha_kovetkezo(const HangAllapot *a, long long most, int jatszik, int *megszakit) {
  *megszakit = 0;
  int h = ha_legfontosabb(a);
  if (jatszik >= 0) {
    if (jatszik < EV_DB && !a->aktiv[jatszik]) *megszakit = 1;   // kikapcsoltak / lejart
    else if (h >= 0 && h < jatszik) *megszakit = 1;              // fontosabb jott
    return -1;
  }
  if (h >= 0) return (most - a->utolso[h] >= a->ismetles_ms) ? h : -1;
  if (a->mondd_var) return EV_MONDD;
  return -1;
}

// 0.5: a varakozo AI-bemondas (mondd_eldob) eldobasa, ha esemeny (tuz / riasztas / ablak) aktiv - nem var a vegere, mint a
// /mondd?f=. Visszateres: az esemeny (EV_...), ami miatt eldobta, vagy -1. (Lejatszas KOZBEN az esemeny megszakitja: ha_kovetkezo.)
static inline int ha_mondd_eldob(HangAllapot *a) {
  int h = ha_legfontosabb(a);
  if (!a->mondd_var || !a->mondd_eldob || h < 0) return -1;
  a->mondd_var = 0; a->mondd_eldob = 0;
  return h;
}

// Egy lejatszas vege (megszakitva is): innen szamit az ismetles.
static inline void ha_lejatszva(HangAllapot *a, int ev, long long most) {
  if (ev >= 0 && ev < EV_DB) a->utolso[ev] = most;
}

#endif
