# SPDX-License-Identifier: GPL-2.0

cf9092_module_dir := $(dir $(lastword $(MAKEFILE_LIST)))

CF9092_SRC := $(cf9092_module_dir)cf9092.c

ifeq (module/,$(cf9092_module_dir))

CF9092_CFLAGS = $(BASIC_HOST_CFLAGS) $(HOST_CFLAGS)

CF9092_OBJ := $(CF9092_SRC:%.c=%.o)

CF9092_OBJ := $(CF9092_OBJ)

ALL_OBJ += $(CF9092_OBJ)

$(CF9092_OBJ): %.o : %.c
	$(QUIET_CC)$(HOST_CC) $(CF9092_CFLAGS) -c -o $@ $<

else

# Makefile is included in another repository, so add proper include directory.
CF9092_CFLAGS = -I$(dir $(patsubst %/,%,$(dir $(cf9092_module_dir))))include

endif
