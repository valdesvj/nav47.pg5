/* dpops.c - NAV47 DP OPS (see dpops.h). Copyright (C) 2026 Victor Valdes - GPL-3.0-or-later. */
#include "dpops.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define D2R 0.017453292519943295f
#define KN  0.514444f                   /* m/s a knot */
#define NSAMP 11                        /* points along the hull for the lee */

const char *const DPO_SIDE[DPS_N] = { "STERN", "STBD", "PORT", "BOW" };

/* a made-up vessel of the Mermaid Asiana's size (95 m x 22 m): three bow tunnels, two azimuths aft. Not her data. */
const char DPO_EXAMPLE_VESSEL[] =
  "# NAV47 DP OPS example: a made-up DP2 vessel, 95 m x 22 m (not any real vessel)\n"
  "name=EXAMPLE DP2 95M\n"
  "lpp=88\nb=22\nt=6.2\n"
  "afw=360\nalw=1250\nxlw=10\n"
  "alc=545\nxlc=0\n"
  "los=92\nxlos=1\nbowdeg=32\n"
  "gen=1,4200\ngen=2,4200\n"
  "# thr=NAME,TYPE,x,y,kW,kN,group,fzFrom,fzTo,OPTS,D,z,Ar,k1\n"
  "thr=BT1,TUN,40,0,880,0,1,0,0,,2.0,2.6\n"
  "thr=BT2,TUN,37.5,0,880,0,2,0,0,,2.0,2.6\n"
  "thr=BT3,TUN,35,0,880,0,1,0,0,,2.0,2.6\n"
  "thr=AZP,AZD,-40,-5,2200,0,1,0,0,,2.8,1.4\n"
  "thr=AZS,AZD,-40,5,2200,0,2,0,0,,2.8,1.4\n";

const char DPO_EXAMPLE_PLAT[] =
  "NAV47 DPOPS 1\n"
  "# an example: a made-up platform\n"
  "PLATFORM EXAMPLE PQ,26.7000,50.5000\n"
  "SIZE 40 30\nORIENT 030\nHEIGHT 45\nSOLID 0\n"
  "FACE AUTO\nSIDE STBD\nPARALLEL 1\nSTANDOFF 10\nTOL 30\nSHELTER 0.3 5\nLOA 95\n"
  "LIM TUN 30\n";

static float wrap(float a) { a = fmodf(a, 360.0f); return a < 0 ? a + 360 : a; }

void dpo_default(DpPlat *p) {
  memset(p, 0, sizeof *p);
  char e[8];
  dpo_parse(DPO_EXAMPLE_PLAT, p, e, sizeof e);
}

static int ieq(const char *a, const char *b) {
  while (*a && *b) if (toupper((unsigned char)*a++) != toupper((unsigned char)*b++)) return 0;
  return !*a && !*b;
}

