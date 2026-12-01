#!/usr/bin/env python3
"""test_web_settings.py - the web page's Settings tab in headless Chrome (Playwright): the times and the position
source are kept, Night follows the header's button, a backup saved and read back into a fresh browser brings the route
back; the Route tab's Plan shows every column; Live has no editing tools. No console errors anywhere.
    python3 test/test_web_settings.py        (a Python with playwright; Chrome)"""
import json, os, sys
from playwright.sync_api import sync_playwright

URL = 'file://' + os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'web', 'index.html')
CHROME = next((c for c in ('/usr/bin/google-chrome-stable', '/usr/bin/google-chrome', '/usr/bin/chromium') if os.path.exists(c)), None)
bad = 0


def ok(c, what, got=None):
    global bad
    bad += not c
    print('  %s  %s%s' % ('ok  ' if c else 'FAIL', what, '' if c else '   got: %r' % (got,)))


def page(b, errs):
    pg = b.new_context(viewport={'width': 1400, 'height': 900}, accept_downloads=True).new_page()
    pg.on('pageerror', lambda e: errs.append(str(e)))
    pg.on('console', lambda m: errs.append(m.text) if m.type == 'error' else None)
    pg.goto(URL)
    pg.wait_for_function('window.NAV47_UP === true', timeout=60000)
    return pg


def tab(pg, name):
    pg.locator('#tabs button', has_text=name).first.click()
    pg.wait_for_timeout(500)


with sync_playwright() as pw:
    b = pw.chromium.launch(executable_path=CHROME, args=['--no-sandbox'])
    errs = []
    pg = page(b, errs)
    print('== Route: the Plan')
    tab(pg, 'Route')
    pg.locator('#wpex').click(); pg.wait_for_timeout(1500)
    heads = pg.eval_on_selector_all('#plancard th', 'ts => ts.map(t => t.textContent.trim())')
    ok(heads[:3] == ['WP', 'Name', 'Position'] and heads[-1].startswith('ETA'), 'the columns: WP Name Position ... ETA', heads)
    box, card = pg.locator('#plancard table').bounding_box(), pg.locator('#plancard').bounding_box()
    ok(box['x'] + box['width'] <= card['x'] + card['width'] + 1, 'the Plan fits its card (no column cut)', (box, card))
    print('== Live: no editing tools')
    tab(pg, 'Live')
    ok(not pg.locator('[data-tool="wp"]').is_visible() and not pg.locator('#del').is_visible(), '+ Waypoint and Delete hidden')
    ok(pg.locator('[data-tool="move"]').is_visible(), 'Move still there')
    print('== Settings')
    tab(pg, 'Settings')
    ok(pg.locator('#t-settings').is_visible() and pg.locator('#times').is_visible() and pg.locator('#posmode').is_visible(),
       'the tab: Times and Position')
    pg.select_option('#times', 'zt'); pg.wait_for_timeout(200)
    ok(pg.evaluate('localStorage.getItem("nav47web:times")') == '"zt"', 'Times ZT kept')
    pg.click('#setnight'); pg.wait_for_timeout(200)
    ok(pg.evaluate('document.documentElement.classList.contains("night")') and
       pg.evaluate('document.getElementById("night").classList.contains("on")'), 'Night from Settings: the header button too')
    pg.click('#night'); pg.wait_for_timeout(200)
    ok(not pg.evaluate('document.getElementById("setnight").classList.contains("on")'), 'Night off from the header: Settings too')
    ok('6 waypoints' in pg.inner_text('#setdata'), 'your data: the route counted', pg.inner_text('#setdata'))
    with pg.expect_download() as d:
        pg.click('#setbackup')
    path = d.value.path()
    o = json.load(open(path))
    ok(o.get('nav47') == 'web backup 1' and 'nav47web:route' in o['keys'], 'a backup with the route', list(o.get('keys', {}))[:5])
    print('== the backup read into a fresh browser')
    pg2 = page(b, errs)
    tab(pg2, 'Settings')
    ok('0 waypoints' in pg2.inner_text('#setdata'), 'a fresh browser: no route')
    pg2.once('dialog', lambda dg: dg.accept())
    pg2.set_input_files('#setrestore', path)
    pg2.wait_for_function('window.NAV47_UP === true', timeout=60000); pg2.wait_for_timeout(500)
    ok(len(json.loads(pg2.evaluate('localStorage.getItem("nav47web:route")'))['wps']) == 6, 'the route back')
    ok(pg2.evaluate('localStorage.getItem("nav47web:times")') == '"zt"', 'the settings back')
    ok(not errs, 'no console errors', errs[:5])
    b.close()
print('ALL PASSED' if not bad else '%d FAILED' % bad)
sys.exit(1 if bad else 0)
