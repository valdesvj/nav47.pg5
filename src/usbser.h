/* usbser.h - NAV47: the main loop's wait while the USB is on (src/sercon.c, both builds). GPL-3.0-or-later. */
#ifndef NAV47_USBSER_H
#define NAV47_USBSER_H
#include <stdint.h>
void usbser_idle(uint32_t ms);   /* instead of sys_sleep() while the USB is on: until a key, or ms milliseconds */

/* SHIFT 0 > USB serial console: DMCP's other streams on channels 0 and 1 while NAV47 has the console on (the user's
   own DMCP switches given back when it goes off); kept in NAV47.CFG ("USB <bits>") */
#define USB_SEND_KEYS   1
#define USB_SEND_PRINTF 2
#define USB_SEND_IR     4
void usb_streams_set(int bits);
int  usb_streams(void);
#endif
