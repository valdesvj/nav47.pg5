/* sercon.c - NAV47: the screen on the PC through DMCP5's serial console, in both builds:
 *   make                  (USB=sercon)  DMCP5 3.58's own console (IFC 3.18): DMCP runs the USB
 *   make USB=tinyusb      the same console played by src/usb/usbcon.c over our own TinyUSB port (any DMCP5)
 * The PC sees the same stream either way, so tools/dm42view.py (screen, --keys, --send, --c47) works with both.
 *
 * With SERIO_SEND_LCD on, every changed row goes out on channel 0 at each refresh ("L <yy>" + the 400 pixels); when
 * the PC sends L the program gets key 77: it redraws and calls lcd_forced_refresh() so every row goes out. So the
 * program only switches the console and the LCD stream on (>> >> USB), handles key 77 (main.c), and gives back the
 * user's DMCP settings when it ends or the USB goes off. In the TinyUSB build usbcon.c sends the rows at
 * usbview_send() (after each redraw) and runs the USB in usbser_idle() (the CPU must not sleep).
 * Copyright (C) 2026 Victor Valdes - GPL-3.0-or-later. */
#include <main.h>
#include <dmcp.h>
#include <stdio.h>
#include <string.h>
#include "usbview.h"
#include "usbser.h"
#include "sercon_ifc.h"
#include "gpsin.h"

#define RD SER_IOCTL_READ
static int on, was_en = -1, was_lcd = -1, redraws;
static int gps_on, gps_lines, gps_ovf;            /* GPS: NMEA in on channel 2 (the console on, no LCD stream) */
static int out_on, out_lines;                     /* NMEA out on channel 2 (GPS SET > NMEA OUTPUT) */
static int streams;                               /* USB_SEND_*: DMCP's other streams, SHIFT 0 > USB serial console */
static const int XOP[3] = { SERIO_SEND_KEYS, SERIO_SEND_PRINTF, SERIO_SEND_IR };
static int was_x[3] = { -1, -1, -1 };

static int sw(int op) { return usb_serial_ioctl(op, RD); }
static void put_back(int op, int v) { if (v == 0 || v == 1) usb_serial_ioctl(op, v); }   /* only a real 0 / 1 */

/* the console's users: the screen (on), the GPS in, the NMEA out. The first one on keeps the user's DMCP switch,
   the last one off gives it back. 1: the console is on */
static int users(void) { return on || gps_on || out_on; }
static void apply_streams(void) { for (int i = 0; i < 3; i++) usb_serial_ioctl(XOP[i], (streams >> i) & 1); }
void usb_streams_set(int bits) { streams = bits & 7; if (users()) apply_streams(); }
int usb_streams(void) { return streams; }
static int con_up(const char *who) {
#ifdef SERCON_TINYUSB
  if (!users()) usbcon_ident(who, PROGRAM_VERSION);
#else
  (void)who;
#endif
  int first = !users();
  if (first) { was_en = sw(SERIO_IS_ENABLED); for (int i = 0; i < 3; i++) was_x[i] = sw(XOP[i]); }
  usb_serial_ioctl(SERIO_IS_ENABLED, 1);
#ifdef SERCON_TINYUSB
  if (sw(SERIO_IS_ENABLED) != 1) return 0;        /* no USB power or no memory: usbview_state says which */
#endif
  if (first) apply_streams();
  return 1;
}
static void con_down(void) {
  if (users()) return;
  for (int i = 0; i < 3; i++) put_back(XOP[i], was_x[i]);
  put_back(SERIO_IS_ENABLED, was_en);
}

void usbview_on(void) {
  if (on) return;
  if (!con_up("NAV47 screen")) return;
  was_lcd = sw(SERIO_SEND_LCD);
  usb_serial_ioctl(SERIO_SEND_LCD, 1);
  on = 1;
}

void usbview_off(void) {
  if (!on) return;
  put_back(SERIO_SEND_LCD, was_lcd);              /* the user's DMCP settings, as they were */
  on = 0;
  con_down();                                     /* the GPS still reads or writes: the console stays on */
}

/* GPS: the console on for channel 2's input (the bridge's NMEA), the LCD stream left as it is */
int gpsin_on(void) {
  if (gps_on) return 1;
  if (!con_up("NAV47 GPS")) return 0;
  while (usb_serial_read_line(GPSIN_CH, NULL, USIN_CHAN_SIZE, NULL) > 0) {}   /* what waited: old */
  gps_on = 1;
  return 1;
}

void gpsin_off(void) {
  if (!gps_on) return;
  gps_on = 0;
  con_down();
}

