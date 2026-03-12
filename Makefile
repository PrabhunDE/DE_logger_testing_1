# Makefile for DEDatalogger (Omega/OpenWrt cross-build)
# Run from DE-Datalogger root. In Docker: make all CFLAGS_EXTRA="-DROOT_TEST_DEPLOY -DDEDATALOGGER_MQTT_NO_SSL"
# Requires: STAGING_DIR set (e.g. /toolchain/openwrt-sdk/staging_dir), CC=mipsel-openwrt-linux-gcc in PATH

PROJ     := DEDatalogger
TGT      ?= $(STAGING_DIR)/target-mipsel_24kc_musl/usr
# Use cross-compiler when STAGING_DIR is set (Docker/OpenWrt build)
CROSS_PREFIX := mipsel-openwrt-linux-
CC         ?= $(CROSS_PREFIX)gcc
CFLAGS_EXTRA ?=
OUT_DIR  := $(PROJ)/Debug
BINARY   := $(OUT_DIR)/DEDatalogger

# All .c files except tests (exclude test_pending_data.c)
SRCS    := $(PROJ)/app/src/main.c \
           $(PROJ)/app/src/core.c \
           $(PROJ)/app/src/statemachine.c \
           $(PROJ)/config/src/config_parser.c \
           $(PROJ)/datalog/src/datalog.c \
           $(PROJ)/modbus/src/modbus_rw.c \
           $(PROJ)/modbus/src/modbus_rtu.c \
           $(PROJ)/modbus/src/modbus_rw_cgi.c \
           $(PROJ)/network/src/eth_wifi.c \
           $(PROJ)/network/src/quectel.c \
           $(PROJ)/platform/onion_omega2/interfaces/src/GPIO.c \
           $(PROJ)/platform/onion_omega2/interfaces/src/I2C.c \
           $(PROJ)/platform/onion_omega2/interfaces/src/UART.c \
           $(PROJ)/platform/onion_omega2/utils/src/cJSON.c \
           $(PROJ)/platform/onion_omega2/utils/src/callback_timer.c \
           $(PROJ)/platform/onion_omega2/utils/src/debugger.c \
           $(PROJ)/platform/onion_omega2/utils/src/utils.c \
           $(PROJ)/platform/external/mcp3428/src/mcp3428.c \
           $(PROJ)/platform/external/mcp7940/src/mcp7940.c \
           $(PROJ)/platform/external/pca9540b/src/pca9540b.c \
           $(PROJ)/rs232/src/rs232.c \
           $(PROJ)/server/src/http.c \
           $(PROJ)/server/src/JSON.c \
           $(PROJ)/server/src/mqtt.c \
           $(PROJ)/server/src/ntp_client.c \
           $(PROJ)/server/src/pending_data.c

OBJS    := $(SRCS:.c=.o)

# Include paths: project includes (modbus, mqtt headers) and project root for relative includes
INCLUDES := -I$(PROJ)/includes/modbus -I$(PROJ)/includes/mqtt -I.

CFLAGS   := -g -O0 $(INCLUDES) -DROOT_TEST_DEPLOY $(CFLAGS_EXTRA)
LDFLAGS  := -L$(TGT)/lib -lmodbus -lpaho-mqtt3cs -lssl -lcrypto -lpthread -lm

.PHONY: all clean

all: $(BINARY)

$(BINARY): $(OBJS)
	@mkdir -p $(OUT_DIR)
	$(CC) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(BINARY)
