/* sercon_ifc.h - the DMCP5 3.58 serial console (IFC 3.18): the calls and constants are the official SDK's
 * (dmcp/dmcp.h, dmcp/lft_ifc.h); this adds only what NAV47 needs besides them.
 *
 * make USB=tinyusb (SERCON_TINYUSB, IFC 17): the same three calls are src/usb/usbcon.c's, DMCP's console played over
 * our own TinyUSB port, so src/sercon.c and the PC tools are the same in both builds. There the SDK's fixed-address
 * calls are undone: on an older DMCP5 those slots hold other functions.
 * GPL-3.0-or-later (NAV47); the names and values are SwissMicros'. */
#ifndef NAV47_SERCON_IFC_H
#define NAV47_SERCON_IFC_H
#include <stdint.h>
#include <dmcp.h>

#define SERCON_KEY_REDRAW   77        /* DMCP's key code when the host sent L: draw the screen, lcd_forced_refresh() */

#if defined(SERCON_TINYUSB) || defined(NAV47_SIM)   /* usbcon.c, or the simulator's test/sim/sercon_sim.c */
#undef usb_serial_read_line
#undef usb_serial_write
#undef usb_serial_ioctl
#undef usb_serial_puts
#endif

#ifdef SERCON_TINYUSB                 /* src/usb/usbcon.c: the console over our own TinyUSB port */
void usbcon_ident(const char *product, const char *version);   /* the USB name, and the V answer */
int  usbcon_error(void);              /* after SERIO_IS_ENABLED 1: 0, -1 no USB power, -2 no memory */
int  usbcon_layout_ok(void);          /* the LCD buffer's layout was learnt (else no LCD rows) */
void usbcon_poll(void);               /* the USB, the PC's lines, channel 0, the LCD rows: call often */
void usbcon_lcd_refreshed(void);      /* after each lcd_refresh(): the changed rows go out (DMCP does it itself) */
void usbcon_idle(uint32_t ms);        /* instead of sys_sleep(): runs the USB until a key, or ms milliseconds */
#endif

#endif
