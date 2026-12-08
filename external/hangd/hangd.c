// hangd - hang modul a Luckfox Pico Plus-on (a regi RPi bemondo utodja + netradio)
//
// Minden hang a Picobol jon (a belso kodek mono LINEOUT-ja); a szobak hangerejet MCP4451 / MCP4461 digitalis
// potmeterek adjak (I2C, 0x2C-0x2F). A SZOBATABLA a fo panelen van (Setup -> Hangrendszer), a fo panel kuldi at
// (POST /szobak); a Pico elmenti (`szobak.txt`) es indulaskor abbol dolgozik, ha a fo panel meg nem kuldte.
// Az ADOLISTA a Picon van (`allomasok.txt`, max 10), a fo panel felulete olvassa / irja (GET / POST /allomasok).
//
// HTTP (alap :80), minden kereshez token (`k=`) - 0.5.1: KOTELEZO (ures tokennel minden keres elutasitva):
//   GET  /esemeny?t=tuz|riasztas|ablak&a=1|0   esemeny be (ujrakuldes = eletjel) / ki
//   GET  /mondd?f=<fajl.wav>                    egyszeri bemondas (ha nincs aktiv esemeny)
//   GET  /mondd?u=<url>[&sz=<maszk>][&p=0-256][&i=<azon>]   0.5: AI-bemondas: a wav letoltese (HTTP/HTTPS, `tmpdir`-be, max 3 MB),
//                                               lejatszas a megadott szobakban (sz: bitmaszk a szobatabla sorrendjeben; nelkule
//                                               mind), p hangeron (nelkule a szobak bemondas-hangereje), utana torles. Ha esemeny
//                                               (tuz / riasztas / ablak) aktiv: 409, ELVESZIK (nem var); szolas kozben az esemeny
//                                               megszakitja. Az eredmeny az /allapot `ai_bemondas`-aban (f=t: mi= / me=).
//   GET  /csend                                 minden esemeny ki (a radio marad)
//   GET  /radio?be=0|1[&a=<adosorszam>]         netradio be / ki, adovaltas (`a` magaban is)
//   GET  /szoba?n=<sorszam>[&be=0|1][&v=0-256]  szoba be / ki a radiohoz, radio-hangero
//   GET  /szobak | POST /szobak?v=<verzio>      szobatabla (soronkent: nev;cim:csuszka[+cim:csuszka];bemondas;radio)
//   GET  /allomasok | POST /allomasok           adolista (JSON / soronkent: nev;url)
//   GET  /allapot[?f=t]                         JSON, vagy (f=t) a fo panelnek egyszeru kulcs=ertek sorok
//   GET  /hangero                               diagnosztika: szobak, csatornak, a csuszkak visszaolvasott allasa
//   POST /feltolt?f=<fajl.wav>                  wav feltoltese (16 bites PCM)
//   GET  /naplo                                 az utolso 64 naplosor
// Csuszka-allas szobankent (a szoba minden csatornaja egyutt): bemondas alatt a szoba bemondas-hangereje; kulonben ha
// szol a radio es a szoba be van kapcsolva: a szoba radio-hangereje; egyebkent 0 = NEMITVA (0.3: az A lab levalasztva - a panel
// reosztatkent van bekotve, a 0-s csuszka nem nemit). A szobatablaban nem szereplo, de a
// buszon levo MCP-chipek (0x2C-0x2F; most: a regi "Radio" bemenet) minden csuszkaja 0.
// Bemondaskor a radio szunetel (a kimenet kozos), utana folytatodik. Radio: MP3 (minimp3), HTTP / HTTPS (mbedTLS),
// atiranyitas, .pls / .m3u lejatszasi lista; megszakadaskor ujrakapcsolodik (2 .. 30 s varakozassal).
// Flash-kimeles: csak valtozaskor ir (szobatabla, adolista, wav); a radio-allapot (`radio.txt`) a valtozas utan 20 s-mal.
// Forditas: tools/pico/fordit_pico.sh; szimulalt (hoston): -DHANGD_SIM (tests/hangd) - I2C-utanzat, a PCM-kimenet
// helyett valos ideju varakozas; a halozat, az MP3 es a TLS valodi.
#define HANGD_VERZIO "0.5.1"

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <strings.h>
#include <stdarg.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <ctype.h>
#include <poll.h>
#include <netdb.h>
#include <pthread.h>
#include <syslog.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#ifndef HANGD_SIM
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <linux/watchdog.h>
#include <tinyalsa/asoundlib.h>
#endif
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_SIMD
#include "minimp3.h"
#include <mbedtls/ssl.h>
#include <mbedtls/entropy.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/error.h>
#include <psa/crypto.h>
#include "hang_logika.h"

static const char *EV_NEV[EV_DB + 1] = { "tuz", "riasztas", "ablak", "mondd" };

// ------------------------------------------------------------------ beallitasok
static struct {
  int port;
  char token[65];
  int i2c_bus, card, dev, lineout, hpmix;
  char wavdir[128], adat[128], ca[160];
  char wav[EV_DB][64];
  char wav_zona[64];                    // 0.4: a riasztas zonankenti wav-ja (printf-minta, %d = zona 1..8)
  int ismetles, eletjel, watchdog, syslog_be;
  char sim_chipek[64];
  char tmpdir[128];                     // 0.5: az AI-bemondas letoltott wav-ja (RAM: /tmp - a NAND kimelese)
} K;

static void k_alap(void) {
  memset(&K, 0, sizeof K);
  K.port = 80; K.i2c_bus = 3; K.card = 0; K.dev = 0; K.lineout = 26; K.hpmix = 1;
  strcpy(K.wavdir, "/userdata/hang");
  strcpy(K.adat, "/userdata/hangd");
  strcpy(K.ca, "/etc/ssl/certs/ca-certificates.crt");
  strcpy(K.wav[EV_TUZ], "tuzjelzes.wav");
  strcpy(K.wav[EV_RIASZTAS], "kert.wav");
  strcpy(K.wav[EV_ABLAK], "ablaknyitva.wav");
  strcpy(K.wav_zona, "riasztas_z%d.wav");
  K.ismetles = 15; K.eletjel = 90;
  strcpy(K.sim_chipek, "2c,2d,2e,2f");
  strcpy(K.tmpdir, "/tmp");
}

// ------------------------------------------------------------------ naplo (memoria + stderr + syslog)
#define NAPLO_DB 64
static char naplo[NAPLO_DB][200];
static int naplo_fej, naplo_ossz;
static pthread_mutex_t naplo_mu = PTHREAD_MUTEX_INITIALIZER;

static void LOG(const char *fmt, ...) {
  char s[170], t[24];
  va_list v; va_start(v, fmt); vsnprintf(s, sizeof s, fmt, v); va_end(v);
  time_t most = time(NULL); struct tm tm; localtime_r(&most, &tm);
  strftime(t, sizeof t, "%m-%d %H:%M:%S", &tm);
  pthread_mutex_lock(&naplo_mu);
  snprintf(naplo[naplo_fej], sizeof naplo[0], "%s %s", t, s);
  naplo_fej = (naplo_fej + 1) % NAPLO_DB; naplo_ossz++;
  pthread_mutex_unlock(&naplo_mu);
  fprintf(stderr, "%s %s\n", t, s);
  if (K.syslog_be) syslog(LOG_INFO, "%s", s);
}

