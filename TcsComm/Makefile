###########################################################
################### Makefile Template #####################
# Modify the definitions belows according to              #
# your project requirements                               #
###########################################################

# ---- configurable section (edit as needed) ----

# target platform, selected by CCENV:
#   gcc     host gcc (default)
#   fcu1104 Forlinx i.MX6UL  (ARM Cortex-A7)
#   fcu2601 Forlinx RK356x   (aarch64)
#   MT6816  OpenWrt MIPS
CCENV = gcc

# output executable name
BIN = PowerLink

# compile tool
ifeq ($(CCENV), gcc)
CC = gcc
LFLAGS = ../comm_lib/lib/libcomm_lib.a
else ifeq ($(CCENV), fcu1104)
CC = arm-poky-linux-gnueabi-gcc -march=armv7ve -mfpu=neon  -mfloat-abi=hard -mcpu=cortex-a7 --sysroot=/opt/fsl-imx-x11/4.1.15-2.0.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi
CFLAGS = -D_FORLINX_PLF
LFLAGS = ../comm_lib/lib/libcomm_lib.a
else ifeq ($(CCENV), fcu2601)
CC = aarch64-linux-gcc
CFLAGS = -D_FORLINX_PLF -D_SOCKET_CAN_LIB_
LFLAGS = ../comm_lib/lib/libcomm_lib.a
else ifeq ($(CCENV), MT6816)
CC = mipsel-openwrt-linux-gcc
CFLAGS = -D_MT6816
LFLAGS = ../comm_lib/lib/libcomm_lib.a
else
# unknown CCENV -> fall back to host gcc
CC = gcc
LFLAGS = ../comm_lib/lib/libcomm_lib.a
endif

###########################################################
########## Do not modify belows if not necessary ##########
###########################################################

# directory layout; backslashes normalized for Windows make
PRJ_DIR = $(subst \,/,$(shell pwd))
# executable output
BIN_DIR = $(PRJ_DIR)/bin
# objects + .d (kept out of src tree)
OBJ_DIR = $(PRJ_DIR)/build

# tools
RM    = rm -rf
ECHO  = echo
MKDIR = mkdir -p

# include search paths
INCFLAGS = -I. -I../comm_lib/inc -I./src_bin -I./include

# default flags; -w silences GBK-encoded source warnings (use -Wall after UTF-8 conversion)
CFLAGS += -w -g -O0 -fno-strict-aliasing -DLINUX $(INCFLAGS)

LFLAGS += -lpthread -lrt -lm

# version metadata (git commit + dirty flag); falls back gracefully without git
GIT_HASH  := $(shell git rev-parse --short HEAD 2>/dev/null || echo unknown)
GIT_DIRTY := $(shell git status --porcelain 2>/dev/null | grep -q . && echo -dirty)
CFLAGS += -DVER_GIT_HASH='"$(GIT_HASH)$(GIT_DIRTY)"'

# collect sources from each module subdirectory
BIN_SRCS  = $(wildcard src_bin/comtrade/*.c)
BIN_SRCS += $(wildcard src_bin/console/*.c)
BIN_SRCS += $(wildcard src_bin/function/*.c)
BIN_SRCS += $(wildcard src_bin/main/*.c)
BIN_SRCS += $(wildcard src_bin/protocol/*.c)
BIN_SRCS += $(wildcard src_bin/rdb/*.c)

# map src_bin/foo/bar.c -> build/foo/bar.o; .d dep files sit next to each .o
OBJS = $(patsubst src_bin/%.c, $(OBJ_DIR)/%.o, $(BIN_SRCS))
DEPS = $(OBJS:.o=.d)

# executable target
BBIN = $(BIN_DIR)/$(BIN)

.PHONY: TARGET clean print_var bump-patch bump-minor bump-major

TARGET: $(BBIN)
	@$(ECHO) Complete building $(BIN)

$(BBIN): $(OBJS)
	@$(MKDIR) $(BIN_DIR)
	$(CC) -o $@ $^ $(LFLAGS)

$(OBJ_DIR)/%.o: src_bin/%.c
	@$(MKDIR) $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# include auto-generated dependency files (ignored when not yet built)
-include $(DEPS)

# clean build artifacts; also drop legacy .o files left in src_bin/ by the old layout
clean:
	@$(RM) $(OBJ_DIR) $(BIN_DIR)/$(BIN) src_bin/*/*.o

print_var:
	@$(ECHO) bin srcs: $(BIN_SRCS)

bump-patch:
	@awk '/VER_PATCH/ { $$3 = $$3 + 1 } /VER_/ { $$1 = $$1 } { print }' include/version.h > include/version.h.tmp && mv include/version.h.tmp include/version.h
	@grep VER_PATCH include/version.h

bump-minor:
	@awk '/VER_MINOR/ { $$3 = $$3 + 1 } /VER_PATCH/ { $$3 = 0 } /VER_/ { $$1 = $$1 } { print }' include/version.h > include/version.h.tmp && mv include/version.h.tmp include/version.h
	@grep -E 'VER_(MINOR|PATCH)' include/version.h

bump-major:
	@awk '/VER_MAJOR/ { $$3 = $$3 + 1 } /VER_MINOR/ { $$3 = 0 } /VER_PATCH/ { $$3 = 0 } /VER_/ { $$1 = $$1 } { print }' include/version.h > include/version.h.tmp && mv include/version.h.tmp include/version.h
	@grep -E 'VER_(MAJOR|MINOR|PATCH)' include/version.h
