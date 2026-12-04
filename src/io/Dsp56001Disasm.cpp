// =============================================================================
//  Dsp56001Disasm.cpp — désassembleur du DSP56001 (débogueur, traces).
//
//  Portage modifié de Hatari src/falcon/dsp_disasm.c @ a03cd7c3 :
//      DSP M56001 emulation — Disassembler
//      (C) 2003-2008 ARAnyM developer team
//      This program is free software; you can redistribute it and/or modify it
//      under the terms of the GNU General Public License as published by the Free
//      Software Foundation; either version 2 of the License, or (at your option)
//      any later version.
//      This program is distributed in the hope that it will be useful, but WITHOUT ANY
//      WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
//      PARTICULAR PURPOSE. See the GNU General Public License for more details.
//  Modifié pour NeoST (2026) : état global remplacé par un objet local à chaque appel,
//  lecture de P: par Dsp56001::peek (la ROM de bootstrap est donc désassemblée en
//  mode 1), mode trace, profilage et comparaison de registres retirés.
// =============================================================================
#include "io/Dsp56001Core.hpp"
#include <cstdio>
#include <cstring>
#include <string>

using namespace dsp56k;

namespace {

static const char *registers_name[64]={
	"","","","",
	"x0","x1","y0","y1",
	"a0","b0","a2","b2",
	"a1","b1","a","b",

	"r0","r1","r2","r3",
	"r4","r5","r6","r7",
	"n0","n1","n2","n3",
	"n4","n5","n6","n7",

	"m0","m1","m2","m3",
	"m4","m5","m6","m7",
	"","","","",
	"","","","",

	"","","","",
	"","","","",
	"","sr","omr","sp",
	"ssh","ssl","la","lc"
};

static const char* opcodes_alu[256] = {
	/* 0x00 - 0x3f */
	"move"     , "tfr b,a", "addr b,a", "tst a", "undefined", "cmp b,a"  , "subr b,a", "cmpm b,a",
	"undefined", "tfr a,b", "addr a,b", "tst b", "undefined", "cmp a,b"  , "subr a,b", "cmpm a,b",
	"add b,a"  , "rnd a"  , "addl b,a", "clr a", "sub b,a"  , "undefined", "subl b,a", "not a",
	"add a,b"  , "rnd b"  , "addl a,b", "clr b", "sub a,b"  , "undefined", "subl a,b", "not b",
	"add x,a"  , "adc x,a", "asr a" , "lsr a", "sub x,a"  , "sbc x,a"  , "abs a" , "ror a",
	"add x,b"  , "adc x,b", "asr b" , "lsr b", "sub x,b"  , "sbc x,b"  , "abs b" , "ror b",
	"add y,a"  , "adc y,a", "asl a" , "lsl a", "sub y,a"  , "sbc y,a"  , "neg a" , "rol a",
	"add y,b"  , "adc y,b", "asl b" , "lsl b", "sub y,b"  , "sbc y,b"  , "neg b" , "rol b",

	/* 0x40 - 0x7f */
	"add x0,a", "tfr x0,a", "or x0,a", "eor x0,a", "sub x0,a", "cmp x0,a", "and x0,a", "cmpm x0,a",
	"add x0,b", "tfr x0,b", "or x0,b", "eor x0,b", "sub x0,b", "cmp x0,b", "and x0,b", "cmpm x0,b",
	"add y0,a", "tfr y0,a", "or y0,a", "eor y0,a", "sub y0,a", "cmp y0,a", "and y0,a", "cmpm y0,a",
	"add y0,b", "tfr y0,b", "or y0,b", "eor y0,b", "sub y0,b", "cmp y0,b", "and y0,b", "cmpm y0,b",
	"add x1,a", "tfr x1,a", "or x1,a", "eor x1,a", "sub x1,a", "cmp x1,a", "and x1,a", "cmpm x1,a",
	"add x1,b", "tfr x1,b", "or x1,b", "eor x1,b", "sub x1,b", "cmp x1,b", "and x1,b", "cmpm x1,b",
	"add y1,a", "tfr y1,a", "or y1,a", "eor y1,a", "sub y1,a", "cmp y1,a", "and y1,a", "cmpm y1,a",
	"add y1,b", "tfr y1,b", "or y1,b", "eor y1,b", "sub y1,b", "cmp y1,b", "and y1,b", "cmpm y1,b",

	/* 0x80 - 0xbf */
	"mpy +x0,x0,a", "mpyr +x0,x0,a", "mac +x0,x0,a", "macr +x0,x0,a", "mpy -x0,x0,a", "mpyr -x0,x0,a", "mac -x0,x0,a", "macr -x0,x0,a",
	"mpy +x0,x0,b", "mpyr +x0,x0,b", "mac +x0,x0,b", "macr +x0,x0,b", "mpy -x0,x0,b", "mpyr -x0,x0,b", "mac -x0,x0,b", "macr -x0,x0,b",
	"mpy +y0,y0,a", "mpyr +y0,y0,a", "mac +y0,y0,a", "macr +y0,y0,a", "mpy -y0,y0,a", "mpyr -y0,y0,a", "mac -y0,y0,a", "macr -y0,y0,a",
	"mpy +y0,y0,b", "mpyr +y0,y0,b", "mac +y0,y0,b", "macr +y0,y0,b", "mpy -y0,y0,b", "mpyr -y0,y0,b", "mac -y0,y0,b", "macr -y0,y0,b",
	"mpy +x1,x0,a", "mpyr +x1,x0,a", "mac +x1,x0,a", "macr +x1,x0,a", "mpy -x1,x0,a", "mpyr -x1,x0,a", "mac -x1,x0,a", "macr -x1,x0,a",
	"mpy +x1,x0,b", "mpyr +x1,x0,b", "mac +x1,x0,b", "macr +x1,x0,b", "mpy -x1,x0,b", "mpyr -x1,x0,b", "mac -x1,x0,b", "macr -x1,x0,b",
	"mpy +y1,y0,a", "mpyr +y1,y0,a", "mac +y1,y0,a", "macr +y1,y0,a", "mpy -y1,y0,a", "mpyr -y1,y0,a", "mac -y1,y0,a", "macr -y1,y0,a",
	"mpy +y1,y0,b", "mpyr +y1,y0,b", "mac +y1,y0,b", "macr +y1,y0,b", "mpy -y1,y0,b", "mpyr -y1,y0,b", "mac -y1,y0,b", "macr -y1,y0,b",

	/* 0xc0 - 0xff */
	"mpy +x0,y1,a", "mpyr +x0,y1,a", "mac +x0,y1,a", "macr +x0,y1,a", "mpy -x0,y1,a", "mpyr -x0,y1,a", "mac -x0,y1,a", "macr -x0,y1,a",
	"mpy +x0,y1,b", "mpyr +x0,y1,b", "mac +x0,y1,b", "macr +x0,y1,b", "mpy -x0,y1,b", "mpyr -x0,y1,b", "mac -x0,y1,b", "macr -x0,y1,b",
	"mpy +y0,x0,a", "mpyr +y0,x0,a", "mac +y0,x0,a", "macr +y0,x0,a", "mpy -y0,x0,a", "mpyr -y0,x0,a", "mac -y0,x0,a", "macr -y0,x0,a",
	"mpy +y0,x0,b", "mpyr +y0,x0,b", "mac +y0,x0,b", "macr +y0,x0,b", "mpy -y0,x0,b", "mpyr -y0,x0,b", "mac -y0,x0,b", "macr -y0,x0,b",
	"mpy +x1,y0,a", "mpyr +x1,y0,a", "mac +x1,y0,a", "macr +x1,y0,a", "mpy -x1,y0,a", "mpyr -x1,y0,a", "mac -x1,y0,a", "macr -x1,y0,a",
	"mpy +x1,y0,b", "mpyr +x1,y0,b", "mac +x1,y0,b", "macr +x1,y0,b", "mpy -x1,y0,b", "mpyr -x1,y0,b", "mac -x1,y0,b", "macr -x1,y0,b",
	"mpy +y1,x1,a", "mpyr +y1,x1,a", "mac +y1,x1,a", "macr +y1,x1,a", "mpy -y1,x1,a", "mpyr -y1,x1,a", "mac -y1,x1,a", "macr -y1,x1,a",
	"mpy +y1,x1,b", "mpyr +y1,x1,b", "mac +y1,x1,b", "macr +y1,x1,b", "mpy -y1,x1,b", "mpyr -y1,x1,b", "mac -y1,x1,b", "macr -y1,x1,b"
};




static const int registers_tcc[16][2] = {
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

static const char *registers_lmove[8] = {
	"a10",
	"b10",
	"x",
	"y",
	"a",
	"b",
	"ab",
	"ba"
};

static const char *ea_names[9] = {
	"(r%d)-n%d",	/* 000xxx */
	"(r%d)+n%d",	/* 001xxx */
	"(r%d)-",		/* 010xxx */
	"(r%d)+",		/* 011xxx */
	"(r%d)",		/* 100xxx */
	"(r%d+n%d)",	/* 101xxx */
	"$%04x",		/* 110000 */
	"-(r%d)",		/* 111xxx */
	"$%06x"		/* 110100 */
};

static const char *cc_name[16] = {
	"cc",
	"ge",
	"ne",
	"pl",
	"nn",
	"ec",
	"lc",
	"gt",

	"cs",
	"lt",
	"eq",
	"mi",
	"nr",
	"es",
	"ls",
	"le"
};


struct Disasm {
    using Op = void (Disasm::*)();
    const Dsp56001& dsp;
    uint16_t pc;
    uint32_t cur_inst = 0;
    uint16_t disasm_cur_inst_len = 1;
    char str_instr[90] = {};
    char parallelmove_name[64] = {};
    static constexpr bool isInDisasmMode = true;
    static const Op opcodes8h[512];
    static const Op opcodes_parmove[16];

    Disasm(const Dsp56001& d, uint16_t at) : dsp(d), pc(at) {}

    uint32_t read_memory(uint32_t currPc) { return dsp.peek(Dsp56001::P, uint16_t(currPc)); }

    void run()
    {
        uint32_t value;
        cur_inst = read_memory(pc);
        disasm_cur_inst_len = 1;
        parallelmove_name[0] = 0;
        if (cur_inst < 0x100000) {
            value = (cur_inst >> 11) & (BITMASK(6) << 3);
            value += (cur_inst >> 5) & BITMASK(3);
            (this->*opcodes8h[value])();
        } else {
            dsp_pm();
            std::snprintf(str_instr, sizeof(str_instr), "%-16s %s", opcodes_alu[cur_inst & BITMASK(8)], parallelmove_name);
        }
    }

    void dsp_pm_class2()
    {
    	dsp_pm();
    	snprintf(str_instr, sizeof(str_instr), "%-16s %s", opcodes_alu[cur_inst & BITMASK(8)], parallelmove_name);
    }


    /**********************************
     *	Conditions code calculation
     **********************************/

    void dsp_calc_cc(uint32_t cc_mode, char *dest)
    {
    	strcpy(dest, cc_name[cc_mode & BITMASK(4)]);
    }

    /**********************************
     *	Effective address calculation
     **********************************/

    int dsp_calc_ea(uint32_t ea_mode, char *dest, unsigned dest_size)
    {
    	int value, retour, numreg;

    	value = (ea_mode >> 3) & BITMASK(3);
    	numreg = ea_mode & BITMASK(3);
    	retour = 0;
    	switch (value) {
    		case 0:
    			/* (Rx)-Nx */
    			snprintf(dest, dest_size, ea_names[value], numreg, numreg);
    			break;
    		case 1:
    			/* (Rx)+Nx */
    			snprintf(dest, dest_size, ea_names[value], numreg, numreg);
    			break;
    		case 5:
    			/* (Rx+Nx) */
    			snprintf(dest, dest_size, ea_names[value], numreg, numreg);
    			break;
    		case 2:
    			/* (Rx)- */
    			snprintf(dest, dest_size, ea_names[value], numreg);
    			break;
    		case 3:
    			/* (Rx)+ */
    			snprintf(dest, dest_size, ea_names[value], numreg);
    			break;
    		case 4:
    			/* (Rx) */
    			snprintf(dest, dest_size, ea_names[value], numreg);
    			break;
    		case 7:
    			/* -(Rx) */
    			snprintf(dest, dest_size, ea_names[value], numreg);
    			break;
    		case 6:
    			disasm_cur_inst_len++;
    			switch ((ea_mode >> 2) & 1) {
    				case 0:
    					/* Absolute address */
    					snprintf(dest, dest_size, ea_names[value], read_memory(pc+1));
    					break;
    				case 1:
    					/* Immediate value */
    					snprintf(dest, dest_size, ea_names[8], read_memory(pc+1));
    					retour = 1;
    					break;
    			}
    			break;
    	}
    	return retour;
    }

    void opcode8h_0()
    {
    	switch(cur_inst) {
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

    void dsp_undefined()
    {
    	/* In Disasm mode, display dc instruction_opcode */
    	if (isInDisasmMode)
    		snprintf(str_instr, sizeof(str_instr), "dc $%06x", cur_inst);
    	/* In trace mode, display unknown instruction */
    	else
    		snprintf(str_instr, sizeof(str_instr), "$%06x unknown instruction", cur_inst);
    }

    void dsp_andi()
    {
    	switch(cur_inst & BITMASK(2)) {
    		case 0:
    			snprintf(str_instr, sizeof(str_instr), "andi #$%02x,mr", (cur_inst>>8) & BITMASK(8));
    			break;
    		case 1:
    			snprintf(str_instr, sizeof(str_instr), "andi #$%02x,ccr", (cur_inst>>8) & BITMASK(8));
    			break;
    		case 2:
    			snprintf(str_instr, sizeof(str_instr), "andi #$%02x,omr", (cur_inst>>8) & BITMASK(8));
    			break;
    		default:
    			break;
    	}
    }

    void dsp_bchg_aa()
    {
    	/* bchg #n,x:aa */
    	/* bchg #n,y:aa */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bchg #%d,%s", numbit, name);
    }

    void dsp_bchg_ea()
    {
    	/* bchg #n,x:ea */
    	/* bchg #n,y:ea */
    	char name[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(name, sizeof(name), "y:%.12s", addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bchg #%d,%s", numbit, name);
    }

    void dsp_bchg_pp()
    {
    	/* bchg #n,x:pp */
    	/* bchg #n,y:pp */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value+0xffc0);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value+0xffc0);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bchg #%d,%s", numbit, name);
    }

    void dsp_bchg_reg()
    {
    	/* bchg #n,R */
    	uint32_t value, numbit;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "bchg #%d,%s", numbit, registers_name[value]);
    }

    void dsp_bclr_aa()
    {
    	/* bclr #n,x:aa */
    	/* bclr #n,y:aa */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bclr #%d,%s", numbit, name);
    }

    void dsp_bclr_ea()
    {
    	/* bclr #n,x:ea */
    	/* bclr #n,y:ea */
    	char name[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(name, sizeof(name), "y:%.12s", addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bclr #%d,%s", numbit, name);
    }

    void dsp_bclr_pp()
    {
    	/* bclr #n,x:pp */
    	/* bclr #n,y:pp */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value+0xffc0);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value+0xffc0);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bclr #%d,%s", numbit, name);
    }

    void dsp_bclr_reg()
    {
    	/* bclr #n,R */
    	uint32_t value, numbit;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "bclr #%d,%s", numbit, registers_name[value]);
    }

    void dsp_bset_aa()
    {
    	/* bset #n,x:aa */
    	/* bset #n,y:aa */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bset #%d,%s", numbit, name);
    }

    void dsp_bset_ea()
    {
    	/* bset #n,x:ea */
    	/* bset #n,y:ea */
    	char name[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(name, sizeof(name), "y:%.12s", addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bset #%d,%s", numbit, name);
    }

    void dsp_bset_pp()
    {
    	/* bset #n,x:pp */
    	/* bset #n,y:pp */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value+0xffc0);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value+0xffc0);
    	}

    	snprintf(str_instr, sizeof(str_instr), "bset #%d,%s", numbit, name);
    }

    void dsp_bset_reg()
    {
    	/* bset #n,R */
    	uint32_t value, numbit;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "bset #%d,%s", numbit, registers_name[value]);
    }