static long long ms_most(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static char *trim(char *s) {
  while (isspace((unsigned char)*s)) s++;
  char *e = s + strlen(s);
  while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
  return s;
}

// JSON-szoveg (idezojel, backslash, vezerlo karakterek kihagyva)
static void json_sz(char *ki, size_t n, const char *s) {
  size_t j = 0;
  for (; *s && j + 2 < n; s++) {
    if (*s == '"' || *s == '\\') { ki[j++] = '\\'; ki[j++] = *s; }
    else if ((unsigned char)*s >= 0x20) ki[j++] = *s;
  }
  ki[j] = 0;
}

static int k_olvas(const char *fn) {
  FILE *f = fopen(fn, "r");
  if (!f) { LOG("HIBA: a config nem olvashato: %s (%s)", fn, strerror(errno)); return -1; }
  char sor[256]; int n = 0, hiba = 0;
  while (fgets(sor, sizeof sor, f)) {
    n++;
    char *s = trim(sor);
    if (!*s || *s == '#') continue;
    char *eq = strchr(s, '=');
    if (!eq) { LOG("config %d. sor: hianyzik az '='", n); hiba++; continue; }
    *eq = 0;
    char *kl = trim(s), *e = trim(eq + 1);
#define SZAM(nev, mezo) else if (!strcmp(kl, nev)) mezo = atoi(e)
#define SZOV(nev, mezo) else if (!strcmp(kl, nev)) snprintf(mezo, sizeof mezo, "%s", e)
    if (0) {}
    SZAM("port", K.port); SZOV("token", K.token); SZAM("i2c_bus", K.i2c_bus); SZAM("card", K.card); SZAM("device", K.dev);
    SZAM("lineout", K.lineout); SZAM("hpmix", K.hpmix); SZOV("wavdir", K.wavdir); SZOV("adat", K.adat); SZOV("ca_fajl", K.ca);
    SZOV("wav_tuz", K.wav[EV_TUZ]); SZOV("wav_riasztas", K.wav[EV_RIASZTAS]); SZOV("wav_ablak", K.wav[EV_ABLAK]); SZOV("wav_zona", K.wav_zona);
    SZAM("ismetles", K.ismetles); SZAM("eletjel", K.eletjel); SZAM("watchdog", K.watchdog); SZAM("syslog", K.syslog_be);
    SZOV("sim_chipek", K.sim_chipek); SZOV("tmpdir", K.tmpdir);
    else if (!strcmp(kl, "csat")) LOG("config %d. sor: a 'csat' megszunt (a szobatabla a fo panelen van) - kihagyva", n);
    else { LOG("config %d. sor: ismeretlen kulcs '%s'", n, kl); hiba++; }
  }
  fclose(f);
  {   // wav_zona: pontosan egy %d, mas % nem (printf-minta)
    const char *p = strchr(K.wav_zona, '%');
    if (!p || p[1] != 'd' || strchr(p + 2, '%')) { LOG("config: hibas wav_zona (%s) - alapertek: riasztas_z%%d.wav", K.wav_zona); strcpy(K.wav_zona, "riasztas_z%d.wav"); hiba++; }
  }
  if (!K.token[0]) LOG("HIBA: nincs token a hangd.conf-ban - minden HTTP-keres elutasitva (0.5.1)");
  if (K.ismetles < 1) K.ismetles = 1;
  return hiba;
}

// Fajl atomikus irasa (ideiglenes + atnevezes), hogy aramszunetnel se maradjon felig irt fajl.
static int fajl_ir(const char *fn, const char *tart) {
  char ideig[300]; snprintf(ideig, sizeof ideig, "%s.uj", fn);
  FILE *f = fopen(ideig, "w");
  if (!f) { LOG("HIBA: %s nem irhato (%s)", ideig, strerror(errno)); return -1; }
  size_t n = strlen(tart);
  int jo = fwrite(tart, 1, n, f) == n;
  if (fflush(f) || fsync(fileno(f))) jo = 0;
  if (fclose(f)) jo = 0;
  if (!jo || rename(ideig, fn)) { unlink(ideig); LOG("HIBA: %s irasa sikertelen", fn); return -1; }
  return 0;
}

static char *fajl_olvas(const char *fn, size_t max) {
  FILE *f = fopen(fn, "r");
  if (!f) return NULL;
  char *b = malloc(max + 1);
  size_t n = fread(b, 1, max, f);
  fclose(f);
  b[n] = 0;
  return b;
}

// ------------------------------------------------------------------ I2C + MCP4451
static pthread_mutex_t i2c_mu = PTHREAD_MUTEX_INITIALIZER;
static int i2c_hibak;
static char i2c_utolso[96];

#ifdef HANGD_SIM
static int sim_reg[128][16];
static int sim_van[128];
static void i2c_nyit(void) {
  char b[64]; snprintf(b, sizeof b, "%s", K.sim_chipek);
  for (char *t = strtok(b, ","); t; t = strtok(NULL, ",")) {
    int c = (int)strtol(t, NULL, 16) & 0x7f;
    sim_van[c] = 1;
    for (int r = 0; r < 16; r++) sim_reg[c][r] = 0x80;
    sim_reg[c][0x04] = sim_reg[c][0x0A] = 0xFF;
  }
}
static int i2c_xfer(int cim, const uint8_t *w, int wl, uint8_t *r, int rl) {
  if (cim < 0 || cim > 127 || !sim_van[cim] || wl < 1) return -1;
  int reg = w[0] >> 4, cmd = (w[0] >> 2) & 3;
  if (cmd == 0 && wl == 2 && rl == 0) { sim_reg[cim][reg] = ((w[0] & 3) << 8) | w[1]; return 0; }
  if (cmd == 3 && wl == 1 && rl == 2) { int v = sim_reg[cim][reg]; r[0] = 0xFE | ((v >> 8) & 1); r[1] = v & 0xff; return 0; }
  return -1;
}
#else
static int i2c_fd = -1;
static void i2c_nyit(void) {
  char fn[32]; snprintf(fn, sizeof fn, "/dev/i2c-%d", K.i2c_bus);
  i2c_fd = open(fn, O_RDWR);
  if (i2c_fd < 0) LOG("HIBA: %s nem nyithato (%s) - a potmeterek nem allithatok", fn, strerror(errno));
}
static int i2c_xfer(int cim, const uint8_t *w, int wl, uint8_t *r, int rl) {
  if (i2c_fd < 0) return -1;
  struct i2c_msg m[2]; int n = 0;
  m[n].addr = cim; m[n].flags = 0; m[n].len = wl; m[n].buf = (uint8_t *)w; n++;
  if (rl) { m[n].addr = cim; m[n].flags = I2C_M_RD; m[n].len = rl; m[n].buf = r; n++; }
  struct i2c_rdwr_ioctl_data d = { m, n };
  return ioctl(i2c_fd, I2C_RDWR, &d) < 0 ? -1 : 0;
}
#endif

static const int CS_REG[4] = { 0x00, 0x01, 0x06, 0x07 };
static int tcon_reg(int cs) { return cs < 2 ? 0x04 : 0x0A; }
static int tcon_a_bit(int cs) { return 1 << ((cs % 2) * 4 + 2); }

static void i2c_hiba(int cim, int reg, const char *mit) {
  i2c_hibak++;
  snprintf(i2c_utolso, sizeof i2c_utolso, "%s 0x%02x reg 0x%02x", mit, cim, reg);
  if (i2c_hibak <= 20 || i2c_hibak % 100 == 0) LOG("I2C hiba (%d.): %s", i2c_hibak, i2c_utolso);
}
static int mcp_ir(int cim, int reg, int ert) {
  uint8_t w[2] = { (uint8_t)((reg << 4) | ((ert >> 8) & 3)), (uint8_t)(ert & 0xff) };
  if (i2c_xfer(cim, w, 2, NULL, 0)) { i2c_hiba(cim, reg, "iras"); return -1; }
  return 0;
}
static int mcp_olvas_csendes(int cim, int reg) {
  uint8_t w[1] = { (uint8_t)((reg << 4) | 0x0C) }, r[2];
  if (i2c_xfer(cim, w, 1, r, 2)) return -1;
  return ((r[0] & 1) << 8) | r[1];
}
static int mcp_olvas(int cim, int reg) {
  int v = mcp_olvas_csendes(cim, reg);
  if (v < 0) i2c_hiba(cim, reg, "olvasas");
  return v;
}

// ------------------------------------------------------------------ szobatabla
#define SZ_MAX 8
#define SZ_CS 2
typedef struct {
  char nev[48];
  int db, cim[SZ_CS], cs[SZ_CS];
  int bem, rad_alap;     // a fo paneltol
  int be, rad;           // futasideju (radio): a szoba be van-e kapcsolva, a radio-hangero
  int irt[SZ_CS];        // az utoljara irt csuszka-ertek (-1: ismeretlen)
} Szoba;

static pthread_mutex_t sz_mu = PTHREAD_MUTEX_INITIALIZER;   // szobatabla + radio-allapot
static Szoba SZ[SZ_MAX];
static int szdb;
static char sz_verzio[32];
static int bemondas_alatt;     // a lejatszo szal allitja (sz_mu alatt)
static int bem_ai, bem_szm, bem_p;   // 0.5: AI-bemondas alatt: a szobak bitmaszkja (-1: mind) es a hangero (-1: a szoba sajatja)

// Szobatabla-szoveg ertelmezese. Visszateres: a szobak szama, vagy -1 (hiba: `hiba`-ban az ok).
static int szobak_ertelmez(const char *szoveg, Szoba *t, char *verzio, size_t vn, char *hiba, size_t hn) {
  int db = 0, sorsz = 0;
  if (verzio && vn) verzio[0] = 0;
  const char *p = szoveg;
  while (*p) {
    const char *e = strchr(p, '\n');
    size_t n = e ? (size_t)(e - p) : strlen(p);
    char sor[256];
    if (n >= sizeof sor) { snprintf(hiba, hn, "%d. sor tul hosszu", sorsz + 1); return -1; }
    memcpy(sor, p, n); sor[n] = 0;
    p = e ? e + 1 : p + n;
    sorsz++;
    char *s = trim(sor);
    if (!*s) continue;
    if (*s == '#') { if (!strncmp(s, "#v=", 3) && verzio) snprintf(verzio, vn, "%s", trim(s + 3)); continue; }
    if (db >= SZ_MAX) { snprintf(hiba, hn, "tul sok szoba (max %d)", SZ_MAX); return -1; }
    char *mz[4]; int m = 0;
    char *q = s;
    for (; m < 4; m++) { mz[m] = q; char *v = strchr(q, ';'); if (!v) { m++; break; } *v = 0; q = v + 1; }
    if (m != 4) { snprintf(hiba, hn, "%d. sor: nev;csatornak;bemondas;radio", sorsz); return -1; }
    Szoba z; memset(&z, 0, sizeof z);
    snprintf(z.nev, sizeof z.nev, "%s", trim(mz[0]));
    if (!z.nev[0]) { snprintf(hiba, hn, "%d. sor: ures nev", sorsz); return -1; }
    char cs[64]; snprintf(cs, sizeof cs, "%s", trim(mz[1]));
    for (char *c = strtok(cs, "+"); c; c = strtok(NULL, "+")) {
      int cim, csz;
      if (z.db >= SZ_CS || sscanf(c, "%x:%d", &cim, &csz) != 2 || cim < 0x08 || cim > 0x77 || csz < 0 || csz > 3) {
        snprintf(hiba, hn, "%d. sor: csatorna = cim(hex):csuszka(0-3), max %d", sorsz, SZ_CS); return -1;
      }
      z.cim[z.db] = cim; z.cs[z.db] = csz; z.db++;
    }
    if (!z.db) { snprintf(hiba, hn, "%d. sor: nincs csatorna", sorsz); return -1; }
    char *v1, *v2;
    z.bem = (int)strtol(trim(mz[2]), &v1, 10);
    z.rad_alap = (int)strtol(trim(mz[3]), &v2, 10);
    if (*v1 || *v2 || z.bem < 0 || z.bem > 256 || z.rad_alap < 0 || z.rad_alap > 256) {
      snprintf(hiba, hn, "%d. sor: hangero 0-256", sorsz); return -1;
    }
    for (int i = 0; i < db; i++) for (int a = 0; a < t[i].db; a++) for (int b = 0; b < z.db; b++)
      if (t[i].cim[a] == z.cim[b] && t[i].cs[a] == z.cs[b]) {
        snprintf(hiba, hn, "%d. sor: a 0x%02x:%d csatorna mar a(z) '%s' szobae", sorsz, z.cim[b], z.cs[b], t[i].nev); return -1;
      }
    z.be = 1; z.rad = z.rad_alap;
    for (int k = 0; k < SZ_CS; k++) z.irt[k] = -1;
    t[db++] = z;
  }
  return db;
}

static void szobak_szovegbe(char *b, size_t n) {
  int j = snprintf(b, n, "#v=%s\n", sz_verzio);
  for (int i = 0; i < szdb && j < (int)n - 1; i++) {
    j += snprintf(b + j, n - j, "%s;", SZ[i].nev);
    for (int k = 0; k < SZ[i].db; k++) j += snprintf(b + j, n - j, "%s%02x:%d", k ? "+" : "", SZ[i].cim[k], SZ[i].cs[k]);
    j += snprintf(b + j, n - j, ";%d;%d\n", SZ[i].bem, SZ[i].rad_alap);
  }
}

// ------------------------------------------------------------------ radio-allapot
#define AL_MAX 10
typedef struct { char nev[48]; char url[220]; } Allomas;
static Allomas AL[AL_MAX];
static int aldb;
static int radio_be, radio_allomas;
static int radio_gen;                  // minden be / ki / adovaltasnal no: a radio-szal ebbol tudja, hogy ujra kell kezdeni
static char radio_allapot[16] = "ki", radio_hiba[128];
static int radio_kbps, radio_frekv, radio_ujra;
static long long radio_keretek;
static long long radio_mentes_ms;      // >0: ekkor kell menteni a radio.txt-t
static pthread_cond_t radio_cv = PTHREAD_COND_INITIALIZER;
static int radio_szunet;               // bemondas alatt 1
static int radio_pcm_nyitva;

static void radio_mentes_kell(void) { radio_mentes_ms = ms_most() + 20000; }

static void radio_ment(void) {
  char b[1024]; int j = snprintf(b, sizeof b, "be=%d\nallomas=%d\n", radio_be, radio_allomas);
  for (int i = 0; i < szdb && j < (int)sizeof b - 80; i++) j += snprintf(b + j, sizeof b - j, "szoba=%d;%d;%s\n", SZ[i].be, SZ[i].rad, SZ[i].nev);
  char fn[200]; snprintf(fn, sizeof fn, "%s/radio.txt", K.adat);
  fajl_ir(fn, b);
}

static void radio_betolt(void) {
  char fn[200]; snprintf(fn, sizeof fn, "%s/radio.txt", K.adat);
  char *b = fajl_olvas(fn, 4096);
  if (!b) return;
  for (char *s = strtok(b, "\n"); s; s = strtok(NULL, "\n")) {
    if (!strncmp(s, "be=", 3)) radio_be = atoi(s + 3) ? 1 : 0;
    else if (!strncmp(s, "allomas=", 8)) radio_allomas = atoi(s + 8);
    else if (!strncmp(s, "szoba=", 6)) {
      int be, v; char nev[64];
      if (sscanf(s + 6, "%d;%d;%63[^\n]", &be, &v, nev) == 3)
        for (int i = 0; i < szdb; i++) if (!strcmp(SZ[i].nev, nev)) { SZ[i].be = be ? 1 : 0; SZ[i].rad = v < 0 ? 0 : v > 256 ? 256 : v; }
    }
  }
  free(b);
}

static void allomasok_betolt(void) {
  char fn[200]; snprintf(fn, sizeof fn, "%s/allomasok.txt", K.adat);
  char *b = fajl_olvas(fn, 8192);
  aldb = 0;
  if (!b) return;
  for (char *s = strtok(b, "\n"); s && aldb < AL_MAX; s = strtok(NULL, "\n")) {
    char *v = strchr(s, ';');
    if (!v) continue;
    *v = 0;
    snprintf(AL[aldb].nev, sizeof AL[0].nev, "%s", trim(s));
    snprintf(AL[aldb].url, sizeof AL[0].url, "%s", trim(v + 1));
    aldb++;
  }
  free(b);
}

// ------------------------------------------------------------------ potmeterek
// 0.3: a potmeter-panel REOSZTATKENT van bekotve (A = a jel be, W = az erosito fele, B nincs foldon): a csuszka 0-s allasa NEM
// nemit, csak a legnagyobb soros ellenallas (a felhasznalo merese, 11-25: "minden csuszka 0 - halkan hallom"). Nemitas = az A lab
// levalasztasa a TCON-ban (mint a regi Pi "Radio"-nemitasa: TCON 0xBB). Ezert egy csatorna: 0 -> A levalasztva (+ csuszka 0),
// >0 -> csuszka, majd A bekotve (kattanas ellen: bekapcsolaskor elobb a csuszka, kikapcsolaskor elobb a lab).
#define TCON_NEMA 0xBB                          // minden A lab levalasztva, a HW / W / B bitek bekotve
static int tcon_c[128][2];                      // a TCON0 / TCON1 utoljara irt erteke (-1: ismeretlen)

// 0.3.1: a csuszka legfeljebb 255 (a regi Pi is 255-ot hasznalt): a 0x100 allasnal a panel ELHALLGAT (a felhasznalo, 11-25: "95%-ig
// szepen hangosodik, 100%-nal elhallgat"). A protokoll skalaja marad 0-256, a 256 = 255.
#define CSUSZKA_MAX 255
static int csat_ir(int cim, int cs, int cel) {
  if (cel > CSUSZKA_MAX) cel = CSUSZKA_MAX;
  int ri = cs < 2 ? 0 : 1, reg = ri ? 0x0A : 0x04, bit = tcon_a_bit(cs);
  int t = tcon_c[cim][ri] < 0 ? TCON_NEMA : tcon_c[cim][ri];
  int uj = cel > 0 ? (t | bit) : (t & ~bit & 0xFF);
  if (cel > 0 && mcp_ir(cim, CS_REG[cs], cel)) return -1;
  if (uj != tcon_c[cim][ri]) { if (mcp_ir(cim, reg, uj)) { tcon_c[cim][ri] = -1; return -1; } tcon_c[cim][ri] = uj; }
  if (cel == 0 && mcp_ir(cim, CS_REG[cs], 0)) return -1;
  return 0;
}

// Egy chip alaphelyzetbe: minden A lab levalasztva, minden csuszka 0 (csend).
static int chip_csend(int cim) {
  int h = mcp_ir(cim, 0x04, TCON_NEMA) | mcp_ir(cim, 0x0A, TCON_NEMA);
  tcon_c[cim][0] = tcon_c[cim][1] = h ? -1 : TCON_NEMA;
  for (int r = 0; r < 4; r++) h |= mcp_ir(cim, CS_REG[r], 0);
  return h;
}

// A csatornak allitasa a mostani allapot szerint (i2c_mu + sz_mu alatt hivando). mind=1: a cache-tol fuggetlenul ir.
static void pot_frissit_zarva(int mind) {
  int radio_szol = radio_be && !strcmp(radio_allapot, "szol");
  for (int i = 0; i < szdb; i++) {
    Szoba *z = &SZ[i];
    int cel = !bemondas_alatt ? ((radio_szol && z->be) ? z->rad : 0)
            : !bem_ai ? z->bem
            : (bem_szm < 0 || ((bem_szm >> i) & 1)) ? (bem_p >= 0 ? bem_p : z->bem) : 0;   // 0.5: AI: csak a kert szobak
    for (int k = 0; k < z->db; k++)
      if (mind || z->irt[k] != cel) z->irt[k] = csat_ir(z->cim[k], z->cs[k], cel) ? -1 : cel;
  }
}
static void pot_frissit(int mind) {
  pthread_mutex_lock(&i2c_mu); pthread_mutex_lock(&sz_mu);
  pot_frissit_zarva(mind);
  pthread_mutex_unlock(&sz_mu); pthread_mutex_unlock(&i2c_mu);
}

// Uj szobatabla utan / indulaskor: a buszon levo MCP-chipek (0x2C-0x2F) es a tabla chipjei csendben (A levalasztva, csuszka 0),
// utana a tabla szerinti allapot.
static void pot_tabla_utan(void) {
  pthread_mutex_lock(&i2c_mu); pthread_mutex_lock(&sz_mu);
  int volt[128] = { 0 };
  for (int cim = 0x2C; cim <= 0x2F; cim++) {
    if (mcp_olvas_csendes(cim, 0x00) < 0) continue;
    volt[cim] = 1;
    chip_csend(cim);
    int hasznalt = 0;
    for (int i = 0; i < szdb; i++) for (int k = 0; k < SZ[i].db; k++) if (SZ[i].cim[k] == cim) hasznalt = 1;
    if (!hasznalt) LOG("a 0x%02x chip nincs a szobatablaban: nemitva (A labak levalasztva)", cim);
  }
  for (int i = 0; i < szdb; i++) for (int k = 0; k < SZ[i].db; k++) {
    int c = SZ[i].cim[k];
    if (!volt[c]) { volt[c] = 1; chip_csend(c); }
    SZ[i].irt[k] = -1;
  }
  pot_frissit_zarva(1);
  pthread_mutex_unlock(&sz_mu); pthread_mutex_unlock(&i2c_mu);
}

// Az uj szobatabla atvetele (a regi szobak futasideju allapota nev szerint marad).
static void szobak_atvesz(Szoba *t, int db, const char *verzio) {
  pthread_mutex_lock(&sz_mu);
  for (int i = 0; i < db; i++)
    for (int j = 0; j < szdb; j++) if (!strcmp(t[i].nev, SZ[j].nev)) { t[i].be = SZ[j].be; t[i].rad = SZ[j].rad; }
  memcpy(SZ, t, sizeof(Szoba) * db);
  szdb = db;
  snprintf(sz_verzio, sizeof sz_verzio, "%s", verzio);
  pthread_mutex_unlock(&sz_mu);
}

static void szobak_betolt(void) {
  char fn[200]; snprintf(fn, sizeof fn, "%s/szobak.txt", K.adat);
  char *b = fajl_olvas(fn, 8192);
  if (!b) { LOG("nincs mentett szobatabla (%s) - a fo panel kuldi", fn); return; }
  Szoba t[SZ_MAX]; char v[32], h[96];
  int db = szobak_ertelmez(b, t, v, sizeof v, h, sizeof h);
  free(b);
  if (db < 0) { LOG("HIBA: a mentett szobatabla hibas: %s", h); return; }
  szobak_atvesz(t, db, v);
  LOG("szobatabla betoltve: %d szoba (verzio %s)", db, v);
}

// ------------------------------------------------------------------ wav
typedef struct { int ch, rate, bits; long adat, hossz; } WavFej;

static int wav_fej(FILE *f, WavFej *w) {
  uint8_t h[12];
  if (fread(h, 1, 12, f) != 12 || memcmp(h, "RIFF", 4) || memcmp(h + 8, "WAVE", 4)) return -1;
  int fmt = 0;
  for (;;) {
    uint8_t c[8];
    if (fread(c, 1, 8, f) != 8) return -2;
    uint32_t n = c[4] | c[5] << 8 | c[6] << 16 | (uint32_t)c[7] << 24;
    if (!memcmp(c, "fmt ", 4)) {
      uint8_t b[16];
      if (n < 16 || fread(b, 1, 16, f) != 16) return -3;
      int tip = b[0] | b[1] << 8;
      w->ch = b[2] | b[3] << 8;
      w->rate = b[4] | b[5] << 8 | b[6] << 16 | b[7] << 24;
      w->bits = b[14] | b[15] << 8;
      if (tip != 1) return -4;
      fseek(f, (long)(n - 16 + (n & 1)), SEEK_CUR);
      fmt = 1;
    } else if (!memcmp(c, "data", 4)) {
      if (!fmt) return -3;
      w->adat = ftell(f); w->hossz = n;
      return 0;
    } else fseek(f, (long)(n + (n & 1)), SEEK_CUR);
  }
}

static int wav_jo(const WavFej *w) {
  return w->bits == 16 && (w->ch == 1 || w->ch == 2) && w->rate >= 8000 && w->rate <= 192000;
}

// ------------------------------------------------------------------ PCM-kimenet (valodi / szimulalt)
typedef struct {
#ifdef HANGD_SIM
  long long kezd, keretek; int rate;
#else
  struct pcm *p;
#endif
} Kimenet;

static int ki_nyit(Kimenet *k, int rate, char *hiba, size_t hn) {
#ifdef HANGD_SIM
  k->kezd = ms_most(); k->keretek = 0; k->rate = rate; (void)hiba; (void)hn;
  return 0;
#else
  struct pcm_config c; memset(&c, 0, sizeof c);
  c.channels = 2; c.rate = rate; c.format = PCM_FORMAT_S16_LE; c.period_size = 1024; c.period_count = 4;
  k->p = pcm_open(K.card, K.dev, PCM_OUT, &c);
  if (!k->p || !pcm_is_ready(k->p)) {
    snprintf(hiba, hn, "pcm_open: %s", k->p ? pcm_get_error(k->p) : "?");
    if (k->p) pcm_close(k->p);
    k->p = NULL;
    return -1;
  }
  return 0;
#endif
}
// sztereo, 16 bites keretek
static int ki_ir(Kimenet *k, const int16_t *ad, int keret, char *hiba, size_t hn) {
#ifdef HANGD_SIM
  (void)ad; (void)hiba; (void)hn;
  k->keretek += keret;
  long long cel = k->kezd + k->keretek * 1000 / k->rate;
  long long most = ms_most();
  if (cel > most) usleep((useconds_t)((cel - most) * 1000));
  return 0;
#else
  if (pcm_writei(k->p, ad, keret) < 0) { snprintf(hiba, hn, "pcm_writei: %s", pcm_get_error(k->p)); return -1; }
  return 0;
#endif
}
static void ki_zar(Kimenet *k) {
#ifndef HANGD_SIM
  if (k->p) pcm_close(k->p);
  k->p = NULL;
#else
  (void)k;
#endif
}

// ------------------------------------------------------------------ bemondas (kulon szal)
static pthread_mutex_t lj_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t lj_cv = PTHREAD_COND_INITIALIZER;
static int lj_kert = -1;          // inditando (EV_.../EV_MONDD), -1: nincs
#define LJ_FDB 8
static char lj_fajl[LJ_FDB][256];   // 0.4: egy bemondas tobb fajlbol is allhat (a riaszto zonai egymas utan)
static int lj_fdb;
static int riasztas_zm;             // 0.4: a riaszto zonai (bitmaszk, 1. bit = 1. zona); 0 = altalanos (pl. panik)
static int lj_ev = -1;            // most szol (a szal allitja)
static int lj_kesz_ev = -1;       // befejezett, meg nem feldolgozott (a fo ciklusnak)
static volatile int lj_allj;
static int lj_db, lj_hibak;
static char lj_utolso_hiba[128];
static HangAllapot HA;
static char mondd_fajl[256];        // 0.5: teljes utvonal (a /mondd?f= a wavdir-bol, az AI a tmpdir-bol)
static int mondd_ai;                // a varakozo mondd AI-bemondas-e (letoltott, lejatszas utan torlendo)
static int lj_ai, lj_ai_szm, lj_ai_p;   // az inditando bemondas AI-e, szobai, hangereje
// 0.5: az AI-bemondas allapota (lj_mu alatt): az utolso keres azonositoja es eredmenye (letoltes / var / szol / elhangzott /
// megszakitva: <ok> / elveszett: <ok> / hiba: <ok>) - a fo panel ebbol jelez vissza a haz-ai-nak.
#define AI_MAX (3L * 1024 * 1024)
static struct { char id[24], ered[160]; int letolt, var_szm, var_p, sorsz; } AI;
static void ai_ered(const char *fmt, ...) {
  va_list v; va_start(v, fmt); vsnprintf(AI.ered, sizeof AI.ered, fmt, v); va_end(v);
}

static int lejatszik(const char *fn) {
  FILE *f = fopen(fn, "rb");
  if (!f) { snprintf(lj_utolso_hiba, sizeof lj_utolso_hiba, "nincs meg: %s", fn); return -1; }
  WavFej w;
  if (wav_fej(f, &w) || !wav_jo(&w)) {
    fclose(f); snprintf(lj_utolso_hiba, sizeof lj_utolso_hiba, "nem 16 bites PCM wav: %s", fn); return -1;
  }
  fseek(f, w.adat, SEEK_SET);
#ifdef HANGD_SIM
  LOG("SIM lejatszas: %s (%ld ms)", fn, (long)((long long)w.hossz * 1000 / ((long long)w.rate * w.ch * 2)));
#endif
  Kimenet k;
  if (ki_nyit(&k, w.rate, lj_utolso_hiba, sizeof lj_utolso_hiba)) { fclose(f); return -1; }
  int ret = 0;
  int16_t be[2048], ki[4096];
  long marad = w.hossz;
  while (marad > 0 && !lj_allj) {
    int keret = 1024;
    long bajt = (long)keret * w.ch * 2;
    if (bajt > marad) { bajt = marad; keret = (int)(bajt / (w.ch * 2)); }
    if (keret <= 0) break;
    if (fread(be, 1, (size_t)keret * w.ch * 2, f) != (size_t)keret * w.ch * 2) break;
    marad -= (long)keret * w.ch * 2;
    const int16_t *ad = be;
    if (w.ch == 1) { for (int i = 0; i < keret; i++) ki[2 * i] = ki[2 * i + 1] = be[i]; ad = ki; }
    if (ki_ir(&k, ad, keret, lj_utolso_hiba, sizeof lj_utolso_hiba)) { ret = -1; break; }
  }
#ifdef HANGD_SIM
  if (lj_allj) LOG("SIM megszakitva: %s", fn);
#endif
  ki_zar(&k);
  fclose(f);
  return ret;
}

// A radio elengedi a kimenetet (max 3 s varakozas).
static void radio_szunetel(int be) {
  pthread_mutex_lock(&sz_mu);
  radio_szunet = be;
  pthread_cond_broadcast(&radio_cv);
  if (be) {
    long long hatar = ms_most() + 3000;
    while (radio_pcm_nyitva && ms_most() < hatar) {
      pthread_mutex_unlock(&sz_mu); usleep(10000); pthread_mutex_lock(&sz_mu);
    }
    if (radio_pcm_nyitva) LOG("FIGYELEM: a radio 3 s alatt sem engedte el a kimenetet");
  }
  pthread_mutex_unlock(&sz_mu);
}

static void *lj_szal(void *x) {
  (void)x;
  for (;;) {
    pthread_mutex_lock(&lj_mu);
    while (lj_kert < 0) pthread_cond_wait(&lj_cv, &lj_mu);
    int ev = lj_kert; lj_kert = -1; lj_ev = ev; lj_allj = 0;
    char fn[LJ_FDB][256]; int fdb = lj_fdb;
    for (int i = 0; i < fdb; i++) snprintf(fn[i], sizeof fn[i], "%s", lj_fajl[i]);
    int ai = ev == EV_MONDD && lj_ai, szm = lj_ai_szm, ap = lj_ai_p;
    if (ai) ai_ered("szol");
    pthread_mutex_unlock(&lj_mu);

    radio_szunetel(1);
    pthread_mutex_lock(&sz_mu); bemondas_alatt = 1; bem_ai = ai; bem_szm = szm; bem_p = ap; pthread_mutex_unlock(&sz_mu);
    pot_frissit(0);
    int r = 0;
    for (int i = 0; i < fdb && !lj_allj; i++) {
      if (i) { long long v = ms_most() + 400; while (!lj_allj && ms_most() < v) usleep(10000); }   // szunet a zonak kozott
      if (lejatszik(fn[i])) r = -1;
    }
    pthread_mutex_lock(&sz_mu); bemondas_alatt = 0; bem_ai = 0; pthread_mutex_unlock(&sz_mu);
    pot_frissit(0);
    radio_szunetel(0);

    pthread_mutex_lock(&lj_mu);
    if (ai) {
      int h = ha_legfontosabb(&HA);
      if (lj_allj) ai_ered("megszakitva: %s", h >= 0 ? EV_NEV[h] : "csend");
      else if (r) ai_ered("hiba: %s", lj_utolso_hiba);
      else ai_ered("elhangzott");
      unlink(fn[0]);
      LOG("AI-bemondas (%s): %s", AI.id, AI.ered);
    }
    lj_db++;
    if (r) { lj_hibak++; LOG("lejatszasi hiba (%s): %s", EV_NEV[ev], lj_utolso_hiba); }
    lj_ev = -1; lj_kesz_ev = ev;
    pthread_mutex_unlock(&lj_mu);
  }
  return NULL;
}

// ------------------------------------------------------------------ halozati kapcsolat (HTTP / HTTPS)
static mbedtls_entropy_context tls_ent;
static mbedtls_ctr_drbg_context tls_drbg;
static mbedtls_x509_crt tls_ca;
static int tls_ca_van, tls_kesz;

static void tls_init(void) {
  psa_crypto_init();
  mbedtls_entropy_init(&tls_ent);
  mbedtls_ctr_drbg_init(&tls_drbg);
  if (mbedtls_ctr_drbg_seed(&tls_drbg, mbedtls_entropy_func, &tls_ent, (const unsigned char *)"hangd", 5)) {
    LOG("HIBA: TLS veletlenszam-generator"); return;
  }
  mbedtls_x509_crt_init(&tls_ca);
  char tart[200]; snprintf(tart, sizeof tart, "%s/ca.pem", K.adat);     // a csomaggal jovo (Mozilla) tanusitvanyok
  const char *jel[2] = { K.ca, tart };
  for (int i = 0; i < 2 && !tls_ca_van; i++)
    if (jel[i][0] && !access(jel[i], R_OK) && mbedtls_x509_crt_parse_file(&tls_ca, jel[i]) >= 0 && tls_ca.version) {
      tls_ca_van = 1; LOG("TLS: tanusitvanyok: %s", jel[i]);
    }
  if (!tls_ca_van) LOG("FIGYELEM: nincs tanusitvany-fajl (%s, %s) - a HTTPS-adok tanusitvanyat nem ellenorzi", K.ca, tart);
  tls_kesz = 1;
}

typedef struct {
  int fd, tls;
  mbedtls_ssl_context ssl;
  mbedtls_ssl_config conf;
} Kapcs;

static int k_send(void *c, const unsigned char *b, size_t n) {
  ssize_t r = send(*(int *)c, b, n, MSG_NOSIGNAL);
  if (r < 0) return (errno == EAGAIN || errno == EWOULDBLOCK) ? MBEDTLS_ERR_SSL_TIMEOUT : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  return (int)r;
}
static int k_recv(void *c, unsigned char *b, size_t n) {
  ssize_t r = recv(*(int *)c, b, n, 0);
  if (r < 0) return (errno == EAGAIN || errno == EWOULDBLOCK) ? MBEDTLS_ERR_SSL_TIMEOUT : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  return (int)r;
}

static void kapcs_zar(Kapcs *k) {
  if (k->tls) { mbedtls_ssl_close_notify(&k->ssl); mbedtls_ssl_free(&k->ssl); mbedtls_ssl_config_free(&k->conf); k->tls = 0; }
  if (k->fd >= 0) close(k->fd);
  k->fd = -1;
}

static int kapcs_ir(Kapcs *k, const char *s, size_t n) {
  while (n) {
    int r = k->tls ? mbedtls_ssl_write(&k->ssl, (const unsigned char *)s, n) : (int)send(k->fd, s, n, MSG_NOSIGNAL);
    if (r <= 0) return -1;
    s += r; n -= (size_t)r;
  }
  return 0;
}
// >0: bajtok, 0: vege, <0: hiba / idotullepes
static int kapcs_olvas(Kapcs *k, void *b, size_t n) {
  if (k->tls) {
    for (;;) {
      int r = mbedtls_ssl_read(&k->ssl, b, n);
      if (r == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) continue;
#ifdef MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET
      if (r == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET) continue;
#endif
      if (r == MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY) return 0;
      return r;
    }
  }
  ssize_t r = recv(k->fd, b, n, 0);
  return r < 0 ? -1 : (int)r;
}

typedef struct { int tls; char host[128]; int port; char ut[256]; } Url;
static int url_bont(const char *u, Url *x) {
  memset(x, 0, sizeof *x);
  const char *p;
  if (!strncasecmp(u, "http://", 7)) { p = u + 7; x->port = 80; }
  else if (!strncasecmp(u, "https://", 8)) { p = u + 8; x->tls = 1; x->port = 443; }
  else return -1;
  const char *per = strchr(p, '/');
  size_t hl = per ? (size_t)(per - p) : strlen(p);
  if (!hl || hl >= sizeof x->host) return -1;
  memcpy(x->host, p, hl);
  char *kp = strchr(x->host, ':');
  if (kp) { *kp = 0; x->port = atoi(kp + 1); if (x->port <= 0 || x->port > 65535) return -1; }
  snprintf(x->ut, sizeof x->ut, "%s", per ? per : "/");
  return 0;
}

static int tcp_nyit(const char *host, int port, char *hiba, size_t hn) {
  struct addrinfo h, *r = NULL; memset(&h, 0, sizeof h);
  h.ai_family = AF_INET; h.ai_socktype = SOCK_STREAM;
  char ps[8]; snprintf(ps, sizeof ps, "%d", port);
  int e = getaddrinfo(host, ps, &h, &r);
  if (e || !r) { snprintf(hiba, hn, "DNS: %s (%s)", host, gai_strerror(e)); return -1; }
  int fd = socket(r->ai_family, SOCK_STREAM, 0);
  if (fd < 0) { freeaddrinfo(r); snprintf(hiba, hn, "socket"); return -1; }
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | O_NONBLOCK);
  int c = connect(fd, r->ai_addr, r->ai_addrlen);
  freeaddrinfo(r);
  if (c && errno != EINPROGRESS) { close(fd); snprintf(hiba, hn, "kapcsolodas: %s", strerror(errno)); return -1; }
  if (c) {
    struct pollfd p = { fd, POLLOUT, 0 };
    int err = 0; socklen_t l = sizeof err;
    if (poll(&p, 1, 6000) <= 0 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &l) || err) {
      close(fd); snprintf(hiba, hn, "kapcsolodas: %s", err ? strerror(err) : "idotullepes"); return -1;
    }
  }
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) & ~O_NONBLOCK);
  struct timeval tv = { 10, 0 };
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  return fd;
}

