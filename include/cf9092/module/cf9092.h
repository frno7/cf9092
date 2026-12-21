// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2026 Fredrik Noring
 */

#ifndef CF9092_MODULE_CF9092_H
#define CF9092_MODULE_CF9092_H

#include "cf9092/types.h"

#define CF9092_REGS32(r)						\
	r(36, srcaddr,    SRCADDR,    "Source address bits 23..1")	\
	r(50, dstaddr,    DSTADDR,    "Destination address bits 23..1")

#define CF9092_REGS16(r)						\
	r( 0, halftone00, HALFTONE00, "Halftone 00")			\
	r( 2, halftone01, HALFTONE01, "Halftone 01")			\
	r( 4, halftone02, HALFTONE02, "Halftone 02")			\
	r( 6, halftone03, HALFTONE03, "Halftone 03")			\
	r( 8, halftone04, HALFTONE04, "Halftone 04")			\
	r(10, halftone05, HALFTONE05, "Halftone 05")			\
	r(12, halftone06, HALFTONE06, "Halftone 06")			\
	r(14, halftone07, HALFTONE07, "Halftone 07")			\
	r(16, halftone08, HALFTONE08, "Halftone 08")			\
	r(18, halftone09, HALFTONE09, "Halftone 09")			\
	r(20, halftone10, HALFTONE10, "Halftone 10")			\
	r(22, halftone11, HALFTONE11, "Halftone 11")			\
	r(24, halftone12, HALFTONE12, "Halftone 12")			\
	r(26, halftone13, HALFTONE13, "Halftone 13")			\
	r(28, halftone14, HALFTONE14, "Halftone 14")			\
	r(30, halftone15, HALFTONE15, "Halftone 15")			\
	r(32, srcxinc,	  SRCXINC,    "Source X increment")		\
	r(34, srcyinc,	  SRCYINC,    "Source Y increment")		\
	r(36, srcaddrhi,  SRCADDRHI,  "Source address bits 23..16")	\
	r(38, srcaddrlo,  SRCADDRLO,  "Source address bits 15..1")	\
	r(40, endmask1,   ENDMASK1,   "Endmask 1")			\
	r(42, endmask2,   ENDMASK2,   "Endmask 2")			\
	r(44, endmask3,   ENDMASK3,   "Endmask 3")			\
	r(46, dstxinc,	  DSTXINC,    "Destination X increment")	\
	r(48, dstyinc,	  DSTYINC,    "Destination Y increment")	\
	r(50, dstaddrhi,  DSTADDRHI,  "Destination address bits 23..16")\
	r(52, dstaddrlo,  DSTADDRLO,  "Destination address bits 15..1")	\
	r(54, xcount,     XCOUNT,     "X count")			\
	r(56, ycount,     YCOUNT,     "Y count")			\
	r(58, operation,  OPERATION,  "Halftone and logic operations")	\
	r(60, config,     CONFIG,     "Busy, hog, smudge, line, FXSR, NFSR and skew")

#define CF9092_REGS8(r)							\
	r(58, hop,        HOP,        "Halftone operation")		\
	r(59, lop,        LOP,        "Logic operation")		\
	r(60, control,    CONTROL,    "Busy, hog, smudge and line")	\
	r(61, skew,       SKEW,       "FXSR, NFSR and skew")

enum cf9092_reg {
#define CF9092_REG8_ENUM(register_, symbol_, label_, description_)	\
	CF9092_REG8_##label_ = register_,
CF9092_REGS8(CF9092_REG8_ENUM)

#define CF9092_REG16_ENUM(register_, symbol_, label_, description_)	\
	CF9092_REG16_##label_ = register_,
CF9092_REGS16(CF9092_REG16_ENUM)
};

struct cf9092_halftone {
	union {
		struct {
			uint8_t hi;
			uint8_t lo;
		} u16[16];
		uint8_t u8[32];
	};
};

struct cf9092_increment {
	union {
		struct {
			uint8_t hi;
			uint8_t lo;
		};
		uint8_t u8[2];
	};
};

struct cf9092_address {
	union {
		struct {
			uint8_t unused;
			uint8_t hi;
			uint8_t mi;
			uint8_t lo;
		};
		uint8_t u8[4];
	};
};

