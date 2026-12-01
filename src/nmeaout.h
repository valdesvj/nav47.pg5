/* nmeaout.h - NAV47 GPS: NMEA 0183 out, as a GPS (and a route's autopilot sentences) would send them, a set a second
 * on the USB serial console's channel 2 (GPS SET > NMEA OUTPUT). No DMCP: the PC test reads them back with nmea.c.
 * GPL-3.0-or-later. */
#ifndef NAV47_NMEAOUT_H
#define NAV47_NMEAOUT_H

#define NMEAOUT_MAX 8           /* sentences a set */
#define NMEAOUT_LEN 84          /* an NMEA sentence: 82 characters, CR LF not included here */

enum { NO_NONE, NO_GPS, NO_DGPS, NO_DR, NO_SET };   /* where the position comes from */

typedef struct {
  double jd;                    /* UT, Julian day */
  int    src;                   /* NO_*: GPS / DGPS valid (A), DR estimated (E), SET manual (M, not valid) */
  double lat, lon;              /* degrees N+ E+ */
  double sog, cog, hdg;         /* knots, degrees true; NAN unknown */
  double magvar;                /* degrees E+, NAN unknown */
  int    nused;                 /* satellites in use, < 0 unknown */
  double hdop, alt;             /* NAN unknown */
  /* the route (rte = 0: none) */
  int    rte, arrived;          /* arrived: inside the arrival circle */
  int    from_no, to_no;        /* the waypoints' numbers (WP001 ...) */
  double to_lat, to_lon;        /* the waypoint steered to */
  double xte;                   /* nm, + right of the track (steer left) */
  double brg, dtw;              /* to the waypoint: degrees true, nm */
  double cts;                   /* the leg's course at the vessel, degrees true */
  double origin_brg;            /* the leg's course from its start, degrees true */
} NmeaOutIn;

/* the sentences of one second, '$' to the checksum (no CR LF): their number */
int nmeaout_build(char out[][NMEAOUT_LEN], const NmeaOutIn *in);

#endif
