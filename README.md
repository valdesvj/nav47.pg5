# NAV47 — a navigation computer for the DM42n: almanac, tides, zones, passage, GPS, DP

**NAV47.pg5** is a native DMCP5 program in C for the SwissMicros **DM42n**. It joins three of the "47" projects
(Almanac 47, Tide 47, Zones 47) into one navigation computer and adds passage planning, a GPS with route monitoring
(NMEA in and out), DP station keeping off a platform (DNV-ST-0111, ABS SKP), the compass, your platforms and
waypoints. **The same C runs in your browser** (WebAssembly, one page, no server), with the web's own tabs: route
planning round the zones, port to port, flight, helicopter, supply, weather. Python tools on the PC show the
calculator's screen, type on it, and bridge the ship's NMEA to it.

**Version 2.2.1** (December 2026) is released for **DMCP5 3.58**: `NAV47.pg5` ([Install](#install-on-the-dm42n)). For an
older DMCP5, build the TinyUSB version yourself (`make USB=tinyusb`); it is not in the release.

![The almanac, the tides, the zones](docs/screens/1_almanac_tides.png)

![Passage planning](docs/screens/2_passage.png)

![The GPS](docs/screens/3_gps.png)

![DP OPS: a DSV at level 1, a semisub at level 2](docs/screens/4_dp.png)

![The web page](docs/screens/5_web.png)

![The Python tools](docs/screens/6_python.png)

![The compass, MOB, the USB](docs/screens/7_compass_mob_usb.png)

*(Pictures from the program itself, the PC simulator and Chrome: `bash docs/manual/screens.sh`. A made-up route,
platforms and GPS track; the menu bar's font stands in for the DMCP one.)*

**Manuals**, with pictures: [the calculator](docs/manual/01-calculator.md), [the GPS and connecting it to a
serial line](docs/manual/02-gps.md), [the web page](docs/manual/03-web.md), [formulas, accuracy and
references](docs/manual/04-formulas.md). As PDFs: `make manual` (`build/manual/NAV47-manual.pdf`).

No start menu: it opens on ALMANAC, and the **soft-key bar** (F1-F6, `>>` for the next row, as Chess 47) goes
everywhere.

| Keys | Page | From | What it shows |
|---|---|---|---|
| F1 | **ALMAN** | [almanac47](https://github.com/valdesvj/almanac47) | ARIES, the 8 bodies (Sun, Moon, a planet, the brightest stars): GHA, Dec, Hc, Zn; rise/set, twilight, meridian passage, SD, the Moon's phase and age |
| F2 | **SPLIT** | almanac47 | the horizon chart with the celestial equator above the table: 6 bodies at a time, **8 2** scroll (the small arrows by BODY show more above / below) |
| F3 | **SKY** | almanac47 | the horizon chart, sine scale, celestial equator; the names of the bodies in turn, one a second |
| F4 | **ALLSK** | almanac47 | the whole sky: all 58 stars, planets, Moon, Sun, above and below the horizon |
| F5 | **MOON** | almanac47 (MOON47) | the disc, phase, % lit, age, HP, SD, the next four phases, the eight phases; **0** the view from the south |
| `>>` F1 | **ANIM** | almanac47 | the movie: the Sun and the Moon across the whole sky, 24 frames 30 min apart |
| `>>` F2 | **T&F** | [tide47](https://github.com/valdesvj/tide47) (ARTF47) | tide and current on one page, as ARTF47: HW−6 … HW+6 with the stream of the FLOW atlas at your position (set, knots, arrow), and the tide of the nearest port (curve, high and low waters). Without an atlas: the chosen station's heights or stream |
| `>>` F3 | **TIDE** | tide47 | the chosen station's day: curve, high and low waters (or slack, flood, ebb), now, the range against springs, the next springs and neaps; **8 2** the previous / next station, **4 6** the day, **ENTER** the station list |
| `>>` F4 | **ROUTE** | | passage planning: waypoints, course and distance of each leg, the cumulative distance; rhumb line or great circle |
| `>>` F5 | **ZONES** | [zones47](https://github.com/valdesvj/zones47) | the world map with the zone column, its time and date, DST computed on the calculator, the cities |
| `>> >>` | **SET GPSSET USB FILES INFO** | | **the settings, together**: SET (position, clock TZ, live or fixed time, wind, DUT1), GPS SET (NMEA in and out, DR, the passage's limits, the alarms), USB (the screen to the PC), the tide files, about |
| `>> >> >>` | **FIX SATS NAV BOW DP** | | the GPS: the fix and its quality (DGPS), the satellites, the passage monitored (XTE, the next waypoint, ETA), the view over the bow, DR, MOB, the anchor watch; DP OPS |
| `>> >> >> >>` | **WPTS LOAD SAVE NEW CMPS** | | the waypoints' list, the routes' library (LOAD, SAVE, NEW), the compass (gyro error, deviation card) |

The views are Almanac 47's (`python/native/c47screen21.py`): the same bodies, charts, glyphs47 symbols (☉ ☾ ♀ ♂ ♃ ♄
★ and the Moon phases), tinyFont scale labels and dotted celestial equator, in the 208 rows above the menu bar. The
text is in Almanac 47's **C47 standard font** (GRFNT 21) on 16-pixel rows, drawn pixel for pixel by NAV47 (what the
simulator shows is what the DM42n shows); the DMCP system font is kept for the menu bar. On the DM42n a view takes
about 0.1 s (battery).

## The web page and the Python tools

`web/index.html`, opened as a file (no server; Chrome or Edge for the GPS's Web Serial), runs the calculator's own C engines compiled to
WebAssembly, and the DM42n program itself on the **Calculator** tab. Its tabs: **Route** (a chart, your objects and
their keep-out zones, the route planned round them by a clearance and a preferred distance where there is room,
**Port to port** along the sea lanes with Suez / Panama and the Emission Control Areas, the plan as CSV, NMEA, GPX
and ROUTE.TXT for the calculator), **Live** (the route monitored by the GPS, the bow view), **Flight** (airport to
airport, great circles or airways), **Helicopter** (rounds of your platforms, refuelling), **Supply**, **Weather**
(online forecast, radar, clouds), **Almanac**, **Sky**, **Tide**, **Flow**, **Zones**, **DP** (the platform for DP
OPS, BEST H / BEST L, ABS SKP), **GPS** (Web Serial: a GPS, a log, a demo; the bridge to the DM42n), **Compass**
(gyro error, deviation cards), **Settings**. The manual: [3. The web page](docs/manual/03-web.md).

Python on the PC (`pip install -r requirements.txt`):

| | |
|---|---|
| `tools/dm42view.py` | the calculator's screen live in a terminal, PNGs, the PC keyboard as its keys, C47 commands ([below](#the-screen-on-your-pc-usb)) |
| `tools/nmea_bridge.py` | the ship's NMEA (serial, UDP, TCP, gpsd, a log) to the calculator ([GPS](#gps-the-fix-the-passage-dr)) |
| `tools/vessel_bmp.py` | a photo of your vessel as `BOW.BMP` / `SHIP.BMP` |
| `tools/gen_tides.py`, `make ticon-pick` | your tide stations and FLOW atlas as `.TID` / `.FLW`; TICON-3's gauges of your regions |

## ROUTE: passage planning

**ADD** a waypoint after the cursor (then type LAT `DD.MMm` ENTER, LON `DDD.MMm` ENTER, **+/−** for S and W),
**HERE** adds the position of SET, **EDIT** (or ENTER) changes it, **DEL** removes it, **UP DOWN** move.
Each row shows the leg from the waypoint before: **CRS** (true), **DIST** and **CUM** (nm), the total on top.

* **RL**, rhumb line: exact on the ellipsoid (the isometric latitude, the meridian arc as a geodesic), parallel
  sailing on an east-west leg, the shorter way across 180°.
* **GC**, great circle: the geodesic on the ellipsoid (Karney's algorithms, GeographicLib's C ported in `src/geo47`),
  the **initial** course (ICRS).
* **CS**, composite: great circles to and from a limiting latitude, the parallel between (**4 6** the limit).

The route is saved in `/NAV47/ROUTE.TXT` (one `lat lon NAME` per line, degrees), up to 100 waypoints. The formulas and
their accuracy: [docs/manual/04-formulas.md](docs/manual/04-formulas.md).

## WPTS: the waypoints' list

`/NAV47/WAYPTS.CSV` (`name, lat, lon`; up to 250), on its page **WPTS** (FILES **WPTS**, or **1** on ROUTE):
**ADD** the position now (the GPS's, else SET's) and type its name (HP-42S style: **F1-F6** a group of letters,
then **F1-F5** the letter; the digits as they are; **←** deletes; **ENTER**, then LAT and LON: ENTER keeps them),
**EDIT**, **DEL**, **SORT** by name or the nearest (BRG and NM from the vessel), **1** your objects (`*`, from
OBJECTS.CSV) listed too. **ROUTE** (or ENTER when opened from ROUTE) puts the waypoint into the route after its
cursor, with its name; **3** on ROUTE saves the cursor's waypoint to the list. The route keeps the names
(ROUTE.TXT: `lat lon NAME`, as the web page writes them): NAV shows **TO BRAVO**. The web page: Route tab,
**WAYPTS.CSV** (the route's waypoints for the list); *To the calculator* also sends your objects (OBJECTS.CSV);
FILES **LOAD** reads OBJECTS.CSV (and the pictures) again; FILES lists your files in /NAV47.

## DP OPS: station keeping off a platform

**DP** (menu 3) asks: can the vessel hold station a few metres off a platform in today's wind, current and sea? If
so, at which heading, inside the thrusters' working limits (a bow tunnel at 30 %), and after the worst single failure?

- **The engine** is DPCAP47's (`src/dp/dpcap.c`, a copy: `make dpsync DPCAP47=~/opt/dpcap47.pg5`). It gives
  DNV-ST-0111 level 1's wind, current and wave-drift forces (x 1.25), and its thrust allocation.
  `src/dpops.c` adds:
  - wind, current and sea from **their own directions**;
  - **the platform's lee**: the default rule is that the platform is taller than the vessel. Close in, 30 % of the
    wind is left; all of it returns 5 platform heights downwind. A SOLID platform shelters the waves too; a jacket
    lets them through;
  - the vessel placed with its **working point STANDOFF m off a face**, on the face's centre line: the middle of the
    starboard or port side (parallel to the face, the usual set-up), or the stern or the bow. A heading turned within
    ± TOL moves her out along the centre line until no corner is closer than MINCLEAR (5 m): both settings kept;
  - **working limits** (`LIM TUN 30`), held in the intact case. After a redundancy group is lost, the remaining
    thrusters may use full thrust.
- **BEST** (ENTER) tries every heading every 5°, on every face with FACE AUTO. It keeps the one with the most
  margin, then finds the wind she holds to from that direction, with its sea.
- **The screen**: the platform with its working face, the standoff line (dashed), the face's centre line (dotted;
  the vessel is centred on it), each thruster's force as an arrow, the wind (W), current (C) and sea (S) as arrows on a
  compass ring pointing in, as on a DP console, the weather's whole push in a circle in the lower right corner (its
  direction above, tonnes below; PUSH: x 1.25, OFF or ON the platform), the vessel, the arrows for wind (W), current (C) and sea (S),
  HOLDS / OVER THE LIMITS / NO HOLD, the worst failure, blow-off or blow-on, and a bar per thruster with its limit.
  0 shows the bars and the arrows after the worst failure; 3 switches the bars between % of full thrust and tonnes.
- **Keys**: 1 switches a starboard- or port-side-to set-up between parallel to the face (PAR, the usual one) and
  within ± TOL. 4 6 turn the heading by hand. 7 9 turn the wind 10°, 8 2 change its speed by 1 kn (the sea
  follows when it is DNV's). UP DOWN move an hour, and the current follows the tide. 5 is now. FACE,
  SIDE, INPUT, LOAD.
- **ABS SKP** (key **.**): the ABS *Guide for Dynamic Positioning Systems*, Section 9, *Station Keeping Performance*,
  for the loaded vessel: SKP(a, b, c, d, e, f), the share of the 36 directions where the limiting wind (1-min mean) is
  not exceeded in the Guide's North Sea wind-wave table, intact (a), after losing the least (b) and the most (c)
  effective thruster, after the worst redundancy group (d), at the current e (today's, to half a knot, or 0.5 to 3 kn:
  **7**) with a margin on the weather (20 %: **8**), location f the North Sea table. The polar shows the limiting wind
  from every direction, intact (solid) and after the worst failure (dashed), and today's wind against the heading of
  DP OPS. DPCAP47's ABS method (its engine, the same results: `make test-dp` checks it); the vessel's capability, not
  today's set-up at the platform. **.** or **DNV** goes back.
- **The weather**: the wind is SET's (FLOW's own). The current comes from the FLOW program at the platform: your
  atlas, else a stream station within 30 NM; or you type it. The sea comes from DNV's table for the wind, or you
  type it (INPUT).
- **The files**: the platform is `/NAV47/DPOPS.TXT`, made on the web page's **DP** tab. The vessel is a DPCAP47
  `.DPV`: the VESSEL line, or `/NAV47/VESSEL.DPV`. Without one, NAV47 uses a made-up 95 m x 22 m DP2 with three
  bow tunnels and two azimuths. Keep your real vessel's file on your disk, not in the repository.
- **DNV level 2**: when the `.DPV` has the vessel's own coefficient tables (`cw=` wind, `cc=` current, `cd=` wave
  drift: 0–180° mirrored, linear between the points), DP OPS uses them for those forces instead of level 1's
  formulas (thrust and its losses stay level 1's; ABS SKP stays the ABS method). The tables are read by DPCAP47's
  engine (0.8), so NAV47, DPCAP47 on the calculator and DPCAP47's PC program use the same code and the same file.
  The help line says **DNV L2**, LOAD *(file, L2)*, the web's DP tab *DNV level 2*. `make test-dp` checks that tables
  made from level 1's own forces give level 1's balance; DPCAP47's `make pccheck` checks its level 2 against the PC's.
- **A semisub or a barge**: `bowdeg=90` (no bow) draws her as a box, the helideck forward. The example
  `docs/vessel/SEMISUB.DPV`: a made-up 90 m × 90 m semisub, six azimuths in three pairs, made-up level 2 tables
  (replace them with your model tests' or CFD's); put `LOA 90` in DPOPS.TXT.

```
NAV47 DPOPS 1
PLATFORM EXAMPLE PQ,26.70000,50.50000
SIZE 40 30          # m: along ORIENT, across (SIZE 40: a square)
ORIENT 030          # the bearing face 0 looks to; faces 1 2 3 at +90 +180 +270
HEIGHT 45           # m
SOLID 0             # 1: the waves sheltered too
FACE AUTO           # or 0..3
SIDE STBD           # STERN STBD PORT BOW
PARALLEL 1          # starboard or port side to: along the face (the usual set-up); 0: within TOL
STANDOFF 10         # m: the working point (the middle of the side, the stern, the bow) off the face
MINCLEAR 5          # m: a turned heading moves her out until no corner is closer than this
TOL 30              # degrees either side of square
SHELTER 0.30 5.0    # the wind left close in, the lee's length (platform heights)
LOA 95
LIM TUN 30          # a type (TUN AZI AZD PROP, AZ both azimuths) or a thruster's name, % of full thrust
```

It is a static balance (DNV level 1). It does not model position excursions, thruster wash on the platform, or
shelter from the current. **Planning, not operations:** check against the vessel's DP FMEA, ASOG and capability
plots. `make test-dp` checks it:
- without lee or limits, every case gives the same answer as DPCAP47's own `dp_held`;
- the hull stays at least STANDOFF m off, on every side, face and heading;
- the lee works as described;
- the limits hold.

## GPS: the fix, the passage, DR

NMEA (a GPS, DGPS, the gyro, the log) comes in over USB: the DM42n's USB port is a device, so a PC, a laptop, a
Raspberry Pi or the web page is the **bridge**. It reads the ship's NMEA network, a USB GPS or a log, and sends the
sentences on the calculator's serial console, channel 2. **GPS SET: NMEA INPUT ON** reads them, in both builds
(DMCP5 3.58's console and TinyUSB).

**NMEA OUTPUT: the calculator as a GPS.** **GPS SET: NMEA OUTPUT ON** (or **SHIFT 0 → USB serial console → GPS: NMEA
out**) sends, every second on channel 2, what a GPS sends: `RMC GGA VTG ZDA`, `HDT` when the gyro's heading is known,
and with a route being monitored the autopilot's `RMB APB XTE` (the next waypoint `WP004` …, the cross-track error,
the bearing to it). The position is the one NAV47 uses: the GPS's (quality, satellites, HDOP and its own time passed
on), dead reckoning marked as such (`RMC … E`, `GGA` quality 6), or SET's position as **not a fix** (`RMC V … M`,
quality 0), so a chart plotter never takes a typed position for a real one. The variation is the GPS's, else WMM's.
Open the port in any program that reads a GPS (OpenCPN, gpsd, a terminal): DMCP puts the channel byte `0x12` before
each line, which NMEA readers skip (they wait for `$`); a plain terminal shows it as an invisible control character.
Turn the screen stream (USB) off for a clean stream. The lines go out only while a program has the port open; the
setting is kept in `NAV47.CFG` and comes back on at start. `make test-gps` reads them back with NAV47's own parser.

```
python3 tools/nmea_bridge.py --udp 10110                       # the ship's NMEA network (NMEA over IP)
python3 tools/nmea_bridge.py --serial /dev/ttyUSB0 --baud 4800 # a GPS, or the ship's NMEA 0183 through a USB adapter
python3 tools/nmea_bridge.py --serial /dev/ttyUSB0 --serial /dev/ttyUSB1:4800   # the GPS and the gyro
python3 tools/nmea_bridge.py --gpsd localhost:2947             # gpsd
python3 tools/nmea_bridge.py --file log.nmea                   # a log (python3 test/nmea/make_log.py log.nmea)
```

The calculator holds 256 bytes a channel (three sentences) and reads them every 0.2 s while the GPS is on, so the
bridge keeps the sentences NAV47 uses (RMC GGA GNS GSA VTG ZDA GST, HDT THS HDG, VHW; GSV every 5 s), always the
latest, 200 bytes at a time. The web page's **GPS** tab does the same from Chrome (Web Serial): *Connect a GPS*,
*Connect the DM42n*.

![The web page's GPS tab](docs/gps_web.png)

On the web page the **Route** tab monitors the route with the GPS too (the same passage engine): the Live card, the
Asiana on the chart with her wake and track, the XTE limits, the alarms, MOB, and the Bow view with your platforms.
The GPS tab's **Demo** sails your route (1 to 60 times faster): `web/index.html#tab=route&ex=field&gpsdemo&gpsx=30`.

![The web page's Route tab with the GPS](docs/gps_web_route.png)

![FIX, SATS, NAV, BOW, the live CHART, DR](docs/gps_views.png)

*(Simulator pictures: a made-up track from test/nmea/make_log.py, made-up platforms.)*

| Page | |
|---|---|
| **FIX** | the position (big), the source: **GPS / DGPS / RTK / DR / SET**; 2D / 3D, the satellites used of those seen, PDOP HDOP VDOP, the DGPS station and its age, the error (GST, 1σ), the GPS's UT against the clock; SOG COG, the gyro's HDG, the log's STW. **7** drops the anchor (the anchor watch: its distance and bearing, an alarm outside the radius). **ENTER**: the Sun's bearing by the gyro, typed: the gyro error (the azimuth from the almanac) |
| **SATS** | the sky: each satellite at its elevation and azimuth, a symbol a system (● GPS ■ GLONASS ◆ Galileo ▲ BeiDou ✕ SBAS ...), filled when used in the fix; the counts used / seen; the signal bars (dB-Hz). **4 6** one system's bars. **0** the Sun, the Moon, the planets and the stars on the same sky |
| **NAV** | the passage on the plan (ROUTE, PLAN): the active leg, **TO WPn** (or its name): BRG, DTG, CTS, the next leg's course; the next user waypoint's distance, **ETA** and TTG, the **final** one's; at SOG (the plan's speed when stopped). SOG (big), COG, HDG, **SET and drift** (the ground vector less the water vector: gyro and log); your **three nearest objects** (BRG, distance, CPA and in how long; inverse, and the alarm ZONE AHEAD, when the CPA is inside its zone within 30 min); the **XTE** bar with its limits, STEER PORT / STBD. The next leg at the arrival circle or past the waypoint (AUTO), or by hand. **4 6** the previous / next leg, **5** start on the leg nearest, **0** the live CHART |
| **BOW** | the view over the Asiana's bow from the helideck (or your `BOW.BMP`): the route a lane to the horizon (its edges the XTE limits), the waypoints' flags, the turn ahead (TURN AHEAD 096°), your platforms as jackets and deck modules in perspective (to their outline, seen from 20 m; drawn bigger far off), growing as she closes and passing by, their zones dotted on the sea, the Sun or the Moon at their bearings, the sea coming at her speed |
| **GPSSET** (8 2 scroll; the field's help on the last line) | NMEA INPUT; NMEA OUTPUT (above); POSITION: AUTO (the GPS, DR when the fix is lost), DR ONLY, OFF (SET's); SET FOLLOWS (the GPS's position to SET once a minute: the almanac, the tides AUTO, the zones and HERE follow); UT FROM GPS (NAV47's times follow the GPS; the calculator's own clock and date are left alone: set them in SHIFT 0); DR AFTER (s); the DR's COURSE and SPEED (typed, or the gyro / COG and the log / SOG); the XTE limit, the arrival circle, the next leg AUTO or by hand; the anchor's radius; the alarms; MOB clear |

- **The live CHART** (NAV **0**): the Asiana from above, to scale when the chart is that close (else 40 px), her
  wake moving and bending in a turn, her heading line and the COG vector (6 minutes), her track (a point every 10 s),
  the active leg's XTE limits (dotted), the next waypoint ringed, the box: BRG, DTG, ETA, XTE, the final distance.
  **1** FOLLOW (on: she stays in the middle), **7 9** zoom (to 0.6 nm across), **0** the globe.
- **DR**: when the fix is lost (DR AFTER, 10 s) the position goes on from the last fix with the gyro's heading and the
  log's speed, or what you typed (DR COURSE, DR SPEED: a speed by hand). FIX shows the time without a fix and where
  the course and speed come from (G gyro, C COG, M typed; L log, S SOG); when the fix comes back, how far the DR was.
- **Alarms** (a beep, the alarm over the top bar, **ENTER** acknowledges): OFF TRACK (XTE over the limit), WAYPOINT,
  ARRIVED, NO FIX: DEAD RECKONING, ANCHOR DRAGGING, IN THE ZONE (a platform's), MOB.
- **MOB**: **R/S** on any GPS page or the live chart: the position now; every GPS page and the chart show its
  bearing and distance (FIX and GPSSET its position too) until GPSSET clears it.
- **The top bar's position**: while the GPS runs, a tag says where it comes from: on the GPS pages and the live chart
  the vessel's (GPS, DGPS, DR…), every second; on the other pages SET's, tagged with the GPS's source when SET
  FOLLOWS is on, else SET. NAV and BOW show her position too.
- **Your objects**: `/NAV47/OBJECTS.CSV`, the web page's objects file (Route tab, *objects.csv*: `type, name, lat,
  lon[, zone m[, orient[, face m[, side m]]]]`): platforms, rigs, wellheads, SPMs, wrecks, buoys, lights, ports with
  their zones (dotted), the platforms to scale when they show, on CHART, VOYAGE, the live chart and BOW; IN THE ZONE
  inside one.
- **Your vessel's pictures**: two BMP files in `/NAV47/`, made or changed with any paint program (1, 4, 8, 24 or
  32 bits, not compressed). Dark pixels are ink, light are paper; light pixels joined to the edge (the sky and the sea
  round her) and pure magenta are see-through. FILES **LOAD** reads them again.
  - `BOW.BMP`: over the bow from the bridge or the helideck, for **BOW**; up to 400 x 150, drawn at the bottom in the
    middle (its top a little below the horizon).
  - `SHIP.BMP`: the vessel from above, **bow up**, for the live **CHART**; up to 64 x 160, turned to her heading, at
    her true length when the chart is that close, else its own size.
  - Templates: `docs/vessel/BOW.BMP`, `docs/vessel/SHIP.BMP` (NAV47's own drawings). From a photo:
    `python3 tools/vessel_bmp.py bow photo.jpg BOW.BMP --top 820 --dither --png check.png` (`--top`: the stem's row
    in the photo); a picture from above: `python3 tools/vessel_bmp.py ship top.png SHIP.BMP --length 64`. The web
    page takes the same files (Route tab, Bow view: *Bow picture*, *Ship icon*). A photo of your ship stays yours:
    don't commit it.
- **Tests**: `make test-gps`: the parser on known sentences and a synthetic log (GPS, GLONASS, Galileo, BeiDou, SBAS,
  DGPS, a loss of the fix, the gyro, the log, bad checksums), the DR and the current against the log's, and the
  passage against geographiclib (XTE, along-track, DTG, BRG on geodesic and rhumb legs; the advance, the alarms).
  The simulator replays a log: `NAV47_NMEA=log.nmea build/sim F6 F6 F6 F1 WAIT:1000 ... SNAP:fix`.

## The screen on your PC (USB)

**`>> >>` USB** (it shows `USB*` while on) sends the screen to the PC over the USB cable, through **DMCP5's serial
console** (DMCP5 3.58, IFC 3.18, the official SDK headers in `dmcp/`). Two builds, **the same stream to the PC**,
so the same tools and commands work with both:

| build | runs the USB | needs | the calculator while USB is on |
|---|---|---|---|
| `make` (USB=sercon) | DMCP5 3.58 itself | DMCP5 3.58 (the .pg5 has IFC 18; an older DMCP5 refuses to load it) | sleeps as usual |
| `make USB=tinyusb` | NAV47, with **TinyUSB** (`src/usb/`, `third_party/tinyusb`, MIT) | any DMCP5 | does not sleep (it would stop the USB) |

USB turns on the console and its LCD stream (`SERIO_IS_ENABLED`, `SERIO_SEND_LCD`); every changed LCD row goes out on
channel 0 (`L <yy> ` + 400 pixels, `yy` in lower-case hex, as the calculator sends it). When the PC asks for the whole
screen (`L`), NAV47 gets the key code 77: it redraws and calls `lcd_forced_refresh()`. Your DMCP settings come back
when the last of NAV47's USB users (the screen, the NMEA in, the NMEA out) goes off, or when you leave. INFO shows the
state. The program side is one file, `src/sercon.c`, in both builds; `src/sercon_ifc.h` adds the TinyUSB build's calls.

**SHIFT 0 → USB serial console** has the switches together, each with its check box: *Screen to the PC*, *GPS: NMEA in
(ch 2)*, *GPS: NMEA out (ch 2)*, and DMCP's own streams while NAV47 has the console on: *Send keys*, *Send printf*,
*Send IR printer* (kept in `NAV47.CFG`).

In the TinyUSB build `src/usb/usbcon.c` **plays DMCP's serial console** over our own port (the firmware's
`usb_acm_on()` leaves the port disconnected, USB47's register probe: `DCTL.SDIS` stays 1): the same channels, the same
`V`, `KPhh`/`KR`/`K hh` and `L` from the PC, the same LCD rows (the line buffer's layout is learnt once, then each row
is sent as DMCP sends it). On purpose it differs only in: `V` answers `DMCP5 TinyUSB`, `B` (DFU) is ignored, no key
reports (`SERIO_SEND_KEYS`: DMCP5 has no call for programs to read the keys held), and a write waits for the PC
instead of losing its end. `make test-usb` checks it on the PC against the data sheet; `make sim USB=tinyusb` and
`make sim` give the same `acm.out` for the same keys (only INFO's USB line differs).

`make both` builds the two side by side: `build/NAV47.pg5` (DMCP5 3.58) and `build/tinyusb/NAV47.pg5` (any DMCP5).

`tools/dm42view.py` sends `V` and `L` when it opens the port, so the whole screen comes at once, then every change:

```bash
python3 tools/dm42view.py                      # the screen in the terminal (Braille dots), new at every change
python3 tools/dm42view.py --zoom 200,16,200,160 # a part, bigger: the small letters readable
python3 tools/dm42view.py --png shots/          # and a PNG of every screen (Pillow)
python3 tools/dm42view.py --once --png .        # one PNG, then exit
python3 tools/dm42view.py --raw                 # also every line received (checking the stream)
```

**The keys from the PC** (both builds): the console takes keys from the PC on channel 0 (`KPhh` holds key
`hh`, DMCP's key code, `KR` releases it) and the program gets them as real keys. Any program, the C47 too:

```bash
python3 tools/dm42view.py --keys                 # the screen and the PC keyboard: digits . + - * / Enter Backspace,
                                                 # Esc = EXIT, arrows, Tab = SHIFT, F1-F6; ":SIN" Enter for any key
python3 tools/dm42view.py --send "SHIFT 7 ENTER WAIT:500 F1"     # press these keys, then exit
python3 tools/dm42view.py --c47 "2 ENTER 3 + SIN STO 01" --once --png .   # C47 commands keyed in, then a PNG
python3 tools/c47keys.py --layout                # the C47 keyboard as read from ~/opt/c43/src/c47/assign.c
```

`tools/c47keys.py` turns C47 commands into keys: numbers (digits, `.`, `E`, `CHS`), any command on a key (primary,
f or g: the names of Almanac 47's `C47_items_master.tsv`), a command's parameter (`STO 01`), `k:NAME` for a key as it
is, `WAIT:ms`. A command only in a menu is reported (open the menu with `k:...`, then `k:F1`-`k:F6`). f = SHIFT,
g = SHIFT SHIFT by default (`--f`, `--g`): check `--layout` against your C47.

In the simulator (`make sim`, or `make sim USB=tinyusb` for usbcon.c) the serial console writes its stream to `./acm.out`; `HOSTL` in the key script is
the PC sending L: `build/sim F6 F6 F3 F6 F1 HOSTL`, then `python3 tools/dm42view.py acm.out --once --png .`

`tools/dm42view.py` and `tools/nmea_bridge.py` find the calculator by name (`/dev/serial/by-id/…SwissMicros…`, the
TinyUSB build) or by DMCP5 3.58's USB ID **0483:5740** ("STM32 USB Device": no SwissMicros in its names), else
`/dev/ttyACM0`; give the port when another STM32 board is plugged in. Your user needs the `uucp` group (Arch) or
`dialout` (Debian).

## Same precision as Almanac 47

* The astronomy (`src/astro.c`) is the C twin of Almanac 47's `python/native/c47astro.py`, step for step, in double
  precision: VSOP87D Sun and planets, IAU1980 nutation, the Meeus Moon with the DE421 correction terms, the 58 stars
  with IAU2006 precession, aberration and nutation.
* **The full NAVINIT is compiled in.** `src/almdata.c` holds all 4,344 coefficients of NAVINIT_FULL
  (MATA MATST MATM MATP), bit for bit from `c47data.py`. That's 35 KB of the DM42n's 1 MB of program flash,
  with nothing to initialize and no RAM used. No TBL tables are needed: the DM42n computes the series directly.
* `test/test_astro.py` compares every result with the Python twin (302 dates × 71 results): the Moon, the Sun
  events and the phase are bit-identical, everything else within 1×10⁻¹¹°.
* Tides: `src/tide.c` is the twin of Tide 47's exact engine, `python/tide47ref.py` `day_exact` / `sday_exact` (`test/test_tide.py`: 478 checks within
  10⁻¹⁴). Zones: the DST rules agree with the IANA database at every change of 2026, 2027 and 2030
  (`test/test_zones.py`).

## Install on the DM42n

1. **Back up the calculator disk**, then copy `NAV47.pg5` to it (from the GitHub release, or `make`). It needs
   **DMCP5 3.58** or later (an older DMCP5 refuses to load it). For an older DMCP5, build `make USB=tinyusb`
   (build/tinyusb/NAV47.pg5: the same program, it runs the USB itself; not in the release). Also keep `DM42-x.yy.pg5`
   on the disk to go back to Free42.
2. Press **RESET while holding F1** to open the DMCP menu, then **Load program → NAV47.pg5**.
3. **SET** (`>>` `>>`, then SET): your position in DD.MMm (as Almanac 47: `26.30` = 26°30′, **+/−** for south / west)
   and **CLOCK TZ**: how far the calculator clock is from UT (+3 for a clock on Gulf time).
4. **SHOW TIMES**: UT or LOCAL (LT). Switch it any time with **+/−** on any page.

To go back to Free42: **RESET + F1 → Load program → DM42-x.yy.pg5**.

## Keys

| Key | Action |
|---|---|
| **F1-F6** | the soft keys; `>>` the next row (ALMAN SPLIT SKY ALLSK MOON / ANIM T&F TIDE ROUTE ZONES / SET GPSSET USB FILES INFO / FIX SATS NAV BOW DP / WPTS LOAD SAVE NEW CMPS) |
| **UP DOWN** | views: one hour later / earlier (as Almanac 47). ZONES: the cities. SET / STATNS / ROUTE: move |
| **4 6 / 7 9** | views: 10 minutes / one day. ZONES: zone west / east. TIDE: High Water before / after |
| **1 3** | TIDE: day before / after |
| **5** | back to now (ZONES: the zone of your clock) |
| **+/−** | every page: the times in UT or local time (LT), saved. Entering a position: south / west |
| **0** | MOON: the view from the south |
| **ENTER** | TIDE: the station list. SET, ROUTE: edit (ENTER again to confirm, EXIT or CANCEL to cancel) |
| **EXIT** | back to ALMANAC |
| **SHIFT EXIT** | power off (settings saved to `/NAV47/NAV47.CFG`) |
| **SHIFT 0** | setup: time, date, beep, USB disk, **USB serial console** (the screen, NMEA in and out, DMCP's streams), System |

**Time:** LIVE uses the calculator clock minus CLOCK TZ. FIXED (SET → TIME) uses a date and UT you enter, for
planning or for checking against the Nautical Almanac.

**UT or LT:** SET → SHOW TIMES, or **+/−** on any page, shows every time in UT or in local time. The header says which
(`UT` / `LT`). Local is the CLOCK TZ on the views (ALMANAC, SPLIT, SKY, ALLSKY, ANIM, MOON47: rise, set, meridian
passage and twilights are then those of your local day), on T&F and on ZONES; TIDE keeps the station's own zone, as a
tide table does (`UTC+3`), and in UT shows `UT (day UTC+3)`: the same station day, its times and hour axis in UT.

## Private data: Aramco tables, Admiralty constants, GEOSA streams, the FLOW atlas

Nothing private is in this repository. You have two ways to get your private data onto your own calculator:

**A. Compiled into your own `.pg5`.** Point the build at your local Tide 47 checkout:

```bash
make TIDE47=~/opt/tide47
```

The build reads `python/stations_private.py`, `streams_private.py` and `flow_private.py` (the git-ignored files that
Tide 47's `make_private*.py` and `make_flow.py` write) into `build/gen/tidedata_priv.c`. They appear first in the
station list as PRIVATE, and TIDE uses the atlas with its reference station (Ras Tanura). `build/` is ignored
by git. **Keep that `.pg5` to yourself.** A plain `make` builds the public version.

**B. As files, loaded in the FILES menu.** Write them on your computer and copy them to `/NAV47/TIDES/` on the
calculator:

```bash
python3 tools/gen_tides.py files ~/opt/tide47 /path/to/DM42n/NAV47/TIDES --private-only
```

That writes one `.TID` file per region (stations: tides and streams) and `FLOW.FLW` (the atlas). On the
DM42n: **>> >> → FILES → TID** (or **FLW**) and choose the file. Loaded files are remembered and reloaded at start;
CLEAR forgets them. The format is plain text (see `src/tidefile.c`), so you can also write a station by hand.

**C. TICON-3's gauges of the regions you choose** (public, CC BY 4.0; TICON_3.zip in ~/Downloads):

```bash
make ticon-list                       # the regions (GULF, REDSEA, MED, NWEUR, CARIB...) and their gauges
make ticon-pick                       # the list, then type the numbers or codes: 1,7,NWEUR
make ticon-pick AREAS=GULF,REDSEA     # no questions;  BOX="22 30 47 57 MYAREA" your own rectangle
```

The files go to `build/ticon/pick/T<REGION>.TID` (200 stations a file at most): copy them to `/NAV47/TIDES/` and
load them with **TID**. Named after the nearest town, the time zone of its country (ZONES47), LAT as the datum.

## Build

```bash
sudo pacman -S arm-none-eabi-gcc arm-none-eabi-newlib make python      # Arch (Debian: gcc-arm-none-eabi)
make                       # build/NAV47.pg5  (public data)
make TIDE47=~/opt/tide47   # + your private data
make test ALMANAC47=~/almanac47 ZONES47=~/zones47 TIDE47_TEST=~/opt/tide47   # the C engines vs the Python twins
make data  ...             # regenerate src/ data from the 47 repositories (same paths)
make sim                   # PC simulator: build/sim, pictures with test/sim/render.py
make check                 # the simulator with ASan/UBSan through every page, bad OBJECTS.CSV lines included
make test-gps test-geo test-dp test-usb
pip install -r requirements.txt   # the Python the tests and tools need (geographiclib, mpmath, Pillow, ...)
```

## Inside

| | |
|---|---|
| `src/astro.c` `almdata.c` | Almanac 47's astronomy and its NAVINIT_FULL series (`tools/gen_almanac.py`) |
| `src/zones.c` `zonedata.c` | Zones 47: 38 zones, 311 cities, tzdata 2026e, the dot map (`tools/gen_zones.py`) |
| `src/tide.c` `tidecons.c` `tidedata_pub.c` | Tide 47's engine, its 60 constituents, 32 public stations (`tools/gen_tides.py`) |
| `src/tidefile.c` | the `.TID` / `.FLW` file reader |
| `src/views.c` `c47scr.c` `fonts21.c` | Almanac 47's views on a C47 screen layer (PIXEL, AGRAPH), glyphs47 symbols and tinyFont (`tools/gen_fonts21.py`) |
| `src/ntext.c` | the page text in the C47 standard font on 16-pixel rows; the degree sign |
| `src/moon47.c` | MOON47, the C twin of Almanac 47's `python/moon47.py` (`test/test_moon47.py`: 400 dates, identical) |
| `src/route.c` | ROUTE: rhumb line and great circle |
| `src/sercon.c`, `src/usb/usbcon.c`, `tools/dm42view.py` | the screen to the PC over DMCP5's serial console (DMCP's own, or played over TinyUSB), and its viewer |
| `src/gfx.c` `fonts.c` | the other pages, C47 standardFont and tinyFont (`tools/gen_fonts.py`) |
| `src/main.c` | the menus, keys, main loop, SET, FILES, INFO, ZONES, the views; the state's types in `app.h` |
| `src/tide_ui.c` `route_ui.c` `dp_ui.c` | the tide pages (STATNS, T&F, TIDE); ROUTE, PLAN, COMPARE, CHART, VOYAGE, ETA; DP OPS, ABS SKP |
| memory | 500 KB of program flash. Static RAM 5.9 KB of 8 KB (the TinyUSB build 7.9 KB); the rest is on the heap |

## Data and credits

* Astronomy: VSOP87 (Bretagnon & Francou), IAU1980 nutation, Meeus *Astronomical Algorithms*, JPL DE421 fit, as in Almanac 47.
* Time zones: the IANA tz database (public domain). Map land mask: GLOBE / NOAA (global-land-mask).
* Tides: NOAA CO-OPS harmonic constants (public domain); TICON-3 (CC-BY 4.0, Piccioni et al.).
* Fonts: the C47 standardFont and tinyFont, (c) the C43/C47 authors, GPL v3.
* `dmcp/`, `stm32_program.ld`: SwissMicros DMCP5 SDK (BSD-3, "NOMAS": not manufacturer supported).

Written with the help of AI. I review and check the results and take responsibility for this project and its
mistakes. See `AI_ASSISTANCE.md` for the responsible-use statement.

**DOES NOT REPLACE THE NAUTICAL ALMANAC OR OFFICIAL TIDE TABLES. Not for use as the primary means of navigation.**

GPL-3.0-or-later © 2026 Victor Valdes.
