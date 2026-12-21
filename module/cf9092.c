// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2026 Fredrik Noring
 */

#include "cf9092/macro.h"
#include "cf9092/module/assert.h"
#include "cf9092/module/cf9092.h"

static uint16_t cf9092_reg_halftone(const struct cf9092_regs *regs,
	const uint32_t src)
{
	const uint8_t line =
		(regs->config.smudge ? src : regs->config.line) & 0xf;

	return (regs->halftone.u16[line].hi << 8)
	      | regs->halftone.u16[line].lo;
}

static void cf9092_reg_halftone_increment(struct cf9092_regs *regs)
{
	if (regs->dstyinc.hi & 0x80)
		regs->config.line--;
	else
		regs->config.line++;
}

static uint32_t cf9092_rd_address(const struct cf9092_address addr)
{
	return (addr.hi << 16) | (addr.mi << 8) | addr.lo;
}

static struct cf9092_address cf9092_wr_address(uint32_t addr)
{
	return (struct cf9092_address) {
		.hi = addr >> 16,
		.mi = addr >> 8,
		.lo = addr
	};
}

static uint32_t cf9092_reg_endmask(const struct cf9092_endmask endmask)
{
	return (endmask.hi << 8) | endmask.lo;
}

static int16_t cf9092_reg_increment(const struct cf9092_increment increment)
{
	return (increment.hi << 8) | increment.lo;
}

static uint32_t cf9092_rd_count(const struct cf9092_count count)
{
	const uint16_t c = (count.hi << 8) | count.lo;

	return c ? c : 0x10000;
}

static struct cf9092_count cf9092_wr_count(uint32_t count)
{
	return (struct cf9092_count) {
		.hi = count >> 8,
		.lo = count
	};
}

static struct cf9092_clk cf9092_clk_next(struct cf9092_clk clk)
{
	return (struct cf9092_clk) { .c = clk.c + clk.d, .d = clk.d };
}

static bool cf9092_dma_rd_src_request(struct cf9092_module *module)
{
	struct cf9092_state *state = &module->state;
	struct cf9092_regs *regs = &state->regs;

	const uint32_t xcount = cf9092_rd_count(regs->xcount);

	if (regs->config.fxsr && xcount == state->hold.xcount && !state->src.fxsr)
		return true;

	if (regs->config.nfsr && xcount == 1 && state->hold.xcount != 1)
		return false;

	return !state->src.rd;
}

static bool cf9092_dma_rd_dst_request(struct cf9092_module *module)
{
	struct cf9092_state *state = &module->state;

	return !state->dst.rd;
}

static void cf9092_dma_rd_src(struct cf9092_module *module, uint16_t src)
{
	struct cf9092_state *state = &module->state;
	struct cf9092_regs *regs = &state->regs;

	const uint32_t xcount = cf9092_rd_count(regs->xcount);
	const uint32_t srcaddr = cf9092_rd_address(regs->srcaddr);
	const int32_t srcxinc = cf9092_reg_increment(regs->srcxinc);
	const int32_t srcyinc = cf9092_reg_increment(regs->srcyinc);

	const bool fxsr = regs->config.fxsr && !state->src.fxsr;
	const bool last = xcount == 1 || (regs->config.nfsr && xcount == 2);

	regs->srcaddr = !last || fxsr ?
		cf9092_wr_address(srcaddr + srcxinc) :
		cf9092_wr_address(srcaddr + srcyinc);

	state->src.u32 = srcxinc < 0 ?
		(src << 16) | (state->src.u32 >> 16) :
		(state->src.u32 << 16) | src;

	if (fxsr)
		state->src.fxsr = true;
	else
		state->src.rd = true;
}

static void cf9092_dma_rd_dst(struct cf9092_module *module, uint16_t dst)
{
	struct cf9092_state *state = &module->state;

	state->dst.u16 = dst;
	state->dst.rd = true;
}