int dpo_parse(const char *text, DpPlat *p, char *err, int errn) {
  char line[96];
  int ln = 0, have = 0;
  float keep_loa = p->loa;
  memset(p, 0, sizeof *p);
  p->len = 40; p->wid = 30; p->height = 45; p->face = -1; p->standoff = 10; p->mincl = 5; p->tol = 30; p->par = 1; p->smin = 0.3f; p->slen = 5;
  p->loa = keep_loa;
  strcpy(p->name, "PLATFORM");
  err[0] = 0;
  while (*text) {
    int n = 0;
    while (*text && *text != '\n' && n < (int)sizeof line - 1) line[n++] = *text++;
    while (*text && *text != '\n') text++;
    if (*text) text++;
    line[n] = 0;
    ln++;
    char *c = strchr(line, '#');
    if (c) *c = 0;
    while (n > 0 && (line[n - 1] == '\r' || line[n - 1] == ' ' || line[n - 1] == '\t')) line[--n] = 0;
    char *s = line;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) continue;
    char key[16];
    int k = 0;
    while (*s && *s != ' ' && *s != '\t' && k < 15) key[k++] = *s++;
    key[k] = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (ieq(key, "NAV47")) { have = 1; continue; }
    if (ieq(key, "PLATFORM")) {
      char *a = strchr(s, ','), *b = a ? strchr(a + 1, ',') : NULL;
      if (!a || !b) { snprintf(err, (size_t)errn, "line %d: PLATFORM name,lat,lon", ln); return -1; }
      *a = 0;
      snprintf(p->name, sizeof p->name, "%.23s", s);
      p->lat = atof(a + 1); p->lon = atof(b + 1);
    } else if (ieq(key, "SIZE")) {
      if (sscanf(s, "%f %f", &p->len, &p->wid) == 1) p->wid = p->len;   /* SIZE 40: a square */
    } else if (ieq(key, "ORIENT")) p->orient = wrap((float)atof(s));
    else if (ieq(key, "HEIGHT")) p->height = (float)atof(s);
    else if (ieq(key, "SOLID")) p->solid = atoi(s) != 0;
    else if (ieq(key, "FACE")) p->face = ieq(s, "AUTO") ? -1 : atoi(s) & 3;
    else if (ieq(key, "SIDE")) {
      p->side = DPS_STERN;
      for (int i = 0; i < DPS_N; i++) if (ieq(s, DPO_SIDE[i])) p->side = i;
    } else if (ieq(key, "STANDOFF")) p->standoff = (float)atof(s);
    else if (ieq(key, "MINCLEAR")) p->mincl = (float)atof(s);
    else if (ieq(key, "TOL")) p->tol = (float)atof(s);
    else if (ieq(key, "PARALLEL")) p->par = atoi(s) != 0;
    else if (ieq(key, "SHELTER")) sscanf(s, "%f %f", &p->smin, &p->slen);
    else if (ieq(key, "LOA")) p->loa = (float)atof(s);
    else if (ieq(key, "VESSEL")) snprintf(p->vessel, sizeof p->vessel, "%.39s", s);
    else if (ieq(key, "LIM")) {                          /* LIM NAME %, or several on one line: LIM TUN 30, AZD 45 */
      for (char *q = s, *e; q; q = e ? e + 1 : NULL) {
        if ((e = strchr(q, ','))) *e = 0;
        char nm[8] = { 0 };
        float pc = 100;
        if (sscanf(q, " %7s %f", nm, &pc) != 2) { snprintf(err, (size_t)errn, "line %d: LIM NAME %%", ln); return -1; }
        if (p->nlim >= MAX_THR) continue;
        strcpy(p->limname[p->nlim], nm); p->limpct[p->nlim] = pc; p->nlim++;
      }
    } else { snprintf(err, (size_t)errn, "line %d: %s?", ln, key); return -1; }
  }
  if (!have) { snprintf(err, (size_t)errn, "not a NAV47 DPOPS file"); return -1; }
  if (p->len < 1) p->len = 1;
  if (p->wid < 1) p->wid = 1;
  if (p->standoff < 1) p->standoff = 1;
  if (p->tol < 0) p->tol = 0;
  if (p->tol > 90) p->tol = 90;
  if (p->smin < 0) p->smin = 0;
  if (p->smin > 1) p->smin = 1;
  return 0;
}

int dpo_write(const DpPlat *p, char *buf, int n) {
  int k = snprintf(buf, (size_t)n,
    "NAV47 DPOPS 1\nPLATFORM %s,%.5f,%.5f\nSIZE %.1f %.1f\nORIENT %03.0f\nHEIGHT %.0f\nSOLID %d\n",
    p->name, p->lat, p->lon, p->len, p->wid, p->orient, p->height, p->solid);
  if (p->face < 0) k += snprintf(buf + k, (size_t)(n - k), "FACE AUTO\n");
  else k += snprintf(buf + k, (size_t)(n - k), "FACE %d\n", p->face);
  k += snprintf(buf + k, (size_t)(n - k), "SIDE %s\nPARALLEL %d\nSTANDOFF %.1f\nMINCLEAR %.1f\nTOL %.0f\nSHELTER %.2f %.1f\n",
                DPO_SIDE[p->side], p->par, p->standoff, p->mincl, p->tol, p->smin, p->slen);
  if (p->loa > 0) k += snprintf(buf + k, (size_t)(n - k), "LOA %.1f\n", p->loa);
  if (p->vessel[0]) k += snprintf(buf + k, (size_t)(n - k), "VESSEL %s\n", p->vessel);
  for (int i = 0; i < p->nlim; i++) k += snprintf(buf + k, (size_t)(n - k), "LIM %s %.0f\n", p->limname[i], p->limpct[i]);
  return k;
}

/* the LIM lines: types first (TUN AZI AZD PROP, AZ both azimuths), then thrusters by name */
void dpo_limits(const Vessel *v, DpPlat *p) {
  for (int i = 0; i < MAX_THR; i++) p->lim[i] = 1;
  for (int pass = 0; pass < 2; pass++)
    for (int k = 0; k < p->nlim; k++)
      for (int i = 0; i < v->nthr; i++) {
        const Thruster *t = &v->thr[i];
        int ty = ieq(p->limname[k], DP_TYPE[t->type]) || (ieq(p->limname[k], "AZ") && (t->type == T_AZI || t->type == T_AZD));
        if (pass == 0 ? ty : ieq(p->limname[k], t->name)) {
          float f = p->limpct[k] / 100;
          p->lim[i] = f < 0.01f ? 0.01f : f > 1 ? 1 : f;
        }
      }
}

float dpo_tol(const DpPlat *p) { return p->par && (p->side == DPS_STBD || p->side == DPS_PORT) ? 0 : p->tol; }
float dpo_loa(const Vessel *v, const DpPlat *p) { return p->loa > 0 ? p->loa : v->lpp * 1.07f; }

