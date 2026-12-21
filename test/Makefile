# SPDX-License-Identifier: GPL-2.0

cf9092_test_dir := $(dir $(lastword $(MAKEFILE_LIST)))

CF9092_TEST := $(addprefix $(cf9092_test_dir),				\
	fxsrnfsr							\
	halftone							\
	logic								\
)

CF9092_TEST_PCS := $(addsuffix .pcs,$(CF9092_TEST))
CF9092_TEST_SRC := $(CF9092_TEST_PCS:%.pcs=%.c)
CF9092_TEST_OBJ := $(CF9092_TEST_SRC:%.c=%.o)

CF9092_TEST_PCSC := $(cf9092_test_dir)pcsc
CF9092_TEST_PCSC_SRC := $(CF9092_TEST_PCSC:%=%.c)
CF9092_TEST_PCSC_OBJ := $(CF9092_TEST_PCSC_SRC:%.c=%.o)

CF9092_TEST_SUITE := $(cf9092_test_dir)suite
CF9092_TEST_SUITE_SRC := $(CF9092_TEST_SUITE:%=%.c)
CF9092_TEST_SUITE_OBJ := $(CF9092_TEST_SUITE_SRC:%.c=%.o)

# -O1 for faster compilation, due to substantial macro expansions.
CF9092_TEST_CFLAGS = $(BASIC_HOST_CFLAGS) -O1 $(HOST_CFLAGS)		\
	-Iinclude/cf9092

ifeq (1,$(TRACE))
CF9092_TEST_CFLAGS += -DHAVE_TRACE
endif

CF9092_TEST_ALL_OBJ =							\
	$(CF9092_TEST_OBJ)						\
	$(CF9092_TEST_PCSC_OBJ)						\
	$(CF9092_TEST_SUITE_OBJ)

ALL_OBJ += $(CF9092_TEST_ALL_OBJ)

OTHER_CLEAN += $(CF9092_TEST_SRC) $(CF9092_TEST_PCSC) $(CF9092_TEST)

$(CF9092_TEST_ALL_OBJ): %.o : %.c
	$(QUIET_CC)$(HOST_CC) $(CF9092_TEST_CFLAGS) -c -o $@ $<

$(CF9092_TEST_SRC): $(CF9092_TEST_PCSC)
$(CF9092_TEST_SRC): %.c : %.pcs
	$(QUIET_GEN)$(CF9092_TEST_PCSC) -o $@ $<

$(CF9092_TEST_PCSC): $(CF9092_TEST_PCSC_OBJ)
	$(QUIET_CC)$(HOST_CC) $(CF9092_TEST_CFLAGS) -o $@ $^

$(CF9092_TEST): $(CF9092_TEST_SUITE_OBJ) $(CF9092_OBJ)
$(CF9092_TEST): %: %.o
	$(QUIET_CC)$(HOST_CC) $(CF9092_TEST_CFLAGS) -o $@ $^

define CF9092_TEST_target
.PHONY: verify-$(1)
verify-$(1): $$(addprefix $$(cf9092_test_dir),$(1))
	$$(QUIET_VERIFY)$$<
endef

$(foreach t,$(notdir $(CF9092_TEST)),$(eval $(call CF9092_TEST_target,$(t))))

.PHONY: test
test: $(CF9092_TEST)

CF9092_TEST_VERIFY := $(addprefix verify-,$(notdir $(CF9092_TEST)))

.PHONY: verify
verify: $(CF9092_TEST_VERIFY)