void cf9092_dma_rd16(struct cf9092_module *module,
	struct cf9092_clk clk, uint16_t val)
{
	if (cf9092_dma_rd_src_request(module))
		cf9092_dma_rd_src(module, val);
	else if (cf9092_dma_rd_dst_request(module))
		cf9092_dma_rd_dst(module, val);
	else
		pr_err_msg(module, "undefined state");
}

static void cf9092_fix_nfsr(struct cf9092_module *module, uint16_t src)
{
	struct cf9092_state *state = &module->state;
	struct cf9092_regs *regs = &state->regs;

	const uint32_t xcount = cf9092_rd_count(regs->xcount);
	const int32_t srcxinc = cf9092_reg_increment(regs->srcxinc);

	if (!regs->config.nfsr || xcount != 1)
		return;

	state->src.u32 = srcxinc < 0 ?
		(src << 16) | (state->src.u32 >> 16) :
		(state->src.u32 << 16) | src;
}

uint16_t cf9092_dma_wr16(struct cf9092_module *module,
	struct cf9092_clk clk)
{
	struct cf9092_state *state = &module->state;
	struct cf9092_regs *regs = &state->regs;

	const uint32_t dstaddr = cf9092_rd_address(regs->dstaddr);
	const uint32_t xcount = cf9092_rd_count(regs->xcount);

	const uint16_t lop0 = (regs->operation.lop & 1) ? 0xffff : 0;
	const uint16_t lop1 = (regs->operation.lop & 2) ? 0xffff : 0;
	const uint16_t lop2 = (regs->operation.lop & 4) ? 0xffff : 0;
	const uint16_t lop3 = (regs->operation.lop & 8) ? 0xffff : 0;

	const uint16_t dst = state->dst.u16;

	cf9092_fix_nfsr(module, dst);

	const uint16_t src = state->src.u32 >> regs->config.skew;
	const uint16_t halftone = cf9092_reg_halftone(regs, src);
	const uint16_t mask =
		xcount == state->hold.xcount ? cf9092_reg_endmask(regs->endmask1) :
		xcount == 1                  ? cf9092_reg_endmask(regs->endmask3) :
					       cf9092_reg_endmask(regs->endmask2) ;
	const uint16_t hop =
		regs->operation.hop == cf9092_hop_all_ones ? 0xffff   :
		regs->operation.hop == cf9092_hop_halftone ? halftone :
		regs->operation.hop == cf9092_hop_source   ? src      :
			/* cf9092_hop_source_and_halftone */ src & halftone;

	const uint16_t lop = (lop3 & ~hop & ~dst)
			   | (lop2 & ~hop &  dst)
			   | (lop1 &  hop & ~dst)
			   | (lop0 &  hop &  dst);

	const uint16_t wr = (lop & mask) | (dst & ~mask);

	cf9092_fix_nfsr(module, wr);

	if (xcount != 1) {
		const int32_t dstxinc = cf9092_reg_increment(regs->dstxinc);

		regs->dstaddr = cf9092_wr_address(dstaddr + dstxinc);

		regs->xcount = cf9092_wr_count(xcount - 1);
	} else {
		const int32_t dstyinc = cf9092_reg_increment(regs->dstyinc);
		const uint32_t ycount = cf9092_rd_count(regs->ycount);

		cf9092_reg_halftone_increment(regs);

		regs->dstaddr = cf9092_wr_address(dstaddr + dstyinc);

		regs->xcount = cf9092_wr_count(state->hold.xcount);
		regs->ycount = cf9092_wr_count(ycount - 1);

		regs->config.busy = ycount != 1;

		state->src.fxsr = false;
	}

	state->src.rd = false;
	state->dst.rd = false;

	return wr;
}

struct cf9092_event cf9092_event(struct cf9092_module *module,
	struct cf9092_clk clk)
{
	struct cf9092_regs *regs = &module->state.regs;

