CC       ?= cc
CFLAGS   += -pthread -Wall -Wextra -std=gnu11 -D_DEFAULT_SOURCE -D_BSD_SOURCE
CFLAGS   += -include src/compat.h
CFLAGS   += -I src -I src/fullmac -I src/fullmac/aic8800_fdrv -I src/fullmac/aic_load_fw
CFLAGS   += -I stubs -I stubs/linux -I stubs/net -I stubs/asm -I stubs/uapi -I stubs/asm-generic
CFLAGS   += -Wno-unused-parameter -Wno-unused-variable -Wno-unused-function
CFLAGS   += -Wno-sign-compare -Wno-pointer-sign -Wno-missing-field-initializers
CFLAGS   += -Wno-implicit-fallthrough -Wno-discarded-qualifiers
CFLAGS   += -Wno-int-conversion -Wno-incompatible-pointer-types
CFLAGS   += -Wno-error
CFLAGS   += -DAICWF_USB_SUPPORT -DUSE_5G -DAICFW_USERMODE -DCONFIG_USB_BT
CFLAGS   += -DCONFIG_RWNX_FULLMAC -DCONFIG_BR_SUPPORT
CFLAGS   += -DNX_VIRT_DEV_MAX=4 -DNX_REMOTE_STA_MAX=32
CFLAGS   += -DNX_MU_GROUP_MAX=62 -DNX_TXDESC_CNT=64
CFLAGS   += -DNX_TX_MAX_RATES=4 -DNX_CHAN_CTXT_CNT=3
CFLAGS   += -DCONFIG_USER_MAX=2 -DNX_TXQ_CNT=5
CFLAGS   += -DNX_REMOTE_STA_MAX_FOR_OLD_IC=8
CFLAGS   += -DDEFAULT_COUNTRY_CODE="\"CN\""
CFLAGS   += -DCONFIG_PLATFORM_UBUNTU

LDLIBS   = -lusb -lexecinfo

# FullMAC source files (relative to src/)
FULLMAC_BASE = src/fullmac
FULLMAC_SRC = \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_msg_tx.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_msg_rx.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_main.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_cmds.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_cfgfile.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_utils.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_rx.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_tx.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_platform.c \
	$(FULLMAC_BASE)/aic8800_fdrv/rwnx_mod_params.c \
	$(FULLMAC_BASE)/aic8800_fdrv/ipc_host.c

# Our user-space sources
OUR_SRC = src/main.c src/stubs.c src/usb_transport.c

FULLMAC_OBJS = $(FULLMAC_SRC:.c=.o)
OUR_OBJS    = $(OUR_SRC:.c=.o)

all: aicfw-usermode

aicfw-usermode: stubs/.stubs_created $(OUR_OBJS) $(FULLMAC_OBJS)
	$(CC) $(CFLAGS) -o $@ $(OUR_OBJS) $(FULLMAC_OBJS) $(LDLIBS)

# Build FullMAC objects
$(FULLMAC_BASE)/%.o: $(FULLMAC_BASE)/%.c
	@echo "  CC $<"
	@$(CC) $(CFLAGS) -c $< -o $@

# Build our objects
src/%.o: src/%.c
	@echo "  CC $<"
	@$(CC) $(CFLAGS) -c $< -o $@

# Create stub headers
stubs/.stubs_created: scripts/create_stubs.sh
	@bash scripts/create_stubs.sh
	@touch stubs/.stubs_created

clean:
	rm -f aicfw-usermode $(OUR_OBJS) $(FULLMAC_OBJS)

distclean: clean
	rm -rf stubs/.stubs_created

.PHONY: all clean distclean
CFLAGS   += -DCONFIG_BR_SUPPORT_BRNAME="\"br0\""
