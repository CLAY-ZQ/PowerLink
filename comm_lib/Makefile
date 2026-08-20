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

# static library name
LIB = libcomm_lib.a

# compile tool
ifeq ($(CCENV), gcc)
CC = gcc
AR = ar
else ifeq ($(CCENV), fcu1104)
CC = arm-poky-linux-gnueabi-gcc -march=armv7ve -mfpu=neon  -mfloat-abi=hard -mcpu=cortex-a7 --sysroot=/opt/fsl-imx-x11/4.1.15-2.0.0/sysroots/cortexa7hf-neon-poky-linux-gnueabi
AR = arm-poky-linux-gnueabi-ar
else ifeq ($(CCENV), fcu2601)
CC = aarch64-linux-gcc
AR = aarch64-linux-ar
else ifeq ($(CCENV), MT6816)
CC = mipsel-openwrt-linux-gcc
AR = mipsel-openwrt-linux-ar
else
# unknown CCENV -> fall back to host gcc
CC = gcc
AR = ar
endif

# compile flags
CFLAGS =

# platform-specific defines
ifeq ($(CCENV), MT6816)
CFLAGS += -D_MT6816
endif

###########################################################
########## Do not modify belows if not necessary ##########
###########################################################

# directory layout; backslashes normalized for Windows make
PRJ_DIR = $(subst \,/,$(shell pwd))
# archive output
LIB_DIR = $(PRJ_DIR)/lib
# source tree
SRC_DIR_LIB = $(PRJ_DIR)/src_lib
# objects + .d (kept out of src tree)
OBJ_DIR = $(PRJ_DIR)/build

# tools
RM    = rm -rf
ECHO  = echo
MKDIR = mkdir -p

# default flags; -w silences GBK-encoded source warnings; -MMD/-MP emit .d files (used by -include below)
CFLAGS += -w -g -O0 -fno-strict-aliasing -DLINUX -I. -I$(SRC_DIR_LIB) -I$(PRJ_DIR)/inc

# archive target
BLIB = $(LIB_DIR)/$(LIB)

# map src_lib/foo.c -> build/foo.o; .d dep files sit next to each .o
LIB_SRCS = $(wildcard src_lib/*.c)
LOOBJS   = $(patsubst src_lib/%.c, $(OBJ_DIR)/%.o, $(LIB_SRCS))
DEPS     = $(LOOBJS:.o=.d)

.PHONY: TARGET clean print_var

TARGET: $(BLIB)
	@$(ECHO) Complete building $(LIB)

$(BLIB): $(LOOBJS)
	@$(MKDIR) $(LIB_DIR)
	$(AR) cr $@ $^

$(OBJ_DIR)/%.o: src_lib/%.c
	@$(MKDIR) $(OBJ_DIR)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# include auto-generated dependency files (ignored when not yet built)
-include $(DEPS)

# clean build artifacts; also drop legacy .o files left in src_lib/ by the old layout
clean:
	@$(RM) $(OBJ_DIR) $(BLIB) $(SRC_DIR_LIB)/*.o

print_var:
	@echo src: $(LIB_SRCS)
