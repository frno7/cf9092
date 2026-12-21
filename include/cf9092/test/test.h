// SPDX-License-Identifier: GPL-2.0

#ifndef CF9092_TEST_TEST_H
#define CF9092_TEST_TEST_H

#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "cf9092/macro.h"
#include "cf9092/test/suite.h"

#define TEST_INIT							\
	struct cf9092_module module = { };				\
	struct cf9092_event event = { };				\
	struct cf9092_clk clk = { .d = 1 };				\
	uint32_t clk_frequency = 4000000	/* Default */

#define ERROR(...)							\
({									\
	fprintf(stderr, __VA_ARGS__);					\
	exit(EXIT_FAILURE);						\
})

#define cycle(n)							\
({									\
	clk.c += n * clk.d;						\
})

struct trace_args {
	char s[32];
};

static inline struct trace_args trace_args(const char *s)
{
	struct trace_args ta = { };

	for (size_t i = 0, k = 0; s[i] && k + 1 < ARRAY_SIZE(ta.s); i++)
		if (s[i] == ' ')
			continue;
		else if (s[i] == ',')
			ta.s[k++] = ':';
		else
			ta.s[k++] = s[i];

	return ta;
}

#if defined(HAVE_TRACE)
#define TRACE_A(line, op, cmd, ...)					\
({									\
	printf("%s:%-4s %8" PRIu64 " %-24s ->",				\
		source, #line ":",					\
		clk.c, trace_args(#cmd #op #__VA_ARGS__).s);		\
})
#define TRACE_B(line, op, ...)						\
({									\
	printf(" event %" PRIu64 "\n", event.clk.c);			\
})
#else
#define TRACE_A(line, op, ...)
#define TRACE_B(line, op, ...)
#endif

#define ASSERT_EVENT_IDLE(module, event, clk, line)			\
({									\
	if (event->e != CF9092_EVENT_IDLE) {				\
		static char str[1024];					\
		snprintf(str, sizeof(str),				\
			"%s:%d: error: assert: %08" PRIu64 ": event %d not idle", \
			source, line, clk.c, event->e);			\
		return str;						\
	}								\
})

#define assign(line, signal, value)					\
	TRACE_A(line, =, signal, value);				\
	ASSERT_EVENT_IDLE((&module), (&event), clk, line);		\
	assign_##signal((&module), (&event), clk, value);		\
	TRACE_B(line, =)
#define assert(line, signal, ...)					\
	TRACE_A(line, !, signal, __VA_ARGS__);				\
	assert_##signal((&module), (&event), clk, __VA_ARGS__, line);	\
	TRACE_B(line, !)

#define EVENT(event, ...)						\
({									\
	__VA_ARGS__;							\
})

#define assign_CLK(module, event, clk, frequency)			\
({									\
	clk_frequency = (frequency);					\
	EVENT(event, *(module) = cf9092_init((struct cf9092_clk) {	\
		.c = clk_frequency,					\
		.d = 1							\
	}));								\
	(module)->debug.report = report;				\
})

static inline void assign_RESET_L(
	struct cf9092_module *module, struct cf9092_event *event,
	struct cf9092_clk clk, bool reset_l)
{
	EVENT(event, cf9092_reset_l(module, clk, reset_l));
}

static inline void assign_SRCADDR(
	struct cf9092_module *module, struct cf9092_event *event,
	struct cf9092_clk clk, uint32_t address)
{
	EVENT(event, cf9092_wr16(module, clk,
		CF9092_REG16_SRCADDRHI, address >> 16));
	EVENT(event, cf9092_wr16(module, clk,
		CF9092_REG16_SRCADDRLO, address));
}

static inline void assign_DSTADDR(
	struct cf9092_module *module, struct cf9092_event *event,
	struct cf9092_clk clk, uint32_t address)
{
	EVENT(event, cf9092_wr16(module, clk,
		CF9092_REG16_DSTADDRHI, address >> 16));
	EVENT(event, cf9092_wr16(module, clk,
		CF9092_REG16_DSTADDRLO, address));
}

#define CF9092_DEFINE_ASSIGN16(reg)					\
static inline void assign_##reg(					\
	struct cf9092_module *module, struct cf9092_event *event,	\
	struct cf9092_clk clk, uint16_t data)				\
{									\
	EVENT(event, *event = cf9092_wr16(module, clk,			\
		CF9092_REG16_##reg, data));				\
}
CF9092_TEST_REGS16(CF9092_DEFINE_ASSIGN16)

#define CF9092_DEFINE_ASSIGN8(reg)					\
static inline void assign_##reg(					\
	struct cf9092_module *module, struct cf9092_event *event,	\
	struct cf9092_clk clk, uint8_t data)				\
{									\
	EVENT(event, *event = cf9092_wr8(module, clk,			\
		CF9092_REG8_##reg, data));				\
}
CF9092_TEST_REGS8(CF9092_DEFINE_ASSIGN8)

#define assert_DMARD(module, event, clk, address_, value, line)		\
({									\
	cf9092_dma_rd16(module, clk, value);				\
									\
	if (event->e != CF9092_EVENT_DMA_RD ||				\
	    event->dma.address != address_) {				\
		static char str[1024];					\
		snprintf(str, sizeof(str),				\
			"%s:%d: error: assert: %08" PRIu64 ": "		\
			"DMARD!%06x:%04x event %d address %06x",	\
			source, line, clk.c, address_, value,		\
			event->e, event->dma.address);			\
		return str;						\
	}								\
									\
	*event = cf9092_event(module, clk);				\
})

#define assert_DMAWR(module, event, clk, address_, value, line)		\
({									\
	const uint16_t actual = cf9092_dma_wr16(module, clk);		\
									\
	if (event->e != CF9092_EVENT_DMA_WR ||				\
	    actual != value || event->dma.address != address_) {	\
		static char str[1024];					\
		snprintf(str, sizeof(str),				\
			"%s:%d: error: assert: %08" PRIu64 ": "		\
			"DMAWR!%06x:%04x event %d address %06x actual %04x", \
			source, line, clk.c, address_, value,		\
			event->e, event->dma.address, actual);		\
		return str;						\
	}								\
									\
	*event = cf9092_event(module, clk);				\
})

#define assert_YCOUNT(module, event, clk, ycount, line)			\
({									\
	const uint16_t actual =						\
		cf9092_rd16(module, clk, CF9092_REG16_YCOUNT);		\
									\
	if ((!ycount && event->e != CF9092_EVENT_IDLE) || ycount != actual) { \
		static char str[1024];					\
		snprintf(str, sizeof(str),				\
			"%s:%d: error: assert: %08" PRIu64 ": YCOUNT!%04x event %d actual %04x", \
			source, line, clk.c, ycount, event->e, actual);	\
		return str;						\
	}								\
									\
	*event = cf9092_event(module, clk);				\
})

#endif /* CF9092_TEST_TEST_H */