void dpo_waves_auto(DpWx *w) {
  float ms = w->wkn * KN;
  int b = 0;
  while (b < NBF - 1 && DP_TABLE[b + 1].wind <= ms) b++;
  if (b >= NBF - 1) { w->hs = DP_TABLE[NBF - 1].hs; w->tp = DP_TABLE[NBF - 1].tp; return; }
  float a = DP_TABLE[b].wind, c = DP_TABLE[b + 1].wind, f = c > a ? (ms - a) / (c - a) : 0;
  w->hs = DP_TABLE[b].hs + f * (DP_TABLE[b + 1].hs - DP_TABLE[b].hs);
  w->tp = DP_TABLE[b].tp + f * (DP_TABLE[b + 1].tp - DP_TABLE[b].tp);
  if (w->hs <= 0) w->tp = 0;
}

/* ------------------------------------------------------------------ the geometry */
float dpo_face_normal(const DpPlat *p, int face) { return wrap(p->orient + 90.0f * (float)(face & 3)); }
static float face_depth(const DpPlat *p, int face) { return (face & 1) ? p->wid / 2 : p->len / 2; }

/* the heading square to the face for the side that faces it */
static float nominal(const DpPlat *p, int face) {
  static const float add[DPS_N] = { 0, 90, -90, 180 };
  return wrap(dpo_face_normal(p, face) + add[p->side]);
}

int dpo_box(const Vessel *v) { return v->bow >= 80 * D2R; }

static void outline(const Vessel *v, const DpPlat *p, float o[7][2]) {   /* vessel frame: x forward, y starboard */
  float L = dpo_loa(v, p), B = v->b, h = L / 2;
  float ship[7][2] = { { -h, -B / 2 }, { h - 0.18f * L, -B / 2 }, { h - 0.06f * L, -B * 0.3f }, { h, 0 },
                       { h - 0.06f * L, B * 0.3f }, { h - 0.18f * L, B / 2 }, { -h, B / 2 } };
  /* a box (a semisub, a barge: no bow), the same 7 points: the corners and the bow's side in four */
  float box[7][2] = { { -h, -B / 2 }, { h, -B / 2 }, { h, -B / 4 }, { h, 0 }, { h, B / 4 }, { h, B / 2 }, { -h, B / 2 } };
  memcpy(o, dpo_box(v) ? box : ship, sizeof ship);
}

static void to_world(float hdg, float px, float py, float x, float y, float *wx, float *wy) {
  float s = sinf(hdg * D2R), c = cosf(hdg * D2R);
  *wx = px + x * s + y * c;                   /* forward (sin h, cos h), starboard (cos h, -sin h) */
  *wy = py + x * c - y * s;
}

int dpo_place(const Vessel *v, const DpPlat *p, int face, float hdg, float *px, float *py) {
  float nb = dpo_face_normal(p, face) * D2R, nx = sinf(nb), ny = cosf(nb), hd = face_depth(p, face);
  float o[7][2];
  outline(v, p, o);
  /* the working point (the stern, a side's middle, the bow) on the face's centre line */
  float wpx = 0, wpy = 0, L = dpo_loa(v, p);
  switch (p->side) {
    case DPS_STERN: wpx = -L / 2; break;
    case DPS_BOW: wpx = L / 2; break;
    case DPS_STBD: wpy = v->b / 2; break;
    default: wpy = -v->b / 2; break;
  }
  float wx, wy;
  to_world(hdg, 0, 0, wpx, wpy, &wx, &wy);
  /* the working point STANDOFF m off the face, on its centre line; a turned heading: moved out along the centre line
     until no corner is closer than MINCLEAR (the working point then a little further than STANDOFF) */
  float along = wx * ny - wy * nx, out = wx * nx + wy * ny;
  *px = -along * ny + (hd + p->standoff - out) * nx;
  *py = along * nx + (hd + p->standoff - out) * ny;
  float c = dpo_clear(v, p, face, hdg, *px, *py);
  if (c < p->mincl) { *px += (p->mincl - c) * nx; *py += (p->mincl - c) * ny; }
  return 1;
}

/* the working point's distance off the face, m */
float dpo_mid(const Vessel *v, const DpPlat *p, int face, float hdg, float px, float py) {
  float nb = dpo_face_normal(p, face) * D2R, nx = sinf(nb), ny = cosf(nb), L = dpo_loa(v, p), x = 0, y = 0, wx, wy;
  switch (p->side) {
    case DPS_STERN: x = -L / 2; break;
    case DPS_BOW: x = L / 2; break;
    case DPS_STBD: y = v->b / 2; break;
    default: y = -v->b / 2; break;
  }
  to_world(hdg, px, py, x, y, &wx, &wy);
  return wx * nx + wy * ny - face_depth(p, face);
}

