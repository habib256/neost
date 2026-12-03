#!/usr/bin/env python3
# =============================================================================
#  patch_hatari.py — modèle de référence du banc tools/dsp_lockstep : dsp_cpu.c de
#  Hatari, inchangé SAUF trois fonctions où NeoST suit le manuel Motorola. Chacune
#  garde le calcul d'origine, applique celui du manuel et compte les instructions où
#  les deux diffèrent (compteurs lus par dsp_lockstep.cpp) :
#    - dsp_update_rn_bitreverse : UM § 5.3.2.3 p. 5-17 (inversion de retenue) ;
#    - dsp_pm_read_accu24 et le mot bas de L:A/L:B : UM § 4.1.5.1 et § 6.4.2.6 ;
#    - dsp_enddo : UM annexe A p. A-71 (seul LF est restauré).
#  Chaque remplacement vérifie que le texte d'origine est présent : un Hatari modifié
#  fait échouer la construction au lieu de fausser le banc.
#
#  Usage : patch_hatari.py <dsp_cpu.c de Hatari> <sortie.c>
#  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
# =============================================================================
import sys

src = open(sys.argv[1]).read()


def sub(old, new):
    global src
    if src.count(old) != 1:
        sys.exit("patch_hatari.py: texte introuvable ou ambigu : " + old[:60])
    src = src.replace(old, new)


HEADER = '''
/* ---- NeoST : compteurs des écarts au manuel (tools/dsp_lockstep) ---- */
uint64_t hatari_dev_bitrev = 0, hatari_dev_limiter = 0, hatari_dev_enddo = 0;
static uint32_t um_reverse16(uint32_t v) { uint32_t r = 0; int i; for (i = 0; i < 16; i++) r = (r << 1) | ((v >> i) & 1); return r; }
static int um_read_accu48(int numreg, uint32_t *hi, uint32_t *lo);
'''
sub('#define DSP_COUNT_IPS 0', HEADER + '#define DSP_COUNT_IPS 0')

# Inversion de retenue : calcul d'origine renommé, enveloppe UM.
sub('static void dsp_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier)\n{',
    '''static void hatari_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier);
static void dsp_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier)
{
	uint32_t r = um_reverse16(reg_value & 0xffff), sum, um;
	hatari_update_rn_bitreverse(numreg, reg_value, reg_mofifier);
	if (reg_mofifier < 0) sum = r - um_reverse16((uint32_t)(-(int32_t)reg_mofifier) & 0xffff);
	else sum = r + um_reverse16((uint32_t)reg_mofifier & 0xffff);
	um = um_reverse16(sum & 0xffff);
	if (dsp_core.registers[DSP_REG_R0+numreg] != um) hatari_dev_bitrev++;
	dsp_core.registers[DSP_REG_R0+numreg] = um;
}

static void hatari_update_rn_bitreverse(uint32_t numreg, uint32_t reg_value, int16_t reg_mofifier)
{''')

# Limiteur 24 bits : calcul d'origine renommé, enveloppe UM.
sub('static int dsp_pm_read_accu24(int numreg, uint32_t *dest)\n{',
    '''static int hatari_pm_read_accu24(int numreg, uint32_t *dest);
static int dsp_pm_read_accu24(int numreg, uint32_t *dest)
{
	uint32_t sr = dsp_core.registers[DSP_REG_SR], h, lo, um_sr;
	int lim = hatari_pm_read_accu24(numreg, &h);
	uint32_t h_sr = dsp_core.registers[DSP_REG_SR];
	dsp_core.registers[DSP_REG_SR] = sr;
	int ulim = um_read_accu48(numreg, dest, &lo);
	um_sr = dsp_core.registers[DSP_REG_SR];
	if (h != *dest || h_sr != um_sr) hatari_dev_limiter++;
	return ulim;
}

static int um_read_accu48(int numreg, uint32_t *hi, uint32_t *lo)
{
	int reg = numreg & 1;
	uint32_t scaling = (dsp_core.registers[DSP_REG_SR]>>DSP_SR_S0) & 3;
	int64_t v = (int64_t)((uint64_t)(int64_t)(int8_t)dsp_core.registers[DSP_REG_A2+reg] << 48)
	          | ((int64_t)(dsp_core.registers[DSP_REG_A1+reg] & 0xffffff) << 24)
	          | (int64_t)(dsp_core.registers[DSP_REG_A0+reg] & 0xffffff);
	int64_t shifted, limit;
	if (scaling == 1) { shifted = v >> 1; limit = (int64_t)1 << 48; }
	else if (scaling == 2) { shifted = (int64_t)((uint64_t)v << 1); limit = (int64_t)1 << 46; }
	else { shifted = v; limit = (int64_t)1 << 47; }
	if (v >= limit || v < -limit) {
		dsp_core.registers[DSP_REG_SR] |= (1<<DSP_SR_L);
		*hi = (v < 0) ? 0x800000 : 0x7fffff;
		*lo = (v < 0) ? 0x000000 : 0xffffff;
		return 1;
	}
	*hi = (uint32_t)(shifted >> 24) & 0xffffff;
	*lo = (uint32_t)shifted & 0xffffff;
	return 0;
}

static int hatari_pm_read_accu24(int numreg, uint32_t *dest)
{''')

# L:A / L:B : mot bas lu à travers le décaleur.
for acc in ('A', 'B'):
    sub('''				if (dsp_pm_read_accu24(DSP_REG_%s, &save_lx)) {
					/* Was limited, set lower part */
					save_ly = (save_lx & (1<<23) ? 0 : 0xffffff);
				} else {
					/* Not limited */
					save_ly = dsp_core.registers[DSP_REG_%s0];
				}''' % (acc, acc),
        '''				{
					uint32_t um_hi;
					uint32_t h_ly;
					if (dsp_pm_read_accu24(DSP_REG_%s, &save_lx))
						h_ly = (save_lx & (1<<23) ? 0 : 0xffffff);
					else
						h_ly = dsp_core.registers[DSP_REG_%s0];
					um_read_accu48(DSP_REG_%s, &um_hi, &save_ly);
					if (save_ly != h_ly) hatari_dev_limiter++;
				}''' % (acc, acc, acc))

# ENDDO : seul LF est restauré.
sub('''	dsp_stack_pop(&saved_pc, &saved_sr);
	dsp_core.registers[DSP_REG_SR] &= 0x7f;''',
    '''	dsp_stack_pop(&saved_pc, &saved_sr);
	if (dsp_core.registers[DSP_REG_SR] & 0x7f00) hatari_dev_enddo++;
	dsp_core.registers[DSP_REG_SR] &= 0x7fff;''')

open(sys.argv[2], 'w').write(src)