struct cf9092_endmask {
	union {
		struct {
			uint8_t hi;
			uint8_t lo;
		};
		uint8_t u8[2];
	};
};

struct cf9092_count {
	union {
		struct {
			uint8_t hi;
			uint8_t lo;
		};
		uint8_t u8[2];
	};
};

enum cf9092_hop {
	cf9092_hop_all_ones = 0,
	cf9092_hop_halftone = 1,
	cf9092_hop_source = 2,
	cf9092_hop_source_and_halftone = 3,
};

struct cf9092_operation {
	union {
		struct {
			CF9092_BITFIELD(uint8_t : 6,
			CF9092_BITFIELD(uint8_t hop : 2,
			;))
			CF9092_BITFIELD(uint8_t : 4,
			CF9092_BITFIELD(uint8_t lop : 4,
			;))
		};
		uint8_t u8[2];
	};
};

struct cf9092_config {
	union {
		struct {
			CF9092_BITFIELD(uint8_t busy : 1,
			CF9092_BITFIELD(uint8_t hog : 1,
			CF9092_BITFIELD(uint8_t smudge : 1,
			CF9092_BITFIELD(uint8_t : 1,
			CF9092_BITFIELD(uint8_t line : 4,
			;)))))
			CF9092_BITFIELD(uint8_t fxsr : 1,
			CF9092_BITFIELD(uint8_t nfsr : 1,
			CF9092_BITFIELD(uint8_t : 2,
			CF9092_BITFIELD(uint8_t skew : 4,
			;))))
		};
		uint8_t u8[2];
	};
};

struct cf9092_regs {
	union {
		struct {
			struct cf9092_halftone halftone;
			struct cf9092_increment srcxinc;
			struct cf9092_increment srcyinc;
			struct cf9092_address srcaddr;
			struct cf9092_endmask endmask1;
			struct cf9092_endmask endmask2;
			struct cf9092_endmask endmask3;
			struct cf9092_increment dstxinc;
			struct cf9092_increment dstyinc;
			struct cf9092_address dstaddr;
			struct cf9092_count xcount;
			struct cf9092_count ycount;
			struct cf9092_operation operation;
			struct cf9092_config config;
			struct cf9092_reg_unused {
				uint8_t u8[2];
			} unused;
		};
		struct {
			uint8_t hi;
			uint8_t lo;
		} u16[32];
		uint8_t u8[64];
	};
};

struct cf9092_clk {
	uint64_t c;
	uint64_t d;
};

struct cf9092_event {
	struct cf9092_clk clk;

	enum {
		CF9092_EVENT_IDLE,
		CF9092_EVENT_DMA_RD,
		CF9092_EVENT_DMA_WR,
	} e;

	struct {
		uint32_t address;
	} dma;
};

struct cf9092_module;

struct cf9092_module {
	struct cf9092_clk clk;

	struct cf9092_state {
		struct cf9092_regs regs;

		struct cf9092_hold {
			uint32_t xcount;
		} hold;

		struct {
			uint32_t u32;
			bool fxsr;
			bool rd;
		} src;

		struct {
			uint32_t u16;
			bool rd;
		} dst;
	} state;

	struct {
		void (*report)(const char *fmt, ...)
			__attribute__((format(printf, 1, 2)));

		bool warned_once;
	} debug;
};

void cf9092_reset_l(struct cf9092_module *module,
	struct cf9092_clk clk, bool reset_l);

uint8_t cf9092_rd8(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r8);
uint16_t cf9092_rd16(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r16);
struct cf9092_event cf9092_wr8(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r8, uint8_t val);
struct cf9092_event cf9092_wr16(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r16, uint16_t val);

struct cf9092_event cf9092_event(struct cf9092_module *module,
	struct cf9092_clk clk);

void cf9092_dma_rd16(struct cf9092_module *module,
	struct cf9092_clk clk, uint16_t val);
uint16_t cf9092_dma_wr16(struct cf9092_module *module,
	struct cf9092_clk clk);

struct cf9092_module cf9092_init(
	struct cf9092_clk clk);

static inline struct cf9092_clk cf9092_clk_cd(
	uint64_t c, uint64_t d)
{
	return (struct cf9092_clk) { .c = c, .d = d };
}

#endif /* CF9092_MODULE_CF9092_H */