/* the hull's nearest point to the face's line, m (STANDOFF when square to it; less when a corner swings in) */
float dpo_clear(const Vessel *v, const DpPlat *p, int face, float hdg, float px, float py) {
  float nb = dpo_face_normal(p, face) * D2R, nx = sinf(nb), ny = cosf(nb), hd = face_depth(p, face), o[7][2], m = 1e9f;
  outline(v, p, o);
  for (int i = 0; i < 7; i++) {
    float ax, ay;
    to_world(hdg, px, py, o[i][0], o[i][1], &ax, &ay);
    float d = ax * nx + ay * ny - hd;
    if (d < m) m = d;
  }
  return m;
}

void dpo_hull(const Vessel *v, const DpPlat *p, float hdg, float px, float py, float xy[7][2]) {
  float o[7][2];
  outline(v, p, o);
  for (int i = 0; i < 7; i++) to_world(hdg, px, py, o[i][0], o[i][1], &xy[i][0], &xy[i][1]);
}

/* where a ray from (x, y) going (ux, uy) first meets the platform (m), -1: never */
static float ray_hit(const DpPlat *p, float x, float y, float ux, float uy) {
  float o = p->orient * D2R, a0x = sinf(o), a0y = cosf(o), a1x = cosf(o), a1y = -sinf(o);
  float q[2] = { x * a0x + y * a0y, x * a1x + y * a1y }, d[2] = { ux * a0x + uy * a0y, ux * a1x + uy * a1y };
  float h[2] = { p->len / 2, p->wid / 2 }, t0 = -1e9f, t1 = 1e9f;
  for (int k = 0; k < 2; k++) {
    if (fabsf(d[k]) < 1e-9f) { if (fabsf(q[k]) > h[k]) return -1; continue; }
    float a = (-h[k] - q[k]) / d[k], b = (h[k] - q[k]) / d[k];
    if (a > b) { float t = a; a = b; b = t; }
    if (a > t0) t0 = a;
    if (b < t1) t1 = b;
  }
  if (t1 < 0 || t1 < t0) return -1;
  return t0 > 0 ? t0 : 0;
}

/* the platform's lee on the hull: the force left (0..1) and where its centre moves (m, vessel x) */
static float lee(const Vessel *v, const DpPlat *p, float hdg, float px, float py, float from, float *xc) {
  float L = dpo_loa(v, p), D = p->slen * p->height, ux = sinf(from * D2R), uy = cosf(from * D2R);
  float sw = 0, sx = 0;
  for (int i = 0; i < NSAMP; i++) {
    float X = -L / 2 + L * ((float)i + 0.5f) / NSAMP, wx, wy;
    to_world(hdg, px, py, X, 0, &wx, &wy);
    float t = D > 0 ? ray_hit(p, wx, wy, ux, uy) : -1, w = 1;
    if (t >= 0 && t < D) w = p->smin + (1 - p->smin) * t / D;
    sw += w; sx += w * X;
  }
  *xc = sw > 0 ? sx / sw : 0;
  return sw / NSAMP;
}

/* ------------------------------------------------------------------ the balance */
static int alloc(Vessel *v, uint32_t mask, const float tau[3], const float *beta, Alloc *a) {
  memset(a, 0, sizeof *a);
  return dp_alloc_b(v, mask, tau, a, dp_maxit, beta);
}

/* a thruster's force as a fraction of its full effective thrust (the ventilation loss counted) */
static float use_of(const Vessel *v, int i, const Alloc *a, const float *tf, const float *tr, const float *beta) {
  const Thruster *t = &v->thr[i];
  float m = sqrtf(a->f[i][0] * a->f[i][0] + a->f[i][1] * a->f[i][1]);
  float cap = (t->type == T_PROP && a->f[i][0] < 0 ? tr[i] : tf[i]) * (beta ? beta[i] : 1);
  return cap > 0 ? m / cap : 0;
}

/* ------------------------------------------------------------------ DNV level 2: the vessel's own tables */
static const DpL2 *L2;

static int l2_key(const char *s) {
  if ((s[0] | 32) != 'c') return -1;
  int c = s[1] | 32, k = c == 'w' ? 0 : c == 'c' ? 1 : c == 'd' ? 2 : -1;
  if (k < 0) return -1;
  s += 2;
  while (*s == ' ' || *s == '\t') s++;
  return *s == '=' ? k : -1;
}

