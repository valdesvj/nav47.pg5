######################################
# NAV47 - DMCP5 program for the SwissMicros DM42n
# Almanac 47 + Zones 47 + Tide 47 in one native program.
#
#   make                          public build (NOAA + TICON-3 stations)
#   make TIDE47=~/opt/tide47      + YOUR private data from that Tide 47 checkout, compiled in:
#                                 python/stations_private.py, streams_private.py, flow_private.py
#                                 (written to build/gen/, never to src/: keep the .pg5 to yourself)
#   make test                     PC tests: C engines against the Python twins (needs the 47 repos)
#   make                          the USB through DMCP5 3.58's serial console (IFC 18: needs DMCP5 3.58)
#   make both                     both: build/NAV47.pg5 and build/tinyusb/NAV47.pg5
#   make USB=tinyusb              the same serial console over our own TinyUSB port (any DMCP5): the same stream,
#                                 so tools/dm42view.py works the same with both
######################################
TARGET = NAV47
BUILD_DIR = build
PYTHON ?= python3
TIDE47 ?=
ALMANAC47 ?= ../almanac47
ZONES47 ?= ../zones47
TIDE47_TEST ?= $(if $(TIDE47),$(TIDE47),../tide47)

USB ?= sercon
# the GPS: NMEA, the position (GPS / DR), the passage, the pages, your objects
GPS_SRC = src/nmea.c src/nmeaout.c src/navfix.c src/passage.c src/gpsui.c src/objects.c src/wpdb.c src/alpha.c src/bmp.c src/ports.c src/wmm.c src/wmmdata.c src/compass.c src/compass_ui.c
C_INCLUDES += -Idmcp -Isrc -Isrc/usb -Ithird_party/tinyusb/src
C_SOURCES  += dmcp/sys/pgm_syscalls.c
ASM_SOURCES = dmcp/startup_pgm.s
C_SOURCES += src/main.c src/tide_ui.c src/route_ui.c src/dp_ui.c src/astro.c src/almdata.c src/gfx.c src/fonts.c src/zones.c src/zonedata.c \
             src/c47scr.c src/views.c src/fonts21.c src/ntext.c src/moon47.c src/route.c \
             src/tide.c src/tidecons.c src/tidedata_pub.c src/tidefile.c $(BUILD_DIR)/gen/tidedata_priv.c \
             $(GPS_SRC)
ifeq ($(USB),sercon)
# the screen through DMCP5 3.58's serial console: DMCP streams the LCD (tools/dm42view.py)
C_SOURCES += src/sercon.c
else
# DMCP5's serial console played over our own TinyUSB port (src/usb/usbcon.c): the same src/sercon.c, the same stream
TUSB = third_party/tinyusb/src
C_DEFS += -DSERCON_TINYUSB -DPLATFORM_IFC_VER=17
C_SOURCES += src/sercon.c src/usb/usbcon.c src/usb/tport.c src/usb/usb_desc.c \
             $(TUSB)/tusb.c $(TUSB)/common/tusb_fifo.c $(TUSB)/device/usbd.c $(TUSB)/class/cdc/cdc_device.c \
             $(TUSB)/portable/synopsys/dwc2/dcd_dwc2.c $(TUSB)/portable/synopsys/dwc2/dwc2_common.c
endif

CC      = arm-none-eabi-gcc
AS      = arm-none-eabi-gcc -x assembler-with-cpp
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

C_DEFS  += -D__weak="__attribute__((weak))" -D__packed="__attribute__((__packed__))"
CPUFLAGS += -mthumb -march=armv7e-m -mfloat-abi=hard -mfpu=fpv4-sp-d16

CFLAGS  = -std=gnu11 $(CPUFLAGS) $(C_DEFS) $(C_INCLUDES) -Wall -fdata-sections -ffunction-sections
CFLAGS += -Wno-misleading-indentation -ffp-contract=off
ifeq ($(DEBUG), 1)
CFLAGS += -O0 -g -DDEBUG
else
CFLAGS += -O2 -g
endif
# the header dependencies, one folder a build (the default and the TinyUSB builds must not share them)
CFLAGS += -MD -MP -MF $(BUILD_DIR)/.dep/$(@F).d

