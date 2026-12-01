/* nmeaout_test.c - NAV47 GPS: src/nmeaout.c (NMEA OUTPUT) on the PC, read back by src/nmea.c, the parser that reads a
 * real GPS: the position, the time and date, the speed and course, the quality, the checksums, the lengths; DR and
 * SET's position marked so a chart plotter does not take them for a fix; a route's RMB APB XTE. make test-gps.
 * GPL-3.0-or-later. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "nmea.h"
#include "nmeaout.h"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define NEAR(a, b, e) CHECK(fabs((a) - (b)) <= (e))

static char S[NMEAOUT_MAX][NMEAOUT_LEN];

static int find(int n, const char *tag) {
  for (int i = 0; i < n; i++) if (!strncmp(S[i] + 3, tag, 3)) return i;
  return -1;
}

static NmeaOutIn base(void) {
  NmeaOutIn o;
  memset(&o, 0, sizeof o);
  o.jd = 2461375.5 + (12 * 3600 + 34 * 60 + 56.25) / 86400.0;   /* 2026-12-01 12:34:56.25 UT */
  o.src = NO_GPS;
  o.lat = 26.5 + 0.123456 / 60; o.lon = -(50.0 + 10.5 / 60);
  o.sog = 12.3; o.cog = 359.96; o.hdg = NAN; o.magvar = 2.4;
  o.nused = 9; o.hdop = 0.8; o.alt = 12.5;
  return o;
}

int main(void) {
  GpsState g;
  NmeaOutIn o = base();
  int n = nmeaout_build(S, &o);
  CHECK(n == 4);                                         /* RMC GGA VTG ZDA, no heading, no route */
  for (int i = 0; i < n; i++) {
    CHECK(nmea_checksum_ok(S[i]) == 1);
    CHECK(strlen(S[i]) <= 80);                           /* 82 with CR LF */
    printf("  %s\n", S[i]);
  }
  nmea_init(&g);
  for (int i = 0; i < n; i++) CHECK(nmea_feed(&g, S[i], 1000) > 0);
  NEAR(g.lat, o.lat, 1e-6); NEAR(g.lon, o.lon, 1e-6);
  NEAR(g.sog, 12.3, 1e-9); NEAR(g.cog, 0.0, 0.05);
  NEAR(g.magvar, 2.4, 1e-9);
  CHECK(g.y == 2026 && g.mo == 12 && g.d == 1);
  NEAR(g.utc, 12 * 3600 + 34 * 60 + 56.25, 0.006);
  CHECK(g.q == Q_GPS && g.nused == 9 && g.have_fix);
  NEAR(g.hdop, 0.8, 1e-9); NEAR(g.alt, 12.5, 1e-9);
  double jd;
  CHECK(nmea_jd(&g, &jd) && fabs(jd - o.jd) < 1e-6);

  o.hdg = 123.4; o.src = NO_DGPS;                       /* DGPS and the gyro */
  n = nmeaout_build(S, &o);
  CHECK(n == 5 && find(n, "HDT") == 4);
  nmea_init(&g);
  for (int i = 0; i < n; i++) nmea_feed(&g, S[i], 1000);
  CHECK(nmea_qual(&g) == Q_DGPS);
  NEAR(g.hdg, 123.4, 1e-9);

  o = base(); o.src = NO_DR; o.nused = 0;               /* dead reckoning: estimated, quality 6, mode E */
  n = nmeaout_build(S, &o);
  printf("  %s\n  %s\n", S[0], S[1]);
  CHECK(strstr(S[0], ",A,") != NULL && S[0][strlen(S[0]) - 4] == 'E');
  CHECK(strstr(S[1], ",6,,,,,,,,*") != NULL);
  nmea_init(&g);
  for (int i = 0; i < n; i++) nmea_feed(&g, S[i], 1000);
  CHECK(g.q == Q_EST);

  o = base(); o.src = NO_SET;                           /* SET's position: not valid (V), manual (M) */
  n = nmeaout_build(S, &o);
  CHECK(strstr(S[0], "$GPRMC,123456.25,V,") == S[0] && S[0][strlen(S[0]) - 4] == 'M');
  CHECK(strstr(S[1], ",0,,,,,,,,*") != NULL);
  nmea_init(&g);
  for (int i = 0; i < n; i++) nmea_feed(&g, S[i], 1000);
  CHECK(!g.have_fix);

  o = base(); o.rte = 1; o.from_no = 3; o.to_no = 4;   /* a route: 0.25 nm right of the track, steer left */
  o.to_lat = 27.0; o.to_lon = -50.0; o.xte = 0.25; o.brg = 31.2; o.dtw = 18.04; o.cts = 30.0; o.origin_brg = 29.5;
  n = nmeaout_build(S, &o);
  CHECK(n == 7);
  int b = find(n, "RMB"), a = find(n, "APB"), x = find(n, "XTE");
  CHECK(b >= 0 && a >= 0 && x >= 0);
  if (b >= 0 && a >= 0 && x >= 0) {
    printf("  %s\n  %s\n  %s\n", S[b], S[a], S[x]);
    CHECK(strstr(S[b], "$GPRMB,A,0.25,L,WP003,WP004,2700.0000,N,05000.0000,W,18.0,31.2,,V,A*") == S[b]);
    CHECK(strstr(S[a], "$GPAPB,A,A,0.25,L,N,V,V,29.5,T,WP004,31.2,T,30.0,T,A*") == S[a]);
    CHECK(strstr(S[x], "$GPXTE,A,A,0.25,L,N,A*") == S[x]);
  }
  for (int i = 0; i < n; i++) CHECK(nmea_checksum_ok(S[i]) == 1 && strlen(S[i]) <= 80);
  o.xte = -0.1; o.arrived = 1;
  n = nmeaout_build(S, &o);
  CHECK(strstr(S[find(n, "RMB")], ",0.10,R,") != NULL && strstr(S[find(n, "RMB")], ",A,A*") != NULL);
  o.src = NO_SET;                                       /* no fix: no steering sentences */
  CHECK(nmeaout_build(S, &o) == 4);

  o = base(); o.lat = -(33.0 + 59.99999 / 60); o.lon = 151.0 + 59.999999 / 60;   /* the minutes round up */
  n = nmeaout_build(S, &o);
  CHECK(strstr(S[0], ",3400.0000,S,15200.0000,E,") != NULL);

  printf("nmeaout: %d checks, %d failed\n", checks, fails);
  return fails != 0;
}