int dpo_l2_parse(const char *text, DpL2 *l2) {
  memset(l2, 0, sizeof *l2);
  const char *p = text;
  while (*p) {
    char line[160];
    int k = 0;
    while (*p && *p != '\n') { if (k < (int)sizeof line - 1) line[k++] = *p; p++; }
    if (*p) p++;
    line[k] = 0;
    char *h = strchr(line, '#');
    if (h) *h = 0;
    char *s = line;
    while (*s == ' ' || *s == '\t') s++;
    int t = l2_key(s);
    if (t < 0) continue;
    s = strchr(s, '=') + 1;
    float f[4];
    int n = 0, bad = 0;
    for (;;) {                                         /* exactly four numbers, as the PC program takes them */
      char *e;
      float x = strtof(s, &e);
      if (e == s) { bad = 1; break; }
      if (n < 4) f[n] = x;
      n++;
      while (*e == ' ' || *e == '\t' || *e == '\r') e++;
      if (*e == ',') { s = e + 1; continue; }
      if (*e) bad = 1;
      break;
    }
    if (bad || n != 4) continue;
    DpL2T *T = &l2->t[t];
    float d = fmodf(f[0], 360.0f);
    if (d < 0) d += 360;
    int i = 0;
    while (i < T->n && T->dir[i] != d) i++;            /* the same direction again: the last one counts */
    if (i == T->n) { if (T->n >= DPO_L2_MAXP) continue; T->n++; }
    T->dir[i] = d; T->c[i][0] = f[1]; T->c[i][1] = f[2]; T->c[i][2] = f[3];
  }
  int bits = 0;
  for (int t = 0; t < 3; t++) {
    DpL2T *T = &l2->t[t];
    if (!T->n) continue;
    bits |= 1 << t;
    float mx = 0;
    for (int i = 0; i < T->n; i++) if (T->dir[i] > mx) mx = T->dir[i];
    if (mx <= 180) {                                   /* 0..180 given: the other side mirrored */
      int n0 = T->n;
      for (int i = 0; i < n0 && T->n < DPO_L2_MAXP; i++)
        if (T->dir[i] > 0 && T->dir[i] < 180) {
          T->dir[T->n] = 360 - T->dir[i];
          T->c[T->n][0] = T->c[i][0]; T->c[T->n][1] = -T->c[i][1]; T->c[T->n][2] = -T->c[i][2]; T->n++;
        }
    }
    for (int i = 1; i < T->n; i++)                     /* by direction */
      for (int j = i; j > 0 && T->dir[j - 1] > T->dir[j]; j--) {
        float a = T->dir[j]; T->dir[j] = T->dir[j - 1]; T->dir[j - 1] = a;
        for (int q = 0; q < 3; q++) { a = T->c[j][q]; T->c[j][q] = T->c[j - 1][q]; T->c[j - 1][q] = a; }
      }
  }
  return bits;
}

void dpo_l2_use(const DpL2 *l2) { L2 = l2; }
int dpo_l2_bits(void) {
  int b = 0;
  if (L2) for (int t = 0; t < 3; t++) if (L2->t[t].n) b |= 1 << t;
  return b;
}

static void l2_coef(const DpL2T *T, float d, float c[3]) {   /* linear between the points, round the circle */
  d = fmodf(d, 360.0f);
  if (d < 0) d += 360;
  int hi = 0;
  while (hi < T->n && T->dir[hi] <= d) hi++;
  int lo = hi - 1;
  float dl, dh;
  if (lo < 0) { lo = T->n - 1; dl = T->dir[lo] - 360; } else dl = T->dir[lo];
  if (hi >= T->n) { hi = 0; dh = T->dir[0] + 360; } else dh = T->dir[hi];
  float t = dh != dl ? (d - dl) / (dh - dl) : 0;
  for (int q = 0; q < 3; q++) c[q] = T->c[lo][q] + t * (T->c[hi][q] - T->c[lo][q]);
}

void dpo_l2_force(const Vessel *v, const Env *e, float from, int k, float o[3]) {
  float c[3], q;
  o[0] = o[1] = o[2] = 0;
  if (!L2 || !L2->t[k].n) return;
  l2_coef(&L2->t[k], from, c);
  if (k == 0) { q = 0.5f * 1.226f * e->wind * e->wind / 1000; o[0] = q * v->afw * c[0]; o[1] = q * v->alw * c[1]; o[2] = q * v->alw * v->lpp * c[2]; }
  else if (k == 1) { q = 0.5f * 1026.0f * e->cur * e->cur / 1000; o[0] = q * v->b * v->t * c[0]; o[1] = q * v->alc * c[1]; o[2] = q * v->alc * v->lpp * c[2]; }
  else { q = 1026.0f * 9.81f * e->hs * e->hs / 1000; o[0] = q * v->lpp * c[0]; o[1] = q * v->lpp * c[1]; o[2] = q * v->lpp * v->lpp * c[2]; }
}