LDSCRIPT = stm32_program.ld
LDFLAGS  = $(CPUFLAGS) -T$(LDSCRIPT) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections \
           -Wl,--wrap=_malloc_r -g -lm

all: $(BUILD_DIR)/$(TARGET).pg5

include geo47.mk
include dpops.mk

OBJECTS  = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

# the private data: regenerated every build from TIDE47 (empty without it)
$(BUILD_DIR)/gen/tidedata_priv.c: FORCE
	@$(PYTHON) tools/gen_tides.py private "$(if $(TIDE47),$(TIDE47),-)" $@.new >/dev/null && \
	  (cmp -s $@.new $@ || mv $@.new $@) && rm -f $@.new && \
	  echo "private data: $(if $(TIDE47),from $(TIDE47),none (public build))"
FORCE:

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

$(BUILD_DIR)/$(TARGET).pg5: $(BUILD_DIR)/$(TARGET).elf tools/pg5tool.py
	$(OBJCOPY) --remove-section .qspi -O binary $< $(BUILD_DIR)/$(TARGET)_flash.bin
	$(OBJCOPY) --only-section   .qspi -O binary $< $(BUILD_DIR)/$(TARGET)_qspi.bin
	@if ! $(PYTHON) tools/pg5tool.py qspi $(BUILD_DIR)/$(TARGET)_qspi.bin src/qspi_crc.h; then \
	   rm -f $(BUILD_DIR)/pgm_syscalls.o $<; $(MAKE) --no-print-directory $@; exit $$?; fi
	$(PYTHON) tools/pg5tool.py pg5 $(BUILD_DIR)/$(TARGET)_flash.bin $@
	$(SIZE) $<

$(BUILD_DIR):
	mkdir -p $@ $@/gen

# regenerate the data from the 47 repositories (committed in src/)
data:
	$(PYTHON) tools/gen_almanac.py $(ALMANAC47)
	$(PYTHON) tools/gen_fonts.py $(ALMANAC47)
	$(PYTHON) tools/gen_fonts21.py $(ALMANAC47)
	$(PYTHON) tools/gen_zones.py $(ZONES47)
	$(PYTHON) tools/gen_tides.py cons $(TIDE47_TEST)
	$(PYTHON) tools/gen_tides.py public $(TIDE47_TEST)

# src/usb/usbcon.c (the TinyUSB build's serial console) on the PC: a fake port and LCD, the data sheet's stream
test-usb: | $(BUILD_DIR)
	gcc -std=gnu11 -Wall -O1 '-D__packed=__attribute__((__packed__))' '-D__weak=__attribute__((weak))' \
	    -DNAV47_SIM -DSERCON_TINYUSB -Itest/sim -Isrc -Isrc/usb -o $(BUILD_DIR)/usbcon_test \
	    test/usbcon_test.c src/usb/usbcon.c
	$(BUILD_DIR)/usbcon_test

# NAV47 GPS: src/nmea.c on the PC, on a synthetic log (test/nmea/make_log.py: made-up positions)
# the gyro error, the deviation, the deviation card's fit and advice (src/compass.c)
test-compass: | $(BUILD_DIR)
	gcc -std=gnu11 -O2 -Wall -Wextra -Isrc -o $(BUILD_DIR)/compass_test test/compass_test.c src/compass.c -lm
	$(BUILD_DIR)/compass_test

# the magnetic variation (src/wmm.c, WMM2025) against NOAA's test values
test-wmm: | $(BUILD_DIR)
	gcc -std=gnu11 -O2 -Wall -Wextra -Isrc -o $(BUILD_DIR)/wmm_test test/wmm_test.c src/wmm.c src/wmmdata.c -lm
	$(BUILD_DIR)/wmm_test test/wmm/WMM2025_TestValues.txt