	if (!regs->config.busy)
		return (struct cf9092_event) { };
	else if (cf9092_dma_rd_src_request(module))
		return (struct cf9092_event) {
			.clk = cf9092_clk_next(clk),
			.e = CF9092_EVENT_DMA_RD,
			.dma = { .address = cf9092_rd_address(regs->srcaddr) }
		};
	else if (cf9092_dma_rd_dst_request(module))
		return (struct cf9092_event) {
			.clk = cf9092_clk_next(clk),
			.e = CF9092_EVENT_DMA_RD,
			.dma = { .address = cf9092_rd_address(regs->dstaddr) }
		};
	else
		return (struct cf9092_event) {
			.clk = cf9092_clk_next(clk),
			.e = CF9092_EVENT_DMA_WR,
			.dma = { .address = cf9092_rd_address(regs->dstaddr) }
		};
}

static bool cf9092_access8(uint8_t r8)
{
	return false
#define CF9092_REG8_ACCESS(register_, symbol_, label_, description_)	\
	   || (r8 == register_)
CF9092_REGS8(CF9092_REG8_ACCESS)
	   ;
}

uint8_t cf9092_rd8(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r8)
{
	if (!cf9092_access8(r8))
		return 0;

	return r8 < ARRAY_SIZE(module->state.regs.u8) ?
	       module->state.regs.u8[r8] : 0;
}

uint16_t cf9092_rd16(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r16)
{
	if (r16 & 1) {
		pr_err(module, "%s: uneven address for 16-bit read\n", __func__);
		return 0;
	}

	const uint16_t r16h = r16 >> 1;

	return r16h < ARRAY_SIZE(module->state.regs.u16) ?
	       (module->state.regs.u16[r16h].hi << 8) |
	        module->state.regs.u16[r16h].lo : 0;
}

static void blitter_hardwire(struct cf9092_regs *regs)
{
	regs->srcxinc.lo &= ~1;
	regs->srcyinc.lo &= ~1;
	regs->srcaddr.unused = 0;
	regs->srcaddr.lo &= ~1;

	regs->dstxinc.lo &= ~1;
	regs->dstyinc.lo &= ~1;
	regs->dstaddr.unused = 0;
	regs->dstaddr.lo &= ~1;

	regs->unused = (struct cf9092_reg_unused) { };
}

struct cf9092_event cf9092_wr8(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r8, uint8_t val)
{
	struct cf9092_state *state = &module->state;

	if (!cf9092_access8(r8))
		goto out;

	if (ARRAY_SIZE(state->regs.u8) <= r8)
		goto out;

	state->regs.u8[r8] = val;

	blitter_hardwire(&state->regs);

out:
	return cf9092_event(module, clk);
}

struct cf9092_event cf9092_wr16(struct cf9092_module *module,
	struct cf9092_clk clk, uint8_t r16, uint16_t val)
{
	struct cf9092_state *state = &module->state;

	if (r16 & 1) {
		pr_err(module, "%s: uneven address for 16-bit read\n", __func__);
		goto out;
	}

	const uint16_t r16h = r16 >> 1;

	if (ARRAY_SIZE(state->regs.u16) <= r16h)
		goto out;

	state->regs.u16[r16h].hi = val >> 8;
	state->regs.u16[r16h].lo = val & 0xff;

	blitter_hardwire(&state->regs);

	if (r16 == CF9092_REG16_XCOUNT)
		state->hold.xcount = cf9092_rd_count(state->regs.xcount);

out:
	return cf9092_event(module, clk);
}

void cf9092_reset_l(struct cf9092_module *module,
	struct cf9092_clk clk, bool reset_l)
{
	if (!reset_l)
		return;

	module->state = (struct cf9092_state) { };
}

struct cf9092_module cf9092_init(
	struct cf9092_clk clk)
{
	BUILD_BUG_ON(sizeof(struct cf9092_regs) != 64);

	return (struct cf9092_module) {
		.clk = clk,
	};
}