void dpo_eval(Vessel *v, const DpPlat *p, const DpWx *w, int face, float hdg, DpRes *r) {
  memset(r, 0, sizeof *r);
  r->hdg = wrap(hdg); r->face = face;
  r->geo = dpo_place(v, p, face, r->hdg, &r->px, &r->py);
  r->clear = dpo_clear(v, p, face, r->hdg, r->px, r->py);
  r->mid = dpo_mid(v, p, face, r->hdg, r->px, r->py);
  float ow[9], oc[9], ov[9];
  Env ew = { w->wkn * KN, 0, 0, 0 }, ec = { 0, 0, 0, w->ckn * KN }, ev = { 0, w->hs, w->tp, 0 };
  float rw = wrap(w->wfrom - r->hdg), rc = wrap(w->cset + 180 - r->hdg), rv = wrap(w->vfrom - r->hdg);
  dp_force_parts(v, &ew, rw, ow);
  dp_force_parts(v, &ec, rc, oc);
  dp_force_parts(v, &ev, rv, ov);
  if (L2) {                                        /* level 2: the vessel's own tables where it has them */
    if (L2->t[0].n) dpo_l2_force(v, &ew, rw, 0, ow);
    if (L2->t[1].n) dpo_l2_force(v, &ec, rc, 1, oc + 3);
    if (L2->t[2].n) dpo_l2_force(v, &ev, rv, 2, ov + 6);
  }
  float xc;
  r->wleft = lee(v, p, r->hdg, r->px, r->py, w->wfrom, &xc);
  float fy = ow[1] * r->wleft;
  ow[0] *= r->wleft; ow[2] = ow[2] * r->wleft + fy * xc; ow[1] = fy;
  r->vleft = 1;
  if (p->solid && w->hs > 0) {
    r->vleft = lee(v, p, r->hdg, r->px, r->py, w->vfrom, &xc);
    fy = ov[7] * r->vleft;
    ov[6] *= r->vleft; ov[8] = ov[8] * r->vleft + fy * xc; ov[7] = fy;
  }
  for (int k = 0; k < 3; k++) r->env[k] = dp_dyn * (ow[k] + oc[3 + k] + ov[6 + k]);
  /* the world: forward (sin h, cos h), starboard (cos h, -sin h) */
  float s = sinf(r->hdg * D2R), c = cosf(r->hdg * D2R);
  r->fworld[0] = r->env[0] * s + r->env[1] * c;
  r->fworld[1] = r->env[0] * c - r->env[1] * s;
  r->fmag = sqrtf(r->fworld[0] * r->fworld[0] + r->fworld[1] * r->fworld[1]);
  r->fto = wrap(atan2f(r->fworld[0], r->fworld[1]) / D2R);
  float nb = dpo_face_normal(p, face) * D2R;
  r->blow = r->fworld[0] * sinf(nb) + r->fworld[1] * cosf(nb);
  /* the thrusters push against it */
  float tau[3] = { -r->env[0], -r->env[1], -r->env[2] }, beta[MAX_THR], tf[MAX_THR], tr[MAX_THR];
  dp_vent(v, &ev, rv, beta);
  for (int i = 0; i < v->nthr; i++) { tf[i] = v->thr[i].tf; tr[i] = v->thr[i].tr; }
  float lim[MAX_THR];
  for (int i = 0; i < v->nthr; i++) lim[i] = p->lim[i] > 0 ? p->lim[i] : 1;
  Alloc a;
  /* intact, inside the working limits */
  for (int i = 0; i < v->nthr; i++) { v->thr[i].tf = tf[i] * lim[i]; v->thr[i].tr = tr[i] * lim[i]; }
  r->held_lim = alloc(v, dp_case_mask(v, 0), tau, beta, &a);
  for (int i = 0; i < v->nthr; i++) { v->thr[i].tf = tf[i]; v->thr[i].tr = tr[i]; }
  if (r->held_lim) r->held_full = 1;
  else r->held_full = alloc(v, dp_case_mask(v, 0), tau, beta, &a);   /* what she needs beyond the limits */
  r->worst = 0; r->worst_thr = 0;
  for (int i = 0; i < v->nthr; i++) { r->f[i][0] = a.f[i][0]; r->f[i][1] = a.f[i][1]; }
  for (int i = 0; i < v->nthr; i++) {
    r->use[i] = use_of(v, i, &a, tf, tr, beta);
    float q = r->use[i] / lim[i];
    if (q > r->worst) { r->worst = q; r->worst_thr = i; }
  }
  /* each single failure: a redundancy group lost, the others at full thrust */
  r->fail_held = 1; r->fail_grp = 0; r->fail_use = 0;
  int worst_bad = 0;
  for (int g = 1; g <= MAX_GRP; g++) {
    int any = 0;
    for (int i = 0; i < v->nthr; i++) if (v->thr[i].grp == g) any = 1;
    if (!any) continue;
    int ok = alloc(v, dp_case_mask(v, g), tau, beta, &a);
    float mx = 0;
    for (int i = 0; i < v->nthr; i++) { float u = use_of(v, i, &a, tf, tr, beta); if (u > mx) mx = u; }
    if (!ok) mx += 1 + a.res;                                     /* not held: worse than any held case */
    if (!ok) r->fail_held = 0;
    if (!r->fail_grp || mx > r->fail_use) {
      r->fail_grp = g; r->fail_use = mx; worst_bad = !ok;
      for (int i = 0; i < v->nthr; i++) { r->fail_wuse[i] = use_of(v, i, &a, tf, tr, beta); r->ff[i][0] = a.f[i][0]; r->ff[i][1] = a.f[i][1]; }
    }
  }
  if (r->fail_use > 1 && !worst_bad) r->fail_use = 1;
  r->rank = r->held_lim ? (r->fail_held ? 3 : 2) : r->held_full ? 1 : 0;
}