test-gps: | $(BUILD_DIR)
	$(PYTHON) test/nmea/make_log.py $(BUILD_DIR)/passage.nmea
	gcc -std=gnu11 -Wall -Wextra -O1 -Isrc -o $(BUILD_DIR)/nmea_test test/nmea_test.c src/nmea.c src/navfix.c -lm
	$(BUILD_DIR)/nmea_test $(BUILD_DIR)/passage.nmea
	gcc -std=gnu11 -Wall -Wextra -O1 -Isrc -o $(BUILD_DIR)/nmeaout_test test/nmeaout_test.c src/nmeaout.c src/nmea.c -lm
	$(BUILD_DIR)/nmeaout_test
	gcc -std=gnu11 -Wall -Wextra -O1 -Isrc -I$(GEO47_DIR) -o $(BUILD_DIR)/passage_test test/passage_test.c src/passage.c $(GEO47_SRC) -lm
	$(BUILD_DIR)/passage_test > $(BUILD_DIR)/passage_out.txt
	$(PYTHON) test/passage_verify.py $(BUILD_DIR)/passage_out.txt

test:
	$(PYTHON) test/test_astro.py $(ALMANAC47)
	$(PYTHON) test/test_moon47.py $(ALMANAC47)
	$(PYTHON) test/test_zones.py $(ZONES47)
	$(PYTHON) test/test_tide.py $(TIDE47_TEST)

# the simulator's USB, into ./acm.out: sercon (test/sim/sercon_sim.c plays DMCP's serial console) or tinyusb
# (src/usb/usbcon.c over test/sim/tport_sim.c): both streams the same, tools/dm42view.py acm.out shows either
SIM_USB = $(if $(filter sercon,$(USB)),src/sercon.c test/sim/sercon_sim.c,\
                src/sercon.c src/usb/usbcon.c test/sim/tport_sim.c)
SIM_DEFS = $(if $(filter sercon,$(USB)),,-DSERCON_TINYUSB)
SIM_SRC = test/sim/sim.c src/main.c src/tide_ui.c src/route_ui.c src/dp_ui.c src/astro.c src/almdata.c src/gfx.c src/fonts.c src/zones.c src/zonedata.c \
          src/c47scr.c src/views.c src/fonts21.c src/ntext.c src/moon47.c src/route.c $(SIM_USB) \
          src/tide.c src/tidecons.c src/tidedata_pub.c src/tidefile.c $(BUILD_DIR)/gen/tidedata_priv.c \
          $(GEO47_SRC) src/geo_nav.c src/map47.c $(DPOPS_SRC) $(GPS_SRC)
$(BUILD_DIR)/gen/simfont.h: test/sim/gen_simfont.py
	@mkdir -p $(BUILD_DIR)/gen
	$(PYTHON) test/sim/gen_simfont.py $@

SIM_CFLAGS ?= -O2 -w
SIM_OUT ?= $(BUILD_DIR)/sim
sim: $(SIM_SRC) $(BUILD_DIR)/gen/simfont.h | $(BUILD_DIR)
	gcc -std=gnu11 $(SIM_CFLAGS) -ffp-contract=off '-D__packed=__attribute__((__packed__))' '-D__weak=__attribute__((weak))' \
	    -DNAV47_SIM $(SIM_DEFS) -Itest/sim -Isrc -I$(GEO47_DIR) -Isrc/usb -I$(BUILD_DIR)/gen -o $(SIM_OUT) $(SIM_SRC) -lm

# check: the simulator with ASan and UBSan, walked through every page (test/sim/check.sh)
check: ; bash test/sim/check.sh

# both .pg5 at once: build/<NAME>.pg5 (DMCP5 3.58's console) and build/tinyusb/<NAME>.pg5 (any DMCP5)
both:
	$(MAKE) USB=sercon
	$(MAKE) USB=tinyusb BUILD_DIR=$(BUILD_DIR)/tinyusb

# clean: the compiled output only; the data made once (coast, noaa: downloaded; tidefiles) stay
clean:
	-rm -fR .dep
	-find $(BUILD_DIR) -mindepth 1 -maxdepth 1 ! -name coast ! -name noaa ! -name ticon ! -name tidefiles -exec rm -rf {} + 2>/dev/null

-include $(shell mkdir -p $(BUILD_DIR)/.dep 2>/dev/null) $(wildcard $(BUILD_DIR)/.dep/*)

# the manuals as PDFs: build/manual/ (docs/manual/*.md; the pictures: bash docs/manual/screens.sh)
manual: ; $(PYTHON) tools/make_manual.py build/manual

.PHONY: both clean all test test-usb test-wmm test-compass data sim check manual FORCE
include web.mk
