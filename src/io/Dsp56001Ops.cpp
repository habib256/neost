// =============================================================================
//  Dsp56001Ops.cpp — interpréteur du DSP56001 (jeu d'instructions, AGU, ALU).
//
//  Portage modifié de Hatari src/falcon/dsp_cpu.c @ a03cd7c3 :
//      DSP M56001 emulation — Instructions interpreter
//      (C) 2003-2008 ARAnyM developer team
//      This program is free software; you can redistribute it and/or modify it
//      under the terms of the GNU General Public License as published by the Free
//      Software Foundation; either version 2 of the License, or (at your option)
//      any later version.
//      This program is distributed in the hope that it will be useful, but WITHOUT ANY
//      WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
//      PARTICULAR PURPOSE. See the GNU General Public License for more details.
//  Modifié pour NeoST (2026) : fonctions devenues membres de Dsp56001::Core (aucun
//  état global), traces et débogueur retirés, et écarts au manuel corrigés ; chaque
//  écart porte son grade et sa source à l'endroit modifié (repère « NeoST : »).
//
//  Le corps des instructions reste celui de Hatari, ligne à ligne, pour que le banc
//  différentiel tools/dsp_lockstep.cpp ne voie que les écarts voulus.
// =============================================================================
#include "io/Dsp56001Core.hpp"

using namespace dsp56k;

namespace {

constexpr uint8_t SIGN_PLUS = 0;
constexpr uint8_t SIGN_MINUS = 1;

const int registers_tcc[16][2] = {
	{DSP_REG_B,DSP_REG_A},
	{DSP_REG_A,DSP_REG_B},
	{DSP_REG_NULL,DSP_REG_NULL},
	{DSP_REG_NULL,DSP_REG_NULL},

	{DSP_REG_NULL,DSP_REG_NULL},
	{DSP_REG_NULL,DSP_REG_NULL},
	{DSP_REG_NULL,DSP_REG_NULL},
	{DSP_REG_NULL,DSP_REG_NULL},

	{DSP_REG_X0,DSP_REG_A},
	{DSP_REG_X0,DSP_REG_B},
	{DSP_REG_Y0,DSP_REG_A},
	{DSP_REG_Y0,DSP_REG_B},

	{DSP_REG_X1,DSP_REG_A},
	{DSP_REG_X1,DSP_REG_B},
	{DSP_REG_Y1,DSP_REG_A},
	{DSP_REG_Y1,DSP_REG_B}
};

}  // namespace

/**********************************
 *	Set/clear ccr bits
 **********************************/

/* reg0 has bits 55..48 */
/* reg1 has bits 47..24 */
/* reg2 has bits 23..0 */

void Dsp56001::Core::dsp_ccr_update_e_u_n_z(uint32_t reg0, uint32_t reg1, uint32_t reg2)
{
	uint32_t scaling, value_e, value_u;

	/* Initialize SR register */
	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_E) | (1<<DSP_SR_U) | (1<<DSP_SR_N) | (1<<DSP_SR_Z));

	scaling = (S.registers[DSP_REG_SR]>>DSP_SR_S0) & BITMASK(2);
	switch(scaling) {
		case 0:
			/* Extension Bit (E) */
			value_e = (reg0<<1) + (reg1>>23);
			if ((value_e != 0) && (value_e != BITMASK(9)))
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_E;

			/* Unnormalized bit (U) */
			if ((reg1 & 0xc00000) == 0 || (reg1 & 0xc00000) == 0xc00000)
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_U;
			break;
		case 1:
			/* Extension Bit (E) */
			if ((reg0 != 0) && (reg0 != BITMASK(8)))
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_E;

			/* Unnormalized bit (U) */
			value_u = ((reg0<<1) + (reg1>>23)) & 3;
			if (value_u == 0 || value_u == 3)
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_U;
			break;
		case 2:
			/* Extension Bit (E) */
			value_e = (reg0<<2) + (reg1>>22);
			if ((value_e != 0) && (value_e != BITMASK(10)))
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_E;

			/* Unnormalized bit (U) */
			if ((reg1 & 0x600000) == 0 || (reg1 & 0x600000) == 0x600000)
				S.registers[DSP_REG_SR] |= 1 << DSP_SR_U;
			break;
		default:
			return;
			break;
	}

	/* Zero Flag (Z) */
	if ((reg1 == 0) && (reg2 == 0) && (reg0 == 0))
		S.registers[DSP_REG_SR] |= 1 << DSP_SR_Z;

	/* Negative Flag (N) */
	S.registers[DSP_REG_SR] |= (reg0>>4) & 0x8;
}

/**********************************
 *	Read/Write memory functions
 **********************************/


void Dsp56001::Core::dsp_update_rn(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier, uint16_t reg_modulo)
{
	uint32_t value;

	if (reg_modulo == 0xffff) {
		/* Linear addressing mode (ie Mx=$ffff)  */
		value = reg_value|0x10000;
		value += reg_mofifier;
		S.registers[DSP_REG_R0+numreg] = value & BITMASK(16);
	}
	else if (reg_modulo == 0) {
		/* Bit reversed carry update */
		dsp_update_rn_bitreverse(numreg, reg_value, reg_mofifier);
	}
	else if (reg_modulo <= 32767) {
		/* Modulo update */
		dsp_update_rn_modulo(numreg, reg_value, reg_mofifier, reg_modulo);
	}
	else {
		/* Undefined */
	}
}

// NeoST : [B] UM § 5.3.2.3 p. 5-17 : « Reverse carry is equivalent to bit reversing
// the contents of Rn and the offset value, Nn, adding normally, and then bit reversing
// the result. » Pour un modificateur négatif ((Rn)-Nn, (Rn)-, -(Rn)) l'additionneur
// soustrait, l'emprunt se propageant aussi à rebours (déduit du même paragraphe : le UM
// ne donne d'exemple qu'en +Nn).
// [D] Hatari dsp_cpu.c:1660-1699 @ a03cd7c3 ne garde que le bit le plus bas du
// modificateur et incrémente toujours : (Rn)-Nn avance au lieu de reculer, un Nn qui
// n'est pas une puissance de deux est faux, et Nn = 0 retourne 17 bits (bit 16 posé
// dans Rn) au lieu de laisser Rn intact. Les trois cas suivent le UM ici.
static uint32_t reverse16(uint32_t v)
{
	uint32_t r = 0;
	for (int i = 0; i < 16; i++) {
		r = (r << 1) | ((v >> i) & 1);
	}
	return r;
}

void Dsp56001::Core::dsp_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier)
{
	const uint32_t r = reverse16(reg_value & BITMASK(16));
	uint32_t sum;
	if (reg_mofifier < 0) {
		sum = r - reverse16((uint32_t)(-(int32_t)reg_mofifier) & BITMASK(16));
	} else {
		sum = r + reverse16((uint32_t)reg_mofifier & BITMASK(16));
	}
	S.registers[DSP_REG_R0+numreg] = reverse16(sum & BITMASK(16));
}

void Dsp56001::Core::dsp_update_rn_modulo(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier, uint16_t reg_modulo)
{
	uint16_t bufsize, bufmask, modulo, abs_modifier;
	uint32_t r_reg, lobound, hibound;

	r_reg = reg_value|0x10000;
	modulo = reg_modulo+1;

	bufsize = 1;
	while (bufsize < modulo) {
		bufsize <<= 1;
	}
	bufmask = bufsize - 1;


	lobound = r_reg - (r_reg&bufmask);
	hibound = lobound + modulo - 1;


	if (reg_mofifier<0) {
		abs_modifier = -reg_mofifier;
	} else {
		abs_modifier = reg_mofifier;
	}


	if (abs_modifier&bufmask) {
		if (abs_modifier>modulo) {
			logWarn("Dsp: Modulo addressing result unpredictable\n");
		} else {
			r_reg += reg_mofifier;

			if (r_reg>hibound) {
				r_reg -= modulo;
			} else if (r_reg<lobound) {
				r_reg += modulo;
			}
		}
	} else {
		r_reg += reg_mofifier;
	}

	S.registers[DSP_REG_R0+numreg] = r_reg & BITMASK(16);
}

int Dsp56001::Core::dsp_calc_ea(uint32_t ea_mode, uint32_t *dst_addr)
{
	uint32_t value, numreg, curreg;
	uint32_t reg_r, reg_n, reg_m;

	value = (ea_mode >> 3) & BITMASK(3);
	numreg = ea_mode & BITMASK(3);

	/*
	   Get AGU values for registers R, N and M.
	   If previous instruction was a parallel move, there's a 1 instruction delay
	   before using the new value of R, N or M as an address pointer
	*/

	/* Registers R0 -> R7 */
	if (S.agu_pipeline_reg[0] == DSP_REG_R0+numreg)
		reg_r = S.agu_pipeline_val[0];
	else
		reg_r = S.registers[DSP_REG_R0+numreg];

	/* Registers N0 -> N7 */
	if (S.agu_pipeline_reg[0] == DSP_REG_N0+numreg)
		reg_n = S.agu_pipeline_val[0];
	else
		reg_n = S.registers[DSP_REG_N0+numreg];

	/* Registers M0 -> M7 */
	if (S.agu_pipeline_reg[0] == DSP_REG_M0+numreg)
		reg_m = S.agu_pipeline_val[0];
	else
		reg_m = S.registers[DSP_REG_M0+numreg];


	switch (value) {
		case 0:
			/* (Rx)-Nx */
			*dst_addr = reg_r;
			dsp_update_rn(numreg, reg_r, -reg_n, reg_m);
			break;
		case 1:
			/* (Rx)+Nx */
			*dst_addr = reg_r;
			dsp_update_rn(numreg, reg_r, +reg_n, reg_m);
			break;
		case 2:
			/* (Rx)- */
			*dst_addr = reg_r;
			dsp_update_rn(numreg, reg_r, -1, reg_m);
			break;
		case 3:
			/* (Rx)+ */
			*dst_addr = reg_r;
			dsp_update_rn(numreg, reg_r, +1, reg_m);
			break;
		case 4:
			/* (Rx) */
			*dst_addr = reg_r;
			break;
		case 5:
			/* (Rx+Nx) */
			S.instr_cycle += 2;
			curreg = S.registers[DSP_REG_R0+numreg];
			dsp_update_rn(numreg, reg_r, reg_n, reg_m);
			*dst_addr = S.registers[DSP_REG_R0+numreg];
			S.registers[DSP_REG_R0+numreg] = curreg;
			break;
		case 6:
			/* aa */
			S.instr_cycle += 2;
			*dst_addr = read_memory_p(S.pc+1);
			S.cur_inst_len++;
			if (numreg != 0) {
				return 1; /* immediate value */
			}
			break;
		case 7:
			/* -(Rx) */
			S.instr_cycle += 2;
			dsp_update_rn(numreg, reg_r, -1, reg_m);
			*dst_addr = S.registers[DSP_REG_R0+numreg];
			break;
	}
	/* address */
	return 0;
}

/**********************************
 *	Condition code test
 **********************************/

int Dsp56001::Core::dsp_calc_cc(uint32_t cc_code)
{
	uint16_t value1, value2, value3;

	switch (cc_code) {
		case 0:  /* CC (HS) */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_C);
			return (value1==0);
		case 1: /* GE */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_N) & 1;
			value2 = (S.registers[DSP_REG_SR] >> DSP_SR_V) & 1;
			return ((value1 ^ value2) == 0);
		case 2: /* NE */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_Z);
			return (value1==0);
		case 3: /* PL */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_N);
			return (value1==0);
		case 4: /* NN */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_Z) & 1;
			value2 = (~(S.registers[DSP_REG_SR] >> DSP_SR_U)) & 1;
			value3 = (~(S.registers[DSP_REG_SR] >> DSP_SR_E)) & 1;
			return ((value1 | (value2 & value3)) == 0);
		case 5: /* EC */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_E);
			return (value1==0);
		case 6: /* LC */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_L);
			return (value1==0);
		case 7: /* GT */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_N) & 1;
			value2 = (S.registers[DSP_REG_SR] >> DSP_SR_V) & 1;
			value3 = (S.registers[DSP_REG_SR] >> DSP_SR_Z) & 1;
			return ((value3 | (value1 ^ value2)) == 0);
		case 8: /* CS (LO) */
			value1 = S.registers[DSP_REG_SR] & (1<<DSP_SR_C);
			return (value1==1);
		case 9: /* LT */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_N) & 1;
			value2 = (S.registers[DSP_REG_SR] >> DSP_SR_V) & 1;
			return ((value1 ^ value2) == 1);
		case 10: /* EQ */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_Z) & 1;
			return (value1==1);
		case 11: /* MI */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_N) & 1;
			return (value1==1);
		case 12: /* NR */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_Z) & 1;
			value2 = (~(S.registers[DSP_REG_SR] >> DSP_SR_U)) & 1;
			value3 = (~(S.registers[DSP_REG_SR] >> DSP_SR_E)) & 1;
			return ((value1 | (value2 & value3)) == 1);
		case 13: /* ES */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_E) & 1;
			return (value1==1);
		case 14: /* LS */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_L) & 1;
			return (value1==1);
		case 15: /* LE */
			value1 = (S.registers[DSP_REG_SR] >> DSP_SR_N) & 1;
			value2 = (S.registers[DSP_REG_SR] >> DSP_SR_V) & 1;
			value3 = (S.registers[DSP_REG_SR] >> DSP_SR_Z) & 1;
			return ((value3 | (value1 ^ value2)) == 1);
	}
	return 0;
}

/**********************************
 *	Highbyte opcodes dispatchers
 **********************************/

void Dsp56001::Core::opcode8h_0()
{
	switch(S.cur_inst) {
		case 0x000000:
			dsp_nop();
			break;
		case 0x000004:
			dsp_rti();
			break;
		case 0x000005:
			dsp_illegal();
			break;
		case 0x000006:
			dsp_swi();
			break;
		case 0x00000c:
			dsp_rts();
			break;
		case 0x000084:
			dsp_reset();
			break;
		case 0x000086:
			dsp_wait();
			break;
		case 0x000087:
			dsp_stop();
			break;
		case 0x00008c:
			dsp_enddo();
			break;
		default:
			dsp_undefined();
			break;
	}
}