static float score(const DpRes *r, const DpPlat *p) {
  float s = (float)r->rank * 10 - r->worst - (r->rank < 3 ? r->fail_use : 0) * 0.1f + (r->blow > 0 ? 0.02f : 0);
  if (r->mid > p->standoff) s -= (r->mid - p->standoff) * 0.02f;     /* moved out for a corner: a little less good */
  return r->geo ? s : s - 1000;
}

int dpo_best(Vessel *v, const DpPlat *p, const DpWx *w, float step, DpRes *best, void (*progress)(int, int)) {
  int f0 = p->face < 0 ? 0 : p->face, f1 = p->face < 0 ? 3 : p->face, n = 0, tot;
  if (step < 1) step = 1;
  float tol = dpo_tol(p);
  int nh = (int)(2 * tol / step) + 1;
  tot = nh * (f1 - f0 + 1);
  float bs = -1e9f;
  DpRes r;
  memset(best, 0, sizeof *best);
  for (int f = f0; f <= f1; f++)
    for (int k = 0; k < nh; k++) {
      float h = nominal(p, f) - tol + step * (float)k;
      dpo_eval(v, p, w, f, h, &r);
      float sc = score(&r, p) - fabsf(step * (float)k - tol) * 1e-4f;   /* ties: nearest square to the face */
      if (sc > bs) { bs = sc; *best = r; }
      n++;
      if (progress) progress(n, tot);
      if (dp_abort) return n;
    }
  return n;
}

float dpo_thrust_sum(const Vessel *v, const DpRes *r) {
  float s = 0;
  for (int i = 0; i < v->nthr; i++) s += hypotf(r->f[i][0], r->f[i][1]);
  return s;
}

static float off180(float a, float b) { float d = fmodf(a - b + 540.0f, 360.0f); if (d < 0) d += 360; return fabsf(d - 180.0f); }

int dpo_best_h(Vessel *v, const DpPlat *p0, const DpWx *w, int face, float from, float margin, float step, DpRes *out,
               void (*progress)(int, int)) {
  DpPlat p = *p0;
  p.par = 0;                                             /* side to: within the tolerance, parallel or not */
  if (face < 0) face = 0;
  if (step < 1) step = 1;
  float tol = p.tol, nom = nominal(&p, face), start = off180(from, nom) <= tol ? from : nom;
  int nh = (int)(2 * tol / step) + 1, n = 0, have1 = 0;
  float bs = -1e9f;
  DpRes r, in1, least;
  memset(out, 0, sizeof *out); memset(&in1, 0, sizeof in1); memset(&least, 0, sizeof least);
  for (int k = 0; k <= nh; k++)                          /* 0, +step, -step, +2 step ...: the nearest first */
    for (int sg = 1; sg >= -1; sg -= 2) {
      if (k == 0 && sg < 0) continue;
      float h = wrap(start + sg * step * (float)k);
      if (off180(h, nom) > tol + 1e-3f) continue;
      dpo_eval(v, &p, w, face, h, &r);
      n++;
      if (progress) progress(n, nh);
      int in = r.rank >= 2, under = in;                  /* every thruster within its limit; and margin under it */
      for (int i = 0; i < v->nthr; i++) {
        if (r.use[i] > p.lim[i] + 1e-4f) in = 0;
        if (r.use[i] > p.lim[i] - margin + 1e-4f) under = 0;
      }
      under = under && in;
      if (under) { *out = r; return 2; }
      if (in && !have1) { in1 = r; have1 = 1; }          /* the nearest within the limits, if the margin never comes */
      float sc = score(&r, &p);
      if (sc > bs) { bs = sc; least = r; }
      if (dp_abort) break;
    }
  *out = have1 ? in1 : least;
  return have1 ? 1 : 0;
}

