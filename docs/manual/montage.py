#!/usr/bin/env python3
"""montage.py - the README's and the forum's sheets: 8 screens each (4 x 2), a label under each, from the manuals'
pictures (bash docs/manual/screens.sh makes them). The calculator at its own 400 x 240, the web pages scaled.
   python3 docs/manual/montage.py [docs/manual/img] [docs/screens]"""
import sys, os
from PIL import Image, ImageDraw, ImageFont

IMG = sys.argv[1] if len(sys.argv) > 1 else "docs/manual/img"
OUT = sys.argv[2] if len(sys.argv) > 2 else "docs/screens"
FONT = "/usr/share/fonts/TTF/DejaVuSans-Bold.ttf"
if not os.path.exists(FONT): FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"

SHEETS = {   # name: title, [(picture, label)] x 8
    "1_almanac_tides": ("NAV47 2.2 on the DM42n: the almanac, the tides, the zones", [
        ("calc_almanac", "ALMANAC"), ("calc_split", "SPLIT"), ("calc_sky", "SKY"), ("calc_allsky", "ALL SKY"),
        ("calc_moon", "MOON"), ("calc_tf", "T&F: tide and flow"), ("calc_tide", "TIDE"), ("calc_zones", "ZONES")]),
    "2_passage": ("NAV47 2.2 on the DM42n: passage planning", [
        ("calc_route", "ROUTE"), ("calc_wpts", "WPTS"), ("calc_plan", "PLAN"), ("calc_chart", "CHART"),
        ("calc_voyage", "VOYAGE"), ("calc_eta", "ETA"), ("calc_set", "SET"), ("calc_files", "FILES")]),
    "3_gps": ("NAV47 2.2 on the DM42n: the GPS", [
        ("gps_fix", "FIX"), ("gps_sats", "SATS"), ("gps_nav", "NAV: the passage monitor"), ("gps_bow", "BOW"),
        ("gps_chart", "the live CHART"), ("gps_dr", "DR: the fix lost"), ("gps_mob", "MOB"), ("gps_set", "GPSSET")]),
    "4_dp": ("NAV47 2.2 DP OPS: a DSV at DNV level 1, a semisub at level 2 (her own cw= cc= cd= tables)", [
        ("calc_dp_wind", "DSV: BEST H, 25 kn"), ("calc_dp_bestl", "DSV: BEST L"),
        ("calc_dp_fail", "DSV: the worst failure"), ("calc_abs", "DSV: ABS SKP"),
        ("calc_dp_semi", "semisub L2: BEST H, 25 kn"), ("calc_dp_semi_bestl", "semisub L2: BEST L"),
        ("calc_dp_semi_fail", "semisub L2: the worst failure"), ("calc_abs_semi", "semisub: ABS SKP")]),
    "5_web": ("NAV47 2.2 in the browser: the same C, compiled to WebAssembly", [
        ("web_route_plan", "Route: planned round the zones"), ("web_live", "Live: monitored by the GPS"),
        ("web_ports", "Port to port"), ("web_flight", "Flight"), ("web_heli", "Helicopter"),
        ("web_dp_semi", "DP: the semisub, level 2"), ("web_compass", "Compass"), ("web_calc", "Calculator: the DM42n program")]),
    "7_compass_mob_usb": ("NAV47 2.2 on the DM42n: the compass, MOB, the USB", [
        ("calc_compass", "COMPASS: gyro error"), ("calc_devcard", "the deviation card"),
        ("gps_mob", "MOB: the alarm"), ("gps_mob_fix", "MOB: back to the mark"),
        ("gps_mob_bow", "MOB: BOW"), ("calc_usb", "USB: the screen to the PC"),
        ("calc_anim", "ANIM: the Sun and the Moon"), ("web_gps", "the GPS in the browser")]),
}
CW, CH = 400, 240            # a cell: the DM42n's screen
WEBW, WEBH = 560, 400        # a web cell
GAP, LAB, TOP = 10, 26, 44
BG, INK = (246, 244, 238), (40, 40, 40)


def cell(name, w, h):
    im = Image.open(os.path.join(IMG, name + ".png")).convert("RGB")
    if name.startswith("web_"):
        im = im.crop((0, 0, im.width, min(im.height, im.width * h // w)))   # the top of the page
        return im.resize((w, h), Image.LANCZOS)
    return im.resize((w, h), Image.NEAREST if im.width == 2 * w else Image.LANCZOS)


def sheet(name, title, items):
    web = items[0][0].startswith("web_")
    w, h = (WEBW, WEBH) if web else (CW, CH)
    W, H = 4 * w + 5 * GAP, TOP + 2 * (h + LAB) + 2 * GAP
    out = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(out)
    d.text((GAP, 10), title, fill=INK, font=ImageFont.truetype(FONT, 22))
    f = ImageFont.truetype(FONT, 15)
    for i, (pic, lab) in enumerate(items):
        x, y = GAP + (i % 4) * (w + GAP), TOP + (i // 4) * (h + LAB + GAP)
        out.paste(cell(pic, w, h), (x, y))
        d.rectangle((x - 1, y - 1, x + w, y + h), outline=(150, 150, 150))
        d.text((x + w // 2, y + h + 5), lab, fill=INK, font=f, anchor="mt")
    if web: out = out.convert("P", palette=Image.ADAPTIVE, colors=128)
    out.save(os.path.join(OUT, name + ".png"), optimize=True)


os.makedirs(OUT, exist_ok=True)
for n, (t, it) in SHEETS.items():
    sheet(n, t, it)
print(len(SHEETS), "sheets in", OUT)
