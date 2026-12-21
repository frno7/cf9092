// SPDX-License-Identifier: GPL-2.0

#ifndef CF9092_TEST_SUITE_H
#define CF9092_TEST_SUITE_H

#include <stddef.h>

#include "cf9092/types.h"
#include "cf9092/module/cf9092.h"

#define CF9092_TEST_PROTOTYPE						\
	const char *test(void (*report)(const char *fmt, ...))
CF9092_TEST_PROTOTYPE;

#define CF9092_TEST_REGS16(a)						\
	a(HALFTONE00)							\
	a(HALFTONE01)							\
	a(HALFTONE02)							\
	a(HALFTONE03)							\
	a(HALFTONE04)							\
	a(HALFTONE05)							\
	a(HALFTONE06)							\
	a(HALFTONE07)							\
	a(HALFTONE08)							\
	a(HALFTONE09)							\
	a(HALFTONE10)							\
	a(HALFTONE11)							\
	a(HALFTONE12)							\
	a(HALFTONE13)							\
	a(HALFTONE14)							\
	a(HALFTONE15)							\
	a(SRCXINC)							\
	a(SRCYINC)							\
	a(SRCADDRHI)							\
	a(SRCADDRLO)							\
	a(ENDMASK1)							\
	a(ENDMASK2)							\
	a(ENDMASK3)							\
	a(DSTXINC)							\
	a(DSTYINC)							\
	a(DSTADDRHI)							\
	a(DSTADDRLO)							\
	a(XCOUNT)							\
	a(YCOUNT)							\
	a(OPERATION)							\
	a(CONFIG)

#define CF9092_TEST_REGS8(r)						\
	r(HOP)								\
	r(LOP)								\
	r(CONTROL)							\
	r(SKEW)

#define CF9092_TEST_ASSIGNS(a)						\
	a(CLK)								\
	a(RESET_L)							\
	CF9092_TEST_REGS(a)

#define CF9092_TEST_ASSERTS(a)						\
	CF9092_TEST_REGS(a)

#endif /* CF9092_TEST_SUITE_H */