/* NMEA out: the console on; the lines go out only while a PC has the port open (else DMCP would keep them) */
int nmeaout_on(void) {
  if (out_on) return 1;
  if (!con_up("NAV47 GPS")) return 0;
  out_on = 1;
  return 1;
}
void nmeaout_off(void) {
  if (!out_on) return;
  out_on = 0;
  con_down();
}
int nmeaout_is_on(void) { return out_on; }
int nmeaout_count(void) { return out_lines; }
int nmeaout_line(const char *s) {
  if (!out_on) return -1;
#ifdef SERCON_TINYUSB
  usbcon_poll();
#endif
  if (sw(SERIO_IS_CONNECTED) <= 0) return 0;      /* nobody listening: dropped */
  char b[100];
  int n = snprintf(b, sizeof b - 2, "%s", s);
  if (n > (int)sizeof b - 3) n = (int)sizeof b - 3;
  b[n++] = '\r'; b[n++] = '\n';
  usb_serial_write(GPSIN_CH, b, n);
  out_lines++;
  return 1;
}

int gpsin_is_on(void) { return gps_on; }
int usb_any_on(void) { return users(); }
void gpsin_counts(int *lines, int *ovf) { *lines = gps_lines; *ovf = gps_ovf; }

/* the next whole line from channel 2, without its end: its length, 0 none */
int gpsin_line(char *buf, int n) {
  if (!gps_on) return 0;
#ifdef SERCON_TINYUSB
  usbcon_poll();
#endif
  for (;;) {
    uint8_t ovf = 0;
    int k = usb_serial_read_line(GPSIN_CH, (uint8_t *)buf, n - 1, &ovf);
    if (k == 0) return 0;
    if (k < 0) { usb_serial_read_line(GPSIN_CH, NULL, USIN_CHAN_SIZE, NULL); gps_ovf++; continue; }   /* too long */
    if (ovf) { gps_ovf++; continue; }
    buf[k] = 0;
    while (k && (buf[k - 1] == '\n' || buf[k - 1] == '\r')) buf[--k] = 0;
    if (!k) continue;
    gps_lines++;
    return k;
  }
}

int usbview_is_on(void) { return on; }

/* after each redraw: DMCP sends the rows itself at lcd_refresh(); the TinyUSB build sends them now */
void usbview_send(void) {
#ifdef SERCON_TINYUSB
  if (on) { usbcon_lcd_refreshed(); usbcon_poll(); }
#endif
}

/* key 77 (the PC sent L): redraw, then every row goes out */
void usbview_redraw_request(void) {
  redraws++;
  lcd_forced_refresh();
#ifdef SERCON_TINYUSB
  usbcon_lcd_refreshed();
#endif
}

void usbview_state(char *a, char *b, int n) {
#ifdef SERCON_TINYUSB
  int e = usbcon_error();
  snprintf(a, (size_t)n, "USB: TinyUSB serial console %s", on ? "ON, the LCD streamed" :
           e == -1 ? "OFF: NO USB POWER" : e == -2 ? "OFF: no memory" : "OFF");
  if (!on) { snprintf(b, (size_t)n, ">> >> USB: on (connect the cable)"); return; }
  snprintf(b, (size_t)n, "PC %s  port %s  layout %s  redraws %d", sw(SERIO_IS_ACTIVE) > 0 ? "sees it" : "-",
           sw(SERIO_IS_CONNECTED) > 0 ? "open" : "closed", usbcon_layout_ok() ? "ok" : "NOT ok", redraws);
#else
  snprintf(a, (size_t)n, "USB: DMCP serial console %s", on ? "ON, the LCD streamed" : "OFF");
  if (!on) { snprintf(b, (size_t)n, ">> >> USB: on (needs DMCP5 3.58)"); return; }
  snprintf(b, (size_t)n, "cable %s  PC port %s  redraws %d", sw(SERIO_IS_ACTIVE) > 0 ? "in" : "OUT",
           sw(SERIO_IS_CONNECTED) > 0 ? "open" : "closed", redraws);
#endif
}

int usbview_line(int ch, const char *s) {
  char b[256];
  if (!on) return -1;
  int n = snprintf(b, sizeof b - 2, "%s", s);
  if (n > (int)sizeof b - 3) n = (int)sizeof b - 3;
  b[n++] = '\r'; b[n++] = '\n';
  usb_serial_write((uint8_t)ch, b, n);            /* DMCP sends at most 255 bytes a call: an NMEA line is <= 82 */
#ifdef SERCON_TINYUSB
  usbcon_poll();
#endif
  return 0;
}

/* the main loop's wait while the USB is on */
void usbser_idle(uint32_t ms) {
#ifdef SERCON_TINYUSB
  usbcon_idle(ms);                                /* the CPU runs the USB: no sleep (it would stop the USB) */
#else
  sys_timer_start(0, ms);                         /* DMCP runs the USB: sleep; a timer, a key or key 77 wakes */
  CLR_ST(STAT_RUNNING);
  sys_sleep();
#endif
}