/**********************************
 *	Non-parallel moves instructions
 **********************************/

// NeoST : [B] UM § 8.2.1.2 p. 8-11 : l'interruption d'instruction illégale (III, niveau
// 3, vecteur P:$003E) suit « the attempted execution of an illegal instruction (any
// undefined operation code) ». [D] Hatari dsp_cpu.c:1947-1962 @ a03cd7c3 reste sur
// l'opcode et ajoute 100 cycles à chaque passage : le DSP boucle à jamais. Le grade B
// l'emporte ; la durée reste [F] (celle d'ILLEGAL, 8 cycles, UM p. A-75).
void Dsp56001::Core::dsp_undefined()
{
	logWarn("Dsp: 0x%04x: 0x%06x Illegal instruction\n",S.pc, S.cur_inst);
	dsp_set_interrupt(DSP_INTER_ILLEGAL, 1);
	S.instr_cycle += 6;
}

void Dsp56001::Core::dsp_andi()
{
	uint32_t regnum, value;

	value = (S.cur_inst >> 8) & BITMASK(8);
	regnum = S.cur_inst & BITMASK(2);
	switch(regnum) {
		case 0:
			/* mr */
			S.registers[DSP_REG_SR] &= (value<<8)|BITMASK(8);
			break;
		case 1:
			/* ccr */
			S.registers[DSP_REG_SR] &= (BITMASK(8)<<8)|value;
			break;
		case 2:
			/* omr */
			S.registers[DSP_REG_OMR] &= value;
			omrChanged();	/* NeoST : ROM de bootstrap, voir Dsp56001.cpp */
			break;
	}
}