    void dsp_btst_aa()
    {
    	/* btst #n,x:aa */
    	/* btst #n,y:aa */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "btst #%d,%s", numbit, name);
    }

    void dsp_btst_ea()
    {
    	/* btst #n,x:ea */
    	/* btst #n,y:ea */
    	char name[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(name, sizeof(name), "y:%.12s", addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "btst #%d,%s", numbit, name);
    }

    void dsp_btst_pp()
    {
    	/* btst #n,x:pp */
    	/* btst #n,y:pp */
    	char name[16];
    	uint32_t memspace, value, numbit;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(name, sizeof(name), "y:$%04x", value+0xffc0);
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", value+0xffc0);
    	}

    	snprintf(str_instr, sizeof(str_instr), "btst #%d,%s", numbit, name);
    }

    void dsp_btst_reg()
    {
    	/* btst #n,R */
    	uint32_t value, numbit;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "btst #%d,%s", numbit, registers_name[value]);
    }

    void dsp_div()
    {
    	uint32_t srcreg=DSP_REG_NULL, destreg;

    	switch((cur_inst>>4) & BITMASK(2)) {
    		case 0:
    			srcreg = DSP_REG_X0;
    				break;
    		case 1:
    			srcreg = DSP_REG_Y0;
    				break;
    		case 2:
    			srcreg = DSP_REG_X1;
    				break;
    		case 3:
    			srcreg = DSP_REG_Y1;
    				break;
    	}
    	destreg = DSP_REG_A+((cur_inst>>3) & 1);

    	snprintf(str_instr, sizeof(str_instr), "div %s,%s", registers_name[srcreg], registers_name[destreg]);
    }

    void dsp_do_aa()
    {
    	char name[16];

    	disasm_cur_inst_len++;

    	if (cur_inst & (1<<6)) {
    		snprintf(name, sizeof(name), "y:$%04x", (cur_inst>>8) & BITMASK(6));
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x", (cur_inst>>8) & BITMASK(6));
    	}

    	snprintf(str_instr, sizeof(str_instr), "do %s,p:$%04x",
    		name,
    		read_memory(pc+1)
    	);
    }

    void dsp_do_imm()
    {
    	disasm_cur_inst_len++;

    	snprintf(str_instr, sizeof(str_instr), "do #$%04x,p:$%04x",
    		((cur_inst>>8) & BITMASK(8))|((cur_inst & BITMASK(4))<<8),
    		read_memory(pc+1)
    	);
    }

    void dsp_do_ea()
    {
    	char addr_name[16], name[18];
    	uint32_t ea_mode;

    	disasm_cur_inst_len++;

    	ea_mode = (cur_inst>>8) & BITMASK(6);
    	dsp_calc_ea(ea_mode, addr_name, sizeof(addr_name));

    	if (cur_inst & (1<<6)) {
    		snprintf(name, sizeof(name), "y:%.12s", addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "do %s,p:$%04x",
    		name,
    		read_memory(pc+1)
    	);
    }

    void dsp_do_reg()
    {
    	disasm_cur_inst_len++;

    	snprintf(str_instr, sizeof(str_instr), "do %s,p:$%04x",
    		registers_name[(cur_inst>>8) & BITMASK(6)],
    		read_memory(pc+1)
    	);
    }

    void dsp_enddo()
    {
    	snprintf(str_instr, sizeof(str_instr), "enddo");
    }

    void dsp_illegal()
    {
    	snprintf(str_instr, sizeof(str_instr), "illegal");
    }

    void dsp_jcc_ea()
    {
    	char cond_name[16], addr_name[16];
    	uint32_t cc_code=0;

    	dsp_calc_ea((cur_inst >>8) & BITMASK(6), addr_name, sizeof(addr_name));
    	cc_code=cur_inst & BITMASK(4);
    	dsp_calc_cc(cc_code, cond_name);

    	snprintf(str_instr, sizeof(str_instr), "j%s p:%s", cond_name, addr_name);
    }

    void dsp_jcc_imm()
    {
    	char cond_name[16], addr_name[16];
    	uint32_t cc_code=0;

    	snprintf(addr_name, sizeof(addr_name), "$%04x", cur_inst & BITMASK(12));
    	cc_code=(cur_inst>>12) & BITMASK(4);
    	dsp_calc_cc(cc_code, cond_name);

    	snprintf(str_instr, sizeof(str_instr), "j%s p:%s", cond_name, addr_name);
    }

    void dsp_jclr_aa()
    {
    	/* jclr #n,x:aa,p:xx */
    	/* jclr #n,y:aa,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jclr_ea()
    {
    	/* jclr #n,x:ea,p:xx */
    	/* jclr #n,y:ea,p:xx */
    	char srcname[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:%.12s", addr_name);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jclr_pp()
    {
    	/* jclr #n,x:pp,p:xx */
    	/* jclr #n,y:pp,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	value += 0xffc0;
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jclr_reg()
    {
    	/* jclr #n,R,p:xx */
    	uint32_t value, numbit;

    	disasm_cur_inst_len++;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "jclr #%d,%s,p:$%04x",
    		numbit,
    		registers_name[value],
    		read_memory(pc+1)
    	);
    }

    void dsp_jmp_imm()
    {
    	snprintf(str_instr, sizeof(str_instr), "jmp p:$%04x", cur_inst & BITMASK(12));
    }

    void dsp_jmp_ea()
    {
    	char dstname[16];

    	dsp_calc_ea((cur_inst >>8) & BITMASK(6), dstname, sizeof(dstname));

    	snprintf(str_instr, sizeof(str_instr), "jmp p:%s", dstname);
    }

    void dsp_jscc_ea()
    {
    	char cond_name[16], addr_name[16];
    	uint32_t cc_code=0;

    	dsp_calc_ea((cur_inst>>8) & BITMASK(6), addr_name, sizeof(addr_name));
    	cc_code=cur_inst & BITMASK(4);
    	dsp_calc_cc(cc_code, cond_name);

    	snprintf(str_instr, sizeof(str_instr), "js%s p:%s", cond_name, addr_name);
    }

    void dsp_jscc_imm()
    {
    	char cond_name[16], addr_name[16];
    	uint32_t cc_code=0;

    	snprintf(addr_name, sizeof(addr_name), "$%04x", cur_inst & BITMASK(12));
    	cc_code=(cur_inst>>12) & BITMASK(4);
    	dsp_calc_cc(cc_code, cond_name);

    	snprintf(str_instr, sizeof(str_instr), "js%s p:%s", cond_name, addr_name);
    }

    void dsp_jsclr_aa()
    {
    	/* jsclr #n,x:aa,p:xx */
    	/* jsclr #n,y:aa,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsclr_ea()
    {
    	/* jsclr #n,x:ea,p:xx */
    	/* jsclr #n,y:ea,p:xx */
    	char srcname[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:%.12s", addr_name);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsclr_pp()
    {
    	/* jsclr #n,x:pp,p:xx */
    	/* jsclr #n,y:pp,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	value += 0xffc0;
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsclr #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsclr_reg()
    {
    	/* jsclr #n,R,p:xx */
    	uint32_t value, numbit;

    	disasm_cur_inst_len++;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "jsclr #%d,%s,p:$%04x",
    		numbit,
    		registers_name[value],
    		read_memory(pc+1)
    	);
    }

    void dsp_jset_aa()
    {
    	/* jset #n,x:aa,p:xx */
    	/* jset #n,y:aa,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jset_ea()
    {
    	/* jset #n,x:ea,p:xx */
    	/* jset #n,y:ea,p:xx */
    	char srcname[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:%.12s", addr_name);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jset_pp()
    {
    	/* jset #n,x:pp,p:xx */
    	/* jset #n,y:pp,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	value += 0xffc0;
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jset_reg()
    {
    	/* jset #n,R,p:xx */
    	uint32_t value, numbit;

    	disasm_cur_inst_len++;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "jset #%d,%s,p:$%04x",
    		numbit,
    		registers_name[value],
    		read_memory(pc+1)
    	);
    }

    void dsp_jsr_imm()
    {
    	snprintf(str_instr, sizeof(str_instr), "jsr p:$%04x", cur_inst & BITMASK(12));
    }

    void dsp_jsr_ea()
    {
    	char dstname[16];

    	dsp_calc_ea((cur_inst>>8) & BITMASK(6), dstname, sizeof(dstname));

    	snprintf(str_instr, sizeof(str_instr), "jsr p:%s", dstname);
    }

    void dsp_jsset_aa()
    {
    	/* jsset #n,x:aa,p:xx */
    	/* jsset #n,y:aa,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsset_ea()
    {
    	/* jsset #n,x:ea,p:xx */
    	/* jsset #n,y:ea,p:xx */
    	char srcname[18], addr_name[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	dsp_calc_ea(value, addr_name, sizeof(addr_name));
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:%.12s", addr_name);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsset_pp()
    {
    	/* jsset #n,x:pp,p:xx */
    	/* jsset #n,y:pp,p:xx */
    	char srcname[16];
    	uint32_t memspace, value, numbit;

    	disasm_cur_inst_len++;

    	memspace = (cur_inst>>6) & 1;
    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	value += 0xffc0;
    	if (memspace) {
    		snprintf(srcname, sizeof(srcname), "y:$%04x", value);
    	} else {
    		snprintf(srcname, sizeof(srcname), "x:$%04x", value);
    	}

    	snprintf(str_instr, sizeof(str_instr), "jsset #%d,%s,p:$%04x",
    		numbit,
    		srcname,
    		read_memory(pc+1)
    	);
    }

    void dsp_jsset_reg()
    {
    	/* jsset #n,r,p:xx */
    	uint32_t value, numbit;

    	disasm_cur_inst_len++;

    	value = (cur_inst>>8) & BITMASK(6);
    	numbit = cur_inst & BITMASK(5);

    	snprintf(str_instr, sizeof(str_instr), "jsset #%d,%s,p:$%04x",
    		numbit,
    		registers_name[value],
    		read_memory(pc+1)
    	);
    }

    void dsp_lua()
    {
    	char addr_name[16], numreg;

    	dsp_calc_ea((cur_inst>>8) & BITMASK(5), addr_name, sizeof(addr_name));
    	numreg = cur_inst & BITMASK(3);

    	if (cur_inst & (1<<3))
    		snprintf(str_instr, sizeof(str_instr), "lua %s,n%d", addr_name, numreg);
    	else
    		snprintf(str_instr, sizeof(str_instr), "lua %s,r%d", addr_name, numreg);
    }

    void dsp_movec_reg()
    {
    	uint32_t numreg1, numreg2;

    	/* S1,D2 */
    	/* S2,D1 */

    	numreg2 = (cur_inst>>8) & BITMASK(6);
    	numreg1 = cur_inst & BITMASK(6);

    	if (cur_inst & (1<<15)) {
    		/* Write D1 */
    		snprintf(str_instr, sizeof(str_instr), "movec %s,%s", registers_name[numreg2], registers_name[numreg1]);
    	} else {
    		/* Read S1 */
    		snprintf(str_instr, sizeof(str_instr), "movec %s,%s", registers_name[numreg1], registers_name[numreg2]);
    	}
    }

    void dsp_movec_aa()
    {
    	const char *spacename;
    	char srcname[16],dstname[16];
    	uint32_t numreg, addr;

    	/* x:aa,D1 */
    	/* S1,x:aa */
    	/* y:aa,D1 */
    	/* S1,y:aa */

    	numreg = cur_inst & BITMASK(6);
    	addr = (cur_inst>>8) & BITMASK(6);

    	if (cur_inst & (1<<6)) {
    		spacename="y";
    	} else {
    		spacename="x";
    	}

    	if (cur_inst & (1<<15)) {
    		/* Write D1 */
    		snprintf(srcname, sizeof(srcname), "%s:$%04x", spacename, addr);
    		strcpy(dstname, registers_name[numreg]);
    	} else {
    		/* Read S1 */
    		strcpy(srcname, registers_name[numreg]);
    		snprintf(dstname, sizeof(dstname), "%s:$%04x", spacename, addr);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movec %s,%s", srcname, dstname);
    }

    void dsp_movec_imm()
    {
    	uint32_t numreg;

    	/* #xx,D1 */

    	numreg = cur_inst & BITMASK(6);

    	snprintf(str_instr, sizeof(str_instr), "movec #$%02x,%s", (cur_inst>>8) & BITMASK(8), registers_name[numreg]);
    }

    void dsp_movec_ea()
    {
    	const char *spacename;
    	char srcname[18], dstname[18], addr_name[16];
    	uint32_t numreg, ea_mode;
    	int retour;

    	/* x:ea,D1 */
    	/* S1,x:ea */
    	/* y:ea,D1 */
    	/* S1,y:ea */
    	/* #xxxx,D1 */

    	numreg = cur_inst & BITMASK(6);
    	ea_mode = (cur_inst>>8) & BITMASK(6);
    	retour = dsp_calc_ea(ea_mode, addr_name, sizeof(addr_name));

    	if (cur_inst & (1<<6)) {
    		spacename="y";
    	} else {
    		spacename="x";
    	}

    	if (cur_inst & (1<<15)) {
    		/* Write D1 */
    		if (retour) {
    			snprintf(srcname, sizeof(srcname), "#%.12s", addr_name);
    		} else {
    			snprintf(srcname, sizeof(srcname), "%s:%.12s", spacename, addr_name);
    		}
    		strcpy(dstname, registers_name[numreg]);
    	} else {
    		/* Read S1 */
    		strcpy(srcname, registers_name[numreg]);
    		snprintf(dstname, sizeof(dstname), "%s:%.12s", spacename, addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movec %s,%s", srcname, dstname);
    }

    void dsp_movem_aa()
    {
    	/* S,p:aa */
    	/* p:aa,D */
    	char addr_name[16], srcname[18], dstname[18];
    	uint32_t numreg;

    	snprintf(addr_name, sizeof(addr_name), "$%04x",(cur_inst>>8) & BITMASK(6));
    	numreg = cur_inst & BITMASK(6);
    	if  (cur_inst & (1<<15)) {
    		/* Write D */
    		snprintf(srcname, sizeof(srcname), "p:%.12s", addr_name);
    		strcpy(dstname, registers_name[numreg]);
    	} else {
    		/* Read S */
    		strcpy(srcname, registers_name[numreg]);
    		snprintf(dstname, sizeof(dstname), "p:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movem %s,%s", srcname, dstname);
    }

    void dsp_movem_ea()
    {
    	/* S,p:ea */
    	/* p:ea,D */
    	char addr_name[16], srcname[18], dstname[18];
    	uint32_t ea_mode, numreg;

    	ea_mode = (cur_inst>>8) & BITMASK(6);
    	dsp_calc_ea(ea_mode, addr_name, sizeof(addr_name));
    	numreg = cur_inst & BITMASK(6);
    	if  (cur_inst & (1<<15)) {
    		/* Write D */
    		snprintf(srcname, sizeof(srcname), "p:%.12s", addr_name);
    		strcpy(dstname, registers_name[numreg]);
    	} else {
    		/* Read S */
    		strcpy(srcname, registers_name[numreg]);
    		snprintf(dstname, sizeof(dstname), "p:%.12s", addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movem %s,%s", srcname, dstname);
    }

    void dsp_movep_0()
    {
    	char srcname[16]="",dstname[16]="";
    	uint32_t addr, memspace, numreg;

    	/* S,x:pp */
    	/* x:pp,D */
    	/* S,y:pp */
    	/* y:pp,D */

    	addr = 0xffc0 + (cur_inst & BITMASK(6));
    	memspace = (cur_inst>>16) & 1;
    	numreg = (cur_inst>>8) & BITMASK(6);

    	if (cur_inst & (1<<15)) {
    		/* Write pp */

    		strcpy(srcname, registers_name[numreg]);

    		if (memspace) {
    			snprintf(dstname, sizeof(dstname), "y:$%04x", addr);
    		} else {
    			snprintf(dstname, sizeof(dstname), "x:$%04x", addr);
    		}
    	} else {
    		/* Read pp */

    		if (memspace) {
    			snprintf(srcname, sizeof(srcname), "y:$%04x", addr);
    		} else {
    			snprintf(srcname, sizeof(srcname), "x:$%04x", addr);
    		}

    		strcpy(dstname, registers_name[numreg]);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movep %s,%s", srcname, dstname);
    }

    void dsp_movep_1()
    {
    	char srcname[18] = "", dstname[18] = "", name[16] = "";
    	uint32_t addr, memspace;

    	/* p:ea,x:pp */
    	/* x:pp,p:ea */
    	/* p:ea,y:pp */
    	/* y:pp,p:ea */

    	addr = 0xffc0 + (cur_inst & BITMASK(6));
    	dsp_calc_ea((cur_inst>>8) & BITMASK(6), name, sizeof(name));
    	memspace = (cur_inst>>16) & 1;

    	if (cur_inst & (1<<15)) {
    		/* Write pp */

    		snprintf(srcname, sizeof(srcname), "p:%s", name);

    		if (memspace) {
    			snprintf(dstname, sizeof(dstname), "y:$%04x", addr);
    		} else {
    			snprintf(dstname, sizeof(dstname), "x:$%04x", addr);
    		}
    	} else {
    		/* Read pp */

    		if (memspace) {
    			snprintf(srcname, sizeof(srcname), "y:$%04x", addr);
    		} else {
    			snprintf(srcname, sizeof(srcname), "x:$%04x", addr);
    		}

    		snprintf(dstname, sizeof(dstname), "p:%s", name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "movep %s,%s", srcname, dstname);
    }

    void dsp_movep_23()
    {
    	char srcname[18] = "", dstname[18] = "", name[16] = "";
    	uint32_t addr, memspace, easpace, retour;

    	/* x:ea,x:pp */
    	/* y:ea,x:pp */
    	/* #xxxxxx,x:pp */
    	/* x:pp,x:ea */
    	/* x:pp,y:ea */

    	/* x:ea,y:pp */
    	/* y:ea,y:pp */
    	/* #xxxxxx,y:pp */
    	/* y:pp,y:ea */
    	/* y:pp,x:ea */

    	addr = 0xffc0 + (cur_inst & BITMASK(6));
    	retour = dsp_calc_ea((cur_inst>>8) & BITMASK(6), name, sizeof(name));
    	memspace = (cur_inst>>16) & 1;
    	easpace = (cur_inst>>6) & 1;

    	if (cur_inst & (1<<15)) {
    		/* Write pp */

    		if (retour) {
    			snprintf(srcname, sizeof(srcname), "#%s", name);
    		} else {
    			if (easpace) {
    				snprintf(srcname, sizeof(srcname), "y:%s", name);
    			} else {
    				snprintf(srcname, sizeof(srcname), "x:%s", name);
    			}
    		}

    		if (memspace) {
    			snprintf(dstname, sizeof(dstname), "y:$%04x", addr);
    		} else {
    			snprintf(dstname, sizeof(dstname), "x:$%04x", addr);
    		}
    	} else {
    		/* Read pp */

    		if (memspace) {
    			snprintf(srcname, sizeof(srcname), "y:$%04x", addr);
    		} else {
    			snprintf(srcname, sizeof(srcname), "x:$%04x", addr);
    		}

    		if (easpace) {
    			snprintf(dstname, sizeof(dstname), "y:%s", name);
    		} else {
    			snprintf(dstname, sizeof(dstname), "x:%s", name);
    		}
    	}

    	snprintf(str_instr, sizeof(str_instr), "movep %s,%s", srcname, dstname);
    }

    void dsp_nop()
    {
    	snprintf(str_instr, sizeof(str_instr), "nop");
    }

    void dsp_norm()
    {
    	uint32_t srcreg, destreg;

    	srcreg = DSP_REG_R0+((cur_inst>>8) & BITMASK(3));
    	destreg = DSP_REG_A+((cur_inst>>3) & 1);

    	snprintf(str_instr, sizeof(str_instr), "norm %s,%s", registers_name[srcreg], registers_name[destreg]);
    }

    void dsp_ori()
    {
    	switch(cur_inst & BITMASK(2)) {
    		case 0:
    			snprintf(str_instr, sizeof(str_instr), "ori #$%02x,mr", (cur_inst>>8) & BITMASK(8));
    			break;
    		case 1:
    			snprintf(str_instr, sizeof(str_instr), "ori #$%02x,ccr", (cur_inst>>8) & BITMASK(8));
    			break;
    		case 2:
    			snprintf(str_instr, sizeof(str_instr), "ori #$%02x,omr", (cur_inst>>8) & BITMASK(8));
    			break;
    		default:
    			break;
    	}

    }

    void dsp_rep_aa()
    {
    	char name[16];

    	/* x:aa */
    	/* y:aa */

    	if (cur_inst & (1<<6)) {
    		snprintf(name, sizeof(name), "y:$%04x",(cur_inst>>8) & BITMASK(6));
    	} else {
    		snprintf(name, sizeof(name), "x:$%04x",(cur_inst>>8) & BITMASK(6));
    	}

    	snprintf(str_instr, sizeof(str_instr), "rep %s", name);
    }

    void dsp_rep_imm()
    {
    	/* #xxx */
    	snprintf(str_instr, sizeof(str_instr), "rep #$%02x", ((cur_inst>>8) & BITMASK(8))
    		+ ((cur_inst & BITMASK(4))<<8));
    }

    void dsp_rep_ea()
    {
    	char name[18], addr_name[16];

    	/* x:ea */
    	/* y:ea */

    	dsp_calc_ea((cur_inst>>8) & BITMASK(6), addr_name, sizeof(addr_name));
    	if (cur_inst & (1<<6)) {
    		snprintf(name, sizeof(name), "y:%s",addr_name);
    	} else {
    		snprintf(name, sizeof(name), "x:%s",addr_name);
    	}

    	snprintf(str_instr, sizeof(str_instr), "rep %s", name);
    }

    void dsp_rep_reg()
    {
    	/* R */

    	snprintf(str_instr, sizeof(str_instr), "rep %s", registers_name[(cur_inst>>8) & BITMASK(6)]);
    }

    void dsp_reset()
    {
    	snprintf(str_instr, sizeof(str_instr), "reset");
    }

    void dsp_rti()
    {
    	snprintf(str_instr, sizeof(str_instr), "rti");
    }

    void dsp_rts()
    {
    	snprintf(str_instr, sizeof(str_instr), "rts");
    }

    void dsp_stop()
    {
    	snprintf(str_instr, sizeof(str_instr), "stop");
    }

    void dsp_swi()
    {
    	snprintf(str_instr, sizeof(str_instr), "swi");
    }

    void dsp_tcc()
    {
    	char ccname[16];
    	uint32_t src1reg, dst1reg, src2reg, dst2reg;

    	dsp_calc_cc((cur_inst>>12) & BITMASK(4), ccname);
    	src1reg = registers_tcc[(cur_inst>>3) & BITMASK(4)][0];
    	dst1reg = registers_tcc[(cur_inst>>3) & BITMASK(4)][1];

    	if (cur_inst & (1<<16)) {
    		src2reg = DSP_REG_R0+((cur_inst>>8) & BITMASK(3));
    		dst2reg = DSP_REG_R0+(cur_inst & BITMASK(3));

    		snprintf(str_instr, sizeof(str_instr), "t%s %s,%s %s,%s",
    			ccname,
    			registers_name[src1reg],
    			registers_name[dst1reg],
    			registers_name[src2reg],
    			registers_name[dst2reg]
    		);
    	} else {
    		snprintf(str_instr, sizeof(str_instr), "t%s %s,%s",
    			ccname,
    			registers_name[src1reg],
    			registers_name[dst1reg]
    		);
    	}
    }

    void dsp_wait()
    {
    	snprintf(str_instr, sizeof(str_instr), "wait");
    }

    /**********************************
     *	Parallel moves
     **********************************/

    void dsp_pm()
    {
    	uint32_t value;

    	value = (cur_inst >> 20) & BITMASK(4);
    	(this->*opcodes_parmove[value])();
    }

    void dsp_pm_0()
    {
    	char addr_name[16];
    	char parallel_instr1[32], parallel_instr2[32];

    	uint32_t memspace, numreg;
    /*
    	0000 100d 00mm mrrr S,x:ea	x0,D
    	0000 100d 10mm mrrr y0,D	S,y:ea
    */
    	memspace = (cur_inst>>15) & 1;
    	numreg = DSP_REG_A+((cur_inst>>16) & 1);
    	dsp_calc_ea((cur_inst>>8) & BITMASK(6), addr_name, sizeof(addr_name));

    	if (memspace) {
    		snprintf(parallel_instr1, sizeof(parallel_instr1), "y0,%s", registers_name[numreg]);
    		snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,y:%s", registers_name[numreg], addr_name);
    	} else {
    		snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,x:%s", registers_name[numreg], addr_name);
    		snprintf(parallel_instr2, sizeof(parallel_instr2), "x0,%s", registers_name[numreg]);
    	}

    	snprintf(parallelmove_name, sizeof(parallelmove_name), "%-16s %s", parallel_instr1, parallel_instr2);
    }

    void dsp_pm_1()
    {
    /*
    	0001 ffdf w0mm mrrr x:ea,D1		S2,D2
    						S1,x:ea		S2,D2
    						#xxxxxx,D1	S2,D2
    	0001 deff w1mm mrrr S1,D1		y:ea,D2
    						S1,D1		S2,y:ea
    						S1,D1		#xxxxxx,D2
    */

    	char addr_name[16];
    	char parallel_instr1[32], parallel_instr2[32];

    	uint32_t memspace, write_flag, retour, s1reg, s2reg, d1reg, d2reg;

    	memspace = (cur_inst>>14) & 1;
    	write_flag = (cur_inst>>15) & 1;
    	retour = dsp_calc_ea((cur_inst>>8) & BITMASK(6), addr_name, sizeof(addr_name));

    	if (memspace==DSP_SPACE_Y) {
    		s2reg = d2reg = DSP_REG_Y0;
    		switch((cur_inst>>16) & BITMASK(2)) {
    			case 0:	s2reg = d2reg = DSP_REG_Y0;	break;
    			case 1:	s2reg = d2reg = DSP_REG_Y1;	break;
    			case 2:	s2reg = d2reg = DSP_REG_A;	break;
    			case 3:	s2reg = d2reg = DSP_REG_B;	break;
    		}

    		s1reg = DSP_REG_A+((cur_inst>>19) & 1);
    		d1reg = DSP_REG_X0+((cur_inst>>18) & 1);

    		if (write_flag) {
    			/* Write D2 */

    			if (retour) {
    				snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,%s", registers_name[s1reg], registers_name[d1reg]);
    				snprintf(parallel_instr2, sizeof(parallel_instr2), "#%s,%s", addr_name, registers_name[d2reg]);
    			} else {
    				snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,%s", registers_name[s1reg], registers_name[d1reg]);
    				snprintf(parallel_instr2, sizeof(parallel_instr2), "y:%s,%s", addr_name, registers_name[d2reg]);
    			}
    		} else {
    			/* Read S2 */
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,%s", registers_name[s1reg], registers_name[d1reg]);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,y:%s", registers_name[s2reg], addr_name);
    		}

    	} else {
    		s1reg = d1reg = DSP_REG_X0;
    		switch((cur_inst>>18) & BITMASK(2)) {
    			case 0:	s1reg = d1reg = DSP_REG_X0;	break;
    			case 1:	s1reg = d1reg = DSP_REG_X1;	break;
    			case 2:	s1reg = d1reg = DSP_REG_A;	break;
    			case 3:	s1reg = d1reg = DSP_REG_B;	break;
    		}

    		s2reg = DSP_REG_A+((cur_inst>>17) & 1);
    		d2reg = DSP_REG_Y0+((cur_inst>>16) & 1);

    		if (write_flag) {
    			/* Write D1 */

    			if (retour) {
    				snprintf(parallel_instr1, sizeof(parallel_instr1), "#%s,%s", addr_name, registers_name[d1reg]);
    				snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,%s", registers_name[s2reg], registers_name[d2reg]);
    			} else {
    				snprintf(parallel_instr1, sizeof(parallel_instr1), "x:%s,%s", addr_name, registers_name[d1reg]);
    				snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,%s", registers_name[s2reg], registers_name[d2reg]);
    			}
    		} else {
    			/* Read S1 */
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,x:%s", registers_name[s1reg], addr_name);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,%s", registers_name[s2reg], registers_name[d2reg]);
    		}

    	}

    	snprintf(parallelmove_name, sizeof(parallelmove_name), "%-16s %s", parallel_instr1, parallel_instr2);
    }

    void dsp_pm_2()
    {
    	char addr_name[16];
    	uint32_t numreg1, numreg2;
    /*
    	0010 0000 0000 0000 nop
    	0010 0000 010m mrrr R update
    	0010 00ee eeed dddd S,D
    	001d dddd iiii iiii #xx,D
    */
    	if (((cur_inst >> 8) & 0xffff) == 0x2000) {
    		return;
    	}

    	if (((cur_inst >> 8) & 0xffe0) == 0x2040) {
    		dsp_calc_ea((cur_inst>>8) & BITMASK(5), addr_name, sizeof(addr_name));
    		snprintf(parallelmove_name, sizeof(parallelmove_name), "%s,r%d", addr_name, (cur_inst>>8) & BITMASK(3));
    		return;
    	}

    	if (((cur_inst >> 8) & 0xfc00) == 0x2000) {
    		numreg1 = (cur_inst>>13) & BITMASK(5);
    		numreg2 = (cur_inst>>8) & BITMASK(5);
    		snprintf(parallelmove_name, sizeof(parallelmove_name), "%s,%s", registers_name[numreg1], registers_name[numreg2]);
    		return;
    	}

    	numreg1 = (cur_inst>>16) & BITMASK(5);
    	snprintf(parallelmove_name, sizeof(parallelmove_name), "#$%02x,%s", (cur_inst >> 8) & BITMASK(8), registers_name[numreg1]);
    }

    void dsp_pm_4()
    {
    	char addr_name[16];
    	uint32_t value, retour, ea_mode, memspace;
    /*
    	0100 l0ll w0aa aaaa l:aa,D
    						S,l:aa
    	0100 l0ll w1mm mrrr l:ea,D
    						S,l:ea
    	01dd 0ddd w0aa aaaa x:aa,D
    						S,x:aa
    	01dd 0ddd w1mm mrrr x:ea,D
    						S,x:ea
    						#xxxxxx,D
    	01dd 1ddd w0aa aaaa y:aa,D
    						S,y:aa
    	01dd 1ddd w1mm mrrr y:ea,D
    						S,y:ea
    						#xxxxxx,D
    */
    	value = (cur_inst>>16) & BITMASK(3);
    	value |= (cur_inst>>17) & (BITMASK(2)<<3);

    	ea_mode = (cur_inst>>8) & BITMASK(6);

    	if ((value>>2)==0) {
    		/* L: memory move */
    		if (cur_inst & (1<<14)) {
    			retour = dsp_calc_ea(ea_mode, addr_name, sizeof(addr_name));
    		} else {
    			snprintf(addr_name, sizeof(addr_name), "$%04x", ea_mode);
    			retour = 0;
    		}

    		value = (cur_inst>>16) & BITMASK(2);
    		value |= (cur_inst>>17) & (1<<2);

    		if (cur_inst & (1<<15)) {
    			/* Write D */

    			if (retour) {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "#%s,%s", addr_name, registers_lmove[value]);
    			} else {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "l:%s,%s", addr_name, registers_lmove[value]);
    			}
    		} else {
    			/* Read S */
    			snprintf(parallelmove_name, sizeof(parallelmove_name), "%s,l:%s", registers_lmove[value], addr_name);
    		}

    		return;
    	}

    	memspace = (cur_inst>>19) & 1;
    	if (cur_inst & (1<<14)) {
    		retour = dsp_calc_ea(ea_mode, addr_name, sizeof(addr_name));
    	} else {
    		snprintf(addr_name, sizeof(addr_name), "$%04x", ea_mode);
    		retour = 0;
    	}

    	if (memspace) {
    		/* Y: */

    		if (cur_inst & (1<<15)) {
    			/* Write D */

    			if (retour) {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "#%s,%s", addr_name, registers_name[value]);
    			} else {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "                 y:%s,%s", addr_name, registers_name[value]);
    			}

    		} else {
    			/* Read S */
    			snprintf(parallelmove_name, sizeof(parallelmove_name), "                 %s,y:%s", registers_name[value], addr_name);
    		}
    	} else {
    		/* X: */

    		if (cur_inst & (1<<15)) {
    			/* Write D */

    			if (retour) {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "#%s,%s", addr_name, registers_name[value]);
    			} else {
    				snprintf(parallelmove_name, sizeof(parallelmove_name), "x:%s,%s", addr_name, registers_name[value]);
    			}
    		} else {
    			/* Read S */
    			snprintf(parallelmove_name, sizeof(parallelmove_name), "%s,x:%s", registers_name[value], addr_name);
    		}
    	}
    }

    void dsp_pm_8()
    {
    	char addr1_name[16], addr2_name[16];
    	char parallel_instr1[32], parallel_instr2[32];

    	uint32_t ea_mode1, ea_mode2, numreg1, numreg2;
    /*
    	1wmm eeff WrrM MRRR 			x:ea,D1		y:ea,D2
    						x:ea,D1		S2,y:ea
    						S1,x:ea		y:ea,D2
    						S1,x:ea		S2,y:ea
    */
    	numreg1 = DSP_REG_X0;
    	switch((cur_inst>>18) & BITMASK(2)) {
    		case 0:	numreg1 = DSP_REG_X0;	break;
    		case 1:	numreg1 = DSP_REG_X1;	break;
    		case 2:	numreg1 = DSP_REG_A;	break;
    		case 3:	numreg1 = DSP_REG_B;	break;
    	}

    	numreg2 = DSP_REG_Y0;
    	switch((cur_inst>>16) & BITMASK(2)) {
    		case 0:	numreg2 = DSP_REG_Y0;	break;
    		case 1:	numreg2 = DSP_REG_Y1;	break;
    		case 2:	numreg2 = DSP_REG_A;	break;
    		case 3:	numreg2 = DSP_REG_B;	break;
    	}

    	ea_mode1 = (cur_inst>>8) & BITMASK(5);
    	if ((ea_mode1>>3) == 0) {
    		ea_mode1 |= (1<<5);
    	}
    	ea_mode2 = (cur_inst>>13) & BITMASK(2);
    	ea_mode2 |= ((cur_inst>>20) & BITMASK(2))<<3;
    	if ((ea_mode1 & (1<<2))==0) {
    		ea_mode2 |= 1<<2;
    	}
    	if ((ea_mode2>>3) == 0) {
    		ea_mode2 |= (1<<5);
    	}

    	dsp_calc_ea(ea_mode1, addr1_name, sizeof(addr1_name));
    	dsp_calc_ea(ea_mode2, addr2_name, sizeof(addr2_name));

    	if (cur_inst & (1<<15)) {
    		if (cur_inst & (1<<22)) {
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "x:%s,%s", addr1_name, registers_name[numreg1]);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "y:%s,%s", addr2_name, registers_name[numreg2]);
    		} else {
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "x:%s,%s", addr1_name, registers_name[numreg1]);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,y:%s", registers_name[numreg2], addr2_name);
    		}
    	} else {
    		if (cur_inst & (1<<22)) {
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,x:%s", registers_name[numreg1], addr1_name);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "y:%s,%s", addr2_name, registers_name[numreg2]);
    		} else {
    			snprintf(parallel_instr1, sizeof(parallel_instr1), "%s,x:%s", registers_name[numreg1], addr1_name);
    			snprintf(parallel_instr2, sizeof(parallel_instr2), "%s,y:%s", registers_name[numreg2], addr2_name);
    		}
    	}

    	snprintf(parallelmove_name, sizeof(parallelmove_name), "%-16s %s", parallel_instr1, parallel_instr2);
    }

};

const Disasm::Op Disasm::opcodes8h[512] = {
	/* 0x00 - 0x3f */
	&Disasm::opcode8h_0, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::opcode8h_0, &Disasm::dsp_andi, &Disasm::dsp_undefined, &Disasm::dsp_ori,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_andi, &Disasm::dsp_undefined, &Disasm::dsp_ori,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_andi, &Disasm::dsp_undefined, &Disasm::dsp_ori,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_andi, &Disasm::dsp_undefined, &Disasm::dsp_ori,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_div, &Disasm::dsp_div, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_norm, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0x40 - 0x7f */
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_tcc, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0x80 - 0xbf */
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_lua, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_movec_reg, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_movec_reg, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_movec_aa, &Disasm::dsp_undefined, &Disasm::dsp_movec_aa, &Disasm::dsp_undefined, &Disasm::dsp_movec_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_movec_ea, &Disasm::dsp_undefined, &Disasm::dsp_movec_ea, &Disasm::dsp_undefined, &Disasm::dsp_movec_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_movec_aa, &Disasm::dsp_undefined, &Disasm::dsp_movec_aa, &Disasm::dsp_undefined, &Disasm::dsp_movec_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_movec_ea, &Disasm::dsp_undefined, &Disasm::dsp_movec_ea, &Disasm::dsp_undefined, &Disasm::dsp_movec_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0xc0 - 0xff */
	&Disasm::dsp_do_aa, &Disasm::dsp_rep_aa, &Disasm::dsp_do_aa, &Disasm::dsp_rep_aa, &Disasm::dsp_do_imm, &Disasm::dsp_rep_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_do_ea, &Disasm::dsp_rep_ea, &Disasm::dsp_do_ea, &Disasm::dsp_rep_ea, &Disasm::dsp_do_imm, &Disasm::dsp_rep_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_do_imm, &Disasm::dsp_rep_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_do_reg, &Disasm::dsp_rep_reg, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_do_imm, &Disasm::dsp_rep_imm, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_movem_aa, &Disasm::dsp_movem_aa, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_movem_ea, &Disasm::dsp_movem_ea, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_movem_aa, &Disasm::dsp_movem_aa, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_movem_ea, &Disasm::dsp_movem_ea, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0x100 - 0x13f */
	&Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2,
	&Disasm::dsp_movep_0, &Disasm::dsp_movep_0, &Disasm::dsp_movep_1, &Disasm::dsp_movep_1, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23,
	&Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2,
	&Disasm::dsp_movep_0, &Disasm::dsp_movep_0, &Disasm::dsp_movep_1, &Disasm::dsp_movep_1, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23,
	&Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2,
	&Disasm::dsp_movep_0, &Disasm::dsp_movep_0, &Disasm::dsp_movep_1, &Disasm::dsp_movep_1, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23,
	&Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2, &Disasm::dsp_pm_class2,
	&Disasm::dsp_movep_0, &Disasm::dsp_movep_0, &Disasm::dsp_movep_1, &Disasm::dsp_movep_1, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23, &Disasm::dsp_movep_23,

	/* 0x140 - 0x17f */
	&Disasm::dsp_bclr_aa, &Disasm::dsp_bset_aa, &Disasm::dsp_bclr_aa, &Disasm::dsp_bset_aa, &Disasm::dsp_jclr_aa, &Disasm::dsp_jset_aa, &Disasm::dsp_jclr_aa, &Disasm::dsp_jset_aa,
	&Disasm::dsp_bclr_ea, &Disasm::dsp_bset_ea, &Disasm::dsp_bclr_ea, &Disasm::dsp_bset_ea, &Disasm::dsp_jclr_ea, &Disasm::dsp_jset_ea, &Disasm::dsp_jclr_ea, &Disasm::dsp_jset_ea,
	&Disasm::dsp_bclr_pp, &Disasm::dsp_bset_pp, &Disasm::dsp_bclr_pp, &Disasm::dsp_bset_pp, &Disasm::dsp_jclr_pp, &Disasm::dsp_jset_pp, &Disasm::dsp_jclr_pp, &Disasm::dsp_jset_pp,
	&Disasm::dsp_jclr_reg, &Disasm::dsp_jset_reg, &Disasm::dsp_bclr_reg, &Disasm::dsp_bset_reg, &Disasm::dsp_jmp_ea, &Disasm::dsp_jcc_ea, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_bchg_aa, &Disasm::dsp_btst_aa, &Disasm::dsp_bchg_aa, &Disasm::dsp_btst_aa, &Disasm::dsp_jsclr_aa, &Disasm::dsp_jsset_aa, &Disasm::dsp_jsclr_aa, &Disasm::dsp_jsset_aa,
	&Disasm::dsp_bchg_ea, &Disasm::dsp_btst_ea, &Disasm::dsp_bchg_ea, &Disasm::dsp_btst_ea, &Disasm::dsp_jsclr_ea, &Disasm::dsp_jsset_ea, &Disasm::dsp_jsclr_ea, &Disasm::dsp_jsset_ea,
	&Disasm::dsp_bchg_pp, &Disasm::dsp_btst_pp, &Disasm::dsp_bchg_pp, &Disasm::dsp_btst_pp, &Disasm::dsp_jsclr_pp, &Disasm::dsp_jsset_pp, &Disasm::dsp_jsclr_pp, &Disasm::dsp_jsset_pp,
	&Disasm::dsp_jsclr_reg, &Disasm::dsp_jsset_reg, &Disasm::dsp_bchg_reg, &Disasm::dsp_btst_reg, &Disasm::dsp_jsr_ea, &Disasm::dsp_jscc_ea, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0x180 - 0x1bf */
	&Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm, &Disasm::dsp_jmp_imm,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm, &Disasm::dsp_jsr_imm,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,
	&Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined, &Disasm::dsp_undefined,

	/* 0x1c0 - 0x1ff */
	&Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm,
	&Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm,
	&Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm,
	&Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm, &Disasm::dsp_jcc_imm,
	&Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm,
	&Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm,
	&Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm,
	&Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm, &Disasm::dsp_jscc_imm,
};

const Disasm::Op Disasm::opcodes_parmove[16] = {
	&Disasm::dsp_pm_0,
	&Disasm::dsp_pm_1,
	&Disasm::dsp_pm_2,
	&Disasm::dsp_pm_2,
	&Disasm::dsp_pm_4,
	&Disasm::dsp_pm_4,
	&Disasm::dsp_pm_4,
	&Disasm::dsp_pm_4,

	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8,
	&Disasm::dsp_pm_8
};


}  // namespace

std::string Dsp56001::disassemble(uint16_t pc, unsigned* words) const {
    Disasm d(*this, pc);
    d.run();
    if (words) *words = d.disasm_cur_inst_len;
    // Texte sans espaces de fin.
    std::string text = d.str_instr;
    while (!text.empty() && text.back() == ' ') text.pop_back();
    return text;
}