int dpo_best_l(Vessel *v, const DpPlat *p0, const DpWx *w, float step, int all_sides, DpRes *out, int *side,
               void (*progress)(int, int)) {
  static const int SIDES[4] = { DPS_STBD, DPS_PORT, DPS_STERN, DPS_BOW };
  int f0 = p0->face < 0 ? 0 : p0->face, f1 = p0->face < 0 ? 3 : p0->face, n = 0, have = 0, ns = all_sides ? 4 : 1;
  if (step < 1) step = 1;
  int nh = (int)(2 * p0->tol / step) + 1, tot = nh * ns * (f1 - f0 + 1);
  float bsum = 0;
  DpRes r;
  memset(out, 0, sizeof *out);
  *side = p0->side;
  for (int si = 0; si < ns; si++) {
    DpPlat p = *p0;
    p.side = all_sides ? SIDES[si] : p0->side; p.par = 0;      /* your side kept: within the tolerance, parallel or not */
    for (int f = f0; f <= f1; f++)
      for (int k = 0; k < nh; k++) {
        float h = nominal(&p, f) - p.tol + step * (float)k;
        dpo_eval(v, &p, w, f, h, &r);
        n++;
        if (progress) progress(n, tot);
        if (!r.geo) continue;
        float sum = dpo_thrust_sum(v, &r);
        if (!have || r.rank > out->rank || (r.rank == out->rank && sum < bsum - 1e-3f)) { *out = r; bsum = sum; *side = p.side; have = 1; }
        if (dp_abort) return n;
      }
  }
  return n;
}

float dpo_limit_wind(Vessel *v, const DpPlat *p, const DpWx *w, int face, float hdg) {
  /* the wind raised from its direction with its sea (DNV Table 2-1), the current kept; up to 64 kn (Beaufort 11) */
  DpWx x = *w;
  DpRes r;
  float lo = 0, hi = DPO_WIND_TOP;
  x.wkn = hi; dpo_waves_auto(&x);
  dpo_eval(v, p, &x, face, hdg, &r);
  if (r.held_lim) return hi;
  x.wkn = 0; dpo_waves_auto(&x);
  dpo_eval(v, p, &x, face, hdg, &r);
  if (!r.held_lim) return 0;
  for (int i = 0; i < 10; i++) {
    x.wkn = (lo + hi) / 2; dpo_waves_auto(&x);
    dpo_eval(v, p, &x, face, hdg, &r);
    if (r.held_lim) lo = x.wkn; else hi = x.wkn;
  }
  return lo;
}

/* ------------------------------------------------------------------ ABS SKP
   dp_abs's steps (src/dp/dpcap.c, the ABS DPS Guide Section 9) with the vessel's copy on the heap: dp_abs keeps it
   static, 1.4 KB the DM42n's 8 KB of static RAM has not got with the TinyUSB build. test/dpops checks the two agree. */
#include <stdlib.h>
static float skp_of(const float *w) {
  float s = 0;
  for (int h = 0; h < NHEAD; h++) s += dp_abs_p(w[h]);
  return s / NHEAD;
}

int dpo_abs(const Vessel *vin, float cur_kn, float margin, AbsResult *r, void (*progress)(int, int)) {
  Vessel *v = (Vessel *)malloc(sizeof *v);
  if (!v) return 0;
  *v = *vin;
  memset(r, 0, sizeof *r);
  r->cur_kn = cur_kn;
  r->margin = margin;
  float cur = cur_kn * 0.514444f;
  dp_abs_prepare(v, cur);
  for (int i = 0; i < v->nthr; i++) r->tf[i] = v->thr[i].tf;
  uint32_t s0 = dp_solves, all = dp_case_mask(v, 0);
  int ng = v->ngrp > 1 ? v->ngrp : 0, total = (1 + v->nthr + ng) * NHEAD, done = 0;
  Alloc a;
  for (int c = 0; c < 1 + v->nthr + ng; c++) {
    uint32_t m = c == 0 ? all : c <= v->nthr ? all & ~(1u << (c - 1)) : dp_case_mask(v, c - v->nthr);
    float *w = c == 0 ? r->intact : c <= v->nthr ? r->single[c - 1] : r->group[c - v->nthr];
    memset(&a, 0, sizeof a);
    for (int h = 0; h < NHEAD && !dp_abort; h++) {
      w[h] = dp_abs_limit(v, m, (float)(h * 10), cur, margin, &a);
      if (progress) progress(++done, total);
    }
  }
  r->a = skp_of(r->intact);
  r->b = -1; r->c = 101; r->d = -1;
  for (int i = 0; i < v->nthr; i++) {
    float s = r->skp_single[i] = skp_of(r->single[i]);
    if (s > r->b) { r->b = s; r->b_thr = i; }
    if (s < r->c) { r->c = s; r->c_thr = i; }
  }
  if (ng) {
    r->d = 101;
    for (int g = 1; g <= ng; g++) {
      float s = r->skp_group[g] = skp_of(r->group[g]);
      if (s < r->d) { r->d = s; r->d_grp = g; }
    }
  }
  r->solves = dp_solves - s0;
  free(v);
  return 1;
}
