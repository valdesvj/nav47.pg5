/* nmeaout.c - NAV47 GPS: NMEA 0183 out. See nmeaout.h.
 * Every second: RMC GGA VTG ZDA (GP talker), HDT when the gyro's heading is known; with a route: RMB APB XTE.
 * Mode letters (NMEA 2.3): A a GPS fix, D differential, E dead reckoning, M SET's position typed by hand (RMC status
 * V and GGA quality 0 there: a chart plotter must not take it for a fix); GGA quality 6 for DR.
 * Copyright (C) 2026 Victor Valdes - GPL-3.0-or-later. */
#include "nmeaout.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void finish(char *s) {                     /* append *CS */
  unsigned x = 0;
  for (const char *p = s + 1; *p; p++) x ^= (unsigned char)*p;
  sprintf(s + strlen(s), "*%02X", x & 0xff);
}

static void lat_s(char *b, double v) {            /* ddmm.mmmm,N */
  if (isnan(v)) { strcpy(b, ","); return; }
  double a = fabs(v); int d = (int)a; double m = (a - d) * 60.0;
  if (m >= 59.99995) { d++; m = 0; }
  sprintf(b, "%02d%07.4f,%c", d, m, v < 0 ? 'S' : 'N');
}
static void lon_s(char *b, double v) {            /* dddmm.mmmm,E */
  if (isnan(v)) { strcpy(b, ","); return; }
  double a = fabs(v); int d = (int)a; double m = (a - d) * 60.0;
  if (m >= 59.99995) { d++; m = 0; }
  sprintf(b, "%03d%07.4f,%c", d, m, v < 0 ? 'W' : 'E');
}
static void num(char *b, double v, int dec) { if (isnan(v)) b[0] = 0; else sprintf(b, "%.*f", dec, v); }
static double deg360(double v) {                  /* 0 .. 359.9 as printed with one decimal (359.96 -> 0.0) */
  v = fmod(v, 360.0);
  if (v < 0) v += 360.0;
  return v >= 359.95 ? 0.0 : v;
}
static void put(char *o, const char *s) {         /* a sentence is <= 82 characters: cut at NMEAOUT_LEN all the same */
  size_t k = strlen(s);
  if (k > NMEAOUT_LEN - 1) k = NMEAOUT_LEN - 1;
  memcpy(o, s, k);
  o[k] = 0;
}

/* the UT of jd: hhmmss.ss and the date */
static void ut_of(double jd, char hms[32], int *y, int *mo, int *d) {
  double z = floor(jd + 0.5), f = jd + 0.5 - z;
  double a = z;
  if (z >= 2299161) { double al = floor((z - 1867216.25) / 36524.25); a = z + 1 + al - floor(al / 4); }
  double b = a + 1524, c = floor((b - 122.1) / 365.25), dd = floor(365.25 * c), e = floor((b - dd) / 30.6001);
  *d = (int)(b - dd - floor(30.6001 * e));
  *mo = (int)(e < 14 ? e - 1 : e - 13);
  *y = (int)(*mo > 2 ? c - 4716 : c - 4715);
  long cs = lround(f * 8640000.0);                /* hundredths of a second */
  if (cs < 0) cs = 0;
  if (cs >= 8640000) cs = 8639999;
  sprintf(hms, "%02ld%02ld%02ld.%02ld", cs / 360000, cs / 6000 % 60, cs / 100 % 60, cs % 100);
}

int nmeaout_build(char out[][NMEAOUT_LEN], const NmeaOutIn *in) {
  int n = 0, y, mo, d;
  char t[32], la[20], lo[20], sog[16], cog[16], var[16], s[192];   /* a sentence is <= 82: s has room */
  ut_of(in->jd, t, &y, &mo, &d);
  int valid = in->src == NO_GPS || in->src == NO_DGPS || in->src == NO_DR;
  char mode = in->src == NO_GPS ? 'A' : in->src == NO_DGPS ? 'D' : in->src == NO_DR ? 'E' : in->src == NO_SET ? 'M' : 'N';
  if (in->src == NO_NONE) { strcpy(la, ","); strcpy(lo, ","); }
  else { lat_s(la, in->lat); lon_s(lo, in->lon); }
  num(sog, in->sog, 1);
  num(cog, isnan(in->cog) ? NAN : deg360(in->cog), 1);
  if (isnan(in->magvar)) strcpy(var, ",");
  else sprintf(var, "%.1f,%c", fabs(in->magvar), in->magvar < 0 ? 'W' : 'E');

  snprintf(s, sizeof s, "$GPRMC,%s,%c,%s,%s,%s,%s,%02d%02d%02d,%s,%c", t, valid ? 'A' : 'V', la, lo, sog, cog,
           d, mo, y % 100, var, mode);
  finish(s); put(out[n++], s);

  int q = in->src == NO_GPS ? 1 : in->src == NO_DGPS ? 2 : in->src == NO_DR ? 6 : 0;
  char nu[16], hd[16], al[16];
  if (in->nused >= 0 && q && q != 6) sprintf(nu, "%02d", in->nused); else nu[0] = 0;
  num(hd, q && q != 6 ? in->hdop : NAN, 1);
  num(al, q && q != 6 ? in->alt : NAN, 1);
  snprintf(s, sizeof s, "$GPGGA,%s,%s,%s,%d,%s,%s,%s,%s,,,,", t, la, lo, q, nu, hd, al, al[0] ? "M" : "");
  finish(s); put(out[n++], s);

  char kmh[16];
  num(kmh, in->sog * 1.852, 1);
  snprintf(s, sizeof s, "$GPVTG,%s,T,,M,%s,N,%s,K,%c", cog, sog, kmh, mode);
  finish(s); put(out[n++], s);

  snprintf(s, sizeof s, "$GPZDA,%s,%02d,%02d,%04d,00,00", t, d, mo, y);
  finish(s); put(out[n++], s);

  if (!isnan(in->hdg)) {
    snprintf(s, sizeof s, "$GPHDT,%.1f,T", deg360(in->hdg));
    finish(s); put(out[n++], s);
  }

  if (in->rte && valid) {
    char tl[20], tn[20], fw[8], tw[8];
    double x = fabs(in->xte) > 9.99 ? 9.99 : fabs(in->xte);
    char dir = in->xte > 0 ? 'L' : 'R';            /* right of the track: steer left */
    sprintf(fw, "WP%03d", in->from_no); sprintf(tw, "WP%03d", in->to_no);
    lat_s(tl, in->to_lat); lon_s(tn, in->to_lon);
    snprintf(s, sizeof s, "$GPRMB,A,%.2f,%c,%s,%s,%s,%s,%.1f,%.1f,,%c,%c", x, dir, fw, tw, tl, tn,
             in->dtw > 999.9 ? 999.9 : in->dtw, deg360(in->brg), in->arrived ? 'A' : 'V', mode);
    finish(s); put(out[n++], s);
    snprintf(s, sizeof s, "$GPAPB,A,A,%.2f,%c,N,%c,V,%.1f,T,%s,%.1f,T,%.1f,T,%c", x, dir, in->arrived ? 'A' : 'V',
             deg360(in->origin_brg), tw, deg360(in->brg), deg360(in->cts), mode);
    finish(s); put(out[n++], s);
    snprintf(s, sizeof s, "$GPXTE,A,A,%.2f,%c,N,%c", x, dir, mode);
    finish(s); put(out[n++], s);
  }
  return n;
}