// GET a cimre; a valaszfejlec utan all (a fejlec maradek bajtjai a `marad`-ban). Atiranyitast kovet (max 4).
// tipus: a Content-Type (kisbetusen). Visszateres: 0 / -1.
static int http_get(Kapcs *k, const char *url0, char *tipus, size_t tn, char *marad, int *mdb, char *hiba, size_t hn) {
  char url[300]; snprintf(url, sizeof url, "%s", url0);
  for (int ugras = 0; ugras < 5; ugras++) {
    Url u;
    if (url_bont(url, &u)) { snprintf(hiba, hn, "hibas cim: %.80s", url); return -1; }
    k->fd = tcp_nyit(u.host, u.port, hiba, hn);
    k->tls = 0;
    if (k->fd < 0) return -1;
    if (u.tls) {
      if (!tls_kesz) { kapcs_zar(k); snprintf(hiba, hn, "TLS nincs elokeszitve"); return -1; }
      mbedtls_ssl_init(&k->ssl); mbedtls_ssl_config_init(&k->conf); k->tls = 1;
      int r = mbedtls_ssl_config_defaults(&k->conf, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
      if (!r) {
        mbedtls_ssl_conf_authmode(&k->conf, tls_ca_van ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
        if (tls_ca_van) mbedtls_ssl_conf_ca_chain(&k->conf, &tls_ca, NULL);
        mbedtls_ssl_conf_rng(&k->conf, mbedtls_ctr_drbg_random, &tls_drbg);
        r = mbedtls_ssl_setup(&k->ssl, &k->conf);
      }
      if (!r) r = mbedtls_ssl_set_hostname(&k->ssl, u.host);
      if (!r) {
        mbedtls_ssl_set_bio(&k->ssl, &k->fd, k_send, k_recv, NULL);
        while ((r = mbedtls_ssl_handshake(&k->ssl)) == MBEDTLS_ERR_SSL_WANT_READ || r == MBEDTLS_ERR_SSL_WANT_WRITE) {}
      }
      if (r) {
        char e[80]; mbedtls_strerror(r, e, sizeof e);
        snprintf(hiba, hn, "TLS %s: %s", u.host, e); kapcs_zar(k); return -1;
      }
    }
    char kr[600];
    int n = snprintf(kr, sizeof kr, "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: hangd/" HANGD_VERZIO "\r\nAccept: */*\r\n"
                     "Icy-MetaData: 0\r\nConnection: close\r\n\r\n", u.ut, u.host);
    if (kapcs_ir(k, kr, (size_t)n)) { snprintf(hiba, hn, "kuldes: %s", u.host); kapcs_zar(k); return -1; }
    char h[4097]; int hdb = 0; char *v = NULL;
    while (hdb < (int)sizeof h - 1) {
      int r = kapcs_olvas(k, h + hdb, sizeof h - 1 - hdb);
      if (r <= 0) break;
      hdb += r; h[hdb] = 0;
      if ((v = strstr(h, "\r\n\r\n"))) break;
    }
    if (!v) { snprintf(hiba, hn, "nincs valaszfejlec: %s", u.host); kapcs_zar(k); return -1; }
    int kod = 0;
    if (sscanf(h, "%*s %d", &kod) != 1) { snprintf(hiba, hn, "hibas valasz: %s", u.host); kapcs_zar(k); return -1; }
    char hely[300] = ""; tipus[0] = 0; int darabolt = 0;
    for (char *s = strstr(h, "\r\n"); s && s < v; s = strstr(s + 2, "\r\n")) {
      char sor[320]; char *t = s + 2, *e = strstr(t, "\r\n");
      if (!e) break;
      snprintf(sor, sizeof sor, "%.*s", (int)(e - t), t);
      char *kp = strchr(sor, ':');
      if (!kp) continue;
      *kp = 0;
      char *ert = trim(kp + 1);
      if (!strcasecmp(sor, "Location")) snprintf(hely, sizeof hely, "%s", ert);
      else if (!strcasecmp(sor, "Content-Type")) { snprintf(tipus, tn, "%s", ert); for (char *c = tipus; *c; c++) *c = (char)tolower((unsigned char)*c); }
      else if (!strcasecmp(sor, "Transfer-Encoding") && strcasestr(ert, "chunked")) darabolt = 1;
    }
    if (kod >= 300 && kod < 400 && hely[0]) {
      kapcs_zar(k);
      if (hely[0] == '/') { char uj[300]; snprintf(uj, sizeof uj, "%s://%s:%d%s", u.tls ? "https" : "http", u.host, u.port, hely); snprintf(url, sizeof url, "%s", uj); }
      else snprintf(url, sizeof url, "%s", hely);
      continue;
    }
    if (kod != 200) { snprintf(hiba, hn, "HTTP %d: %s", kod, u.host); kapcs_zar(k); return -1; }
    if (darabolt) { snprintf(hiba, hn, "darabolt (chunked) valasz nem tamogatott: %s", u.host); kapcs_zar(k); return -1; }
    *mdb = hdb - (int)(v + 4 - h);
    memcpy(marad, v + 4, (size_t)*mdb);
    return 0;
  }
  snprintf(hiba, hn, "tul sok atiranyitas");
  return -1;
}

// ------------------------------------------------------------------ netradio (kulon szal)
static int radio_kell_leallni(int gen) {
  return !radio_be || radio_szunet || gen != radio_gen;
}

static void radio_allapotba(const char *a, const char *hiba) {
  snprintf(radio_allapot, sizeof radio_allapot, "%s", a);
  if (hiba) snprintf(radio_hiba, sizeof radio_hiba, "%s", hiba);
}

#define MP3_PUF 32768
static void *radio_szal(void *x) {
  (void)x;
  static uint8_t puf[MP3_PUF];
  static mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME];
  static int16_t sz[MINIMP3_MAX_SAMPLES_PER_FRAME * 2];
  int varakozas = 0;
  for (;;) {
    pthread_mutex_lock(&sz_mu);
    while (!radio_be || radio_szunet || radio_allomas < 0 || radio_allomas >= aldb) {
      if (!radio_be) radio_allapotba("ki", NULL);
      else if (radio_szunet) radio_allapotba("szunet", NULL);
      else radio_allapotba("hiba", "nincs ilyen ado");
      pthread_cond_wait(&radio_cv, &sz_mu);
      varakozas = 0;
    }
    int gen = radio_gen;
    char url[220], nev[48];
    snprintf(url, sizeof url, "%s", AL[radio_allomas].url);
    snprintf(nev, sizeof nev, "%s", AL[radio_allomas].nev);
    if (!varakozas) radio_allapotba("kapcsolodik", "");   // hiba utan a varakozas alatt "hiba" marad, az okkal
    pthread_mutex_unlock(&sz_mu);

    if (varakozas) {     // ujrakapcsolodas elott (megszakithato)
      long long hatar = ms_most() + varakozas * 1000LL;
      while (ms_most() < hatar && !radio_kell_leallni(gen)) usleep(50000);
      if (radio_kell_leallni(gen)) { varakozas = 0; continue; }
      pthread_mutex_lock(&sz_mu);
      if (gen == radio_gen) radio_allapotba("kapcsolodik", NULL);   // az elozo hiba oka megmarad
      pthread_mutex_unlock(&sz_mu);
    }

    Kapcs k; memset(&k, 0, sizeof k); k.fd = -1;
    char tipus[96], hiba[128] = "";
    int db = 0;
    int r = http_get(&k, url, tipus, sizeof tipus, (char *)puf, &db, hiba, sizeof hiba);
    // lejatszasi lista (.pls / .m3u): az elso http(s) sor
    if (!r && (strstr(tipus, "mpegurl") || strstr(tipus, "scpls") || strstr(tipus, "x-pls"))) {
      while (db < 8191) { int n = kapcs_olvas(&k, puf + db, 8191 - db); if (n <= 0) break; db += n; }
      puf[db] = 0;
      kapcs_zar(&k);
      if (strstr((char *)puf, "#EXT-X-")) { r = -1; snprintf(hiba, sizeof hiba, "HLS lejatszasi lista - nem tamogatott"); }
      else {
        char *h = strstr((char *)puf, "http");
        if (!h) { r = -1; snprintf(hiba, sizeof hiba, "a lejatszasi listaban nincs cim"); }
        else {
          char uj[220]; int i = 0;
          while (h[i] && !isspace((unsigned char)h[i]) && i < (int)sizeof uj - 1) { uj[i] = h[i]; i++; }
          uj[i] = 0;
          LOG("radio: lejatszasi lista -> %s", uj);
          db = 0;
          r = http_get(&k, uj, tipus, sizeof tipus, (char *)puf, &db, hiba, sizeof hiba);
        }
      }
    }
    if (r) {
      pthread_mutex_lock(&sz_mu);
      if (gen == radio_gen) { radio_allapotba("hiba", hiba); radio_ujra++; }
      pthread_mutex_unlock(&sz_mu);
      LOG("radio (%s): %s", nev, hiba);
      varakozas = varakozas ? (varakozas * 2 > 30 ? 30 : varakozas * 2) : 2;
      continue;
    }
    if (!r && (!strncmp(tipus, "text/", 5) || strstr(tipus, "json") || strstr(tipus, "xml"))) {
      kapcs_zar(&k); r = -1;
      snprintf(hiba, sizeof hiba, "nem MP3 (Content-Type: %.60s)", tipus);
    }
    if (r) {
      pthread_mutex_lock(&sz_mu);
      if (gen == radio_gen) { radio_allapotba("hiba", hiba); radio_ujra++; }
      pthread_mutex_unlock(&sz_mu);
      LOG("radio (%s): %s", nev, hiba);
      varakozas = varakozas ? (varakozas * 2 > 30 ? 30 : varakozas * 2) : 2;
      continue;
    }
    if (tipus[0] && !strstr(tipus, "mpeg") && !strstr(tipus, "mp3") && !strstr(tipus, "octet"))
      LOG("radio (%s): figyelem, Content-Type: %s (csak MP3 megy)", nev, tipus);

    mp3dec_t dec; mp3dec_init(&dec);
    Kimenet ki; memset(&ki, 0, sizeof ki); int ki_rate = 0, keret_db = 0, rossz = 0;
    long long bajt_ossz = 0, kezd = ms_most();
    hiba[0] = 0;
    for (;;) {
      if (radio_kell_leallni(gen)) break;
      if (db < 16384) {
        int n = kapcs_olvas(&k, puf + db, MP3_PUF - db);
        if (n <= 0) { snprintf(hiba, sizeof hiba, n == 0 ? "a stream veget ert" : "a stream megszakadt"); break; }
        db += n; bajt_ossz += n;
        if (db < 4096) continue;
      }
      mp3dec_frame_info_t fi;
      int minta = mp3dec_decode_frame(&dec, puf, db, pcm, &fi);
      if (fi.frame_bytes > 0) { memmove(puf, puf + fi.frame_bytes, (size_t)(db - fi.frame_bytes)); db -= fi.frame_bytes; }
      else if (!minta) {   // nem talalt keretet: a puffer elejet eldobjuk
        if (++rossz > 50) { snprintf(hiba, sizeof hiba, "nem MP3 adat"); break; }
        int dobd = db > 1024 ? db - 1024 : 0; memmove(puf, puf + dobd, (size_t)(db - dobd)); db -= dobd;
        continue;
      }
      if (minta <= 0) continue;
      rossz = 0;
      if (fi.hz != ki_rate) {
        if (ki_rate) ki_zar(&ki);
        pthread_mutex_lock(&sz_mu); radio_pcm_nyitva = 1; pthread_mutex_unlock(&sz_mu);
        if (ki_nyit(&ki, fi.hz, hiba, sizeof hiba)) { ki_rate = 0; break; }
        ki_rate = fi.hz;
        pthread_mutex_lock(&sz_mu);
        radio_frekv = fi.hz; radio_kbps = fi.bitrate_kbps; radio_allapotba("szol", "");
        pthread_mutex_unlock(&sz_mu);
        pot_frissit(0);
        LOG("radio szol: %s (%d Hz, %d kbps, %d csatorna)", nev, fi.hz, fi.bitrate_kbps, fi.channels);
        varakozas = 0;
      }
      const int16_t *ad = pcm;
      if (fi.channels == 1) { for (int i = 0; i < minta; i++) sz[2 * i] = sz[2 * i + 1] = pcm[i]; ad = sz; }
      if (ki_ir(&ki, ad, minta, hiba, sizeof hiba)) break;
      keret_db++;
      if ((keret_db & 63) == 0) {
        pthread_mutex_lock(&sz_mu);
        radio_keretek = keret_db;
        long long eltelt = ms_most() - kezd;
        if (eltelt > 2000) radio_kbps = (int)(bajt_ossz * 8 / eltelt);
        pthread_mutex_unlock(&sz_mu);
      }
    }
    if (ki_rate) ki_zar(&ki);
    kapcs_zar(&k);
    pthread_mutex_lock(&sz_mu);
    radio_pcm_nyitva = 0;
    radio_keretek = keret_db;
    int vege_kert = !radio_be || radio_szunet || gen != radio_gen;
    if (!vege_kert) { radio_allapotba("hiba", hiba); radio_ujra++; }
    pthread_mutex_unlock(&sz_mu);
    pot_frissit(0);
    if (!vege_kert) {
      LOG("radio (%s): %s - ujrakapcsolodas", nev, hiba);
      varakozas = varakozas ? (varakozas * 2 > 30 ? 30 : varakozas * 2) : 2;
    }
  }
  return NULL;
}

// ------------------------------------------------------------------ allapot (a fo szal es a HTTP kozos)
static long long indult_ms;
static volatile sig_atomic_t vege;

static int nev_jo(const char *f) {
  size_t n = strlen(f);
  if (n < 5 || n > 60 || f[0] == '.' || strcasecmp(f + n - 4, ".wav")) return 0;
  for (size_t i = 0; i < n; i++)
    if (!isalnum((unsigned char)f[i]) && f[i] != '_' && f[i] != '-' && f[i] != '.') return 0;
  return 1;
}

// 0.4: riasztasnal a zonak sajat wav-jai egymas utan (a wav_zona minta szerint); ha egy zonae nincs meg, vagy nincs zona
// (pl. panik): az altalanos (wav_riasztas). Egy-egy fajl tobbszor nem kerul be.
static void inditas(int ev) {
  lj_fdb = 0;
  if (ev == EV_RIASZTAS && riasztas_zm) {
    int alt = 0;
    for (int z = 1; z <= 8 && lj_fdb < LJ_FDB; z++) {
      if (!(riasztas_zm & (1 << (z - 1)))) continue;
      char f[64], fn[256];
      snprintf(f, sizeof f, K.wav_zona, z);
      snprintf(fn, sizeof fn, "%s/%s", K.wavdir, f);
      if (!access(fn, R_OK)) snprintf(lj_fajl[lj_fdb++], sizeof lj_fajl[0], "%s", fn);
      else if (!alt) { alt = 1; snprintf(lj_fajl[lj_fdb++], sizeof lj_fajl[0], "%s/%s", K.wavdir, K.wav[EV_RIASZTAS]); }
    }
  }
  if (!lj_fdb) {
    if (ev == EV_MONDD) snprintf(lj_fajl[0], sizeof lj_fajl[0], "%s", mondd_fajl);
    else snprintf(lj_fajl[0], sizeof lj_fajl[0], "%s/%s", K.wavdir, K.wav[ev]);
    lj_fdb = 1;
  }
  lj_ai = ev == EV_MONDD && mondd_ai; lj_ai_szm = AI.var_szm; lj_ai_p = AI.var_p;
  if (ev == EV_MONDD) { mondd_ai = 0; HA.mondd_eldob = 0; }
  lj_kert = ev;
  pthread_cond_signal(&lj_cv);
}

// Egy utemezesi lepes (a fo ciklusbol, es a HTTP-valtozas utan azonnal).
static void utemez(void) {
  long long most = ms_most();
  pthread_mutex_lock(&lj_mu);
  int m = ha_lejar(&HA, most);
  for (int ev = 0; ev < EV_DB; ev++)
    if (m & (1 << ev)) LOG("esemeny lejart (%d mp eletjel nelkul): %s", K.eletjel, EV_NEV[ev]);
  if (lj_kesz_ev >= 0) { ha_lejatszva(&HA, lj_kesz_ev, most); lj_kesz_ev = -1; }
  int ed = ha_mondd_eldob(&HA);                         // 0.5: a varakozo AI-bemondas esemeny alatt elveszik
  if (ed >= 0 && mondd_ai) {
    unlink(mondd_fajl); mondd_ai = 0;
    ai_ered("elveszett: %s", EV_NEV[ed]);
    LOG("AI-bemondas (%s): elveszett (%s)", AI.id, EV_NEV[ed]);
  }
  int jatszik = lj_kert >= 0 ? lj_kert : lj_ev, megsz;
  int k = ha_kovetkezo(&HA, most, jatszik, &megsz);
  if (megsz) lj_allj = 1;
  else if (k >= 0) {
    if (k == EV_MONDD) HA.mondd_var = 0;
    inditas(k);
  }
  pthread_mutex_unlock(&lj_mu);
}

// ------------------------------------------------------------------ HTTP
static void kuld(int c, const char *s, size_t n) {
  while (n) { ssize_t k = send(c, s, n, MSG_NOSIGNAL); if (k <= 0) return; s += k; n -= (size_t)k; }
}
static void valasz(int c, int kod, const char *tipus, const char *torzs) {
  const char *szoveg = kod == 200 ? "OK" : kod == 400 ? "Bad Request" : kod == 401 ? "Unauthorized" :
                       kod == 404 ? "Not Found" : kod == 409 ? "Conflict" : kod == 413 ? "Payload Too Large" : "Internal Server Error";
  char h[256];
  int n = snprintf(h, sizeof h, "HTTP/1.0 %d %s\r\nContent-Type: %s; charset=utf-8\r\nContent-Length: %zu\r\n"
                   "Cache-Control: no-store\r\nConnection: close\r\n\r\n", kod, szoveg, tipus, strlen(torzs));
  kuld(c, h, (size_t)n); kuld(c, torzs, strlen(torzs));
}
static void hiba_json(int c, int kod, const char *uz) {
  char b[300], e[200]; json_sz(e, sizeof e, uz);
  snprintf(b, sizeof b, "{\"ok\":false,\"hiba\":\"%s\"}\n", e); valasz(c, kod, "application/json", b);
}
static void ok_json(int c) { valasz(c, 200, "application/json", "{\"ok\":true}\n"); }

static int hexe(int c) { return isdigit(c) ? c - '0' : (tolower(c) - 'a' + 10); }
// A query-bol a `kulcs` erteke (URL-dekodolva); 1 = megvan.
static int param(const char *q, const char *kulcs, char *ki, size_t n) {
  size_t kl = strlen(kulcs);
  for (const char *p = q; p && *p; ) {
    const char *amp = strchr(p, '&');
    if (!strncmp(p, kulcs, kl) && p[kl] == '=') {
      const char *v = p + kl + 1, *e = amp ? amp : v + strlen(v);
      size_t j = 0;
      while (v < e && j + 1 < n) {
        if (*v == '%' && v + 2 < e && isxdigit((unsigned char)v[1]) && isxdigit((unsigned char)v[2])) {
          ki[j++] = (char)(hexe(v[1]) * 16 + hexe(v[2])); v += 3;
        } else { ki[j++] = *v == '+' ? ' ' : *v; v++; }
      }
      ki[j] = 0;
      return 1;
    }
    p = amp ? amp + 1 : NULL;
  }
  if (n) ki[0] = 0;
  return 0;
}
// egesz szam parameter: 1 = megvan es ervenyes
static int param_szam(const char *q, const char *kulcs, int min, int max, int *ki) {
  char b[16], *e;
  if (!param(q, kulcs, b, sizeof b) || !b[0]) return 0;
  long v = strtol(b, &e, 10);
  if (*e || v < min || v > max) return -1;
  *ki = (int)v;
  return 1;
}

static int token_jo(const char *q) {
  if (!K.token[0]) return 0;
  char t[80];
  if (!param(q, "k", t, sizeof t)) return 0;
  size_t a = strlen(t), b = strlen(K.token);
  int d = (int)(a ^ b);
  for (size_t i = 0; i < b; i++) d |= (unsigned char)K.token[i] ^ (unsigned char)(i < a ? t[i] : 0);
  return d == 0;
}

static void h_allapot(int c, const char *q) {
  char f[4]; param(q, "f", f, sizeof f);
  static char b[6144]; int n = 0;
  long long most = ms_most();
  pthread_mutex_lock(&lj_mu);
  int szol = lj_ev, esem = 0;
  for (int ev = 0; ev < EV_DB; ev++) if (HA.aktiv[ev]) esem |= 1 << ev;
  int ldb = lj_db, lh = lj_hibak, mv = HA.mondd_var;
  char aid[24], aer[160]; snprintf(aid, sizeof aid, "%s", AI.id); snprintf(aer, sizeof aer, "%s", AI.ered);
  char lhs[128]; snprintf(lhs, sizeof lhs, "%s", lj_hibak ? lj_utolso_hiba : "");
  long long fris[EV_DB]; for (int ev = 0; ev < EV_DB; ev++) fris[ev] = HA.aktiv[ev] ? (most - HA.frissitve[ev]) / 1000 : -1;
  pthread_mutex_unlock(&lj_mu);
  pthread_mutex_lock(&sz_mu);
  const char *anev = (radio_allomas >= 0 && radio_allomas < aldb) ? AL[radio_allomas].nev : "";
  if (!strcmp(f, "t")) {
    // a fo panelnek: kulcs=ertek sorok (sz<i>=be,hangero,nev)
    n += snprintf(b + n, sizeof b - n, "v=%s\nszv=%s\nuzem=%lld\nesem=%d\nrz=%d\nszol=%s\nrb=%d\nra=%d\nrn=%s\nrs=%s\nrk=%d\nrh=%s\naldb=%d\nszdb=%d\n",
                  HANGD_VERZIO, sz_verzio, (most - indult_ms) / 1000, esem, riasztas_zm, szol >= 0 ? EV_NEV[szol] : "-", radio_be,
                  radio_allomas, anev, radio_allapot, radio_kbps, radio_hiba, aldb, szdb);
    for (int i = 0; i < szdb; i++) n += snprintf(b + n, sizeof b - n, "sz%d=%d,%d\n", i, SZ[i].be, SZ[i].rad);
    for (int i = 0; i < aldb; i++) n += snprintf(b + n, sizeof b - n, "al%d=%s\n", i, AL[i].nev);
    n += snprintf(b + n, sizeof b - n, "i2c=%d\nmi=%s\nme=%s\n", i2c_hibak, aid, aer);
    pthread_mutex_unlock(&sz_mu);
    valasz(c, 200, "text/plain", b);
    return;
  }
  char e1[200], e2[100], e3[150];
  n += snprintf(b + n, sizeof b - n, "{\"ok\":true,\"verzio\":\"%s\",\"uzemido\":%lld,\"esemeny\":{", HANGD_VERZIO, (most - indult_ms) / 1000);
  for (int ev = 0; ev < EV_DB; ev++)
    n += snprintf(b + n, sizeof b - n, "%s\"%s\":{\"aktiv\":%d,\"frissitve_mp\":%lld}", ev ? "," : "", EV_NEV[ev], (esem >> ev) & 1, fris[ev]);
  json_sz(e1, sizeof e1, lhs);
  n += snprintf(b + n, sizeof b - n, "},\"riasztas_zonak\":%d,\"szol\":\"%s\",\"mondd_var\":%d,\"lejatszas\":%d,\"lejatszasi_hiba\":%d,"
                "\"utolso_lejatszasi_hiba\":\"%s\",", riasztas_zm, szol >= 0 ? EV_NEV[szol] : "", mv, ldb, lh, e1);
  json_sz(e2, sizeof e2, anev); json_sz(e3, sizeof e3, radio_hiba);
  n += snprintf(b + n, sizeof b - n, "\"radio\":{\"be\":%d,\"allomas\":%d,\"nev\":\"%s\",\"allapot\":\"%s\",\"hiba\":\"%s\","
                "\"kbps\":%d,\"hz\":%d,\"keretek\":%lld,\"ujrakapcsolodas\":%d},\"szobak_verzio\":\"%s\",\"szobak\":[",
                radio_be, radio_allomas, e2, radio_allapot, e3, radio_kbps, radio_frekv, radio_keretek, radio_ujra, sz_verzio);
  for (int i = 0; i < szdb; i++) {
    json_sz(e2, sizeof e2, SZ[i].nev);
    n += snprintf(b + n, sizeof b - n, "%s{\"nev\":\"%s\",\"be\":%d,\"v\":%d,\"bemondas\":%d}", i ? "," : "", e2, SZ[i].be, SZ[i].rad, SZ[i].bem);
  }
  pthread_mutex_unlock(&sz_mu);
  { char e4[200]; json_sz(e4, sizeof e4, aer); json_sz(e2, sizeof e2, aid);
    n += snprintf(b + n, sizeof b - n, "],\"ai_bemondas\":{\"id\":\"%s\",\"allapot\":\"%s\"", e2, e4); }
  n += snprintf(b + n, sizeof b - n, "},\"i2c_hiba\":%d,\"utolso_i2c_hiba\":\"%s\",\"ismetles\":%d,\"eletjel\":%d}\n",
                i2c_hibak, i2c_utolso, K.ismetles, K.eletjel);
  valasz(c, 200, "application/json", b);
}

static int ev_nevbol(const char *s) {
  for (int ev = 0; ev < EV_DB; ev++) if (!strcmp(s, EV_NEV[ev])) return ev;
  return -1;
}

static void h_esemeny(int c, const char *q) {
  char t[16], a[4];
  param(q, "t", t, sizeof t); param(q, "a", a, sizeof a);
  int ev = ev_nevbol(t);
  if (ev < 0 || (strcmp(a, "0") && strcmp(a, "1"))) { hiba_json(c, 400, "t=tuz|riasztas|ablak, a=0|1"); return; }
  int z = -1, rz = param_szam(q, "z", 0, 255, &z);     // 0.4: riasztasnal a zonak bitmaszkja
  if (rz < 0) { hiba_json(c, 400, "z=0-255 (a zonak bitmaszkja)"); return; }
  pthread_mutex_lock(&lj_mu);
  int r = ha_esemeny(&HA, ev, a[0] == '1', ms_most());
  if (ev == EV_RIASZTAS && a[0] == '1' && rz > 0 && z != riasztas_zm) {
    riasztas_zm = z;
    if (r != 1) { LOG("riasztas: a zonak valtoztak (%d)", z); HA.utolso[ev] = ms_most() - HA.ismetles_ms; }   // azonnal az uj szoveg
  }
  if (ev == EV_RIASZTAS && a[0] == '1' && rz == 0 && r == 1) riasztas_zm = 0;
  pthread_mutex_unlock(&lj_mu);
  if (r == 1) LOG("esemeny BE: %s%s", EV_NEV[ev], ev == EV_RIASZTAS && riasztas_zm ? " (zonak)" : "");
  else if (r == 2) LOG("esemeny KI: %s", EV_NEV[ev]);
  utemez();
  ok_json(c);
}

// 0.5: AI-bemondas - a letoltes kulon szalon (a HTTP-kiszolgalo es az utemezes ne alljon), a tmpdir-be, egyedi nevvel (a most
// szolo fajlt ne irja felul). Siker utan varakozo mondd lesz (eldobhato: esemeny alatt elveszik); egy korabbi, meg nem szolt
// AI-bemondast lecserel.
typedef struct { char url[320], id[24]; int szm, p, sorsz; } AiKeres;
static void *ai_letolt_szal(void *x) {
  AiKeres *kr = x;
  char hiba[160] = "", fn[300], ideig[310], tipus[64];
  static char marad[4097];   // egyszerre csak egy letoltes fut (AI.letolt)
  snprintf(fn, sizeof fn, "%s/hangd_ai_%d.wav", K.tmpdir, kr->sorsz);
  snprintf(ideig, sizeof ideig, "%s.uj", fn);
  Kapcs k; memset(&k, 0, sizeof k); k.fd = -1;
  int mdb = 0, h = 0; long db = 0; FILE *o = NULL;
  if (http_get(&k, kr->url, tipus, sizeof tipus, marad, &mdb, hiba, sizeof hiba)) h = 1;
  else if (!(o = fopen(ideig, "wb"))) { snprintf(hiba, sizeof hiba, "nem irhato: %s", ideig); h = 1; }
  else {
    if (mdb && fwrite(marad, 1, (size_t)mdb, o) != (size_t)mdb) { snprintf(hiba, sizeof hiba, "iras hiba"); h = 1; }
    db = mdb;
    char b[8192];
    while (!h) {
      int n = kapcs_olvas(&k, b, sizeof b);
      if (n == 0) break;
      if (n < 0) { snprintf(hiba, sizeof hiba, "a letoltes megszakadt"); h = 1; break; }
      db += n;
      if (db > AI_MAX) { snprintf(hiba, sizeof hiba, "tul nagy (max 3 MB)"); h = 1; break; }
      if (fwrite(b, 1, (size_t)n, o) != (size_t)n) { snprintf(hiba, sizeof hiba, "iras hiba (tele?)"); h = 1; }
    }
  }
  if (o && fclose(o) && !h) { snprintf(hiba, sizeof hiba, "iras hiba (tele?)"); h = 1; }
  kapcs_zar(&k);
  if (!h) {
    FILE *e = fopen(ideig, "rb"); WavFej w;
    int jo = e && !wav_fej(e, &w) && wav_jo(&w);
    if (e) fclose(e);
    if (!jo) { snprintf(hiba, sizeof hiba, "nem 16 bites PCM wav (%ld bajt)", db); h = 1; }
  }
  if (!h && rename(ideig, fn)) { snprintf(hiba, sizeof hiba, "atnevezes: %s", strerror(errno)); h = 1; }
  if (h) unlink(ideig);
  pthread_mutex_lock(&lj_mu);
  AI.letolt = 0;
  int ev = ha_legfontosabb(&HA);
  if (h) ai_ered("hiba: %s", hiba);
  else if (ev >= 0) { unlink(fn); ai_ered("elveszett: %s", EV_NEV[ev]); }
  else {
    if (HA.mondd_var && mondd_ai) { unlink(mondd_fajl); LOG("AI-bemondas: a korabbi, meg nem szolt bemondas lecserelve"); }
    snprintf(mondd_fajl, sizeof mondd_fajl, "%s", fn);
    mondd_ai = 1; HA.mondd_eldob = 1; HA.mondd_var = 1;
    AI.var_szm = kr->szm; AI.var_p = kr->p;
    ai_ered("var");
  }
  char er[160]; snprintf(er, sizeof er, "%s", AI.ered);
  pthread_mutex_unlock(&lj_mu);
  LOG("AI-bemondas (%s): %s%s", kr->id, h ? "" : "letoltve, ", er);
  free(kr);
  return NULL;
}

static void h_mondd_ai(int c, const char *q, const char *u) {
  int szm = -1, p = -1;
  int rs = param_szam(q, "sz", 1, 255, &szm), rp = param_szam(q, "p", 0, 256, &p);
  char id[24]; param(q, "i", id, sizeof id);
  int id_jo = 1;
  for (const char *x = id; *x; x++) if (!isalnum((unsigned char)*x) && *x != '-' && *x != '_') id_jo = 0;
  if (strlen(u) >= 300 || (strncasecmp(u, "http://", 7) && strncasecmp(u, "https://", 8)) || rs < 0 || rp < 0 || !id_jo) {
    hiba_json(c, 400, "u=<http(s)://...wav>[&sz=1-255][&p=0-256][&i=<azonosito>]"); return;
  }
  pthread_mutex_lock(&lj_mu);
  int ev = ha_legfontosabb(&HA);
  if (ev >= 0) {
    snprintf(AI.id, sizeof AI.id, "%s", id); ai_ered("elveszett: %s", EV_NEV[ev]);
    pthread_mutex_unlock(&lj_mu);
    LOG("AI-bemondas (%s): elveszett (szol: %s)", id, EV_NEV[ev]);
    char b[80]; snprintf(b, sizeof b, "esemeny szol: %s - az AI-bemondas elveszett", EV_NEV[ev]);
    hiba_json(c, 409, b); return;
  }
  if (AI.letolt) { pthread_mutex_unlock(&lj_mu); hiba_json(c, 409, "egy AI-bemondas mar letoltodik"); return; }
  AiKeres *kr = calloc(1, sizeof *kr);
  if (!kr) { pthread_mutex_unlock(&lj_mu); hiba_json(c, 500, "memoria"); return; }
  snprintf(kr->url, sizeof kr->url, "%s", u); snprintf(kr->id, sizeof kr->id, "%s", id);
  kr->szm = szm; kr->p = p; kr->sorsz = ++AI.sorsz;
  AI.letolt = 1; snprintf(AI.id, sizeof AI.id, "%s", id); ai_ered("letoltes");
  pthread_t t;
  if (pthread_create(&t, NULL, ai_letolt_szal, kr)) {
    AI.letolt = 0; ai_ered("hiba: szal"); pthread_mutex_unlock(&lj_mu); free(kr); hiba_json(c, 500, "szal"); return;
  }
  pthread_detach(t);
  pthread_mutex_unlock(&lj_mu);
  LOG("AI-bemondas kerve (%s): szobak %d, hangero %d", id, szm, p);
  ok_json(c);
}

static void h_mondd(int c, const char *q) {
  char f[80], u[320];
  if (param(q, "u", u, sizeof u)) { h_mondd_ai(c, q, u); return; }
  param(q, "f", f, sizeof f);
  if (!nev_jo(f)) { hiba_json(c, 400, "f=<fajlnev.wav> (betu, szam, _ - .)"); return; }
  char fn[256]; snprintf(fn, sizeof fn, "%s/%s", K.wavdir, f);
  if (access(fn, R_OK)) { hiba_json(c, 404, "nincs ilyen wav"); return; }
  pthread_mutex_lock(&lj_mu);
  if (HA.mondd_var && mondd_ai) { unlink(mondd_fajl); ai_ered("elveszett: masik bemondas"); }
  snprintf(mondd_fajl, sizeof mondd_fajl, "%s", fn);
  mondd_ai = 0; HA.mondd_eldob = 0;
  HA.mondd_var = 1;
  pthread_mutex_unlock(&lj_mu);
  LOG("bemondas kerve: %s", f);
  utemez();
  ok_json(c);
}

static void h_csend(int c) {
  pthread_mutex_lock(&lj_mu);
  for (int ev = 0; ev < EV_DB; ev++) HA.aktiv[ev] = 0;
  if (HA.mondd_var && mondd_ai) { unlink(mondd_fajl); mondd_ai = 0; ai_ered("elveszett: csend"); }
  HA.mondd_var = 0; HA.mondd_eldob = 0;
  if (lj_ev >= 0) lj_allj = 1;
  pthread_mutex_unlock(&lj_mu);
  LOG("csend: minden esemeny ki");
  ok_json(c);
}

static void h_radio(int c, const char *q) {
  int be = -1, a = -1;
  int rb = param_szam(q, "be", 0, 1, &be), ra = param_szam(q, "a", 0, AL_MAX - 1, &a);
  if (rb < 0 || ra < 0 || (!rb && !ra)) { hiba_json(c, 400, "be=0|1 es/vagy a=<adosorszam>"); return; }
  pthread_mutex_lock(&sz_mu);
  if (ra > 0 && a >= aldb) { pthread_mutex_unlock(&sz_mu); hiba_json(c, 400, "nincs ilyen ado"); return; }
  int valt = 0;
  if (ra > 0 && a != radio_allomas) { radio_allomas = a; valt = 1; }
  if (rb > 0 && be != radio_be) { radio_be = be; valt = 1; }
  if (valt) {
    radio_gen++; radio_ujra = 0; radio_hiba[0] = 0;
    if (radio_be) radio_allapotba("kapcsolodik", "");
    pthread_cond_broadcast(&radio_cv);
    radio_mentes_kell();
  }
  int rbe = radio_be, ral = radio_allomas;
  const char *n = ral < aldb ? AL[ral].nev : "?";
  char nev[48]; snprintf(nev, sizeof nev, "%s", n);
  pthread_mutex_unlock(&sz_mu);
  if (valt) LOG("radio %s: %s", rbe ? "BE" : "KI", nev);
  pot_frissit(0);
  ok_json(c);
}

static void h_szoba(int c, const char *q) {
  int n = -1, be = -1, v = -1;
  int rn = param_szam(q, "n", 0, SZ_MAX - 1, &n), rb = param_szam(q, "be", 0, 1, &be), rv = param_szam(q, "v", 0, 256, &v);
  if (rn <= 0 || rb < 0 || rv < 0 || (!rb && !rv)) { hiba_json(c, 400, "n=<szoba>&be=0|1&v=0-256"); return; }
  pthread_mutex_lock(&sz_mu);
  if (n >= szdb) { pthread_mutex_unlock(&sz_mu); hiba_json(c, 400, "nincs ilyen szoba"); return; }
  if (rb > 0) SZ[n].be = be;
  if (rv > 0) SZ[n].rad = v;
  radio_mentes_kell();
  pthread_mutex_unlock(&sz_mu);
  pot_frissit(0);
  ok_json(c);
}

static void h_hangero(int c) {
  static char b[4096]; int n = snprintf(b, sizeof b, "{\"ok\":true,\"szobak\":[");
  pthread_mutex_lock(&i2c_mu); pthread_mutex_lock(&sz_mu);
  for (int i = 0; i < szdb && n < (int)sizeof b - 400; i++) {
    char e[100]; json_sz(e, sizeof e, SZ[i].nev);
    n += snprintf(b + n, sizeof b - n, "%s{\"n\":%d,\"nev\":\"%s\",\"csatornak\":[", i ? "," : "", i, e);
    for (int k = 0; k < SZ[i].db; k++) {
      int w = mcp_olvas(SZ[i].cim[k], CS_REG[SZ[i].cs[k]]), t = mcp_olvas(SZ[i].cim[k], tcon_reg(SZ[i].cs[k]));
      n += snprintf(b + n, sizeof b - n, "%s{\"cim\":\"0x%02x\",\"csuszka\":%d,\"allas\":%d,\"a_bekotve\":%d}", k ? "," : "",
                    SZ[i].cim[k], SZ[i].cs[k], w, t < 0 ? -1 : !!(t & tcon_a_bit(SZ[i].cs[k])));
    }
    n += snprintf(b + n, sizeof b - n, "]}");
  }
  n += snprintf(b + n, sizeof b - n, "],\"egyeb\":[");
  int elso = 1;
  for (int cim = 0x2C; cim <= 0x2F; cim++) {
    int hasznalt = 0;
    for (int i = 0; i < szdb; i++) for (int k = 0; k < SZ[i].db; k++) if (SZ[i].cim[k] == cim) hasznalt = 1;
    if (hasznalt || mcp_olvas_csendes(cim, 0) < 0) continue;
    n += snprintf(b + n, sizeof b - n, "%s{\"cim\":\"0x%02x\",\"allas\":[%d,%d,%d,%d],\"tcon\":[%d,%d]}", elso ? "" : ",", cim,
                  mcp_olvas(cim, 0), mcp_olvas(cim, 1), mcp_olvas(cim, 6), mcp_olvas(cim, 7), mcp_olvas(cim, 4) & 0xFF, mcp_olvas(cim, 0x0A) & 0xFF);
    elso = 0;
  }
  pthread_mutex_unlock(&sz_mu); pthread_mutex_unlock(&i2c_mu);
  snprintf(b + n, sizeof b - n, "]}\n");
  valasz(c, 200, "application/json", b);
}

static void h_naplo(int c) {
  static char b[NAPLO_DB * 202];
  int n = 0;
  pthread_mutex_lock(&naplo_mu);
  int db = naplo_ossz < NAPLO_DB ? naplo_ossz : NAPLO_DB;
  for (int i = 0; i < db; i++) {
    int j = (naplo_fej - db + i + NAPLO_DB) % NAPLO_DB;
    n += snprintf(b + n, sizeof b - n, "%s\n", naplo[j]);
  }
  pthread_mutex_unlock(&naplo_mu);
  b[n] = 0;
  valasz(c, 200, "text/plain", b);
}

// POST-torzs beolvasasa a memoriaba (max `max` bajt). NULL: hiba (a valasz mar elment).
static char *torzs_olvas(int c, const char *test, size_t testdb, long hossz, long max) {
  if (hossz < 0) { hiba_json(c, 400, "hianyzik a Content-Length"); return NULL; }
  if (hossz > max) { hiba_json(c, 413, "tul nagy"); return NULL; }
  char *b = malloc((size_t)hossz + 1);
  long kesz = testdb > (size_t)hossz ? hossz : (long)testdb;
  memcpy(b, test, (size_t)kesz);
  while (kesz < hossz) {
    ssize_t k = recv(c, b + kesz, (size_t)(hossz - kesz), 0);
    if (k <= 0) { free(b); hiba_json(c, 400, "megszakadt a feltoltes"); return NULL; }
    kesz += k;
  }
  b[hossz] = 0;
  return b;
}

static void h_szobak_post(int c, const char *q, const char *test, size_t testdb, long hossz) {
  char v[32]; param(q, "v", v, sizeof v);
  char *b = torzs_olvas(c, test, testdb, hossz, 8192);
  if (!b) return;
  Szoba t[SZ_MAX]; char fv[32], h[128];
  int db = szobak_ertelmez(b, t, fv, sizeof fv, h, sizeof h);
  free(b);
  if (db < 0) { LOG("szobatabla elutasitva: %s", h); hiba_json(c, 400, h); return; }
  if (!v[0]) snprintf(v, sizeof v, "%s", fv);
  szobak_atvesz(t, db, v);
  char sz[4096];
  pthread_mutex_lock(&sz_mu); szobak_szovegbe(sz, sizeof sz); pthread_mutex_unlock(&sz_mu);
  char fn[200]; snprintf(fn, sizeof fn, "%s/szobak.txt", K.adat);
  char *regi = fajl_olvas(fn, 8192);
  int valtozott = !regi || strcmp(regi, sz);
  free(regi);
  if (valtozott) { mkdir(K.adat, 0755); fajl_ir(fn, sz); LOG("uj szobatabla: %d szoba (verzio %s)", db, v); }
  pot_tabla_utan();
  ok_json(c);
}

static void h_szobak_get(int c) {
  char sz[4096];
  pthread_mutex_lock(&sz_mu); szobak_szovegbe(sz, sizeof sz); pthread_mutex_unlock(&sz_mu);
  valasz(c, 200, "text/plain", sz);
}

static void h_allomasok_get(int c) {
  static char b[4096]; int n = snprintf(b, sizeof b, "{\"ok\":true,\"allomasok\":[");
  pthread_mutex_lock(&sz_mu);
  for (int i = 0; i < aldb; i++) {
    char e1[100], e2[300]; json_sz(e1, sizeof e1, AL[i].nev); json_sz(e2, sizeof e2, AL[i].url);
    n += snprintf(b + n, sizeof b - n, "%s{\"n\":%d,\"nev\":\"%s\",\"url\":\"%s\"}", i ? "," : "", i, e1, e2);
  }
  pthread_mutex_unlock(&sz_mu);
  snprintf(b + n, sizeof b - n, "]}\n");
  valasz(c, 200, "application/json", b);
}

static void h_allomasok_post(int c, const char *test, size_t testdb, long hossz) {
  char *b = torzs_olvas(c, test, testdb, hossz, 8192);
  if (!b) return;
  Allomas t[AL_MAX]; int db = 0, sor = 0; char h[96] = "";
  for (char *s = strtok(b, "\n"); s; s = strtok(NULL, "\n")) {
    sor++;
    s = trim(s);
    if (!*s || *s == '#') continue;
    char *v = strchr(s, ';');
    if (!v) { snprintf(h, sizeof h, "%d. sor: nev;url", sor); break; }
    *v = 0;
    char *nev = trim(s), *url = trim(v + 1);
    Url u;
    if (!*nev || strlen(nev) >= sizeof t[0].nev) { snprintf(h, sizeof h, "%d. sor: a nev 1-47 bajt", sor); break; }
    if (strlen(url) >= sizeof t[0].url || url_bont(url, &u)) { snprintf(h, sizeof h, "%d. sor: http(s)://... (max 219 bajt)", sor); break; }
    if (db >= AL_MAX) { snprintf(h, sizeof h, "max %d ado", AL_MAX); break; }
    snprintf(t[db].nev, sizeof t[0].nev, "%s", nev);
    snprintf(t[db].url, sizeof t[0].url, "%s", url);
    db++;
  }
  free(b);
  if (h[0]) { hiba_json(c, 400, h); return; }
  char sz[4096]; int n = 0;
  for (int i = 0; i < db; i++) n += snprintf(sz + n, sizeof sz - n, "%s;%s\n", t[i].nev, t[i].url);
  sz[n] = 0;
  mkdir(K.adat, 0755);
  char fn[200]; snprintf(fn, sizeof fn, "%s/allomasok.txt", K.adat);
  if (fajl_ir(fn, sz)) { hiba_json(c, 500, "iras hiba"); return; }
  pthread_mutex_lock(&sz_mu);
  int regi_url_valt = radio_allomas >= db || (radio_allomas < aldb && strcmp(AL[radio_allomas].url, t[radio_allomas].url));
  memcpy(AL, t, sizeof(Allomas) * db);
  aldb = db;
  if (regi_url_valt) { radio_gen++; pthread_cond_broadcast(&radio_cv); }
  pthread_mutex_unlock(&sz_mu);
  LOG("uj adolista: %d ado", db);
  ok_json(c);
}

#define FELTOLT_MAX (4L * 1024 * 1024)
static void h_feltolt(int c, const char *q, const char *test, size_t testdb, long hossz) {
  char f[80];
  param(q, "f", f, sizeof f);
  if (!nev_jo(f)) { hiba_json(c, 400, "f=<fajlnev.wav> (betu, szam, _ - .)"); return; }
  if (hossz <= 44) { hiba_json(c, 400, "hianyzik a Content-Length vagy ures"); return; }
  if (hossz > FELTOLT_MAX) { hiba_json(c, 413, "tul nagy (max 4 MB)"); return; }
  mkdir(K.wavdir, 0755);
  char fn[256], ideig[272];
  snprintf(fn, sizeof fn, "%s/%s", K.wavdir, f);
  snprintf(ideig, sizeof ideig, "%s.uj", fn);
  FILE *o = fopen(ideig, "wb");
  if (!o) { hiba_json(c, 500, "nem irhato"); return; }
  long kesz = 0; int hiba = 0;
  if (testdb) { size_t m = testdb > (size_t)hossz ? (size_t)hossz : testdb; if (fwrite(test, 1, m, o) != m) hiba = 1; kesz = (long)m; }
  char buf[4096];
  while (!hiba && kesz < hossz) {
    ssize_t k = recv(c, buf, (size_t)(hossz - kesz) < sizeof buf ? (size_t)(hossz - kesz) : sizeof buf, 0);
    if (k <= 0) { hiba = 2; break; }
    if (fwrite(buf, 1, (size_t)k, o) != (size_t)k) hiba = 1;
    kesz += k;
  }
  if (fclose(o)) hiba = 1;
  if (hiba) { unlink(ideig); hiba_json(c, hiba == 2 ? 400 : 500, hiba == 2 ? "megszakadt a feltoltes" : "iras hiba (tele?)"); return; }
  FILE *ell = fopen(ideig, "rb"); WavFej w; int jo = ell && !wav_fej(ell, &w) && wav_jo(&w);
  if (ell) fclose(ell);
  if (!jo) { unlink(ideig); hiba_json(c, 400, "nem 16 bites PCM wav"); return; }
  if (rename(ideig, fn)) { unlink(ideig); hiba_json(c, 500, "atnevezes hiba"); return; }
  LOG("feltoltve: %s (%ld bajt, %d Hz, %d csatorna)", f, hossz, w.rate, w.ch);
  ok_json(c);
}

static void kapcsolat(int c) {
  struct timeval tv = { 5, 0 };
  setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
  setsockopt(c, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
  char h[4097]; size_t n = 0; char *fej_vege = NULL;
  while (n < sizeof h - 1) {
    ssize_t k = recv(c, h + n, sizeof h - 1 - n, 0);
    if (k <= 0) return;
    n += (size_t)k; h[n] = 0;
    if ((fej_vege = strstr(h, "\r\n\r\n"))) break;
  }
  if (!fej_vege) { hiba_json(c, 400, "tul hosszu fejlec"); return; }
  char modszer[8], ut[1024];
  if (sscanf(h, "%7s %1023s", modszer, ut) != 2) { hiba_json(c, 400, "hibas keres"); return; }
  char *q = strchr(ut, '?');
  if (q) *q++ = 0; else q = (char *)"";
  long hossz = -1;
  for (char *s = h; s && s < fej_vege; s = strstr(s, "\r\n")) {
    if (*s == '\r') s += 2;
    if (!strncasecmp(s, "Content-Length:", 15)) hossz = atol(s + 15);
  }
  if (!token_jo(q)) { LOG("elutasitva (token): %s %s", modszer, ut); hiba_json(c, 401, "token"); return; }
  int get = !strcmp(modszer, "GET"), post = !strcmp(modszer, "POST");
  const char *test = fej_vege + 4; size_t testdb = n - (size_t)(fej_vege + 4 - h);
  if (get && !strcmp(ut, "/allapot")) h_allapot(c, q);
  else if (get && !strcmp(ut, "/esemeny")) h_esemeny(c, q);
  else if (get && !strcmp(ut, "/mondd")) h_mondd(c, q);
  else if (get && !strcmp(ut, "/csend")) h_csend(c);
  else if (get && !strcmp(ut, "/radio")) h_radio(c, q);
  else if (get && !strcmp(ut, "/szoba")) h_szoba(c, q);
  else if (get && !strcmp(ut, "/szobak")) h_szobak_get(c);
  else if (post && !strcmp(ut, "/szobak")) h_szobak_post(c, q, test, testdb, hossz);
  else if (get && !strcmp(ut, "/allomasok")) h_allomasok_get(c);
  else if (post && !strcmp(ut, "/allomasok")) h_allomasok_post(c, test, testdb, hossz);
  else if (get && !strcmp(ut, "/hangero")) h_hangero(c);
  else if (get && !strcmp(ut, "/naplo")) h_naplo(c);
  else if (post && !strcmp(ut, "/feltolt")) h_feltolt(c, q, test, testdb, hossz);
  else hiba_json(c, 404, "ismeretlen");
}

// ------------------------------------------------------------------ kevero, watchdog, main
static void kevero(void) {
#ifndef HANGD_SIM
  struct mixer *m = mixer_open(K.card);
  if (!m) { LOG("HIBA: a kevero nem nyithato (card %d)", K.card); return; }
  struct { const char *nev; int v; } t[2] = { { "DAC LINEOUT Volume", K.lineout }, { "DAC HPMIX Volume", K.hpmix } };
  for (int i = 0; i < 2; i++) {
    struct mixer_ctl *k = mixer_get_ctl_by_name(m, t[i].nev);
    if (!k || mixer_ctl_set_value(k, 0, t[i].v)) LOG("HIBA: '%s' = %d nem allithato", t[i].nev, t[i].v);
  }
  mixer_close(m);
#endif
  LOG("kevero: LINEOUT %d, HPMIX %d", K.lineout, K.hpmix);
}

static int wd_fd = -1;
static void wd_nyit(void) {
#ifndef HANGD_SIM
  if (!K.watchdog) return;
  wd_fd = open("/dev/watchdog", O_WRONLY);
  if (wd_fd < 0) { LOG("HIBA: /dev/watchdog (%s)", strerror(errno)); return; }
  int t = 30; ioctl(wd_fd, WDIOC_SETTIMEOUT, &t);
  LOG("watchdog be (%d mp)", t);
#endif
}
static void wd_rug(void) { if (wd_fd >= 0 && write(wd_fd, "1", 1) < 0) {} }
static void wd_zar(void) { if (wd_fd >= 0) { if (write(wd_fd, "V", 1) < 0) {} close(wd_fd); wd_fd = -1; } }

static void jel(int s) { (void)s; vege = 1; }

int main(int argc, char **argv) {
  const char *cfg = "/userdata/hangd/hangd.conf";
  for (int i = 1; i < argc; i++) {
    if (!strcmp(argv[i], "-c") && i + 1 < argc) cfg = argv[++i];
    else if (!strcmp(argv[i], "-v")) { printf("hangd %s\n", HANGD_VERZIO); return 0; }
    else { fprintf(stderr, "hasznalat: hangd [-c config] [-v]\n"); return 2; }
  }
  k_alap();
  if (k_olvas(cfg) < 0) return 1;
  if (K.syslog_be) openlog("hangd", 0, LOG_DAEMON);
  LOG("hangd %s indul: port %d, I2C-%d, wav: %s, adat: %s", HANGD_VERZIO, K.port, K.i2c_bus, K.wavdir, K.adat);

  signal(SIGPIPE, SIG_IGN);
  signal(SIGTERM, jel);
  signal(SIGINT, jel);

  indult_ms = ms_most();
  ha_init(&HA, (long long)K.ismetles * 1000, (long long)K.eletjel * 1000);
  mkdir(K.adat, 0755);
  szobak_betolt();
  allomasok_betolt();
  radio_betolt();
  if (radio_be) { radio_gen++; LOG("radio: a mentett allapot szerint BE (%d. ado)", radio_allomas); }
  memset(tcon_c, 0xFF, sizeof tcon_c);                // -1: ismeretlen
  i2c_nyit();
  pot_tabla_utan();
  kevero();
  tls_init();

  int s = socket(AF_INET, SOCK_STREAM, 0), igen = 1;
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &igen, sizeof igen);
  struct sockaddr_in a; memset(&a, 0, sizeof a);
  a.sin_family = AF_INET; a.sin_port = htons((uint16_t)K.port); a.sin_addr.s_addr = htonl(INADDR_ANY);
  if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 8)) {
    LOG("HIBA: a %d-es port nem nyithato (%s)", K.port, strerror(errno)); return 1;
  }

  pthread_t t1, t2;
  pthread_create(&t1, NULL, lj_szal, NULL);
  pthread_create(&t2, NULL, radio_szal, NULL);
  wd_nyit();

  while (!vege) {
    struct pollfd p = { s, POLLIN, 0 };
    if (poll(&p, 1, 100) > 0 && (p.revents & POLLIN)) {
      int c = accept(s, NULL, NULL);
      if (c >= 0) { kapcsolat(c); close(c); }
    }
    utemez();
    pthread_mutex_lock(&sz_mu);
    if (radio_mentes_ms && ms_most() >= radio_mentes_ms) { radio_mentes_ms = 0; radio_ment(); }
    pthread_mutex_unlock(&sz_mu);
    wd_rug();
  }

  LOG("hangd leall");
  lj_allj = 1;
  pthread_mutex_lock(&sz_mu);
  if (radio_mentes_ms) radio_ment();
  radio_be = 0; radio_gen++; pthread_cond_broadcast(&radio_cv);
  pthread_mutex_unlock(&sz_mu);
  usleep(300000);
  pthread_mutex_lock(&sz_mu); bemondas_alatt = 0; pthread_mutex_unlock(&sz_mu);
  pot_frissit(1);
  wd_zar();
  return 0;
}