void Dsp56001::Core::dsp_bchg_aa()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	if (newcarry) {
		value -= (1<<numbit);
	} else {
		value += (1<<numbit);
	}
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bchg_ea()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	if (newcarry) {
		value -= (1<<numbit);
	} else {
		value += (1<<numbit);
	}
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bchg_pp()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	if (newcarry) {
		value -= (1<<numbit);
	} else {
		value += (1<<numbit);
	}
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bchg_reg()
{
	uint32_t value, numreg, newcarry, numbit;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	newcarry = (value>>numbit) & 1;
	if (newcarry) {
		value -= (1<<numbit);
	} else {
		value += (1<<numbit);
	}

	dsp_write_reg(numreg, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bclr_aa()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value &= 0xffffffff-(1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bclr_ea()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value &= 0xffffffff-(1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bclr_pp()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value &= 0xffffffff-(1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bclr_reg()
{
	uint32_t value, numreg, newcarry, numbit;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	newcarry = (value>>numbit) & 1;
	value &= 0xffffffff-(1<<numbit);

	dsp_write_reg(numreg, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bset_aa()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value |= (1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bset_ea()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value |= (1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bset_pp()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;
	value |= (1<<numbit);
	write_memory(memspace, addr, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_bset_reg()
{
	uint32_t value, numreg, newcarry, numbit;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	newcarry = (value>>numbit) & 1;
	value |= (1<<numbit);

	dsp_write_reg(numreg, value);

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_btst_aa()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_btst_ea()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_btst_pp()
{
	uint32_t memspace, addr, value, newcarry, numbit;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newcarry = (value>>numbit) & 1;

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_btst_reg()
{
	uint32_t value, numreg, newcarry, numbit;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	newcarry = (value>>numbit) & 1;

	/* Set carry */
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_C);
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_C;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_div()
{
	uint32_t srcreg, destreg, source[3], dest[3];
	uint16_t newsr;

	srcreg = DSP_REG_NULL;
	switch((S.cur_inst>>4) & BITMASK(2)) {
		case 0:	srcreg = DSP_REG_X0;	break;
		case 1:	srcreg = DSP_REG_Y0;	break;
		case 2:	srcreg = DSP_REG_X1;	break;
		case 3:	srcreg = DSP_REG_Y1;	break;
	}
	source[2] = 0;
	source[1] = S.registers[srcreg];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	destreg = DSP_REG_A + ((S.cur_inst>>3) & 1);
	if (destreg == DSP_REG_A) {
		dest[0] = S.registers[DSP_REG_A2];
		dest[1] = S.registers[DSP_REG_A1];
		dest[2] = S.registers[DSP_REG_A0];
	}
	else {
		dest[0] = S.registers[DSP_REG_B2];
		dest[1] = S.registers[DSP_REG_B1];
		dest[2] = S.registers[DSP_REG_B0];
	}

	if (((dest[0]>>7) & 1) ^ ((source[1]>>23) & 1)) {
		/* D += S */
		newsr = dsp_asl56(dest);
		dsp_add56(source, dest);
	} else {
		/* D -= S */
		newsr = dsp_asl56(dest);
		dsp_sub56(source, dest);
	}

	dest[2] |= (S.registers[DSP_REG_SR]>>DSP_SR_C) & 1;

	if (destreg == DSP_REG_A) {
		S.registers[DSP_REG_A2] = dest[0];
		S.registers[DSP_REG_A1] = dest[1];
		S.registers[DSP_REG_A0] = dest[2];
	}
	else {
		S.registers[DSP_REG_B2] = dest[0];
		S.registers[DSP_REG_B1] = dest[1];
		S.registers[DSP_REG_B0] = dest[2];
	}

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= (1-((dest[0]>>7) & 1))<<DSP_SR_C;
	S.registers[DSP_REG_SR] |= newsr & (1<<DSP_SR_L);
	S.registers[DSP_REG_SR] |= newsr & (1<<DSP_SR_V);
}

/*
	DO instruction parameter encoding

	xxxxxxxx 00xxxxxx 0xxxxxxx	aa
	xxxxxxxx 01xxxxxx 0xxxxxxx	ea
	xxxxxxxx YYxxxxxx 1xxxxxxx	imm
	xxxxxxxx 11xxxxxx 0xxxxxxx	reg
*/

void Dsp56001::Core::dsp_do_aa()
{
	uint32_t memspace, addr;

	/* x:aa */
	/* y:aa */

	dsp_stack_push(S.registers[DSP_REG_LA], S.registers[DSP_REG_LC], 0);
	S.registers[DSP_REG_LA] = read_memory_p(S.pc+1) & BITMASK(16);
	S.cur_inst_len++;
	dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_LF);

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	S.registers[DSP_REG_LC] = read_memory(memspace, addr) & BITMASK(16);

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_do_imm()
{
	/* #xx */

	dsp_stack_push(S.registers[DSP_REG_LA], S.registers[DSP_REG_LC], 0);
	S.registers[DSP_REG_LA] = read_memory_p(S.pc+1) & BITMASK(16);
	S.cur_inst_len++;
	dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_LF);

	S.registers[DSP_REG_LC] = ((S.cur_inst>>8) & BITMASK(8))
		+ ((S.cur_inst & BITMASK(4))<<8);

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_do_ea()
{
	uint32_t memspace, ea_mode, addr;

	/* x:ea */
	/* y:ea */

	dsp_stack_push(S.registers[DSP_REG_LA], S.registers[DSP_REG_LC], 0);
	S.registers[DSP_REG_LA] = read_memory_p(S.pc+1) & BITMASK(16);
	S.cur_inst_len++;
	dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_LF);

	memspace = (S.cur_inst>>6) & 1;
	ea_mode = (S.cur_inst>>8) & BITMASK(6);
	dsp_calc_ea(ea_mode, &addr);
	S.registers[DSP_REG_LC] = read_memory(memspace, addr) & BITMASK(16);

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_do_reg()
{
	uint32_t numreg;

	/* S */

	dsp_stack_push(S.registers[DSP_REG_LA], S.registers[DSP_REG_LC], 0);
	S.registers[DSP_REG_LA] = read_memory_p(S.pc+1) & BITMASK(16);
	S.cur_inst_len++;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	if ((numreg == DSP_REG_A) || (numreg == DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &S.registers[DSP_REG_LC]);
	} else {
		S.registers[DSP_REG_LC] = S.registers[numreg];
	}
	S.registers[DSP_REG_LC] &= BITMASK(16);

	dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_LF);

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_enddo()
{
	uint32_t saved_pc, saved_sr;

	/* NeoST : [B] UM annexe A, ENDDO p. A-71 : « SSL(LF) → SR », le reste de SR ne
	   change pas. [D] Hatari dsp_cpu.c:2495 @ a03cd7c3 masque SR avec $7F et efface
	   aussi I1:I0, S1:S0, T et le bit 7 : après ENDDO les interruptions seraient
	   démasquées et le mode de mise à l'échelle perdu. */
	dsp_stack_pop(&saved_pc, &saved_sr);
	S.registers[DSP_REG_SR] &= 0x7fff;
	S.registers[DSP_REG_SR] |= saved_sr & (1<<DSP_SR_LF);
	dsp_stack_pop(&S.registers[DSP_REG_LA], &S.registers[DSP_REG_LC]);
}

void Dsp56001::Core::dsp_illegal()
{
	/* Raise interrupt p:0x003e */
	dsp_set_interrupt(DSP_INTER_ILLEGAL, 1);
	/* NeoST : [B] UM annexe A, ILLEGAL p. A-75 : 8 cycles ; Hatari en compte 2. */
	S.instr_cycle += 6;
}

void Dsp56001::Core::dsp_jcc_imm()
{
	uint32_t cc_code, newpc;

	newpc = S.cur_inst & BITMASK(12);
	cc_code=(S.cur_inst>>12) & BITMASK(4);
	if (dsp_calc_cc(cc_code)) {
		S.pc = newpc;
		S.cur_inst_len = 0;
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jcc_ea()
{
	uint32_t newpc, cc_code;

	dsp_calc_ea((S.cur_inst >>8) & BITMASK(6), &newpc);
	cc_code=S.cur_inst & BITMASK(4);

	if (dsp_calc_cc(cc_code)) {
		S.pc = newpc;
		S.cur_inst_len = 0;
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jclr_aa()
{
	uint32_t memspace, addr, value, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		S.pc = newaddr;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jclr_ea()
{
	uint32_t memspace, addr, value, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	newaddr = read_memory_p(S.pc+1);

	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		S.pc = newaddr;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jclr_pp()
{
	uint32_t memspace, addr, value, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		S.pc = newaddr;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jclr_reg()
{
	uint32_t value, numreg, numbit, newaddr;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	newaddr = read_memory_p(S.pc+1);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		S.pc = newaddr;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jmp_ea()
{
	uint32_t newpc;

	dsp_calc_ea((S.cur_inst>>8) & BITMASK(6), &newpc);
	S.cur_inst_len = 0;
	S.pc = newpc;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jmp_imm()
{
	uint32_t newpc;

	newpc = S.cur_inst & BITMASK(12);
	S.cur_inst_len = 0;
	S.pc = newpc;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jscc_ea()
{
	uint32_t newpc, cc_code;

	dsp_calc_ea((S.cur_inst >>8) & BITMASK(6), &newpc);
	cc_code=S.cur_inst & BITMASK(4);

	if (dsp_calc_cc(cc_code)) {
		dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
		S.pc = newpc;
		S.cur_inst_len = 0;
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jscc_imm()
{
	uint32_t cc_code, newpc;

	newpc = S.cur_inst & BITMASK(12);
	cc_code=(S.cur_inst>>12) & BITMASK(4);
	if (dsp_calc_cc(cc_code)) {
		dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
		S.pc = newpc;
		S.cur_inst_len = 0;
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jsclr_aa()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsclr_ea()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsclr_pp()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsclr_reg()
{
	uint32_t value, numreg, newpc, numbit, newaddr;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	newaddr = read_memory_p(S.pc+1);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	S.instr_cycle += 4;

	if ((value & (1<<numbit))==0) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jset_aa()
{
	uint32_t memspace, addr, value, numbit, newpc, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len=0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jset_ea()
{
	uint32_t memspace, addr, value, numbit, newpc, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len=0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jset_pp()
{
	uint32_t memspace, addr, value, numbit, newpc, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len=0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jset_reg()
{
	uint32_t value, numreg, numbit, newpc, newaddr;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	newaddr = read_memory_p(S.pc+1);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len=0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsr_imm()
{
	uint32_t newpc;

	newpc = S.cur_inst & BITMASK(12);

	if (S.interrupt_state != DSP_INTERRUPT_LONG){
		dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	}
	else {
		S.interrupt_state = DSP_INTERRUPT_DISABLED;
	}

	S.pc = newpc;
	S.cur_inst_len = 0;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jsr_ea()
{
	uint32_t newpc;

	dsp_calc_ea((S.cur_inst>>8) & BITMASK(6),&newpc);

	if (S.interrupt_state != DSP_INTERRUPT_LONG){
		dsp_stack_push(S.pc+S.cur_inst_len, S.registers[DSP_REG_SR], 0);
	}
	else {
		S.interrupt_state = DSP_INTERRUPT_DISABLED;
	}

	S.pc = newpc;
	S.cur_inst_len = 0;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_jsset_aa()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	addr = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsset_ea()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	dsp_calc_ea(value, &addr);
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsset_pp()
{
	uint32_t memspace, addr, value, newpc, numbit, newaddr;

	memspace = (S.cur_inst>>6) & 1;
	value = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	addr = 0xffc0 + value;
	value = read_memory(memspace, addr);
	newaddr = read_memory_p(S.pc+1);

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_jsset_reg()
{
	uint32_t value, numreg, newpc, numbit, newaddr;

	numreg = (S.cur_inst>>8) & BITMASK(6);
	numbit = S.cur_inst & BITMASK(5);
	newaddr = read_memory_p(S.pc+1);

	if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &value);
	} else {
		value = S.registers[numreg];
	}

	S.instr_cycle += 4;

	if (value & (1<<numbit)) {
		dsp_stack_push(S.pc+2, S.registers[DSP_REG_SR], 0);
		newpc = newaddr;
		S.pc = newpc;
		S.cur_inst_len = 0;
		return;
	}
	++S.cur_inst_len;
}

void Dsp56001::Core::dsp_lua()
{
	uint32_t value, srcreg, dstreg, srcsave, srcnew;

	srcreg = (S.cur_inst>>8) & BITMASK(3);

	srcsave = S.registers[DSP_REG_R0+srcreg];
	dsp_calc_ea((S.cur_inst>>8) & BITMASK(5), &value);
	srcnew = S.registers[DSP_REG_R0+srcreg];
	S.registers[DSP_REG_R0+srcreg] = srcsave;

	if (S.cur_inst & (1<<3))
		dstreg = DSP_REG_N0 + (S.cur_inst & BITMASK(3));
	else
		dstreg = DSP_REG_R0 + (S.cur_inst & BITMASK(3));

	S.agu_move_indirect_instr = 1;
	dsp_write_reg(dstreg, srcnew);
	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_movec_reg()
{
	uint32_t numreg1, numreg2, value, dummy;

	/* S1,D2 */
	/* S2,D1 */

	numreg2 = (S.cur_inst>>8) & BITMASK(6);
	numreg1 = S.cur_inst & BITMASK(6);

	S.agu_move_indirect_instr = 1;

	if (S.cur_inst & (1<<15)) {
		/* Write D1 */

		if ((numreg2 == DSP_REG_A) || (numreg2 == DSP_REG_B)) {
			dsp_pm_read_accu24(numreg2, &value);
		} else {
			value = S.registers[numreg2];
		}
		dsp_write_reg(numreg1, value);
	} else {
		/* Read S1 */
		if (numreg1 == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else {
			value = S.registers[numreg1];
		}

		dsp_write_reg(numreg2, value);
	}
}

void Dsp56001::Core::dsp_movec_aa()
{
	uint32_t numreg, addr, memspace, value, dummy;

	/* x:aa,D1 */
	/* S1,x:aa */
	/* y:aa,D1 */
	/* S1,y:aa */

	numreg = S.cur_inst & BITMASK(6);
	addr = (S.cur_inst>>8) & BITMASK(6);
	memspace = (S.cur_inst>>6) & 1;

	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		value = read_memory(memspace, addr);
		S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	} else {
		/* Read S1 */
		if (numreg == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else {
			value = S.registers[numreg];
		}
		write_memory(memspace, addr, value);
	}
}

void Dsp56001::Core::dsp_movec_imm()
{
	uint32_t numreg, value;

	/* #xx,D1 */
	numreg = S.cur_inst & BITMASK(6);
	value = (S.cur_inst>>8) & BITMASK(8);
	S.agu_move_indirect_instr = 1;
	dsp_write_reg(numreg, value);
}

void Dsp56001::Core::dsp_movec_ea()
{
	uint32_t numreg, addr, memspace, ea_mode, value, dummy;
	int retour;

	/* x:ea,D1 */
	/* S1,x:ea */
	/* y:ea,D1 */
	/* S1,y:ea */
	/* #xxxx,D1 */

	numreg = S.cur_inst & BITMASK(6);
	ea_mode = (S.cur_inst>>8) & BITMASK(6);
	memspace = (S.cur_inst>>6) & 1;

	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		retour = dsp_calc_ea(ea_mode, &addr);
		if (retour) {
			value = addr;
		} else {
			value = read_memory(memspace, addr);
		}
		S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	} else {
		/* Read S1 */
		dsp_calc_ea(ea_mode, &addr);
		if (numreg == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else {
			value = S.registers[numreg];
		}
		write_memory(memspace, addr, value);
	}
}

void Dsp56001::Core::dsp_movem_aa()
{
	uint32_t numreg, addr, value, dummy;

	numreg = S.cur_inst & BITMASK(6);
	addr = (S.cur_inst>>8) & BITMASK(6);

	if  (S.cur_inst & (1<<15)) {
		/* Write D */
		value = read_memory_p(addr);
		/* [LS] According to Motorola doc, MOVEM is said to be a parallel move instruction.
		   But tests seems to contradict this.
		   Next line should stay commented for now.
		*/
		//S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	} else {
		/* Read S */
		if (numreg == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else if ((numreg == DSP_REG_A) || (numreg == DSP_REG_B)) {
			dsp_pm_read_accu24(numreg, &value);
		}
		else {
			value = S.registers[numreg];
		}
		write_memory(DSP_SPACE_P, addr, value);
	}

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_movem_ea()
{
	uint32_t numreg, addr, ea_mode, value, dummy;

	numreg = S.cur_inst & BITMASK(6);
	ea_mode = (S.cur_inst>>8) & BITMASK(6);
	dsp_calc_ea(ea_mode, &addr);

	if  (S.cur_inst & (1<<15)) {
		/* Write D */
		value = read_memory_p(addr);
		/* [LS] According to Motorola doc, MOVEM is said to be a parallel move instruction.
		   But tests seems to contradict this.
		   Next line should stay commented for now.
		*/
		//S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	} else {
		/* Read S */
		if (numreg == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else if ((numreg == DSP_REG_A) || (numreg == DSP_REG_B)) {
			dsp_pm_read_accu24(numreg, &value);
		}
		else {
			value = S.registers[numreg];
		}
		write_memory(DSP_SPACE_P, addr, value);
	}

	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_movep_0()
{
	/* S,x:pp */
	/* x:pp,D */
	/* S,y:pp */
	/* y:pp,D */

	uint32_t addr, memspace, numreg, value, dummy;

	addr = 0xffc0 + (S.cur_inst & BITMASK(6));
	memspace = (S.cur_inst>>16) & 1;
	numreg = (S.cur_inst>>8) & BITMASK(6);

	if  (S.cur_inst & (1<<15)) {
		/* Write pp */
		if ((numreg == DSP_REG_A) || (numreg == DSP_REG_B)) {
			dsp_pm_read_accu24(numreg, &value);
		}
		else if (numreg == DSP_REG_SSH) {
			dsp_stack_pop(&value, &dummy);
		}
		else {
			value = S.registers[numreg];
		}
		write_memory(memspace, addr, value);
	} else {
		/* Read pp */
		value = read_memory(memspace, addr);
		S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_movep_1()
{
	/* p:ea,x:pp */
	/* x:pp,p:ea */
	/* p:ea,y:pp */
	/* y:pp,p:ea */

	uint32_t xyaddr, memspace, paddr;

	xyaddr = 0xffc0 + (S.cur_inst & BITMASK(6));
	dsp_calc_ea((S.cur_inst>>8) & BITMASK(6), &paddr);
	memspace = (S.cur_inst>>16) & 1;

	if (S.cur_inst & (1<<15)) {
		/* Write pp */
		write_memory(memspace, xyaddr, read_memory_p(paddr));
	} else {
		/* Read pp */
		write_memory(DSP_SPACE_P, paddr, read_memory(memspace, xyaddr));
	}

	/* Movep is 4 cycles, but according to the motorola doc, */
	/* movep from p memory to x or y peripheral memory takes */
	/* 2 more cycles, so +4 cycles at total */
	S.instr_cycle += 4;
}

void Dsp56001::Core::dsp_movep_23()
{
	/* x:ea,x:pp */
	/* y:ea,x:pp */
	/* #xxxxxx,x:pp */
	/* x:pp,x:ea */
	/* x:pp,y:pp */
	/* x:ea,y:pp */
	/* y:ea,y:pp */
	/* #xxxxxx,y:pp */
	/* y:pp,y:ea */
	/* y:pp,x:ea */

	uint32_t addr, peraddr, easpace, perspace, ea_mode;
	int retour;

	peraddr = 0xffc0 + (S.cur_inst & BITMASK(6));
	perspace = (S.cur_inst>>16) & 1;

	ea_mode = (S.cur_inst>>8) & BITMASK(6);
	easpace = (S.cur_inst>>6) & 1;
	retour = dsp_calc_ea(ea_mode, &addr);

	if (S.cur_inst & (1<<15)) {
		/* Write pp */

		if (retour) {
			write_memory(perspace, peraddr, addr);
		} else {
			write_memory(perspace, peraddr, read_memory(easpace, addr));
		}
	} else {
		/* Read pp */
		write_memory(easpace, addr, read_memory(perspace, peraddr));
	}

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_norm()
{
	uint32_t cursr,cur_e, cur_euz, dest[3], numreg, rreg;
	uint16_t newsr;

	cursr = S.registers[DSP_REG_SR];
	cur_e = (cursr>>DSP_SR_E) & 1;	/* E */
	cur_euz = ~cur_e;			/* (not E) and U and (not Z) */
	cur_euz &= (cursr>>DSP_SR_U) & 1;
	cur_euz &= ~((cursr>>DSP_SR_Z) & 1);
	cur_euz &= 1;

	numreg = (S.cur_inst>>3) & 1;
	dest[0] = S.registers[DSP_REG_A2+numreg];
	dest[1] = S.registers[DSP_REG_A1+numreg];
	dest[2] = S.registers[DSP_REG_A0+numreg];
	rreg = DSP_REG_R0+((S.cur_inst>>8) & BITMASK(3));

	if (cur_euz) {
		newsr = dsp_asl56(dest);
		--S.registers[rreg];
		S.registers[rreg] &= BITMASK(16);
	} else if (cur_e) {
		newsr = dsp_asr56(dest);
		++S.registers[rreg];
		S.registers[rreg] &= BITMASK(16);
	} else {
		newsr = 0;
	}

	S.registers[DSP_REG_A2+numreg] = dest[0];
	S.registers[DSP_REG_A1+numreg] = dest[1];
	S.registers[DSP_REG_A0+numreg] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_ori()
{
	uint32_t regnum, value;

	value = (S.cur_inst >> 8) & BITMASK(8);
	regnum = S.cur_inst & BITMASK(2);
	switch(regnum) {
		case 0:
			/* mr */
			S.registers[DSP_REG_SR] |= value<<8;
			break;
		case 1:
			/* ccr */
			S.registers[DSP_REG_SR] |= value;
			break;
		case 2:
			/* omr */
			S.registers[DSP_REG_OMR] |= value;
			S.registers[DSP_REG_OMR] &= 0xc7;	/* NeoST : bits définis seulement, comme MOVEC */
			omrChanged();	/* NeoST : ROM de bootstrap, voir Dsp56001.cpp */
			break;
	}
}

/*
	REP instruction parameter encoding

	xxxxxxxx 00xxxxxx 0xxxxxxx	aa
	xxxxxxxx 01xxxxxx 0xxxxxxx	ea
	xxxxxxxx YYxxxxxx 1xxxxxxx	imm
	xxxxxxxx 11xxxxxx 0xxxxxxx	reg
*/

void Dsp56001::Core::dsp_rep_aa()
{
	/* x:aa */
	/* y:aa */
	S.registers[DSP_REG_LCSAVE] = S.registers[DSP_REG_LC];
	S.pc_on_rep = 1;	/* Not decrement LC at first time */
	S.loop_rep = 1; 	/* We are now running rep */

	S.registers[DSP_REG_LC]=read_memory((S.cur_inst>>6) & 1,(S.cur_inst>>8) & BITMASK(6));

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_rep_imm()
{
	/* #xxx */

	S.registers[DSP_REG_LCSAVE] = S.registers[DSP_REG_LC];
	S.pc_on_rep = 1;	/* Not decrement LC at first time */
	S.loop_rep = 1; 	/* We are now running rep */

	S.registers[DSP_REG_LC] = ((S.cur_inst>>8) & BITMASK(8))
		+ ((S.cur_inst & BITMASK(4))<<8);

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_rep_ea()
{
	uint32_t value;

	/* x:ea */
	/* y:ea */

	S.registers[DSP_REG_LCSAVE] = S.registers[DSP_REG_LC];
	S.pc_on_rep = 1;	/* Not decrement LC at first time */
	S.loop_rep = 1; 	/* We are now running rep */

	dsp_calc_ea((S.cur_inst>>8) & BITMASK(6),&value);
	S.registers[DSP_REG_LC]= read_memory((S.cur_inst>>6) & 1, value);

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_rep_reg()
{
	uint32_t numreg;

	/* R */

	S.registers[DSP_REG_LCSAVE] = S.registers[DSP_REG_LC];
	S.pc_on_rep = 1;	/* Not decrement LC at first time */
	S.loop_rep = 1; 	/* We are now running rep */

	numreg = (S.cur_inst>>8) & BITMASK(6);
	if ((numreg == DSP_REG_A) || (numreg == DSP_REG_B)) {
		dsp_pm_read_accu24(numreg, &S.registers[DSP_REG_LC]);
	} else {
		S.registers[DSP_REG_LC] = S.registers[numreg];
	}
	S.registers[DSP_REG_LC] &= BITMASK(16);

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_reset()
{
	/* Clear the IPR register */
	write_memory(DSP_SPACE_X, 0xffc0 + DSP_IPR, 0);

	/* Software reset all on-chip peripherals */

	/* HOST_HCR x:$FFE8 : clear the full register */
	write_memory(DSP_SPACE_X, 0xffc0 + DSP_HOST_HCR, 0);

	/* HOST_ICR $0 : clear the full register */
	dsp_core_write_host(CPU_HOST_ICR, 0);

	/* HOST_CVR $1 : set the register to $12 */
	dsp_core_write_host(CPU_HOST_CVR, 0x12);

	/* HOST_ISR $2 : set the bits TRDY and TXDE 1, other bits to 0 */
	S.hostport[CPU_HOST_ISR] = (1<<CPU_HOST_ISR_TRDY)|(1<<CPU_HOST_ISR_TXDE);

	/* NeoST : [B] UM tableau 8-7 p. 8-32, colonne SW : HSR = HTDE seul (HRDF, HCP,
	   HF1-0 et DMA à 0). Hatari ne touche pas HTDE ni HRDF. HREQ suit ISR. Ports B
	   et C : [B] UM tableau 8-11 p. 8-35, PBC, PBDDR, PCC et PCDDR à 0. */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] = 1<<DSP_HOST_HSR_HTDE;
	dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, 1);
	dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 0);
	dsp_set_interrupt(DSP_INTER_HOST_COMMAND, 0);
	dsp_core_hostport_update_hreq();
	write_memory(DSP_SPACE_X, 0xffc0 + DSP_PBC, 0);
	S.periph[DSP_SPACE_X][DSP_PBDDR] = 0;
	S.periph[DSP_SPACE_X][DSP_PCC] = 0;
	S.periph[DSP_SPACE_X][DSP_PCDDR] = 0;

	/* HOST_IVR $3 : set the register to $0f */
	dsp_core_write_host(CPU_HOST_IVR, 0x0f);

	/* SSI_CRA x:$FFEC : clear the full register */
	write_memory(DSP_SPACE_X, 0xffc0 + DSP_SSI_CRA, 0);

	/* SSI_CRB x:$FFED : clear the full register */
	write_memory(DSP_SPACE_X, 0xffc0 + DSP_SSI_CRB, 0);

	/* SSI_SR x:$FFEE : set the register to $40 */
	/* NeoST : écrit directement. [D] Hatari passe par write_memory (dsp_cpu.c:1320 @ 36a8acf0), où $FFEE est
	   l'adresse de TSR : l'écriture vide TDE au lieu de poser SR = $40. ROE et TUE
	   effacés, séquences d'effacement oubliées, demandes recalculées (ssiResetFlags). */
	ssiResetFlags();

	/* SCI : SCR et SCCR à 0, SSR à $03 ([B] UM tableau 11-1 p. 11-27, colonne SW).
	   NeoST : SSR est en lecture seule, l'écriture de Hatari ne le poserait plus. */
	sciReset(true);

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_rti()
{
	uint32_t newpc = 0, newsr = 0;

	dsp_stack_pop(&newpc, &newsr);
	S.pc = newpc;
	S.registers[DSP_REG_SR] = newsr;
	S.cur_inst_len = 0;

	S.instr_cycle += 2;
}

void Dsp56001::Core::dsp_rts()
{
	uint32_t newpc = 0, newsr;

	dsp_stack_pop(&newpc, &newsr);
	S.pc = newpc;
	S.cur_inst_len = 0;

	S.instr_cycle += 2;
}

// NeoST : [B] UM § 8.5 p. 8-38 et annexe A, STOP p. A-204 : oscillateur coupé ; les
// interruptions de périphériques (HI, SSI, SCI) et externes (IRQA, IRQB, NMI) en
// attente sont effacées, trace et erreur de pile restent ; HI, SSI et SCI sont tenus
// en reset individuel. Sortie par IRQA à 0 ou par RESET. [B] SG § 2.3.11.1 : sur le
// Falcon IRQA est « tied high », donc seul RESET (PSG port A bit 4) relance le DSP.
// [D] Hatari dsp_cpu.c:3498-3501 @ a03cd7c3 : NOP.
void Dsp56001::Core::dsp_stop()
{
	S.interrupt_status &= DSP_INTER_NMI_MASK & ~(1u<<DSP_INTER_NMI);
	/* HI en reset individuel, [B] UM tableaux 8-7 et 8-8 p. 8-32/8-33, colonne ST. */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] = 1<<DSP_HOST_HSR_HTDE;
	S.hostport[CPU_HOST_ICR] = 0;
	S.hostport[CPU_HOST_CVR] = 0x12;
	S.hostport[CPU_HOST_ISR] = (S.hostport[CPU_HOST_ISR] & ((1<<CPU_HOST_ISR_HF3)|(1<<CPU_HOST_ISR_HF2)))
	                         | (1<<CPU_HOST_ISR_TRDY)|(1<<CPU_HOST_ISR_TXDE);
	dsp_core_hostport_update_hreq();
	/* SSI : [B] UM tableau 8-9 p. 8-33, colonne ST : SR = TDE seul (ROE, TUE effacés). Les
	   demandes en attente restent effacées (ci-dessus) : SSI en reset individuel. */
	S.periph[DSP_SPACE_X][DSP_SSI_SR] = 1<<DSP_SSI_SR_TDE;
	S.ssi.roeArmed = S.ssi.tueArmed = S.ssi.tsrSlot = S.ssi.rxLatch = 0;
	S.run = uint8_t(Dsp56001::Run::Stop);
	ssiIntSchedule();   /* horloge interne arrêtée */
	/* SCI : SSR remis à $03 et arrêt ([B] UM § 11.2.3 et tableau 11-1, colonne ST). */
	sciStop();
}

// NeoST : [B] UM annexe A, SWI p. A-212 : « Begin SWI exception processing », niveau
// 3, vecteur P:$0006 (UM § 8.2.1.2 p. 8-11). [D] Hatari dsp_cpu.c:3503-3507 @ a03cd7c3 n'en
// compte que la durée : SWI y est un NOP de 8 cycles.
void Dsp56001::Core::dsp_swi()
{
	/* Raise interrupt p:0x0006 */
	dsp_set_interrupt(DSP_INTER_SWI, 1);
	S.instr_cycle += 6;
}

void Dsp56001::Core::dsp_tcc()
{
	uint32_t cc_code, regsrc1, regdest1;
	uint32_t regsrc2, regdest2;
	uint32_t val0, val1, val2;

	cc_code = (S.cur_inst>>12) & BITMASK(4);

	if (dsp_calc_cc(cc_code)) {
		regsrc1 = registers_tcc[(S.cur_inst>>3) & BITMASK(4)][0];
		regdest1 = registers_tcc[(S.cur_inst>>3) & BITMASK(4)][1];

		/* Read S1 */
		if (regsrc1 == DSP_REG_A) {
			val0 = S.registers[DSP_REG_A0];
			val1 = S.registers[DSP_REG_A1];
			val2 = S.registers[DSP_REG_A2];
		}
		else if (regsrc1 == DSP_REG_B) {
			val0 = S.registers[DSP_REG_B0];
			val1 = S.registers[DSP_REG_B1];
			val2 = S.registers[DSP_REG_B2];
		}
		else {
			val0 = 0;
			val1 = S.registers[regsrc1];
			val2 = val1 & (1<<23) ? 0xff : 0x0;
		}

		/* Write D1 */
		if (regdest1 == DSP_REG_A) {
			S.registers[DSP_REG_A2] = val2;
			S.registers[DSP_REG_A1] = val1;
			S.registers[DSP_REG_A0] = val0;
		}
		else {
			S.registers[DSP_REG_B2] = val2;
			S.registers[DSP_REG_B1] = val1;
			S.registers[DSP_REG_B0] = val0;
		}

		/* S2,D2 transfer */
		if (S.cur_inst & (1<<16)) {
			regsrc2 = DSP_REG_R0+((S.cur_inst>>8) & BITMASK(3));
			regdest2 = DSP_REG_R0+(S.cur_inst & BITMASK(3));
			S.agu_move_indirect_instr = 1;
			dsp_write_reg(regdest2, S.registers[regsrc2]);
		}
	}
}

// NeoST : [B] UM annexe A, WAIT p. A-220 et § 8.4 p. 8-36 : horloges du cœur coupées
// jusqu'à une interruption démasquée ; si une interruption est déjà en attente,
// « the effect will be the same as if the processor never entered the WAIT state ».
// Le réveil est dans Dsp56001::Core::stepOne. [D] Hatari dsp_cpu.c:3560-3563
// @ a03cd7c3 : NOP. [B] Si une interruption attend déjà : « a minimum of 16 cycles » (p. A-221,
// p. PDF 635), soit les huit NOP de la fig. 8-16 (p. 8-37). Ici 2 + 12, puis les 2 du réveil. Une
// interruption déjà lancée dans le pipeline (interrupt_state) ne compte pas : le manuel n'en dit rien.
void Dsp56001::Core::dsp_wait()
{
	if (S.interrupt_state != DSP_INTERRUPT_DISABLED && interruptPending()) S.instr_cycle += 12;
	S.run = uint8_t(Dsp56001::Run::Wait);
}

// NeoST : lecture de A ou B à travers le décaleur et le limiteur, sur 48 bits.
// [B] UM § 4.1.5.1 p. 4-6/4-7 : la limitation s'applique APRÈS le décalage de mise à
// l'échelle, dès que l'extension est utilisée, et la valeur limitée garde le signe de
// l'accumulateur : $7FFFFF:FFFFFF ou $800000:000000 (tableau 4-1). Extension utilisée
// au sens du bit E, [B] UM § 6.4.2.6 p. 6-10 : partie entière = bits 55-47 sans échelle,
// 55-48 en réduction, 55-46 en agrandissement, utilisée si elle n'est pas toute à 0 ou
// toute à 1.
// [D] Hatari dsp_cpu.c:3565-3628 @ a03cd7c3 ne regarde que A2 et le bit de signe du
// mot décalé : en agrandissement, A2 = 0 avec le bit 47 à 1 passe sans limitation. Et
// pour L:A / L:B (dsp_pm_4x) il prend le mot bas dans A0 sans le décaler. Corrigé.
int Dsp56001::Core::dsp_pm_read_accu48(int numreg, uint32_t *hi, uint32_t *lo)
{
	const int reg = numreg & 1;
	const uint32_t scaling = (S.registers[DSP_REG_SR]>>DSP_SR_S0) & BITMASK(2);
	const int64_t v = (int64_t)((uint64_t)(int64_t)(int8_t)S.registers[DSP_REG_A2+reg] << 48)
	                | ((int64_t)(S.registers[DSP_REG_A1+reg] & BITMASK(24)) << 24)
	                | (int64_t)(S.registers[DSP_REG_A0+reg] & BITMASK(24));
	int64_t shifted;
	int64_t limit;		/* |v| doit rester sous cette borne */
	switch (scaling) {
		case 1:		/* scaling down */
			shifted = v >> 1;
			limit = (int64_t)1 << 48;
			break;
		case 2:		/* scaling up */
			shifted = (int64_t)((uint64_t)v << 1);
			limit = (int64_t)1 << 46;
			break;
		default:	/* no scaling ; 3 = réservé, traité comme Hatari */
			shifted = v;
			limit = (int64_t)1 << 47;
			break;
	}
	if (v >= limit || v < -limit) {
		S.registers[DSP_REG_SR] |= (1<<DSP_SR_L);
		*hi = (v < 0) ? 0x800000 : 0x7fffff;
		*lo = (v < 0) ? 0x000000 : 0xffffff;
		return 1;
	}
	*hi = (uint32_t)(shifted >> 24) & BITMASK(24);
	*lo = (uint32_t)shifted & BITMASK(24);
	return 0;
}

int Dsp56001::Core::dsp_pm_read_accu24(int numreg, uint32_t *dest)
{
	uint32_t lo;
	return dsp_pm_read_accu48(numreg, dest, &lo);
}

void Dsp56001::Core::dsp_pm_0()
{
	uint32_t memspace, numreg, addr, save_accu, save_xy0;
/*
	0000 100d 00mm mrrr S,x:ea	x0,D
	0000 100d 10mm mrrr S,y:ea	y0,D
*/
	memspace = (S.cur_inst>>15) & 1;
	numreg = (S.cur_inst>>16) & 1;
	dsp_calc_ea((S.cur_inst>>8) & BITMASK(6), &addr);

	/* Save A or B */
	dsp_pm_read_accu24(numreg, &save_accu);

	/* Save X0 or Y0 */
	save_xy0 = S.registers[DSP_REG_X0+(memspace<<1)];

	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();

	/* Move [A|B] to [x|y]:ea */
	write_memory(memspace, addr, save_accu);

	/* Move [x|y]0 to [A|B] */
	S.registers[DSP_REG_A0+numreg] = 0;
	S.registers[DSP_REG_A1+numreg] = save_xy0;
	S.registers[DSP_REG_A2+numreg] = save_xy0 & (1<<23) ? 0xff : 0x0;
}

void Dsp56001::Core::dsp_pm_1()
{
	uint32_t memspace, numreg1, numreg2, value, xy_addr, retour, save_1, save_2;
/*
	0001 ffdf w0mm mrrr 			x:ea,D1		S2,D2
						S1,x:ea		S2,D2
						#xxxxxx,D1	S2,D2
	0001 deff w1mm mrrr 			S1,D1		y:ea,D2
						S1,D1		S2,y:ea
						S1,D1		#xxxxxx,D2
*/
	value = (S.cur_inst>>8) & BITMASK(6);
	retour = dsp_calc_ea(value, &xy_addr);
	memspace = (S.cur_inst>>14) & 1;
	numreg1 = numreg2 = DSP_REG_NULL;

	if (memspace) {
		/* Y: */
		switch((S.cur_inst>>16) & BITMASK(2)) {
			case 0:	numreg1 = DSP_REG_Y0;	break;
			case 1:	numreg1 = DSP_REG_Y1;	break;
			case 2:	numreg1 = DSP_REG_A;	break;
			case 3:	numreg1 = DSP_REG_B;	break;
		}
	} else {
		/* X: */
		switch((S.cur_inst>>18) & BITMASK(2)) {
			case 0:	numreg1 = DSP_REG_X0;	break;
			case 1:	numreg1 = DSP_REG_X1;	break;
			case 2:	numreg1 = DSP_REG_A;	break;
			case 3:	numreg1 = DSP_REG_B;	break;
		}
	}

	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		if (retour)
			save_1 = xy_addr;
		else
			save_1 = read_memory(memspace, xy_addr);
	} else {
		/* Read S1 */
		if ((numreg1==DSP_REG_A) || (numreg1==DSP_REG_B))
			dsp_pm_read_accu24(numreg1, &save_1);
		else
			save_1 = S.registers[numreg1];
	}

	/* S2 */
	if (memspace) {
		/* Y: */
		numreg2 = DSP_REG_A + ((S.cur_inst>>19) & 1);
	} else {
		/* X: */
		numreg2 = DSP_REG_A + ((S.cur_inst>>17) & 1);
	}
	dsp_pm_read_accu24(numreg2, &save_2);


	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();


	/* Write parallel move values */
	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		dsp_write_reg(numreg1, save_1);
	} else {
		/* Read S1 */
		write_memory(memspace, xy_addr, save_1);
	}

	/* S2 -> D2 */
	if (memspace) {
		/* Y: */
		numreg2 = DSP_REG_X0 + ((S.cur_inst>>18) & 1);
	} else {
		/* X: */
		numreg2 = DSP_REG_Y0 + ((S.cur_inst>>16) & 1);
	}
	S.registers[numreg2] = save_2;
}

void Dsp56001::Core::dsp_pm_2()
{
	uint32_t dummy;
/*
	0010 0000 0000 0000 nop
	0010 0000 010m mrrr R update
	0010 00ee eeed dddd S,D
	001d dddd iiii iiii #xx,D
*/
	if ((S.cur_inst & 0xffff00) == 0x200000) {
		/* Execute parallel instruction */
		(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();
		return;
	}

	if ((S.cur_inst & 0xffe000) == 0x204000) {
		dsp_calc_ea((S.cur_inst>>8) & BITMASK(5), &dummy);
		/* Execute parallel instruction */
		(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();
		return;
	}

	if ((S.cur_inst & 0xfc0000) == 0x200000) {
		dsp_pm_2_2();
		return;
	}

	dsp_pm_3();
}

void Dsp56001::Core::dsp_pm_2_2()
{
/*
	0010 00ee eeed dddd S,D
*/
	uint32_t srcreg, dstreg, save_reg;

	srcreg = (S.cur_inst >> 13) & BITMASK(5);
	dstreg = (S.cur_inst >> 8) & BITMASK(5);

	if ((srcreg == DSP_REG_A) || (srcreg == DSP_REG_B))
		/* Accu to register: limited 24 bits */
		dsp_pm_read_accu24(srcreg, &save_reg);
	else
		save_reg = S.registers[srcreg];

	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();

	/* Write reg */
	S.agu_move_indirect_instr = 1;
	dsp_write_reg(dstreg, save_reg);
}

void Dsp56001::Core::dsp_pm_3()
{
	uint32_t dstreg, srcvalue;
/*
	001d dddd iiii iiii #xx,R
*/

	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();

	/* Write reg */
	dstreg = (S.cur_inst >> 16) & BITMASK(5);
	srcvalue = (S.cur_inst >> 8) & BITMASK(8);

	switch(dstreg) {
		case DSP_REG_X0:
		case DSP_REG_X1:
		case DSP_REG_Y0:
		case DSP_REG_Y1:
		case DSP_REG_A:
		case DSP_REG_B:
			srcvalue <<= 16;
			break;
	}

	S.agu_move_indirect_instr = 1;
	dsp_write_reg(dstreg, srcvalue);
}

void Dsp56001::Core::dsp_pm_4()
{
/*
	0100 l0ll w0aa aaaa 			l:aa,D
						S,l:aa
	0100 l0ll w1mm mrrr 			l:ea,D
						S,l:ea
	01dd 0ddd w0aa aaaa 			x:aa,D
						S,x:aa
	01dd 0ddd w1mm mrrr 			x:ea,D
						S,x:ea
						#xxxxxx,D
	01dd 1ddd w0aa aaaa 			y:aa,D
						S,y:aa
	01dd 1ddd w1mm mrrr 			y:ea,D
						S,y:ea
						#xxxxxx,D
*/
	if ((S.cur_inst & 0xf40000)==0x400000) {
		dsp_pm_4x();
		return;
	}

	dsp_pm_5();
}

void Dsp56001::Core::dsp_pm_4x()
{
	uint32_t value, numreg, l_addr, save_lx, save_ly;
/*
	0100 l0ll w0aa aaaa 		l:aa,D
					S,l:aa
	0100 l0ll w1mm mrrr 		l:ea,D
					S,l:ea
*/
	value = (S.cur_inst>>8) & BITMASK(6);
	if (S.cur_inst & (1<<14)) {
		dsp_calc_ea(value, &l_addr);
	} else {
		l_addr = value;
	}

	numreg = (S.cur_inst>>16) & BITMASK(2);
	numreg |= (S.cur_inst>>17) & (1<<2);

	if (S.cur_inst & (1<<15)) {
		/* Write D */
		save_lx = read_memory(DSP_SPACE_X,l_addr);
		save_ly = read_memory(DSP_SPACE_Y,l_addr);
	}
	else {
		/* Read S */
		switch(numreg) {
			case 0:
				/* A10 */
				save_lx = S.registers[DSP_REG_A1];
				save_ly = S.registers[DSP_REG_A0];
				break;
			case 1:
				/* B10 */
				save_lx = S.registers[DSP_REG_B1];
				save_ly = S.registers[DSP_REG_B0];
				break;
			case 2:
				/* X */
				save_lx = S.registers[DSP_REG_X1];
				save_ly = S.registers[DSP_REG_X0];
				break;
			case 3:
				/* Y */
				save_lx = S.registers[DSP_REG_Y1];
				save_ly = S.registers[DSP_REG_Y0];
				break;
			case 4:
				/* A */
				dsp_pm_read_accu48(DSP_REG_A, &save_lx, &save_ly);
				break;
			case 5:
				/* B */
				dsp_pm_read_accu48(DSP_REG_B, &save_lx, &save_ly);
				break;
			case 6:
				/* AB */
				dsp_pm_read_accu24(DSP_REG_A, &save_lx);
				dsp_pm_read_accu24(DSP_REG_B, &save_ly);
				break;
			case 7:
				/* BA */
				dsp_pm_read_accu24(DSP_REG_B, &save_lx);
				dsp_pm_read_accu24(DSP_REG_A, &save_ly);
				break;
		}
	}

	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();


	if (S.cur_inst & (1<<15)) {
		/* Write D */
		switch(numreg) {
			case 0:	/* A10 */
				S.registers[DSP_REG_A1] = save_lx;
				S.registers[DSP_REG_A0] = save_ly;
				break;
			case 1:	/* B10 */
				S.registers[DSP_REG_B1] = save_lx;
				S.registers[DSP_REG_B0] = save_ly;
				break;
			case 2:	/* X */
				S.registers[DSP_REG_X1] = save_lx;
				S.registers[DSP_REG_X0] = save_ly;
				break;
			case 3:	/* Y */
				S.registers[DSP_REG_Y1] = save_lx;
				S.registers[DSP_REG_Y0] = save_ly;
				break;
			case 4:	/* A */
				S.registers[DSP_REG_A0] = save_ly;
				S.registers[DSP_REG_A1] = save_lx;
				S.registers[DSP_REG_A2] = save_lx & (1<<23) ? 0xff : 0;
				break;
			case 5:	/* B */
				S.registers[DSP_REG_B0] = save_ly;
				S.registers[DSP_REG_B1] = save_lx;
				S.registers[DSP_REG_B2] = save_lx & (1<<23) ? 0xff : 0;
				break;
			case 6:	/* AB */
				S.registers[DSP_REG_A0] = 0;
				S.registers[DSP_REG_A1] = save_lx;
				S.registers[DSP_REG_A2] = save_lx & (1<<23) ? 0xff : 0;
				S.registers[DSP_REG_B0] = 0;
				S.registers[DSP_REG_B1] = save_ly;
				S.registers[DSP_REG_B2] = save_ly & (1<<23) ? 0xff : 0;
				break;
			case 7:	/* BA */
				S.registers[DSP_REG_B0] = 0;
				S.registers[DSP_REG_B1] = save_lx;
				S.registers[DSP_REG_B2] = save_lx & (1<<23) ? 0xff : 0;
				S.registers[DSP_REG_A0] = 0;
				S.registers[DSP_REG_A1] = save_ly;
				S.registers[DSP_REG_A2] = save_ly & (1<<23) ? 0xff : 0;
				break;
		}
	}
	else {
		/* Read S */
		write_memory(DSP_SPACE_X, l_addr, save_lx);
		write_memory(DSP_SPACE_Y, l_addr, save_ly);
	}
}

void Dsp56001::Core::dsp_pm_5()
{
	uint32_t memspace, numreg, value, xy_addr, retour;
/*
	01dd 0ddd w0aa aaaa 			x:aa,D
						S,x:aa
	01dd 0ddd w1mm mrrr 			x:ea,D
						S,x:ea
						#xxxxxx,D
	01dd 1ddd w0aa aaaa 			y:aa,D
						S,y:aa
	01dd 1ddd w1mm mrrr 			y:ea,D
						S,y:ea
						#xxxxxx,D
*/

	value = (S.cur_inst>>8) & BITMASK(6);

	if (S.cur_inst & (1<<14)) {
		retour = dsp_calc_ea(value, &xy_addr);
	} else {
		xy_addr = value;
		retour = 0;
	}

	memspace = (S.cur_inst>>19) & 1;
	numreg = (S.cur_inst>>16) & BITMASK(3);
	numreg |= (S.cur_inst>>17) & (BITMASK(2)<<3);

	if (S.cur_inst & (1<<15)) {
		/* Write D */
		if (retour)
			value = xy_addr;
		else
			value = read_memory(memspace, xy_addr);
	}
	else {
		/* Read S */
		if ((numreg==DSP_REG_A) || (numreg==DSP_REG_B))
			dsp_pm_read_accu24(numreg, &value);
		else
			value = S.registers[numreg];
	}


	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();

	if (S.cur_inst & (1<<15)) {
		/* Write D */
		S.agu_move_indirect_instr = 1;
		dsp_write_reg(numreg, value);
	}
	else {
		/* Read S */
		write_memory(memspace, xy_addr, value);
	}
}

void Dsp56001::Core::dsp_pm_8()
{
	uint32_t ea1, ea2;
	uint32_t numreg1, numreg2;
	uint32_t save_reg1, save_reg2, x_addr, y_addr;
/*
	1wmm eeff WrrM MRRR 			x:ea,D1		y:ea,D2
						x:ea,D1		S2,y:ea
						S1,x:ea		y:ea,D2
						S1,x:ea		S2,y:ea
*/
	numreg1 = numreg2 = DSP_REG_NULL;

	ea1 = (S.cur_inst>>8) & BITMASK(5);
	if ((ea1>>3) == 0) {
		ea1 |= (1<<5);
	}
	ea2 = (S.cur_inst>>13) & BITMASK(2);
	ea2 |= (S.cur_inst>>17) & (BITMASK(2)<<3);
	if ((ea1 & (1<<2))==0) {
		ea2 |= 1<<2;
	}
	if ((ea2>>3) == 0) {
		ea2 |= (1<<5);
	}

	dsp_calc_ea(ea1, &x_addr);
	dsp_calc_ea(ea2, &y_addr);

	switch((S.cur_inst>>18) & BITMASK(2)) {
		case 0:	numreg1=DSP_REG_X0;	break;
		case 1:	numreg1=DSP_REG_X1;	break;
		case 2:	numreg1=DSP_REG_A;	break;
		case 3:	numreg1=DSP_REG_B;	break;
	}
	switch((S.cur_inst>>16) & BITMASK(2)) {
		case 0:	numreg2=DSP_REG_Y0;	break;
		case 1:	numreg2=DSP_REG_Y1;	break;
		case 2:	numreg2=DSP_REG_A;	break;
		case 3:	numreg2=DSP_REG_B;	break;
	}

	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		save_reg1 = read_memory(DSP_SPACE_X, x_addr);
	} else {
		/* Read S1 */
		if ((numreg1==DSP_REG_A) || (numreg1==DSP_REG_B))
			dsp_pm_read_accu24(numreg1, &save_reg1);
		else
			save_reg1 = S.registers[numreg1];
	}

	if (S.cur_inst & (1<<22)) {
		/* Write D2 */
		save_reg2 = read_memory(DSP_SPACE_Y, y_addr);
	} else {
		/* Read S2 */
		if ((numreg2==DSP_REG_A) || (numreg2==DSP_REG_B))
			dsp_pm_read_accu24(numreg2, &save_reg2);
		else
			save_reg2 = S.registers[numreg2];
	}


	/* Execute parallel instruction */
	(this->*opcodes_alu[S.cur_inst & BITMASK(8)])();

	/* Write first parallel move */
	if (S.cur_inst & (1<<15)) {
		/* Write D1 */
		if (numreg1 == DSP_REG_A) {
			S.registers[DSP_REG_A0] = 0x0;
			S.registers[DSP_REG_A1] = save_reg1;
			S.registers[DSP_REG_A2] = save_reg1 & (1<<23) ? 0xff : 0x0;
		}
		else if (numreg1 == DSP_REG_B) {
			S.registers[DSP_REG_B0] = 0x0;
			S.registers[DSP_REG_B1] = save_reg1;
			S.registers[DSP_REG_B2] = save_reg1 & (1<<23) ? 0xff : 0x0;
		}
		else {
			S.registers[numreg1] = save_reg1;
		}
	} else {
		/* Read S1 */
		write_memory(DSP_SPACE_X, x_addr, save_reg1);
	}

	/* Write second parallel move */
	if (S.cur_inst & (1<<22)) {
		/* Write D2 */
		if (numreg2 == DSP_REG_A) {
			S.registers[DSP_REG_A0] = 0x0;
			S.registers[DSP_REG_A1] = save_reg2;
			S.registers[DSP_REG_A2] = save_reg2 & (1<<23) ? 0xff : 0x0;
		}
		else if (numreg2 == DSP_REG_B) {
			S.registers[DSP_REG_B0] = 0x0;
			S.registers[DSP_REG_B1] = save_reg2;
			S.registers[DSP_REG_B2] = save_reg2 & (1<<23) ? 0xff : 0x0;
		}
		else {
			S.registers[numreg2] = save_reg2;
		}
	} else {
		/* Read S2 */
		write_memory(DSP_SPACE_Y, y_addr, save_reg2);
	}
}

/**********************************
 *	56bit arithmetic
 **********************************/

/* source,dest[0] is 55:48 */
/* source,dest[1] is 47:24 */
/* source,dest[2] is 23:00 */

uint16_t Dsp56001::Core::dsp_abs56(uint32_t *dest)
{
	uint32_t zerodest[3];
	uint16_t newsr;

	/* D=|D| */

	if (dest[0] & (1<<7)) {
		zerodest[0] = zerodest[1] = zerodest[2] = 0;

		newsr = dsp_sub56(dest, zerodest);

		dest[0] = zerodest[0];
		dest[1] = zerodest[1];
		dest[2] = zerodest[2];
	} else {
		newsr = 0;
	}

	return newsr;
}

uint16_t Dsp56001::Core::dsp_asl56(uint32_t *dest)
{
	uint16_t overflow, carry;

	/* Shift left dest 1 bit: D<<=1 */

	carry = (dest[0]>>7) & 1;

	dest[0] <<= 1;
	dest[0] |= (dest[1]>>23) & 1;
	dest[0] &= BITMASK(8);

	dest[1] <<= 1;
	dest[1] |= (dest[2]>>23) & 1;
	dest[1] &= BITMASK(24);

	dest[2] <<= 1;
	dest[2] &= BITMASK(24);

	overflow = (carry != ((dest[0]>>7) & 1));

	return (overflow<<DSP_SR_L)|(overflow<<DSP_SR_V)|(carry<<DSP_SR_C);
}

uint16_t Dsp56001::Core::dsp_asr56(uint32_t *dest)
{
	uint16_t carry;

	/* Shift right dest 1 bit: D>>=1 */

	carry = dest[2] & 1;

	dest[2] >>= 1;
	dest[2] |= (dest[1] & 1)<<23;

	dest[1] >>= 1;
	dest[1] |= (dest[0] & 1)<<23;

	dest[0] >>= 1;
	dest[0] |= (dest[0] & (1<<6))<<1;

	return (carry<<DSP_SR_C);
}

uint16_t Dsp56001::Core::dsp_add56(uint32_t *source, uint32_t *dest)
{
	uint16_t overflow, carry, flg_s, flg_d, flg_r;

	flg_s = (source[0]>>7) & 1;
	flg_d = (dest[0]>>7) & 1;

	/* Add source to dest: D = D+S */
	dest[2] += source[2];
	dest[1] += source[1]+((dest[2]>>24) & 1);
	dest[0] += source[0]+((dest[1]>>24) & 1);

	carry = (dest[0]>>8) & 1;

	dest[2] &= BITMASK(24);
	dest[1] &= BITMASK(24);
	dest[0] &= BITMASK(8);

	flg_r = (dest[0]>>7) & 1;

	/*set overflow*/
	overflow = (flg_s ^ flg_r) & (flg_d ^ flg_r);

	return (overflow<<DSP_SR_L)|(overflow<<DSP_SR_V)|(carry<<DSP_SR_C);
}

uint16_t Dsp56001::Core::dsp_sub56(uint32_t *source, uint32_t *dest)
{
	uint16_t overflow, carry, flg_s, flg_d, flg_r, dest_save;

	dest_save = dest[0];

	/* Subtract source from dest: D = D-S */
	dest[2] -= source[2];
	dest[1] -= source[1]+((dest[2]>>24) & 1);
	dest[0] -= source[0]+((dest[1]>>24) & 1);

	carry = (dest[0]>>8) & 1;

	dest[2] &= BITMASK(24);
	dest[1] &= BITMASK(24);
	dest[0] &= BITMASK(8);

	flg_s = (source[0]>>7) & 1;
	flg_d = (dest_save>>7) & 1;
	flg_r = (dest[0]>>7) & 1;

	/* set overflow */
	overflow = (flg_s ^ flg_d) & (flg_r ^ flg_d);

	return (overflow<<DSP_SR_L)|(overflow<<DSP_SR_V)|(carry<<DSP_SR_C);
}

void Dsp56001::Core::dsp_mul56(uint32_t source1, uint32_t source2, uint32_t *dest, uint8_t signe)
{
	uint32_t part[4], zerodest[3], value;

	/* Multiply: D = S1*S2 */
	if (source1 & (1<<23)) {
		signe ^= 1;
		source1 = (1<<24) - source1;
	}
	if (source2 & (1<<23)) {
		signe ^= 1;
		source2 = (1<<24) - source2;
	}

	/* bits 0-11 * bits 0-11 */
	part[0]=(source1 & BITMASK(12))*(source2 & BITMASK(12));
	/* bits 12-23 * bits 0-11 */
	part[1]=((source1>>12) & BITMASK(12))*(source2 & BITMASK(12));
	/* bits 0-11 * bits 12-23 */
	part[2]=(source1 & BITMASK(12))*((source2>>12)  & BITMASK(12));
	/* bits 12-23 * bits 12-23 */
	part[3]=((source1>>12) & BITMASK(12))*((source2>>12) & BITMASK(12));

	/* Calc dest 2 */
	dest[2] = part[0];
	dest[2] += (part[1] & BITMASK(12)) << 12;
	dest[2] += (part[2] & BITMASK(12)) << 12;

	/* Calc dest 1 */
	dest[1] = (part[1]>>12) & BITMASK(12);
	dest[1] += (part[2]>>12) & BITMASK(12);
	dest[1] += part[3];

	/* Calc dest 0 */
	dest[0] = 0;

	/* Add carries */
	value = (dest[2]>>24) & BITMASK(8);
	if (value) {
		dest[1] += value;
		dest[2] &= BITMASK(24);
	}
	value = (dest[1]>>24) & BITMASK(8);
	if (value) {
		dest[0] += value;
		dest[1] &= BITMASK(24);
	}

	/* Get rid of extra sign bit */
	dsp_asl56(dest);

	if (signe) {
		zerodest[0] = zerodest[1] = zerodest[2] = 0;

		dsp_sub56(dest, zerodest);

		dest[0] = zerodest[0];
		dest[1] = zerodest[1];
		dest[2] = zerodest[2];
	}
}

void Dsp56001::Core::dsp_rnd56(uint32_t *dest)
{
	uint32_t rnd_const[3];

	rnd_const[0] = 0;

	/* Scaling mode S0 */
	if (S.registers[DSP_REG_SR] & (1<<DSP_SR_S0)) {
		rnd_const[1] = 1;
		rnd_const[2] = 0;
		dsp_add56(rnd_const, dest);

		if ((dest[2]==0) && ((dest[1] & 1) == 0)) {
			dest[1] &= (0xffffff - 0x3);
		}
		dest[1] &= 0xfffffe;
		dest[2]=0;
	}
	/* Scaling mode S1 */
	else if (S.registers[DSP_REG_SR] & (1<<DSP_SR_S1)) {
		rnd_const[1] = 0;
		rnd_const[2] = (1<<22);
		dsp_add56(rnd_const, dest);

		if ((dest[2] & 0x7fffff) == 0){
			dest[2] = 0;
		}
		dest[2] &= 0x800000;
	}
	/* No Scaling */
	else {
		rnd_const[1] = 0;
		rnd_const[2] = (1<<23);
		dsp_add56(rnd_const, dest);

		if (dest[2] == 0) {
			dest[1] &= 0xfffffe;
		}
		dest[2]=0;
	}
}

/**********************************
 *	Parallel moves instructions
 **********************************/

void Dsp56001::Core::dsp_abs_a()
{
	uint32_t dest[3], overflowed;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	overflowed = ((dest[2]==0) && (dest[1]==0) && (dest[0]==0x80));

	dsp_abs56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= (overflowed<<DSP_SR_L)|(overflowed<<DSP_SR_V);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_abs_b()
{
	uint32_t dest[3], overflowed;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	overflowed = ((dest[2]==0) && (dest[1]==0) && (dest[0]==0x80));

	dsp_abs56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= (overflowed<<DSP_SR_L)|(overflowed<<DSP_SR_V);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_adc_x_a()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>DSP_SR_C) & 1;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_add56(source, dest);
	}

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_adc_x_b()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>DSP_SR_C) & 1;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_add56(source, dest);
	}

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_adc_y_a()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>DSP_SR_C) & 1;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_add56(source, dest);
	}

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_adc_y_b()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>DSP_SR_C) & 1;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_add56(source, dest);
	}

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[1] = S.registers[DSP_REG_X1];
	source[2] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[1] = S.registers[DSP_REG_X1];
	source[2] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[1] = S.registers[DSP_REG_Y1];
	source[2] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[1] = S.registers[DSP_REG_Y1];
	source[2] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_add_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_addl_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_asl56(dest);

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];
	newsr |= dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_addl_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_asl56(dest);

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];
	newsr |= dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_addr_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_asr56(dest);

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];
	newsr |= dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_addr_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_asr56(dest);

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];
	newsr |= dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_and_x0_a()
{
	S.registers[DSP_REG_A1] &= S.registers[DSP_REG_X0];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_x0_b()
{
	S.registers[DSP_REG_B1] &= S.registers[DSP_REG_X0];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_y0_a()
{
	S.registers[DSP_REG_A1] &= S.registers[DSP_REG_Y0];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_y0_b()
{
	S.registers[DSP_REG_B1] &= S.registers[DSP_REG_Y0];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_x1_a()
{
	S.registers[DSP_REG_A1] &= S.registers[DSP_REG_X1];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_x1_b()
{
	S.registers[DSP_REG_B1] &= S.registers[DSP_REG_X1];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_y1_a()
{
	S.registers[DSP_REG_A1] &= S.registers[DSP_REG_Y1];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_and_y1_b()
{
	S.registers[DSP_REG_B1] &= S.registers[DSP_REG_Y1];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_asl_a()
{
	uint32_t dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	newsr = dsp_asl56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newsr;

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_asl_b()
{
	uint32_t dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	newsr = dsp_asl56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newsr;

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_asr_a()
{
	uint32_t dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	newsr = dsp_asr56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newsr;

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_asr_b()
{
	uint32_t dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	newsr = dsp_asr56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newsr;

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_clr_a()
{
	S.registers[DSP_REG_A2] = 0;
	S.registers[DSP_REG_A1] = 0;
	S.registers[DSP_REG_A0] = 0;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_E)|(1<<DSP_SR_N)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_U)|(1<<DSP_SR_Z);
}

void Dsp56001::Core::dsp_clr_b()
{
	S.registers[DSP_REG_B2] = 0;
	S.registers[DSP_REG_B1] = 0;
	S.registers[DSP_REG_B0] = 0;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_E)|(1<<DSP_SR_N)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= (1<<DSP_SR_U)|(1<<DSP_SR_Z);
}

void Dsp56001::Core::dsp_cmp_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}
void Dsp56001::Core::dsp_cmp_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmp_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	dsp_abs56(dest);

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	dsp_abs56(dest);

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_cmpm_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	dsp_abs56(dest);

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;
	dsp_abs56(source);

	newsr = dsp_sub56(source, dest);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_eor_x0_a()
{
	S.registers[DSP_REG_A1] ^= S.registers[DSP_REG_X0];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_x0_b()
{
	S.registers[DSP_REG_B1] ^= S.registers[DSP_REG_X0];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_y0_a()
{
	S.registers[DSP_REG_A1] ^= S.registers[DSP_REG_Y0];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_y0_b()
{
	S.registers[DSP_REG_B1] ^= S.registers[DSP_REG_Y0];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_x1_a()
{
	S.registers[DSP_REG_A1] ^= S.registers[DSP_REG_X1];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_x1_b()
{
	S.registers[DSP_REG_B1] ^= S.registers[DSP_REG_X1];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_y1_a()
{
	S.registers[DSP_REG_A1] ^= S.registers[DSP_REG_Y1];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_eor_y1_b()
{
	S.registers[DSP_REG_B1] ^= S.registers[DSP_REG_Y1];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_lsl_a()
{
	uint32_t newcarry = (S.registers[DSP_REG_A1]>>23) & 1;

	S.registers[DSP_REG_A1] <<= 1;
	S.registers[DSP_REG_A1] &= BITMASK(24);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_lsl_b()
{
	uint32_t newcarry = (S.registers[DSP_REG_B1]>>23) & 1;

	S.registers[DSP_REG_B1] <<= 1;
	S.registers[DSP_REG_B1] &= BITMASK(24);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_lsr_a()
{
	uint32_t newcarry = S.registers[DSP_REG_A1] & 1;
	S.registers[DSP_REG_A1] >>= 1;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_lsr_b()
{
	uint32_t newcarry = S.registers[DSP_REG_B1] & 1;
	S.registers[DSP_REG_B1] >>= 1;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_mac_p_x0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}
void Dsp56001::Core::dsp_mac_p_x0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y0_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y0_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}
void Dsp56001::Core::dsp_mac_p_y0_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y0_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x1_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x1_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x1_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x1_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x0_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x0_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x0_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x0_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_x1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_x1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y1_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y1_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_p_y1_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_mac_m_y1_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}
void Dsp56001::Core::dsp_macr_p_x0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y0_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y0_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}
void Dsp56001::Core::dsp_macr_p_y0_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y0_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x1_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x1_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x1_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x1_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x0_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x0_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x0_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x0_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y0_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y0_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x1_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_x1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_x1_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y1_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y1_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_p_y1_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}

void Dsp56001::Core::dsp_macr_m_y1_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_add56(source, dest);

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= newsr & 0xfe;
}


void Dsp56001::Core::dsp_move()
{
	/*	move instruction inside alu opcodes
		taken care of by parallel move dispatcher */
}

void Dsp56001::Core::dsp_mpy_p_x0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x0_x0_b()
{
	uint32_t source[3];


	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y0_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y0_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y0_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y0_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x1_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x1_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x1_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x1_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x0_y1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x0_y1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x0_y1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x0_y1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_x1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_x1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y1_x1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y1_x1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_p_y1_x1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpy_m_y1_x1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x0_x0_b()
{
	uint32_t source[3];


	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y0_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y0_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y0_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y0_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x1_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x1_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x1_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x1_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x0_y1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x0_y1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x0_y1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x0_y1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X0], S.registers[DSP_REG_Y1], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y0_x0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y0_x0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y0], S.registers[DSP_REG_X0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x1_y0_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_x1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_x1_y0_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_X1], S.registers[DSP_REG_Y0], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y1_x1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y1_x1_a()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_A2] = source[0];
	S.registers[DSP_REG_A1] = source[1];
	S.registers[DSP_REG_A0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_p_y1_x1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_PLUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_mpyr_m_y1_x1_b()
{
	uint32_t source[3];

	dsp_mul56(S.registers[DSP_REG_Y1], S.registers[DSP_REG_X1], source, SIGN_MINUS);
	dsp_rnd56(source);

	S.registers[DSP_REG_B2] = source[0];
	S.registers[DSP_REG_B1] = source[1];
	S.registers[DSP_REG_B0] = source[2];

	dsp_ccr_update_e_u_n_z(source[0], source[1], source[2]);
	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_neg_a()
{
	uint32_t source[3], dest[3], overflowed;

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];

	overflowed = ((source[2]==0) && (source[1]==0) && (source[0]==0x80));

	dest[0] = dest[1] = dest[2] = 0;

	dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= (overflowed<<DSP_SR_L)|(overflowed<<DSP_SR_V);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_neg_b()
{
	uint32_t source[3], dest[3], overflowed;

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];

	overflowed = ((source[2]==0) && (source[1]==0) && (source[0]==0x80));

	dest[0] = dest[1] = dest[2] = 0;

	dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
	S.registers[DSP_REG_SR] |= (overflowed<<DSP_SR_L)|(overflowed<<DSP_SR_V);

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_nop()
{
}

void Dsp56001::Core::dsp_not_a()
{
	S.registers[DSP_REG_A1] = ~S.registers[DSP_REG_A1];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_not_b()
{
	S.registers[DSP_REG_B1] = ~S.registers[DSP_REG_B1];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_x0_a()
{
	S.registers[DSP_REG_A1] |= S.registers[DSP_REG_X0];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_x0_b()
{
	S.registers[DSP_REG_B1] |= S.registers[DSP_REG_X0];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_y0_a()
{
	S.registers[DSP_REG_A1] |= S.registers[DSP_REG_Y0];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_y0_b()
{
	S.registers[DSP_REG_B1] |= S.registers[DSP_REG_Y0];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_x1_a()
{
	S.registers[DSP_REG_A1] |= S.registers[DSP_REG_X1];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_x1_b()
{
	S.registers[DSP_REG_B1] |= S.registers[DSP_REG_X1];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_y1_a()
{
	S.registers[DSP_REG_A1] |= S.registers[DSP_REG_Y1];
	S.registers[DSP_REG_A1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_or_y1_b()
{
	S.registers[DSP_REG_B1] |= S.registers[DSP_REG_Y1];
	S.registers[DSP_REG_B1] &= BITMASK(24); /* FIXME: useless ? */

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_rnd_a()
{
	uint32_t dest[3];

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	dsp_rnd56(dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_rnd_b()
{
	uint32_t dest[3];

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	dsp_rnd56(dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);
}

void Dsp56001::Core::dsp_rol_a()
{
	uint32_t newcarry;

	newcarry = (S.registers[DSP_REG_A1]>>23) & 1;

	S.registers[DSP_REG_A1] <<= 1;
	S.registers[DSP_REG_A1] |= S.registers[DSP_REG_SR] & 1;
	S.registers[DSP_REG_A1] &= BITMASK(24);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_A1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_rol_b()
{
	uint32_t newcarry;

	newcarry = (S.registers[DSP_REG_B1]>>23) & 1;

	S.registers[DSP_REG_B1] <<= 1;
	S.registers[DSP_REG_B1] |= S.registers[DSP_REG_SR] & 1;
	S.registers[DSP_REG_B1] &= BITMASK(24);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= ((S.registers[DSP_REG_B1]>>23) & 1)<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_ror_a()
{
	uint32_t newcarry;

	newcarry = S.registers[DSP_REG_A1] & 1;

	S.registers[DSP_REG_A1] >>= 1;
	S.registers[DSP_REG_A1] |= (S.registers[DSP_REG_SR] & 1)<<23;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_A1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_ror_b()
{
	uint32_t newcarry;

	newcarry = S.registers[DSP_REG_B1] & 1;

	S.registers[DSP_REG_B1] >>= 1;
	S.registers[DSP_REG_B1] |= (S.registers[DSP_REG_SR] & 1)<<23;

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_C)|(1<<DSP_SR_N)|(1<<DSP_SR_Z)|(1<<DSP_SR_V));
	S.registers[DSP_REG_SR] |= newcarry;
	S.registers[DSP_REG_SR] |= newcarry<<DSP_SR_N;
	S.registers[DSP_REG_SR] |= (S.registers[DSP_REG_B1]==0)<<DSP_SR_Z;
}

void Dsp56001::Core::dsp_sbc_x_a()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>(DSP_SR_C)) & 1;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_sub56(source, dest);
	}

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sbc_x_b()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>(DSP_SR_C)) & 1;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_sub56(source, dest);
	}

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sbc_y_a()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>(DSP_SR_C)) & 1;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_sub56(source, dest);
	}

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sbc_y_b()
{
	uint32_t source[3], dest[3], curcarry;
	uint16_t newsr;

	curcarry = (S.registers[DSP_REG_SR]>>(DSP_SR_C)) & 1;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	if (curcarry) {
		source[0]=0; source[1]=0; source[2]=1;
		newsr |= dsp_sub56(source, dest);
	}

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_b_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = S.registers[DSP_REG_B0];
	source[1] = S.registers[DSP_REG_B1];
	source[0] = S.registers[DSP_REG_B2];

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_a_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = S.registers[DSP_REG_A0];
	source[1] = S.registers[DSP_REG_A1];
	source[0] = S.registers[DSP_REG_A2];

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = S.registers[DSP_REG_X0];
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = S.registers[DSP_REG_Y0];
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y0_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y0_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y0];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_x1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_X1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y1_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_A0];
	dest[1] = S.registers[DSP_REG_A1];
	dest[0] = S.registers[DSP_REG_A2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_sub_y1_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[2] = S.registers[DSP_REG_B0];
	dest[1] = S.registers[DSP_REG_B1];
	dest[0] = S.registers[DSP_REG_B2];

	source[2] = 0;
	source[1] = S.registers[DSP_REG_Y1];
	source[0] = source[1] & (1<<23) ? 0xff : 0x0;

	newsr = dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_subl_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];
	newsr = dsp_asl56(dest);

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];
	newsr |= dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_subl_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];
	newsr = dsp_asl56(dest);

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];
	newsr |= dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_subr_a()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_A2];
	dest[1] = S.registers[DSP_REG_A1];
	dest[2] = S.registers[DSP_REG_A0];

	newsr = dsp_asr56(dest);

	source[0] = S.registers[DSP_REG_B2];
	source[1] = S.registers[DSP_REG_B1];
	source[2] = S.registers[DSP_REG_B0];

	newsr |= dsp_sub56(source, dest);

	S.registers[DSP_REG_A2] = dest[0];
	S.registers[DSP_REG_A1] = dest[1];
	S.registers[DSP_REG_A0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_subr_b()
{
	uint32_t source[3], dest[3];
	uint16_t newsr;

	dest[0] = S.registers[DSP_REG_B2];
	dest[1] = S.registers[DSP_REG_B1];
	dest[2] = S.registers[DSP_REG_B0];

	newsr = dsp_asr56(dest);

	source[0] = S.registers[DSP_REG_A2];
	source[1] = S.registers[DSP_REG_A1];
	source[2] = S.registers[DSP_REG_A0];

	newsr |= dsp_sub56(source, dest);

	S.registers[DSP_REG_B2] = dest[0];
	S.registers[DSP_REG_B1] = dest[1];
	S.registers[DSP_REG_B0] = dest[2];

	dsp_ccr_update_e_u_n_z(dest[0], dest[1], dest[2]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_V)|(1<<DSP_SR_C));
	S.registers[DSP_REG_SR] |= newsr;
}

void Dsp56001::Core::dsp_tfr_b_a()
{
	S.registers[DSP_REG_A0] = S.registers[DSP_REG_B0];
	S.registers[DSP_REG_A1] = S.registers[DSP_REG_B1];
	S.registers[DSP_REG_A2] = S.registers[DSP_REG_B2];
}

void Dsp56001::Core::dsp_tfr_a_b()
{
	S.registers[DSP_REG_B0] = S.registers[DSP_REG_A0];
	S.registers[DSP_REG_B1] = S.registers[DSP_REG_A1];
	S.registers[DSP_REG_B2] = S.registers[DSP_REG_A2];
}

void Dsp56001::Core::dsp_tfr_x0_a()
{
	dsp_write_reg(DSP_REG_A, S.registers[DSP_REG_X0]);
}

void Dsp56001::Core::dsp_tfr_x0_b()
{
	dsp_write_reg(DSP_REG_B, S.registers[DSP_REG_X0]);
}

void Dsp56001::Core::dsp_tfr_y0_a()
{
	dsp_write_reg(DSP_REG_A, S.registers[DSP_REG_Y0]);
}

void Dsp56001::Core::dsp_tfr_y0_b()
{
	dsp_write_reg(DSP_REG_B, S.registers[DSP_REG_Y0]);
}

void Dsp56001::Core::dsp_tfr_x1_a()
{
	dsp_write_reg(DSP_REG_A, S.registers[DSP_REG_X1]);
}

void Dsp56001::Core::dsp_tfr_x1_b()
{
	dsp_write_reg(DSP_REG_B, S.registers[DSP_REG_X1]);
}

void Dsp56001::Core::dsp_tfr_y1_a()
{
	dsp_write_reg(DSP_REG_A, S.registers[DSP_REG_Y1]);
}

void Dsp56001::Core::dsp_tfr_y1_b()
{
	dsp_write_reg(DSP_REG_B, S.registers[DSP_REG_Y1]);
}

void Dsp56001::Core::dsp_tst_a()
{
	dsp_ccr_update_e_u_n_z(	S.registers[DSP_REG_A2],
				S.registers[DSP_REG_A1],
				S.registers[DSP_REG_A0]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

void Dsp56001::Core::dsp_tst_b()
{
	dsp_ccr_update_e_u_n_z(	S.registers[DSP_REG_B2],
				S.registers[DSP_REG_B1],
				S.registers[DSP_REG_B0]);

	S.registers[DSP_REG_SR] &= BITMASK(16)-(1<<DSP_SR_V);
}

/*
vim:ts=4:sw=4:
*/

/**********************************
 *	Dispatch tables
 **********************************/

const Dsp56001::Core::Op Dsp56001::Core::opcodes8h[512] = {
	/* 0x00 - 0x3f */
	&Core::opcode8h_0, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::opcode8h_0, &Core::dsp_andi, &Core::dsp_undefined, &Core::dsp_ori,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_andi, &Core::dsp_undefined, &Core::dsp_ori,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_andi, &Core::dsp_undefined, &Core::dsp_ori,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_andi, &Core::dsp_undefined, &Core::dsp_ori,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_div, &Core::dsp_div, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_norm, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0x40 - 0x7f */
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_tcc, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0x80 - 0xbf */
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_lua, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_movec_reg, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_movec_reg, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_movec_aa, &Core::dsp_undefined, &Core::dsp_movec_aa, &Core::dsp_undefined, &Core::dsp_movec_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_movec_ea, &Core::dsp_undefined, &Core::dsp_movec_ea, &Core::dsp_undefined, &Core::dsp_movec_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_movec_aa, &Core::dsp_undefined, &Core::dsp_movec_aa, &Core::dsp_undefined, &Core::dsp_movec_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_movec_ea, &Core::dsp_undefined, &Core::dsp_movec_ea, &Core::dsp_undefined, &Core::dsp_movec_imm, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0xc0 - 0xff */
	&Core::dsp_do_aa, &Core::dsp_rep_aa, &Core::dsp_do_aa, &Core::dsp_rep_aa, &Core::dsp_do_imm, &Core::dsp_rep_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_do_ea, &Core::dsp_rep_ea, &Core::dsp_do_ea, &Core::dsp_rep_ea, &Core::dsp_do_imm, &Core::dsp_rep_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_do_imm, &Core::dsp_rep_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_do_reg, &Core::dsp_rep_reg, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_do_imm, &Core::dsp_rep_imm, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_movem_aa, &Core::dsp_movem_aa, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_movem_ea, &Core::dsp_movem_ea, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_movem_aa, &Core::dsp_movem_aa, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_movem_ea, &Core::dsp_movem_ea, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0x100 - 0x13f */
	&Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0,
	&Core::dsp_movep_0, &Core::dsp_movep_0, &Core::dsp_movep_1, &Core::dsp_movep_1, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23,
	&Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0,
	&Core::dsp_movep_0, &Core::dsp_movep_0, &Core::dsp_movep_1, &Core::dsp_movep_1, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23,
	&Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0,
	&Core::dsp_movep_0, &Core::dsp_movep_0, &Core::dsp_movep_1, &Core::dsp_movep_1, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23,
	&Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0, &Core::dsp_pm_0,
	&Core::dsp_movep_0, &Core::dsp_movep_0, &Core::dsp_movep_1, &Core::dsp_movep_1, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23, &Core::dsp_movep_23,

	/* 0x140 - 0x17f */
	&Core::dsp_bclr_aa, &Core::dsp_bset_aa, &Core::dsp_bclr_aa, &Core::dsp_bset_aa, &Core::dsp_jclr_aa, &Core::dsp_jset_aa, &Core::dsp_jclr_aa, &Core::dsp_jset_aa,
	&Core::dsp_bclr_ea, &Core::dsp_bset_ea, &Core::dsp_bclr_ea, &Core::dsp_bset_ea, &Core::dsp_jclr_ea, &Core::dsp_jset_ea, &Core::dsp_jclr_ea, &Core::dsp_jset_ea,
	&Core::dsp_bclr_pp, &Core::dsp_bset_pp, &Core::dsp_bclr_pp, &Core::dsp_bset_pp, &Core::dsp_jclr_pp, &Core::dsp_jset_pp, &Core::dsp_jclr_pp, &Core::dsp_jset_pp,
	&Core::dsp_jclr_reg, &Core::dsp_jset_reg, &Core::dsp_bclr_reg, &Core::dsp_bset_reg, &Core::dsp_jmp_ea, &Core::dsp_jcc_ea, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_bchg_aa, &Core::dsp_btst_aa, &Core::dsp_bchg_aa, &Core::dsp_btst_aa, &Core::dsp_jsclr_aa, &Core::dsp_jsset_aa, &Core::dsp_jsclr_aa, &Core::dsp_jsset_aa,
	&Core::dsp_bchg_ea, &Core::dsp_btst_ea, &Core::dsp_bchg_ea, &Core::dsp_btst_ea, &Core::dsp_jsclr_ea, &Core::dsp_jsset_ea, &Core::dsp_jsclr_ea, &Core::dsp_jsset_ea,
	&Core::dsp_bchg_pp, &Core::dsp_btst_pp, &Core::dsp_bchg_pp, &Core::dsp_btst_pp, &Core::dsp_jsclr_pp, &Core::dsp_jsset_pp, &Core::dsp_jsclr_pp, &Core::dsp_jsset_pp,
	&Core::dsp_jsclr_reg, &Core::dsp_jsset_reg, &Core::dsp_bchg_reg, &Core::dsp_btst_reg, &Core::dsp_jsr_ea, &Core::dsp_jscc_ea, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0x180 - 0x1bf */
	&Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm, &Core::dsp_jmp_imm,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm, &Core::dsp_jsr_imm,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,
	&Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined, &Core::dsp_undefined,

	/* 0x1c0 - 0x1ff */
	&Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm,
	&Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm,
	&Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm,
	&Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm, &Core::dsp_jcc_imm,
	&Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm,
	&Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm,
	&Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm,
	&Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm, &Core::dsp_jscc_imm,
};

const Dsp56001::Core::Op Dsp56001::Core::opcodes_parmove[16] = {
	&Core::dsp_pm_0, &Core::dsp_pm_1, &Core::dsp_pm_2, &Core::dsp_pm_3, &Core::dsp_pm_4, &Core::dsp_pm_5, &Core::dsp_pm_5, &Core::dsp_pm_5,
	&Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8, &Core::dsp_pm_8
};

const Dsp56001::Core::Op Dsp56001::Core::opcodes_alu[256] = {
	/* 0x00 - 0x3f */
	&Core::dsp_move     , &Core::dsp_tfr_b_a, &Core::dsp_addr_b_a, &Core::dsp_tst_a, &Core::dsp_undefined, &Core::dsp_cmp_b_a, &Core::dsp_subr_a, &Core::dsp_cmpm_b_a,
	&Core::dsp_undefined, &Core::dsp_tfr_a_b, &Core::dsp_addr_a_b, &Core::dsp_tst_b, &Core::dsp_undefined, &Core::dsp_cmp_a_b, &Core::dsp_subr_b, &Core::dsp_cmpm_a_b,
	&Core::dsp_add_b_a, &Core::dsp_rnd_a, &Core::dsp_addl_b_a, &Core::dsp_clr_a, &Core::dsp_sub_b_a, &Core::dsp_undefined, &Core::dsp_subl_a, &Core::dsp_not_a,
	&Core::dsp_add_a_b, &Core::dsp_rnd_b, &Core::dsp_addl_a_b, &Core::dsp_clr_b, &Core::dsp_sub_a_b, &Core::dsp_undefined, &Core::dsp_subl_b, &Core::dsp_not_b,
	&Core::dsp_add_x_a, &Core::dsp_adc_x_a, &Core::dsp_asr_a, &Core::dsp_lsr_a, &Core::dsp_sub_x_a, &Core::dsp_sbc_x_a, &Core::dsp_abs_a, &Core::dsp_ror_a,
	&Core::dsp_add_x_b, &Core::dsp_adc_x_b, &Core::dsp_asr_b, &Core::dsp_lsr_b, &Core::dsp_sub_x_b, &Core::dsp_sbc_x_b, &Core::dsp_abs_b, &Core::dsp_ror_b,
	&Core::dsp_add_y_a, &Core::dsp_adc_y_a, &Core::dsp_asl_a, &Core::dsp_lsl_a, &Core::dsp_sub_y_a, &Core::dsp_sbc_y_a, &Core::dsp_neg_a, &Core::dsp_rol_a,
	&Core::dsp_add_y_b, &Core::dsp_adc_y_b, &Core::dsp_asl_b, &Core::dsp_lsl_b, &Core::dsp_sub_y_b, &Core::dsp_sbc_y_b, &Core::dsp_neg_b, &Core::dsp_rol_b,

	/* 0x40 - 0x7f */
	&Core::dsp_add_x0_a, &Core::dsp_tfr_x0_a, &Core::dsp_or_x0_a, &Core::dsp_eor_x0_a, &Core::dsp_sub_x0_a, &Core::dsp_cmp_x0_a, &Core::dsp_and_x0_a, &Core::dsp_cmpm_x0_a,
	&Core::dsp_add_x0_b, &Core::dsp_tfr_x0_b, &Core::dsp_or_x0_b, &Core::dsp_eor_x0_b, &Core::dsp_sub_x0_b, &Core::dsp_cmp_x0_b, &Core::dsp_and_x0_b, &Core::dsp_cmpm_x0_b,
	&Core::dsp_add_y0_a, &Core::dsp_tfr_y0_a, &Core::dsp_or_y0_a, &Core::dsp_eor_y0_a, &Core::dsp_sub_y0_a, &Core::dsp_cmp_y0_a, &Core::dsp_and_y0_a, &Core::dsp_cmpm_y0_a,
	&Core::dsp_add_y0_b, &Core::dsp_tfr_y0_b, &Core::dsp_or_y0_b, &Core::dsp_eor_y0_b, &Core::dsp_sub_y0_b, &Core::dsp_cmp_y0_b, &Core::dsp_and_y0_b, &Core::dsp_cmpm_y0_b,
	&Core::dsp_add_x1_a, &Core::dsp_tfr_x1_a, &Core::dsp_or_x1_a, &Core::dsp_eor_x1_a, &Core::dsp_sub_x1_a, &Core::dsp_cmp_x1_a, &Core::dsp_and_x1_a, &Core::dsp_cmpm_x1_a,
	&Core::dsp_add_x1_b, &Core::dsp_tfr_x1_b, &Core::dsp_or_x1_b, &Core::dsp_eor_x1_b, &Core::dsp_sub_x1_b, &Core::dsp_cmp_x1_b, &Core::dsp_and_x1_b, &Core::dsp_cmpm_x1_b,
	&Core::dsp_add_y1_a, &Core::dsp_tfr_y1_a, &Core::dsp_or_y1_a, &Core::dsp_eor_y1_a, &Core::dsp_sub_y1_a, &Core::dsp_cmp_y1_a, &Core::dsp_and_y1_a, &Core::dsp_cmpm_y1_a,
	&Core::dsp_add_y1_b, &Core::dsp_tfr_y1_b, &Core::dsp_or_y1_b, &Core::dsp_eor_y1_b, &Core::dsp_sub_y1_b, &Core::dsp_cmp_y1_b, &Core::dsp_and_y1_b, &Core::dsp_cmpm_y1_b,

	/* 0x80 - 0xbf */
	&Core::dsp_mpy_p_x0_x0_a, &Core::dsp_mpyr_p_x0_x0_a, &Core::dsp_mac_p_x0_x0_a, &Core::dsp_macr_p_x0_x0_a, &Core::dsp_mpy_m_x0_x0_a, &Core::dsp_mpyr_m_x0_x0_a, &Core::dsp_mac_m_x0_x0_a, &Core::dsp_macr_m_x0_x0_a,
	&Core::dsp_mpy_p_x0_x0_b, &Core::dsp_mpyr_p_x0_x0_b, &Core::dsp_mac_p_x0_x0_b, &Core::dsp_macr_p_x0_x0_b, &Core::dsp_mpy_m_x0_x0_b, &Core::dsp_mpyr_m_x0_x0_b, &Core::dsp_mac_m_x0_x0_b, &Core::dsp_macr_m_x0_x0_b,
	&Core::dsp_mpy_p_y0_y0_a, &Core::dsp_mpyr_p_y0_y0_a, &Core::dsp_mac_p_y0_y0_a, &Core::dsp_macr_p_y0_y0_a, &Core::dsp_mpy_m_y0_y0_a, &Core::dsp_mpyr_m_y0_y0_a, &Core::dsp_mac_m_y0_y0_a, &Core::dsp_macr_m_y0_y0_a,
	&Core::dsp_mpy_p_y0_y0_b, &Core::dsp_mpyr_p_y0_y0_b, &Core::dsp_mac_p_y0_y0_b, &Core::dsp_macr_p_y0_y0_b, &Core::dsp_mpy_m_y0_y0_b, &Core::dsp_mpyr_m_y0_y0_b, &Core::dsp_mac_m_y0_y0_b, &Core::dsp_macr_m_y0_y0_b,
	&Core::dsp_mpy_p_x1_x0_a, &Core::dsp_mpyr_p_x1_x0_a, &Core::dsp_mac_p_x1_x0_a, &Core::dsp_macr_p_x1_x0_a, &Core::dsp_mpy_m_x1_x0_a, &Core::dsp_mpyr_m_x1_x0_a, &Core::dsp_mac_m_x1_x0_a, &Core::dsp_macr_m_x1_x0_a,
	&Core::dsp_mpy_p_x1_x0_b, &Core::dsp_mpyr_p_x1_x0_b, &Core::dsp_mac_p_x1_x0_b, &Core::dsp_macr_p_x1_x0_b, &Core::dsp_mpy_m_x1_x0_b, &Core::dsp_mpyr_m_x1_x0_b, &Core::dsp_mac_m_x1_x0_b, &Core::dsp_macr_m_x1_x0_b,
	&Core::dsp_mpy_p_y1_y0_a, &Core::dsp_mpyr_p_y1_y0_a, &Core::dsp_mac_p_y1_y0_a, &Core::dsp_macr_p_y1_y0_a, &Core::dsp_mpy_m_y1_y0_a, &Core::dsp_mpyr_m_y1_y0_a, &Core::dsp_mac_m_y1_y0_a, &Core::dsp_macr_m_y1_y0_a,
	&Core::dsp_mpy_p_y1_y0_b, &Core::dsp_mpyr_p_y1_y0_b, &Core::dsp_mac_p_y1_y0_b, &Core::dsp_macr_p_y1_y0_b, &Core::dsp_mpy_m_y1_y0_b, &Core::dsp_mpyr_m_y1_y0_b, &Core::dsp_mac_m_y1_y0_b, &Core::dsp_macr_m_y1_y0_b,

	/* 0xc0_m_ 0xff */
	&Core::dsp_mpy_p_x0_y1_a, &Core::dsp_mpyr_p_x0_y1_a, &Core::dsp_mac_p_x0_y1_a, &Core::dsp_macr_p_x0_y1_a, &Core::dsp_mpy_m_x0_y1_a, &Core::dsp_mpyr_m_x0_y1_a, &Core::dsp_mac_m_x0_y1_a, &Core::dsp_macr_m_x0_y1_a,
	&Core::dsp_mpy_p_x0_y1_b, &Core::dsp_mpyr_p_x0_y1_b, &Core::dsp_mac_p_x0_y1_b, &Core::dsp_macr_p_x0_y1_b, &Core::dsp_mpy_m_x0_y1_b, &Core::dsp_mpyr_m_x0_y1_b, &Core::dsp_mac_m_x0_y1_b, &Core::dsp_macr_m_x0_y1_b,
	&Core::dsp_mpy_p_y0_x0_a, &Core::dsp_mpyr_p_y0_x0_a, &Core::dsp_mac_p_y0_x0_a, &Core::dsp_macr_p_y0_x0_a, &Core::dsp_mpy_m_y0_x0_a, &Core::dsp_mpyr_m_y0_x0_a, &Core::dsp_mac_m_y0_x0_a, &Core::dsp_macr_m_y0_x0_a,
	&Core::dsp_mpy_p_y0_x0_b, &Core::dsp_mpyr_p_y0_x0_b, &Core::dsp_mac_p_y0_x0_b, &Core::dsp_macr_p_y0_x0_b, &Core::dsp_mpy_m_y0_x0_b, &Core::dsp_mpyr_m_y0_x0_b, &Core::dsp_mac_m_y0_x0_b, &Core::dsp_macr_m_y0_x0_b,
	&Core::dsp_mpy_p_x1_y0_a, &Core::dsp_mpyr_p_x1_y0_a, &Core::dsp_mac_p_x1_y0_a, &Core::dsp_macr_p_x1_y0_a, &Core::dsp_mpy_m_x1_y0_a, &Core::dsp_mpyr_m_x1_y0_a, &Core::dsp_mac_m_x1_y0_a, &Core::dsp_macr_m_x1_y0_a,
	&Core::dsp_mpy_p_x1_y0_b, &Core::dsp_mpyr_p_x1_y0_b, &Core::dsp_mac_p_x1_y0_b, &Core::dsp_macr_p_x1_y0_b, &Core::dsp_mpy_m_x1_y0_b, &Core::dsp_mpyr_m_x1_y0_b, &Core::dsp_mac_m_x1_y0_b, &Core::dsp_macr_m_x1_y0_b,
	&Core::dsp_mpy_p_y1_x1_a, &Core::dsp_mpyr_p_y1_x1_a, &Core::dsp_mac_p_y1_x1_a, &Core::dsp_macr_p_y1_x1_a, &Core::dsp_mpy_m_y1_x1_a, &Core::dsp_mpyr_m_y1_x1_a, &Core::dsp_mac_m_y1_x1_a, &Core::dsp_macr_m_y1_x1_a,
	&Core::dsp_mpy_p_y1_x1_b, &Core::dsp_mpyr_p_y1_x1_b, &Core::dsp_mac_p_y1_x1_b, &Core::dsp_macr_p_y1_x1_b, &Core::dsp_mpy_m_y1_x1_b, &Core::dsp_mpyr_m_y1_x1_b, &Core::dsp_mac_m_y1_x1_b, &Core::dsp_macr_m_y1_x1_b
};

