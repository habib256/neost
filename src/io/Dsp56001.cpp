// =============================================================================
//  Dsp56001.cpp — DSP56001 : état, reset, mémoires, ROM internes, pile,
//  interruptions, port hôte et SSI côté DSP, sérialisation.
//
//  Portage modifié de Hatari src/falcon/dsp_core.c et dsp_cpu.c @ a03cd7c3 :
//      DSP M56001 emulation — Host/Emulator <-> DSP glue, Instructions interpreter
//      (C) 2003-2008 ARAnyM developer team
//      This program is free software; you can redistribute it and/or modify it
//      under the terms of the GNU General Public License as published by the Free
//      Software Foundation; either version 2 of the License, or (at your option)
//      any later version.
//      This program is distributed in the hope that it will be useful, but WITHOUT ANY
//      WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
//      PARTICULAR PURPOSE. See the GNU General Public License for more details.
//  Modifié pour NeoST (2026) : objet par instance, ROM de bootstrap du DSP56001
//  réellement exécutée (au lieu du chargement simulé de dsp_core.c:1085-1090 et 1125-1141),
//  états WAIT et STOP, et écarts au manuel corrigés. Chaque écart à Hatari porte
//  son grade et sa source ; la liste est reprise dans docs (lot B1) et dans le
//  banc tools/dsp_lockstep.cpp, qui les neutralise un par un.
//
//  Références :
//    UM  = DSP56000/DSP56001 Digital Signal Processor User's Manual, Motorola 1990
//          (extern/datasheets/DSP56000_DSP56001_UM_1990.pdf, sha256 036102ba…).
//    DS  = DSP56001 Technical Data (DSP56001/D), Motorola 1991
//          (extern/datasheets/DSP56001_Data_Sheet_1991.pdf, sha256 34d3bb2e…).
//    SG  = Atari Falcon030 Service Guide C303062-001, 1er oct. 1992.
// =============================================================================
#include "io/Dsp56001Core.hpp"
#include "util/Env.hpp"
#include "core/StateArchive.hpp"
#include "util/Log.hpp"
#include "util/Unknowns.hpp"   // NEOST_F : passages dans les chemins [F]
#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <cstdio>
#include <cstring>

using namespace dsp56k;

namespace dsp56k {

// [B] DS annexe C, fig. C-1 « Mu-Law/A-Law Expansion Table Contents » (X:$0100-$01FF)
// et UM § 3.3.1 (p. 3-7). Valeurs calculées par la formule de décodage G.711
// (μ-law : ((m<<3)+0x84)<<e) − 0x84 ; A-law : (m<<4)+8, ou ((m<<4)+0x108)<<(e−1)),
// décalées de 8 bits ; vérifiées contre la couche texte du DS (383 entrées sur 394
// identiques, 11 dont seule l'étiquette est mal reconnue) et identiques, mot à mot,
// à Hatari dsp_core.c:44-304 @ a03cd7c3.
const uint32_t kXRom[256] = {
    0x7D7C00, 0x797C00, 0x757C00, 0x717C00, 0x6D7C00, 0x697C00, 0x657C00, 0x617C00,  // $00
    0x5D7C00, 0x597C00, 0x557C00, 0x517C00, 0x4D7C00, 0x497C00, 0x457C00, 0x417C00,  // $08
    0x3E7C00, 0x3C7C00, 0x3A7C00, 0x387C00, 0x367C00, 0x347C00, 0x327C00, 0x307C00,  // $10
    0x2E7C00, 0x2C7C00, 0x2A7C00, 0x287C00, 0x267C00, 0x247C00, 0x227C00, 0x207C00,  // $18
    0x1EFC00, 0x1DFC00, 0x1CFC00, 0x1BFC00, 0x1AFC00, 0x19FC00, 0x18FC00, 0x17FC00,  // $20
    0x16FC00, 0x15FC00, 0x14FC00, 0x13FC00, 0x12FC00, 0x11FC00, 0x10FC00, 0x0FFC00,  // $28
    0x0F3C00, 0x0EBC00, 0x0E3C00, 0x0DBC00, 0x0D3C00, 0x0CBC00, 0x0C3C00, 0x0BBC00,  // $30
    0x0B3C00, 0x0ABC00, 0x0A3C00, 0x09BC00, 0x093C00, 0x08BC00, 0x083C00, 0x07BC00,  // $38
    0x075C00, 0x071C00, 0x06DC00, 0x069C00, 0x065C00, 0x061C00, 0x05DC00, 0x059C00,  // $40
    0x055C00, 0x051C00, 0x04DC00, 0x049C00, 0x045C00, 0x041C00, 0x03DC00, 0x039C00,  // $48
    0x036C00, 0x034C00, 0x032C00, 0x030C00, 0x02EC00, 0x02CC00, 0x02AC00, 0x028C00,  // $50
    0x026C00, 0x024C00, 0x022C00, 0x020C00, 0x01EC00, 0x01CC00, 0x01AC00, 0x018C00,  // $58
    0x017400, 0x016400, 0x015400, 0x014400, 0x013400, 0x012400, 0x011400, 0x010400,  // $60
    0x00F400, 0x00E400, 0x00D400, 0x00C400, 0x00B400, 0x00A400, 0x009400, 0x008400,  // $68
    0x007800, 0x007000, 0x006800, 0x006000, 0x005800, 0x005000, 0x004800, 0x004000,  // $70
    0x003800, 0x003000, 0x002800, 0x002000, 0x001800, 0x001000, 0x000800, 0x000000,  // $78
    0x158000, 0x148000, 0x178000, 0x168000, 0x118000, 0x108000, 0x138000, 0x128000,  // $80
    0x1D8000, 0x1C8000, 0x1F8000, 0x1E8000, 0x198000, 0x188000, 0x1B8000, 0x1A8000,  // $88
    0x0AC000, 0x0A4000, 0x0BC000, 0x0B4000, 0x08C000, 0x084000, 0x09C000, 0x094000,  // $90
    0x0EC000, 0x0E4000, 0x0FC000, 0x0F4000, 0x0CC000, 0x0C4000, 0x0DC000, 0x0D4000,  // $98
    0x560000, 0x520000, 0x5E0000, 0x5A0000, 0x460000, 0x420000, 0x4E0000, 0x4A0000,  // $A0
    0x760000, 0x720000, 0x7E0000, 0x7A0000, 0x660000, 0x620000, 0x6E0000, 0x6A0000,  // $A8
    0x2B0000, 0x290000, 0x2F0000, 0x2D0000, 0x230000, 0x210000, 0x270000, 0x250000,  // $B0
    0x3B0000, 0x390000, 0x3F0000, 0x3D0000, 0x330000, 0x310000, 0x370000, 0x350000,  // $B8
    0x015800, 0x014800, 0x017800, 0x016800, 0x011800, 0x010800, 0x013800, 0x012800,  // $C0
    0x01D800, 0x01C800, 0x01F800, 0x01E800, 0x019800, 0x018800, 0x01B800, 0x01A800,  // $C8
    0x005800, 0x004800, 0x007800, 0x006800, 0x001800, 0x000800, 0x003800, 0x002800,  // $D0
    0x00D800, 0x00C800, 0x00F800, 0x00E800, 0x009800, 0x008800, 0x00B800, 0x00A800,  // $D8
    0x056000, 0x052000, 0x05E000, 0x05A000, 0x046000, 0x042000, 0x04E000, 0x04A000,  // $E0
    0x076000, 0x072000, 0x07E000, 0x07A000, 0x066000, 0x062000, 0x06E000, 0x06A000,  // $E8
    0x02B000, 0x029000, 0x02F000, 0x02D000, 0x023000, 0x021000, 0x027000, 0x025000,  // $F0
    0x03B000, 0x039000, 0x03F000, 0x03D000, 0x033000, 0x031000, 0x037000, 0x035000,  // $F8
};

// [B] DS annexe D, fig. D-1 « Sine Wave Table Contents » (Y:$0100-$01FF) et UM § 3.3.2
// (p. 3-8) : sinus d'un tour en 256 points, round(sin(2πn/256) × 2^23), écrêté à
// $7FFFFF pour n = 64. Même vérification : couche texte du DS et Hatari
// dsp_core.c:307-564 @ a03cd7c3, identiques.
const uint32_t kYRom[256] = {
    0x000000, 0x03242B, 0x0647D9, 0x096A90, 0x0C8BD3, 0x0FAB27, 0x12C810, 0x15E214,  // $00
    0x18F8B8, 0x1C0B82, 0x1F19F9, 0x2223A5, 0x25280C, 0x2826B9, 0x2B1F35, 0x2E110A,  // $08
    0x30FBC5, 0x33DEF3, 0x36BA20, 0x398CDD, 0x3C56BA, 0x3F174A, 0x41CE1E, 0x447ACD,  // $10
    0x471CED, 0x49B415, 0x4C3FE0, 0x4EBFE9, 0x5133CD, 0x539B2B, 0x55F5A5, 0x5842DD,  // $18
    0x5A827A, 0x5CB421, 0x5ED77D, 0x60EC38, 0x62F202, 0x64E889, 0x66CF81, 0x68A69F,  // $20
    0x6A6D99, 0x6C2429, 0x6DCA0D, 0x6F5F03, 0x70E2CC, 0x72552D, 0x73B5EC, 0x7504D3,  // $28
    0x7641AF, 0x776C4F, 0x788484, 0x798A24, 0x7A7D05, 0x7B5D04, 0x7C29FC, 0x7CE3CF,  // $30
    0x7D8A5F, 0x7E1D94, 0x7E9D56, 0x7F0992, 0x7F6237, 0x7FA737, 0x7FD888, 0x7FF622,  // $38
    0x7FFFFF, 0x7FF622, 0x7FD888, 0x7FA737, 0x7F6237, 0x7F0992, 0x7E9D56, 0x7E1D94,  // $40
    0x7D8A5F, 0x7CE3CF, 0x7C29FC, 0x7B5D04, 0x7A7D05, 0x798A24, 0x788484, 0x776C4F,  // $48
    0x7641AF, 0x7504D3, 0x73B5EC, 0x72552D, 0x70E2CC, 0x6F5F03, 0x6DCA0D, 0x6C2429,  // $50
    0x6A6D99, 0x68A69F, 0x66CF81, 0x64E889, 0x62F202, 0x60EC38, 0x5ED77D, 0x5CB421,  // $58
    0x5A827A, 0x5842DD, 0x55F5A5, 0x539B2B, 0x5133CD, 0x4EBFE9, 0x4C3FE0, 0x49B415,  // $60
    0x471CED, 0x447ACD, 0x41CE1E, 0x3F174A, 0x3C56BA, 0x398CDD, 0x36BA20, 0x33DEF3,  // $68
    0x30FBC5, 0x2E110A, 0x2B1F35, 0x2826B9, 0x25280C, 0x2223A5, 0x1F19F9, 0x1C0B82,  // $70
    0x18F8B8, 0x15E214, 0x12C810, 0x0FAB27, 0x0C8BD3, 0x096A90, 0x0647D9, 0x03242B,  // $78
    0x000000, 0xFCDBD5, 0xF9B827, 0xF69570, 0xF3742D, 0xF054D9, 0xED37F0, 0xEA1DEC,  // $80
    0xE70748, 0xE3F47E, 0xE0E607, 0xDDDC5B, 0xDAD7F4, 0xD7D947, 0xD4E0CB, 0xD1EEF6,  // $88
    0xCF043B, 0xCC210D, 0xC945E0, 0xC67323, 0xC3A946, 0xC0E8B6, 0xBE31E2, 0xBB8533,  // $90
    0xB8E313, 0xB64BEB, 0xB3C020, 0xB14017, 0xAECC33, 0xAC64D5, 0xAA0A5B, 0xA7BD23,  // $98
    0xA57D86, 0xA34BDF, 0xA12883, 0x9F13C8, 0x9D0DFE, 0x9B1777, 0x99307F, 0x975961,  // $A0
    0x959267, 0x93DBD7, 0x9235F3, 0x90A0FD, 0x8F1D34, 0x8DAAD3, 0x8C4A14, 0x8AFB2D,  // $A8
    0x89BE51, 0x8893B1, 0x877B7C, 0x8675DC, 0x8582FB, 0x84A2FC, 0x83D604, 0x831C31,  // $B0
    0x8275A1, 0x81E26C, 0x8162AA, 0x80F66E, 0x809DC9, 0x8058C9, 0x802778, 0x8009DE,  // $B8
    0x800000, 0x8009DE, 0x802778, 0x8058C9, 0x809DC9, 0x80F66E, 0x8162AA, 0x81E26C,  // $C0
    0x8275A1, 0x831C31, 0x83D604, 0x84A2FC, 0x8582FB, 0x8675DC, 0x877B7C, 0x8893B1,  // $C8
    0x89BE51, 0x8AFB2D, 0x8C4A14, 0x8DAAD3, 0x8F1D34, 0x90A0FD, 0x9235F3, 0x93DBD7,  // $D0
    0x959267, 0x975961, 0x99307F, 0x9B1777, 0x9D0DFE, 0x9F13C8, 0xA12883, 0xA34BDF,  // $D8
    0xA57D86, 0xA7BD23, 0xAA0A5B, 0xAC64D5, 0xAECC33, 0xB14017, 0xB3C020, 0xB64BEB,  // $E0
    0xB8E313, 0xBB8533, 0xBE31E2, 0xC0E8B6, 0xC3A946, 0xC67323, 0xC945E0, 0xCC210D,  // $E8
    0xCF043B, 0xD1EEF6, 0xD4E0CB, 0xD7D947, 0xDAD7F4, 0xDDDC5B, 0xE0E607, 0xE3F47E,  // $F0
    0xE70748, 0xEA1DEC, 0xED37F0, 0xF054D9, 0xF3742D, 0xF69570, 0xF9B827, 0xFCDBD5,  // $F8
};

// [B] DS annexe A, fig. A-2 « Assembler Listing for Bootstrap Program », bootcode.asm
// (© 1986 Motorola), p. 66-68 du PDF : les 31 mots P:$0000-$001E, relus sur l'image
// des pages (la couche texte donne « 000018 » pour $00001B et « 000099 » pour
// $0000B9). [F] P:$001F n'est pas listé : NOP supposé ; le programme ne l'atteint
// jamais.
const uint32_t kBootRom[32] = {
    0x62F400, 0x00FFE9,     // $00 START   MOVE #$FFE9,R2   adresse de HSR
    0x61F400, 0x00C000,     // $02         MOVE #$C000,R1   EPROM externe
    0x300000,               // $04         MOVE #0,R0
    0x07E18C,               // $05         MOVE P:(R1),A1   lit P:$C000
    0x200037,               // $06         ROL A            bit 23 → C
    0x0E0009,               // $07         JCC <INLOOP      C=0 : port hôte
    0x0040F9,               // $08         ORI #$40,CCR     L=1 : EPROM
    0x060082, 0x00001B,     // $09 INLOOP  DO #512,_LOOP1
    0x0E6012,               // $0B         JLC <_HOSTLD
    0x060380, 0x000010,     // $0C         DO #3,_LOOP2
    0x07D98A,               // $0E         MOVE P:(R1)+,A2
    0x0608A0,               // $0F         REP #8
    0x200022,               // $10         ASR A
    0x0C001B,               // $11         JMP <_STORE
    0x0AA020,               // $12 _HOSTLD BSET #0,X:$FFE0  PBC : port B = HI
    0x0AA983, 0x000017,     // $13 _LBLA   JCLR #3,X:$FFE9,_LBLB  HF0 ?
    0x00008C,               // $15         ENDDO
    0x0C001C,               // $16         JMP <_BOOTEND
    0x0A6280, 0x000013,     // $17 _LBLB   JCLR #0,X:(R2),_LBLA   HRDF ?
    0x54F000, 0x00FFEB,     // $19         MOVE X:$FFEB,A1  HRX
    0x07588C,               // $1B _STORE  MOVE A1,P:(R0)+
    0x0502BA,               // $1C _BOOTEND MOVEC #2,OMR
    0x0000B9,               // $1D         ANDI #$0,CCR
    0x0C0000,               // $1E         JMP <$0
    0x000000,               // $1F         [F] non listé
};

}  // namespace dsp56k

namespace {

const char dsp_inter_priority_list[32] = {
	DSP_INTER_ILLEGAL, DSP_INTER_TRACE, DSP_INTER_SWI, DSP_INTER_IRQA,					/* 0 */
	DSP_INTER_IRQB, DSP_INTER_HOST_COMMAND, DSP_INTER_SSI_TRX_DATA_E, DSP_INTER_SSI_RCV_DATA,		/* 4 */
	DSP_INTER_SCI_RCV_DATA_E, DSP_INTER_SSI_TRX_DATA, DSP_INTER_SCI_TRX_DATA, DSP_INTER_SCI_RCV_DATA,	/* 8 */
	DSP_INTER_SCI_IDLE_LINE, DSP_INTER_SCI_TIMER, DSP_PRIORITY_LIST_EXIT, DSP_INTER_STACK_ERROR,		/* 12 */
	DSP_INTER_HOST_TRX_DATA, DSP_INTER_SSI_RCV_DATA_E, DSP_INTER_HOST_RCV_DATA, 0,				/* 16 */
	0, 0, 0, 0,												/* 20 */
	0, 0, 0, 0,												/* 24 */
	0, 0, 0, DSP_INTER_NMI,											/* 28 */
};

const int registers_mask[64] = {
	0, 0, 0, 0,
	24, 24, 24, 24,
	24, 24, 8, 8,
	24, 24, 24, 24,

	16, 16, 16, 16,
	16, 16, 16, 16,
	16, 16, 16, 16,
	16, 16, 16, 16,

	16, 16, 16, 16,
	16, 16, 16, 16,
	0, 0, 0, 0,
	0, 0, 0, 0,

	0, 0, 0, 0,
	0, 0, 0, 0,
	0, 16, 8, 6,
	16, 16, 16, 16
};

// Mode d'exploitation relu sur MODB:MODA à la sortie de reset.
// [B] SG § 2.3.11.1 (broches 123 et 121) : MODA/IRQA « tied high », MODB/IRQB « tied
// to reset ». [B] DS p. 24 du PDF, « AC Electrical Characteristics - Reset, Stop, Mode
// Select and Interrupt Timing », lignes 14-15 : « Mode Select Setup Time » 100 ns min.
// avant la remontée de RESET, « Mode Select Hold Time » 0 ns. MODB
// suit donc RESET et vaut 0 pendant toute la fenêtre d'échantillonnage : MB:MA = 01,
// mode 1 « Special Bootstrap » (UM tableau 3-2, p. 3-9).
// [D] Hatari dsp_core.c:604 @ a03cd7c3 pose OMR = $02 (mode 2) et simule le
// chargement ; le grade B l'emporte.
constexpr uint32_t kFalconResetMode = 1;

}  // namespace

// =============================================================================
//  Reset
// =============================================================================

// [F] Contenu des RAM à la mise sous tension : indéterminé sur le silicium (SRAM).
// À mesurer sur Falcon : lire X/Y externes avant toute écriture DSP après dix
// démarrages à froid, puis comparer à un reset sans coupure.
// Tout est mis à zéro pour le déterminisme. Conséquence visible : P:$C000 (= RAM
// externe $4000 sur le Falcon) a son bit 23 à 0, d'où un bootstrap par le port hôte.
// [B] Schémas Falcon030 rév. A f. 13 et rév. L f. 14 (SG p. PDF 168), lus sur image : sur la
// machine ce choix ne dépend pas de la RAM. La bascule U40, mise à 1 par XDSPRESET, tient E1
// des SRAM haut jusqu'à la première écriture du 68030 au port hôte ; R176 (39 kΩ à la masse)
// tire alors D23 à 0 (cf. extRam).
void Dsp56001::Core::powerOnClear() {
    S = State{};
    S.run = uint8_t(Run::Reset);
}

// Entrée dans l'état reset (broche RESET active).
// [B] UM § 8.3 « Reset Processing State », p. 8-27 : 1) périphériques remis à zéro,
// 2) Mn = $FFFF, 3) IPR = 0, 4) BCR = $FFFF, 5) SP = 0, 6) S, T, LF et CCR effacés,
// masque I1:I0 mis à 1, 7) DE, SD et le bit de strobe de l'OMR effacés. Les autres
// registres (Rn, Nn, X, Y, A, B, LA, LC, contenu de la pile) ne sont pas cités : ils
// gardent leur valeur.
// [D] Hatari dsp_core_reset() (dsp_core.c:586-660 @ a03cd7c3) efface TOUS les
// registres et laisse SR = 0, donc les interruptions démasquées au niveau 0 : le
// grade B l'emporte (un programme qui n'abaisse pas le masque ne doit pas être
// interrompu).
void Dsp56001::Core::hardwareReset() {
    int i;

	/* Registers */
	for (i=0;i<8;i++) {
		S.registers[DSP_REG_M0+i]=0x00ffff;
	}
	S.registers[DSP_REG_SP] = 0;
	dsp_compute_ssh_ssl();
	S.registers[DSP_REG_SR] = (1<<DSP_SR_I0)|(1<<DSP_SR_I1);
	S.registers[DSP_REG_OMR] = 0;
	S.loop_rep = 0;
	S.pc_on_rep = 0;
	S.sramOff = 1;   // [B] SG C303062-001 schéma rév. L f. 14, U40 (cf. extRam)

	/* Interruptions */
	S.interrupt_state = DSP_INTERRUPT_NONE;
	S.interrupt_instr_fetch = -1;
	S.interrupt_save_pc = -1;
	S.interrupt_pipeline_count = 0;
	S.interrupt_IplToRaise = 0;
	memset(S.interrupt_mask_level, 0, sizeof(S.interrupt_mask_level));
	S.interrupt_status = 0;
	S.interrupt_mask = (DSP_INTER_IRQA_MASK|DSP_INTER_IRQB_MASK);
	S.interrupt_enable = 0;
	S.interrupt_edgetriggered_mask = DSP_INTER_EDGE_MASK;

	/* Périphériques : registres de contrôle effacés ([B] UM tableaux 8-7 à 8-11,
	   p. 8-32 à 8-35, colonne « HW Reset »). Les registres de données (HRX, HTX,
	   RX, TX, RX/TX du port hôte côté 68030, PBD, PCD) ne changent pas. */
	const uint32_t pbd = S.periph[DSP_SPACE_X][DSP_PBD];
	const uint32_t pcd = S.periph[DSP_SPACE_X][DSP_PCD];
	memset(S.periph, 0, sizeof(S.periph));
	S.periph[DSP_SPACE_X][DSP_PBD] = pbd;
	S.periph[DSP_SPACE_X][DSP_PCD] = pcd;

	/* host port init, dsp side */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR]=(1<<DSP_HOST_HSR_HTDE);
	dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, 1);

	/* host port init, cpu side */
	S.hostport[CPU_HOST_ICR] = 0x0;
	S.hostport[CPU_HOST_CVR] = 0x12;
	S.hostport[CPU_HOST_ISR] = (1<<CPU_HOST_ISR_TRDY)|(1<<CPU_HOST_ISR_TXDE);
	S.hostport[CPU_HOST_IVR] = 0x0f;
	S.hostport[CPU_HOST_RX0] = 0x0;

	/* host port init, hreq */
	dsp_host_interrupt(0);

	/* SSI registers */
	S.ssi.waitFrameTX = 1;
	S.ssi.waitFrameRX = 1;
	S.ssi.dspPlay_handshakeMode_frame = 0;
	S.ssi.intNext = kSciNever;
	S.ssi.intSlot = S.ssi.intWord = 0;
	dsp_core_ssi_configure(DSP_SSI_CRA, 0);
	dsp_core_ssi_configure(DSP_SSI_CRB, 0);
	ssiResetFlags();

	/* SCI : SCR et SCCR à 0, SSR = $000003 (TRNE et TDRE), [B] UM tableau 8-10, p. 8-34,
	   et tableau 11-1 p. 11-27 (Dsp56001Sci.cpp). */
	sciReset(true);

	/* Other hardware registers */
	S.periph[DSP_SPACE_X][DSP_IPR]=0;
	S.periph[DSP_SPACE_X][DSP_BCR]=0xffff;

	/* AGU pipeline reset */
	for (i=0; i<2; i++) {
		S.agu_pipeline_reg[i] = 0;
		S.agu_pipeline_val[i] = 0;
	}

	S.bootMapped = 0;
	S.bootMapTarget = 0;
	S.bootMapDelay = 0;
	S.run = uint8_t(Run::Reset);
}

// Sortie de l'état reset : [B] UM § 8.3 p. 8-27, points 9 et 10 — MB:MA chargés depuis
// les broches, exécution à $0000 (à $E000 en mode 2 seulement). En mode 1, [B] UM
// § 3.3.5.2 p. 3-10 : la ROM de bootstrap est projetée sur P:$0000.
void Dsp56001::Core::leaveReset() {
    S.registers[DSP_REG_OMR] = (S.registers[DSP_REG_OMR] & ~3u) | kFalconResetMode;
    S.bootMapped = (kFalconResetMode == 1);
    S.bootMapTarget = S.bootMapped;
    S.bootMapDelay = 0;
    S.pc = (kFalconResetMode == 2) ? 0xe000 : 0x0000;
    S.run = uint8_t(Run::Normal);
}

// =============================================================================
//  Exécution
// =============================================================================

// Un pas : une instruction en état normal, le réveil d'un WAIT, sinon rien.
// Rend les cycles consommés (0 = rien à exécuter).
unsigned Dsp56001::Core::stepOne() {
    switch (Run(S.run)) {
    case Run::Normal:
        if (traceLeft && S.cycles >= traceFrom) {
            --traceLeft;
            std::fprintf(stderr, "DSP %llu P:%04X %06X %06X SR=%04X HSR=%02X ISR=%02X A=%02X:%06X:%06X B=%02X:%06X:%06X X0=%06X R0=%04X\n",
                         (unsigned long long)S.cycles, S.pc, peek_memory(DSP_SPACE_P, S.pc),
                         peek_memory(DSP_SPACE_P, uint16_t(S.pc + 1)), S.registers[DSP_REG_SR],
                         S.periph[DSP_SPACE_X][DSP_HOST_HSR], S.hostport[CPU_HOST_ISR],
                         S.registers[DSP_REG_A2], S.registers[DSP_REG_A1], S.registers[DSP_REG_A0],
                         S.registers[DSP_REG_B2], S.registers[DSP_REG_B1], S.registers[DSP_REG_B0],
                         S.registers[DSP_REG_X0], S.registers[DSP_REG_R0]);
        }
        dsp56k_execute_instruction();
        return S.instr_cycle;
    case Run::Wait:
        // [B] UM § 8.4 p. 8-36/8-37, fig. 8-15 : une interruption démasquée fait
        // sortir de WAIT ; ses deux mots de vecteur passent dans le pipeline, puis
        // l'instruction qui suit WAIT. On arme l'interruption et on joue tout de suite
        // les deux étapes de préchargement du modèle de Hatari.
        if (!interruptPending()) return 0;
        S.run = uint8_t(Run::Normal);
        if (S.interrupt_state != DSP_INTERRUPT_DISABLED) {
            dsp_postexecute_interrupts();               // arme (compte 5)
        }
        while (S.interrupt_state == DSP_INTERRUPT_DISABLED && S.interrupt_pipeline_count > 3) {
            const auto before = S.interrupt_pipeline_count;
            dsp_postexecute_interrupts();               // 5 → 4, puis saut au vecteur
            // Sous REP (WAIT cible d'un REP, interruption déjà armée), l'appel rend la main
            // sans rien avancer : la boucle ne finissait jamais et gelait l'émulateur. Le
            // préchargement reprend alors aux instructions suivantes, comme hors de WAIT.
            if (S.interrupt_pipeline_count == before) break;
        }
        // [F] Durée de la sortie de WAIT : la fig. 8-15 la dit variable ; deux cycles.
        // À mesurer sur Falcon : délai entre l’IRQ hôte et une impulsion sur port C
        // au vecteur, avec WAIT puis une boucle de NOP, mêmes priorités.
        return 2;
    case Run::Stop:
    case Run::Reset:
        return 0;
    }
    return 0;
}

// Une interruption serait-elle acceptée maintenant ? Même sélection que
// dsp_postexecute_interrupts(), sans effet de bord.
bool Dsp56001::Core::interruptPending() const {
    if (S.interrupt_state == DSP_INTERRUPT_DISABLED) return true;
    if (S.interrupt_status & DSP_INTER_NMI_MASK) return true;
    const uint32_t inter = S.interrupt_status & S.interrupt_enable & S.interrupt_mask;
    if (!inter) return false;
    const int ipl_sr = (S.registers[DSP_REG_SR]>>DSP_SR_I0) & BITMASK(2);
    for (int i = 2; i >= ipl_sr; i--) {
        if (inter & S.interrupt_mask_level[i]) return true;
    }
    return false;
}

static bool isPeripheralBitJump(uint32_t opcode)
{
    return (opcode & 0xfec080) == 0x0a8080; // JCLR, JSET, JSCLR, JSSET en adressage pp
}

void Dsp56001::Core::dsp56k_execute_instruction()
{
	uint32_t value;

	/* NeoST : remappage différé de la ROM de bootstrap après une écriture de
	   l'OMR (voir omrChanged). */
	if (S.bootMapDelay && --S.bootMapDelay == 0) {
		S.bootMapped = S.bootMapTarget;
	}

	/* Initialise the number of access to the external memory for this instruction */
	/* for cycles counting */
	S.access_to_ext_memory = 0;

	/* Init the indirect AGU move instruction flag */
	S.agu_move_indirect_instr = 0;

	/* Trace Interrupt at end of instruction? */
	if (S.registers[DSP_REG_SR] & (1<<DSP_SR_T)) {
		dsp_set_interrupt(DSP_INTER_TRACE, 1);
	}

	/* Decode and execute current instruction */
	S.cur_inst = read_memory_p(S.pc);

	/* Initialize instruction size and cycle counter */
	S.cur_inst_len = 1;
	S.instr_cycle = 2;

    // [B] DSP56000/56001 UM §8.2.3 : si le premier mot du vecteur prend la
    // place de l'extension d'une instruction, celle-ci est abandonnée, puis
    // relue au retour. Au dernier préchargement avant le vecteur (étape 4),
    // les sauts sur bit périphérique JCLR/JSET/JSCLR/JSSET attendent tous
    // leur destination en P:PC+1. Ne pas encore lire le périphérique (HRX
    // notamment se vide à la lecture), ni avancer le PC ou la boucle DO.
    if (S.interrupt_state == DSP_INTERRUPT_DISABLED && S.interrupt_pipeline_count == 4 &&
        !S.loop_rep && isPeripheralBitJump(S.cur_inst)) {
        dsp_postexecute_interrupts();
        return;
    }

	if (S.cur_inst < 0x100000) {
		value = (S.cur_inst >> 11) & (BITMASK(6) << 3);
		value += (S.cur_inst >> 5) & BITMASK(3);
		(this->*opcodes8h[value])();
	} else {
		/* Do parallel move read */
		(this->*opcodes_parmove[(S.cur_inst>>20) & BITMASK(4)])();
	}

	/* Add the waitstate due to external memory access */
	/* (2 extra cycles per extra access to the external memory after the first one */
	if (S.access_to_ext_memory != 0) {
		value  = (S.access_to_ext_memory >> DSP_SPACE_X) & 1;
		value += (S.access_to_ext_memory >> DSP_SPACE_Y) & 1;
		value += (S.access_to_ext_memory >> DSP_SPACE_P) & 1;
		value += (S.access_to_ext_memory & kExtIo) ? 1 : 0;

		if (value > 1)
			S.instr_cycle += (value - 1) * 2;

		/* NeoST : états d'attente programmés dans le BCR (X:$FFFE). [B] UM § 9.2.2
		   p. 9-12 et fig. 9-10 : quatre champs de 4 bits, X externe (bits 15-12),
		   Y externe (11-8), P externe (7-4), E/S externes (3-0) ; « each wait state adds
		   one-half instruction cycle to each memory access », soit un cycle de
		   l'oscillateur ; « On processor RESET, the BCR is preset to all ones ».
		   [B] annexe A, tableau A-14 p. A-232 : +wx, +wy, +wp par accès externe.
		   [A] Falcon030 d'Anima, DSPPROBE (Atari-Forum et F030MXDRV @ 2a740695) : BCR à $FFFF,
		   17 cycles par mot en P, X et Y externes, 2 en P interne ; 2 partout à $0000. NeoST donne
		   les huit mêmes coûts (docs/ATARI_FORUM_MESURES.md § DSP56001 et SSI).
		   [F] Un accès compté par espace et par instruction (access_to_ext_memory ne
		   compte pas les accès). E/S externes (wio, bits 3-0) : [B] UM § 3.2.2 p. 3-2, « The
		   off-chip peripheral registers should be mapped into the top 64 locations
		   ($FFC0-$FFFF) » de Y, X:$FFC0-$FFFF étant interne (§ 3.2.1, fig. 3-1 « NOT available
		   externally ») ; tableau A-14 note 1, « wio = external I/O memory access wait
		   states » : un accès à Y:$FFC0-$FFFF paie wio et compte comme un accès externe.
		   [B] Schéma rév. A, feuille 13 : ni DS ni A15 ne vont aux SRAM, A14 y est remplacé
		   par X/Y hors de P ; déduit : Y:$FFC0-$FFFF y tombe sur Y:$3FC0-$3FFF, ce que fait NeoST depuis
		   le 2026-12-26. TOS 4.04
		   met BCR à 0 dans ses chargeurs ([C] cinq « movep #0,x:$fffe », 08F4BE 000000,
		   de $E4AA99 à $E4ABC5) : seul un programme qui écrit BCR, ou qui tourne avant ce
		   chargeur (Dsp_ExecBoot), le voit. Hatari n'en tient pas compte. */
		const uint32_t bcr = S.periph[DSP_SPACE_X][DSP_BCR];
		if (bcr) {
			if (S.access_to_ext_memory & (1 << DSP_SPACE_X)) S.instr_cycle += (bcr >> 12) & 15;
			if (S.access_to_ext_memory & (1 << DSP_SPACE_Y)) S.instr_cycle += (bcr >> 8) & 15;
			if (S.access_to_ext_memory & (1 << DSP_SPACE_P)) S.instr_cycle += (bcr >> 4) & 15;
			if (S.access_to_ext_memory & kExtIo) S.instr_cycle += bcr & 15;
		}
	}

	/* Process the AGU pipeline */
	S.agu_pipeline_reg[0] = 0;

	if (S.agu_pipeline_reg[1] != 0 ) {
		S.agu_pipeline_reg[0] = S.agu_pipeline_reg[1];
		S.agu_pipeline_val[0] = S.agu_pipeline_val[1];
		S.agu_pipeline_reg[1] = 0;
	}

	/* Process the PC */
	/* NeoST (performance) : hors REP et hors boucle DO, dsp_postexecute_update_pc()
	   se réduit à « pc += cur_inst_len » ; l'appel hors ligne est réservé aux deux cas
	   qui ont du travail. Même résultat, état compris (A/B par --state-hash-every). */
	if (S.loop_rep) {
		dsp_postexecute_update_pc();
	} else {
		/* Hors REP : la suite de dsp_postexecute_update_pc(), en ligne. Seule la
		   dernière instruction d'une boucle DO appelle le traitement hors ligne. */
		S.pc += S.cur_inst_len;
		if ((S.registers[DSP_REG_SR] & (1<<DSP_SR_LF)) &&
		    S.pc == S.registers[DSP_REG_LA] + 1) {
			dsp_postexecute_do_end();
		}
	}

	/* NeoST : après STOP ou WAIT, les interruptions sont prises au réveil
	   (stepOne), pas ici. */
	if (S.run != uint8_t(Run::Normal)) {
		return;
	}

	/* Process Interrupts */
	/* NeoST (performance) : hors pipeline d'interruption (état DISABLED), sans NMI ni
	   interruption à la fois levée, autorisée et démasquée, dsp_postexecute_interrupts()
	   rend la main sans rien toucher : on ne l'appelle pas. */
	if (S.interrupt_state == DSP_INTERRUPT_DISABLED ||
	    (S.interrupt_status & (DSP_INTER_NMI_MASK | (S.interrupt_enable & S.interrupt_mask)))) {
		dsp_postexecute_interrupts();
	}
}

/**********************************
 *	Update the PC
**********************************/

void Dsp56001::Core::dsp_postexecute_update_pc()
{
	/* When running a REP, PC must stay on the current instruction */
	if (S.loop_rep) {
		/* Is PC on the instruction to repeat ? */
		if (S.pc_on_rep==0) {
			--S.registers[DSP_REG_LC];
			S.registers[DSP_REG_LC] &= BITMASK(16);

			if (S.registers[DSP_REG_LC] > 0) {
				S.cur_inst_len = 0;	/* Stay on this instruction */
			} else {
				S.loop_rep = 0;
				S.registers[DSP_REG_LC] = S.registers[DSP_REG_LCSAVE];
			}
		} else {
			/* Init LC at right value */
			if (S.registers[DSP_REG_LC] == 0) {
				S.registers[DSP_REG_LC] = 0x010000;
			}
			S.pc_on_rep = 0;
		}
	}

	/* Normal execution, go to next instruction */
	S.pc += S.cur_inst_len;

	/* When running a DO loop, we test the end of loop with the */
	/* updated PC, pointing to last instruction of the loop */
	if (S.registers[DSP_REG_SR] & (1<<DSP_SR_LF)) {

		/* Did we execute the last instruction in loop ? */
		if (S.pc == S.registers[DSP_REG_LA] + 1) {
			dsp_postexecute_do_end();
		}
	}
}

/* NeoST : fin d'itération d'une boucle DO (PC sur LA + 1), sortie de
   dsp_postexecute_update_pc() pour que le cas courant reste en ligne. */
void Dsp56001::Core::dsp_postexecute_do_end()
{
	if (S.registers[DSP_REG_LC] == 1) {
		/* end of the loop */
		uint32_t saved_pc, saved_sr;

		dsp_stack_pop(&saved_pc, &saved_sr);
		S.registers[DSP_REG_SR] &= 0x7fff;
		S.registers[DSP_REG_SR] |= saved_sr & (1<<DSP_SR_LF);
		dsp_stack_pop(&S.registers[DSP_REG_LA], &S.registers[DSP_REG_LC]);
	} else {
		/* Loop one more time */
		--S.registers[DSP_REG_LC];
		S.registers[DSP_REG_LC] &= BITMASK(16);
		S.pc = S.registers[DSP_REG_SSH];
	}
}


/**********************************
 *	Interrupts
**********************************/

/* Set the status of an interrupt */
void Dsp56001::Core::dsp_set_interrupt(uint32_t intr, uint32_t set)
{
	if (set)
		S.interrupt_status |= (1u<<intr);
	else
		S.interrupt_status &= ~(1u<<intr);
}

/* Mask or unmask an interrupt */
void Dsp56001::Core::dsp_set_interrupt_mask(uint32_t intr, uint32_t set)
{
	if (set)
		S.interrupt_mask |= (1u<<intr);
	else
		S.interrupt_mask &= ~(1u<<intr);
}

void Dsp56001::Core::dsp_setInterruptIPL(uint32_t value)
{
	uint32_t ipl_irqa, ipl_irqb, ipl_hi, ipl_ssi, ipl_sci;

	ipl_irqa = (value & 3);
	ipl_irqb = ((value >> 3) & 3);
	ipl_hi  = ((value >> 10) & 3);
	ipl_ssi = ((value >> 12) & 3);
	ipl_sci = ((value >> 14) & 3);

	/* Reset all masks */
	S.interrupt_enable = 0;
	S.interrupt_mask_level[0] = 0;
	S.interrupt_mask_level[1] = 0;
	S.interrupt_mask_level[2] = 0;
	S.interrupt_edgetriggered_mask = DSP_INTER_EDGE_MASK;

    /* Set masks to programmed values */
	if (ipl_irqa) {
		S.interrupt_enable |= DSP_INTER_IRQA_MASK;
		S.interrupt_mask_level[ipl_irqa-1] |= DSP_INTER_IRQA_MASK;
	}
	if (ipl_irqb) {
		S.interrupt_enable |= DSP_INTER_IRQB_MASK;
		S.interrupt_mask_level[ipl_irqb-1] |= DSP_INTER_IRQB_MASK;
	}
	if (ipl_hi) {
		S.interrupt_enable |= DSP_INTER_HOST_MASK;
		S.interrupt_mask_level[ipl_hi-1] |= DSP_INTER_HOST_MASK;
	}
	if (ipl_ssi) {
		S.interrupt_enable |= DSP_INTER_SSI_MASK;
		S.interrupt_mask_level[ipl_ssi-1] |= DSP_INTER_SSI_MASK;
	}
	if (ipl_sci) {
		S.interrupt_enable |= DSP_INTER_SCI_MASK;
		S.interrupt_mask_level[ipl_sci-1] |= DSP_INTER_SCI_MASK;
	}

	/* Add IRQA, IRQB as edge triggered, if configured */
	if (value & 0x04) {
		S.interrupt_edgetriggered_mask |= DSP_INTER_IRQA_MASK;
	}
	if (value & 0x20) {
		S.interrupt_edgetriggered_mask |= DSP_INTER_IRQB_MASK;
	}
}

static bool isJumpForLongInterrupt(uint32_t instr)
{
	return ((instr & 0xfff000) == 0x0d0000) || ((instr & 0xffc0ff) == 0x0bc080) ||		/* JSR pattern */
	       ((instr & 0xfff000) == 0x0c0000) || ((instr & 0xffc0ff) == 0x0ac080);		/* JMP pattern */
}

void Dsp56001::Core::dsp_postexecute_interrupts()
{
	int i;
	uint32_t interrupt, inter;
	uint32_t priority_list_start;
	uint32_t instr;
	int32_t ipl_sr;


	/* REP is not interruptible */
	if (S.loop_rep) {
		return;
	}

	/* A fast interrupt can not be interrupted. */
	if (S.interrupt_state == DSP_INTERRUPT_DISABLED) {

		switch (S.interrupt_pipeline_count) {
			case 5:
				S.interrupt_pipeline_count --;
				// [B] DSP56000/56001 UM (1990), § 8.2.3 et fig. 8-6 : le
				// deuxième mot du saut occupe la deuxième prélecture normale.
				// Le saut se termine avant le vecteur, avec son PC cible si pris.
				// Retarder le vecteur d'une instruction de plus fausse le débit
				// du port hôte, notamment dans les boucles d'attente de Lockup.
				if (!isPeripheralBitJump(S.cur_inst)) return;
				[[fallthrough]];
			case 4:
				/* Prefetch interrupt instruction 1 */
				S.interrupt_save_pc = S.pc;
				S.pc = S.interrupt_instr_fetch;

				/* is it a LONG interrupt ? */

				/* Extract from Motorola doc
				   A long interrupt is formed if one of the interrupt instructions fetched is a JSR instruction.
				   The PC is immediately released, the SR and the PC are saved in the stack, and the jump instruction
				   controls where the next instruction is fetched from. While either an unconditional jump or
				   conditional jump can be used to form a long interrupt, they do not store the PC on the stack;
				   therefore, there is no return path.
				*/

				instr = read_memory_p(S.interrupt_instr_fetch);
				// JSR or JMP ?
				if (isJumpForLongInterrupt(instr)) {
					S.interrupt_state = DSP_INTERRUPT_LONG;
					dsp_stack_push(S.interrupt_save_pc, S.registers[DSP_REG_SR], 0);
					S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_LF)|(1<<DSP_SR_T)  |
											(1<<DSP_SR_S1)|(1<<DSP_SR_S0) |
											(1<<DSP_SR_I0)|(1<<DSP_SR_I1));
					S.registers[DSP_REG_SR] |= S.interrupt_IplToRaise<<DSP_SR_I0;
				}
				S.interrupt_pipeline_count --;
				return;
			case 3:
				/* Prefetch interrupt instruction 2, if first one was single word */
				if (S.pc == S.interrupt_instr_fetch+1) {
					instr = read_memory_p(S.pc);
					if (isJumpForLongInterrupt(instr)) {
						S.interrupt_state = DSP_INTERRUPT_LONG;
						dsp_stack_push(S.interrupt_save_pc, S.registers[DSP_REG_SR], 0);
						S.registers[DSP_REG_SR] &= BITMASK(16)-((1<<DSP_SR_LF)|(1<<DSP_SR_T)  |
												(1<<DSP_SR_S1)|(1<<DSP_SR_S0) |
												(1<<DSP_SR_I0)|(1<<DSP_SR_I1));
						S.registers[DSP_REG_SR] |= S.interrupt_IplToRaise<<DSP_SR_I0;
					}
					S.interrupt_pipeline_count --;
					return;
				}
				S.interrupt_pipeline_count --;
				/* First instruction was 2 word. Fall through */
				[[fallthrough]];
			case 2:
				/* 1 instruction executed after interrupt */
				/* before re enable interrupts */
				/* Was it a FAST interrupt ? */
				if (S.pc == S.interrupt_instr_fetch+2) {
					S.pc = S.interrupt_save_pc;
				}
				S.interrupt_pipeline_count --;
				return;
			case 1:
				/* Last instruction executed after interrupt */
				/* before re enable interrupts */
				S.interrupt_pipeline_count --;
				return;
			case 0:
				/* Re enable interrupts */
				/* All 6 instruction are done, Interrupts can be enabled again */
				S.interrupt_save_pc = -1;
				S.interrupt_instr_fetch = -1;
				S.interrupt_state = DSP_INTERRUPT_NONE;
				break;
		}
	}

	/* See if there is an interrupt pending */
	if (S.interrupt_status & DSP_INTER_NMI_MASK) {
		interrupt = S.interrupt_status & DSP_INTER_NMI_MASK;
		S.interrupt_IplToRaise = 3;
		priority_list_start = DSP_INTER_RESET;
	} else {
		interrupt = 0;
		inter = S.interrupt_status & S.interrupt_enable & S.interrupt_mask;

		/* If there is no enabled interrupt, stop here */
		if (!inter) {
			return;
		}

		/* Find out the interrupt priority level */
		ipl_sr = (S.registers[DSP_REG_SR]>>DSP_SR_I0) & BITMASK(2);
		for (i = 2; i >= ipl_sr; i--) {
			if (inter & S.interrupt_mask_level[i]) {
				S.interrupt_IplToRaise = i+1;
				interrupt = inter & S.interrupt_mask_level[i];
				break;
			}
		}
		priority_list_start = DSP_INTER_IRQA;
	}

	/* If there is no unmasked interrupt, stop here */
	if (!interrupt) {
		return;
	}

	/* Find out which interrupt is pending, using priorities */
	for (i = priority_list_start; i != DSP_PRIORITY_LIST_EXIT; i = dsp_inter_priority_list[i]) {
		if (interrupt & (1u<<i)) {
			interrupt = i;
			break;
		}
	}

	/* Auto-release edge triggered interrupts (IRQB simplified for NeXT) */
	if ((1u<<interrupt) & (S.interrupt_edgetriggered_mask|DSP_INTER_IRQB_MASK)) {
		dsp_set_interrupt(interrupt, 0);
	}

	/* Host command interrupt */
	if (interrupt == DSP_INTER_HOST_COMMAND) {
		interrupt = S.hostport[CPU_HOST_CVR] & BITMASK(5);

		/* Clear HC and HCP interrupt */
		S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= 0xff - (1<<DSP_HOST_HSR_HCP);
		S.hostport[CPU_HOST_CVR] &= 0xff - (1<<CPU_HOST_CVR_HC);
	}

	/* Set variables for interrupt routine */
	S.interrupt_pipeline_count = 5;
	S.interrupt_state = DSP_INTERRUPT_DISABLED;

	/* Set the interrupt vector */
	S.interrupt_instr_fetch = interrupt * 2;
}

/**********************************
 *	Read/Write memory functions
 **********************************/

// Plan mémoire du Falcon : 32 Ki mots de RAM externe sans état d'attente ; P couvre les
// 32 Ki mots, X et Y en voient chacun 16 Ki, X dans la moitié haute. [B] Developer
// Documentation Hardware.25 et schéma rév. A feuille 13 (cf. DSP_RAMSIZE, Dsp56001Core.hpp) ;
// [D] Hatari dsp_cpu.c:21-66 @ a03cd7c3, idem.
//
// NeoST : en mode 1, [B] UM § 3.3.5.2 p. 3-10, point 2 — les lectures de P:$0000-$01FF
// viennent de la ROM de bootstrap (seuls les bits 4-0 de l'adresse comptent), les
// écritures vont à la RAM programme.
uint32_t Dsp56001::Core::read_memory_p(uint16_t address)
{
	/* Internal RAM ? */
	if (address < 0x200) {
		if (S.bootMapped) {
			return kBootRom[address & 0x1f];
		}
		return S.ramint[DSP_SPACE_P][address] & BITMASK(24);
	}

	/* Access to the external P memory */
	S.access_to_ext_memory |= 1 << DSP_SPACE_P;

	/* External RAM, mask address to available ram size */
	return extRam(address & (DSP_RAMSIZE-1));
}

// SRAM externe du Falcon, adresse déjà repliée sur 32 K mots.
// [B] Falcon030 Service Guide C303062-001, schéma rév. L f. 14 (rév. A f. 13) : la bascule U40, armée par
//     XDSPRESET, tient E1 des trois SRAM haut jusqu'à la première écriture du 68030 au port hôte. D23 est tiré
//     à la masse par R176 (39 kΩ) : le bootstrap lit donc 0 au bit 23 de P:$C000, qui choisit le port hôte,
//     même si un programme y a laissé un 1. [F] Bits 22-0 : bus flottant ; la RAM y est rendue faute de mesure.
//     À mesurer sur Falcon : sonder D22..D0 au premier accès P:$C000 sous XDSPRESET relâché, avant HRX.
// [B] Mêmes feuilles : ni DS ni A15 ne vont aux SRAM, A14 y est remplacé par X/Y. Déduction, non mesurée :
//     Y:$FFC0-$FFFF tombe dans la SRAM, en Y:$3FC0-$3FFF. [D] Hatari en fait 64 registres à part
//     (dsp_cpu.c @ a03cd7c3).
uint32_t Dsp56001::Core::extRam(uint32_t address) const
{
	return S.ramext[address] & (S.sramOff ? 0x7fffffu : 0xffffffu);
}

uint32_t Dsp56001::Core::read_memory(int space, uint16_t address)
{
	uint32_t value;

	/* Program memory space ? */
	if (space == DSP_SPACE_P) {
		return read_memory_p(address);
	}

	/* Internal RAM ? */
	if (address < 0x100) {
		return S.ramint[space][address] & BITMASK(24);
	}

	/* Internal ROM ? */
	if (address < 0x200) {
		if (S.registers[DSP_REG_OMR] & (1<<DSP_OMR_DE)) {
			return (space == DSP_SPACE_X ? kXRom : kYRom)[address - 0x100];
		}
	}

	/* Peripheral address ? */
	if (address >= 0xffc0) {
		if (space == DSP_SPACE_Y) {
			S.access_to_ext_memory |= kExtIo;   /* NeoST : E/S externes (wio) */
			return extRam(address & 0x3fff);
		}
		value = S.periph[space][address-0xffc0] & BITMASK(24);
		if (space == DSP_SPACE_X) {
			if (address >= 0xffc0+DSP_SSI_CRA && address <= 0xffc0+DSP_SSI_RX)
				ssiClearSeqAccess(address - 0xffc0, false);
			if (address == 0xffc0+DSP_HOST_HRX) {
				++effects;
				value = S.dsp_host_rtx;
				if (hostTraceLeft) traceHostWord("HRX", value, S.cycles);
				dsp_core_hostport_dspread();
			}
			else if (address == 0xffc0+DSP_SSI_RX) {
				++effects;
				value = dsp_core_ssi_readRX();
			}
			else if (address == 0xffc0+DSP_SSI_SR) {
				value = ssiReadSr();
			}
			else if (address == 0xffc0+DSP_SCI_SSR || (address >= 0xfff3 && address <= 0xfff6)) {
				value = sciRead(address - 0xffc0);
			}
		}
		return value;
	}

	/* Access to external memory */
	S.access_to_ext_memory |= 1 << space;

	/* Falcon: External X or Y RAM access */
	address &= (DSP_RAMSIZE>>1) - 1;

	if (space == DSP_SPACE_X) {
		/* Map X to upper 16K of matching space in Y,P */
		address |= DSP_RAMSIZE>>1;
	}

	/* Falcon: External RAM, finally map X,Y to P */
	return extRam(address & (DSP_RAMSIZE-1));
}

// Lecture sans effet de bord (débogueur, tests) : reprend read_memory_disasm de
// Hatari (dsp_cpu.c:1216-1253).
uint32_t Dsp56001::Core::peek_memory(int space, uint16_t address) const
{
	if (space == DSP_SPACE_P) {
		if (address < 0x200) {
			return S.bootMapped ? kBootRom[address & 0x1f]
			                    : S.ramint[DSP_SPACE_P][address] & BITMASK(24);
		}
		return extRam(address & (DSP_RAMSIZE-1));
	}
	if (address < 0x100) {
		return S.ramint[space][address] & BITMASK(24);
	}
	if ((S.registers[DSP_REG_OMR] & (1<<DSP_OMR_DE)) && (address < 0x200)) {
		return (space == DSP_SPACE_X ? kXRom : kYRom)[address - 0x100];
	}
	if (address >= 0xffc0) {
		if ((space == DSP_SPACE_X) && (address == 0xffc0+DSP_HOST_HTX)) {
			return S.dsp_host_htx;
		}
		if ((space == DSP_SPACE_X) && (address == 0xffc0+DSP_SSI_TX)) {
			return S.ssi.transmit_value & 0xffffff;
		}
		if ((space == DSP_SPACE_X) && (address == 0xffc0+DSP_SCI_SSR || (address >= 0xfff3 && address <= 0xfff6))) {
			return sciPeek(address - 0xffc0);
		}
		if (space == DSP_SPACE_Y) return extRam(address & 0x3fff);
		return S.periph[space][address-0xffc0] & BITMASK(24);
	}
	address &= (DSP_RAMSIZE>>1) - 1;
	if (space == DSP_SPACE_X) {
		address |= DSP_RAMSIZE>>1;
	}
	return extRam(address & (DSP_RAMSIZE-1));
}

void Dsp56001::Core::write_memory(int space, uint16_t address, uint32_t value)
{
	++effects;
	value &= BITMASK(24);

	/* Peripheral address ? */
	if (address >= 0xffc0) {
		if (space == DSP_SPACE_X) {
			switch(address-0xffc0) {
				case DSP_HOST_HTX:
					S.dsp_host_htx = value;
					dsp_core_hostport_dspwrite();
					break;
				case DSP_HOST_HCR:
					S.periph[DSP_SPACE_X][DSP_HOST_HCR] = value & 0x1f;
					/* Set HF3 and HF2 accordingly on the host side */
					S.hostport[CPU_HOST_ISR] &=
						BITMASK(8)-((1<<CPU_HOST_ISR_HF3)|(1<<CPU_HOST_ISR_HF2));
					S.hostport[CPU_HOST_ISR] |=
						S.periph[DSP_SPACE_X][DSP_HOST_HCR] & ((1<<CPU_HOST_ISR_HF3)|(1<<CPU_HOST_ISR_HF2));
					/* Handle interrupt mask */
					dsp_set_interrupt_mask(DSP_INTER_HOST_RCV_DATA, S.periph[DSP_SPACE_X][DSP_HOST_HCR]&(1<<DSP_HOST_HCR_HRIE));
					dsp_set_interrupt_mask(DSP_INTER_HOST_TRX_DATA, S.periph[DSP_SPACE_X][DSP_HOST_HCR]&(1<<DSP_HOST_HCR_HTIE));
					dsp_set_interrupt_mask(DSP_INTER_HOST_COMMAND, S.periph[DSP_SPACE_X][DSP_HOST_HCR]&(1<<DSP_HOST_HCR_HCIE));
					break;
				case DSP_HOST_HSR:
					/* Read only */
					break;
				case DSP_SSI_CRA:
					ssiClearSeqAccess(DSP_SSI_CRA, true);
					S.periph[DSP_SPACE_X][address-0xffc0] = value;
					dsp_core_ssi_configure(address-0xffc0, value);
					break;
				case DSP_SSI_CRB:
					ssiClearSeqAccess(DSP_SSI_CRB, true);
					S.periph[DSP_SPACE_X][address-0xffc0] = value;
					dsp_core_ssi_configure(address-0xffc0, value);
					dsp_set_interrupt_mask(DSP_INTER_SSI_RCV_DATA_E, S.periph[DSP_SPACE_X][DSP_SSI_CRB]&(1<<DSP_SSI_CRB_RIE));
					dsp_set_interrupt_mask(DSP_INTER_SSI_RCV_DATA, S.periph[DSP_SPACE_X][DSP_SSI_CRB]&(1<<DSP_SSI_CRB_RIE));
					dsp_set_interrupt_mask(DSP_INTER_SSI_TRX_DATA_E, S.periph[DSP_SPACE_X][DSP_SSI_CRB]&(1<<DSP_SSI_CRB_TIE));
					dsp_set_interrupt_mask(DSP_INTER_SSI_TRX_DATA, S.periph[DSP_SPACE_X][DSP_SSI_CRB]&(1<<DSP_SSI_CRB_TIE));
					break;
				case DSP_SSI_TSR:
					ssiClearSeqAccess(DSP_SSI_TSR, true);
					dsp_core_ssi_writeTSR();
					break;
				case DSP_SSI_TX:
					ssiClearSeqAccess(DSP_SSI_TX, true);
					dsp_core_ssi_writeTX(value);
					break;
				case DSP_IPR:
					S.periph[DSP_SPACE_X][DSP_IPR] = value;
					dsp_setInterruptIPL(value);
					break;
				case DSP_PCD:
					S.periph[DSP_SPACE_X][DSP_PCD] = value;
					dsp_core_setPortCDataRegister(value);
					break;
				case DSP_PBC: {
					/* NeoST : [D] Hatari dsp_cpu.c:1381-1388 @ a03cd7c3 prend ici les masques
					   d'interruption du SCI dans PBC ; ils sont dans SCR, bits 10-13 ([B] UM
					   § 11.2.2.1.9-12). Corrigé : cf. Dsp56001Sci.cpp, sciIrq. */
					// [B] UM 1990 § 10.1 p. 10-2 et § 10.2.2.5 p. 10-15.
					const bool active = S.periph[DSP_SPACE_X][DSP_PBC] & 1;
					S.periph[DSP_SPACE_X][DSP_PBC] = value & 1;
					if (active && !(value & 1)) hostIndividualReset();
					break;
				}
				case DSP_PCC: {
					/* Bits 0-2 : broches du SCI ; tous à 0, reset individuel ([B] UM
					   § 11.2.3 p. 11-25). */
					const uint32_t old = S.periph[DSP_SPACE_X][DSP_PCC];
					S.periph[DSP_SPACE_X][DSP_PCC] = value;
					sciPccChanged(old);
					ssiPccChanged(old);
					break;
				}
				case DSP_BCR:
					/* [B] UM fig. 9-10 : registre de 16 bits. */
					S.periph[DSP_SPACE_X][DSP_BCR] = value & 0xffff;
					break;
				case DSP_SCI_SCR: case DSP_SCI_SSR: case DSP_SCI_SCCR:
				case 0x33: case 0x34: case 0x35: case 0x36:
					sciWrite(int(address - 0xffc0), value);
					break;
				default:
					S.periph[DSP_SPACE_X][address-0xffc0] = value;
					break;
			}
			return;
		}
		else if (space == DSP_SPACE_Y) {
			S.access_to_ext_memory |= kExtIo;   /* NeoST : E/S externes (wio) */
			if (!S.sramOff) S.ramext[address & 0x3fff] = value;
			return;
		}
	}

	/* Internal RAM ? */
	if (address < 0x100) {
		S.ramint[space][address] = value;
		return;
	}

	/* Internal ROM ? */
	if (address < 0x200) {
		if (space != DSP_SPACE_P) {
			if (S.registers[DSP_REG_OMR] & (1<<DSP_OMR_DE)) {
				/* Can not write to ROM space */
				return;
			}
		}
		else {
			/* Space P RAM */
			S.ramint[DSP_SPACE_P][address] = value;
			return;
		}
	}

	/* Access to external memory */
	S.access_to_ext_memory |= 1 << space;

	/* Access to X, Y or P external RAM */

	if (space != DSP_SPACE_P) {
		address &= (DSP_RAMSIZE>>1) - 1;

		if (space == DSP_SPACE_X) {
			/* Access to the X external RAM */
			/* map X to upper 16K of matching space in Y,P */
			address |= DSP_RAMSIZE>>1;
		}
	}

	/* Falcon: External RAM, map X,Y to P */
	if (S.sramOff) return;
	S.ramext[address & (DSP_RAMSIZE-1)] = value;
}

void Dsp56001::Core::dsp_write_reg(uint32_t numreg, uint32_t value)
{
	uint32_t stack_error;

	switch (numreg) {
		case DSP_REG_A:
			S.registers[DSP_REG_A0] = 0;
			S.registers[DSP_REG_A1] = value & BITMASK(24);
			S.registers[DSP_REG_A2] = value & (1<<23) ? 0xff : 0x0;
			break;
		case DSP_REG_B:
			S.registers[DSP_REG_B0] = 0;
			S.registers[DSP_REG_B1] = value & BITMASK(24);
			S.registers[DSP_REG_B2] = value & (1<<23) ? 0xff : 0x0;
			break;
		case DSP_REG_R0:
		case DSP_REG_R1:
		case DSP_REG_R2:
		case DSP_REG_R3:
		case DSP_REG_R4:
		case DSP_REG_R5:
		case DSP_REG_R6:
		case DSP_REG_R7:
		case DSP_REG_N0:
		case DSP_REG_N1:
		case DSP_REG_N2:
		case DSP_REG_N3:
		case DSP_REG_N4:
		case DSP_REG_N5:
		case DSP_REG_N6:
		case DSP_REG_N7:
		case DSP_REG_M0:
		case DSP_REG_M1:
		case DSP_REG_M2:
		case DSP_REG_M3:
		case DSP_REG_M4:
		case DSP_REG_M5:
		case DSP_REG_M6:
		case DSP_REG_M7:
			/* Indirect move instructions (LUA, MOVEC, MOVEP, Tcc, parallel moves)
			   to registers Rn, Nn, or Mn are delayed by one instruction
			*/
			if (S.agu_move_indirect_instr == 1) {
				S.agu_pipeline_reg[1] = numreg;
				S.agu_pipeline_val[1] = S.registers[numreg];
			}
			S.registers[numreg] = value & BITMASK(16);
			break;
		case DSP_REG_OMR:
			S.registers[DSP_REG_OMR] = value & 0xc7;
			omrChanged();
			break;
		case DSP_REG_SR:
			S.registers[DSP_REG_SR] = value & 0xaf7f;
			break;
		case DSP_REG_SP:
			// NeoST : la pile n'est pas dans SpinKey ; changer SP change la case de la
			// pile que SSH/SSL montrent. Compté comme un effet (saut des boucles).
			++effects;
			stack_error = S.registers[DSP_REG_SP] & (3<<DSP_SP_SE);
			if ((stack_error==0) && (value & (3<<DSP_SP_SE))) {
				/* Stack underflow or overflow detected, raise interrupt */
				dsp_set_interrupt(DSP_INTER_STACK_ERROR, 1);
				S.registers[DSP_REG_SP] = value & (3<<DSP_SP_SE);
				logWarn("Dsp: Stack Overflow or Underflow\n");
			}
			else
				S.registers[DSP_REG_SP] = value & BITMASK(6);
			dsp_compute_ssh_ssl();
			break;
		case DSP_REG_SSH:
			dsp_stack_push(value, 0, 1);
			break;
		case DSP_REG_SSL:
			++effects;	/* NeoST : écrit la pile, hors SpinKey (saut des boucles) */
			numreg = S.registers[DSP_REG_SP] & BITMASK(4);
			if (numreg == 0) {
				value = 0;
			}
			S.stack[1][numreg] = value & BITMASK(16);
			S.registers[DSP_REG_SSL] = value & BITMASK(16);
			break;
		default:
			S.registers[numreg] = value;
			S.registers[numreg] &= BITMASK(registers_mask[numreg]);
			break;
	}
}

// NeoST : une écriture de l'OMR (MOVEC, ANDI, ORI) qui fait entrer en mode 1 ou en
// sortir déplace la ROM de bootstrap après un délai. [B] UM § 3.3.5.2 p. 3-11 et
// § 8.1.1 p. 8-3/8-4 (« Case 3 ») : en sortie, MOVEC #2,OMR ; ANDI #0,CCR ; JMP <$0 —
// le JMP, déjà chargé depuis la ROM, va chercher sa cible dans la RAM ; en entrée,
// MOVEC #1,OMR ; NOP ; JMP <$0 — le JMP vient encore de la RAM. Les deux instructions
// qui suivent l'écriture voient l'ancienne carte, la troisième la nouvelle.
void Dsp56001::Core::omrChanged()
{
	const uint8_t target = (S.registers[DSP_REG_OMR] & 3) == 1;
	const uint8_t current = S.bootMapDelay ? S.bootMapTarget : S.bootMapped;
	if (target != current) {
		S.bootMapTarget = target;
		S.bootMapDelay = 3;
	}
}

/**********************************
 *	Stack push/pop
 **********************************/

void Dsp56001::Core::dsp_stack_push(uint32_t curpc, uint32_t cursr, uint16_t sshOnly)
{
	++effects;
	uint32_t stack_error, underflow, stack;

	stack_error = S.registers[DSP_REG_SP] & (1<<DSP_SP_SE);
	underflow = S.registers[DSP_REG_SP] & (1<<DSP_SP_UF);
	stack = (S.registers[DSP_REG_SP] & BITMASK(4)) + 1;


	if ((stack_error==0) && (stack & (1<<DSP_SP_SE))) {
		/* Stack full, raise interrupt */
		dsp_set_interrupt(DSP_INTER_STACK_ERROR, 1);
		logWarn("Dsp: Stack Overflow\n");
	}

	S.registers[DSP_REG_SP] = (underflow | stack_error | stack) & BITMASK(6);
	stack &= BITMASK(4);

	if (stack) {
		/* SSH part */
		S.stack[0][stack] = curpc & BITMASK(16);
		/* SSL part, if instruction is not like "MOVEC xx, SSH"  */
		if (sshOnly == 0) {
			S.stack[1][stack] = cursr & BITMASK(16);
		}
	} else {
		S.stack[0][0] = 0;
		S.stack[1][0] = 0;
	}

	/* Update SSH and SSL registers */
	S.registers[DSP_REG_SSH] = S.stack[0][stack];
	S.registers[DSP_REG_SSL] = S.stack[1][stack];
}

void Dsp56001::Core::dsp_stack_pop(uint32_t *newpc, uint32_t *newsr)
{
	uint32_t stack_error, underflow, stack;

	stack_error = S.registers[DSP_REG_SP] & (1<<DSP_SP_SE);
	underflow = S.registers[DSP_REG_SP] & (1<<DSP_SP_UF);
	stack = (S.registers[DSP_REG_SP] & BITMASK(4)) - 1;

	if ((stack_error==0) && (stack & (1<<DSP_SP_SE))) {
		/* Stack empty*/
		dsp_set_interrupt(DSP_INTER_STACK_ERROR, 1);
		logWarn("Dsp: Stack underflow\n");
	}

	S.registers[DSP_REG_SP] = (underflow | stack_error | stack) & BITMASK(6);
	stack &= BITMASK(4);
	*newpc = S.registers[DSP_REG_SSH];
	*newsr = S.registers[DSP_REG_SSL];

	S.registers[DSP_REG_SSH] = S.stack[0][stack];
	S.registers[DSP_REG_SSL] = S.stack[1][stack];
}

void Dsp56001::Core::dsp_compute_ssh_ssl()
{
	uint32_t stack;

	stack = S.registers[DSP_REG_SP];
	stack &= BITMASK(4);
	S.registers[DSP_REG_SSH] = S.stack[0][stack];
	S.registers[DSP_REG_SSL] = S.stack[1][stack];
}

// Les avertissements du cœur (pile, adressage modulo, opcode illégal) sont comptés ;
// seuls les premiers sont écrits, en mode verbeux, pour ne pas inonder le journal
// quand un programme DSP boucle sur une faute.
void Dsp56001::Core::logWarn(const char* fmt, ...)
{
	++warnings;
	if (warnings > 16 || !neost::log::verbose()) return;
	char line[160];
	va_list ap;
	va_start(ap, fmt);
	std::vsnprintf(line, sizeof line, fmt, ap);
	va_end(ap);
	neost::log::err("%s", line);
}

/*
	HOST INTERFACE processing
*/

void Dsp56001::Core::dsp_host_interrupt(int set)
{
	const uint8_t level = set ? 1 : 0;
	if (level == S.hreqLine) return;
	S.hreqLine = level;
	if (hreqFn) hreqFn(hreqCtx, level != 0);
}

// [B] DSP56000/DSP56001 UM 1990, tableaux 10-1 et 10-5, p. 10-15 et
// 10-26, colonnes IR et ST. HCR, HF2/3, IVR et les données restent en place.
// STOP neutralise les demandes internes, contrairement au retour en GPIO.
void Dsp56001::Core::hostIndividualReset()
{
    S.periph[DSP_SPACE_X][DSP_HOST_HSR] = 1 << DSP_HOST_HSR_HTDE;
    S.hostport[CPU_HOST_ICR] = 0;
    S.hostport[CPU_HOST_CVR] = 0x12;
    S.hostport[CPU_HOST_ISR] = (S.hostport[CPU_HOST_ISR] & ((1 << CPU_HOST_ISR_HF3) | (1 << CPU_HOST_ISR_HF2)))
                             | (1 << CPU_HOST_ISR_TRDY) | (1 << CPU_HOST_ISR_TXDE);
    dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 0);
    dsp_set_interrupt(DSP_INTER_HOST_COMMAND, 0);
    dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, S.run != uint8_t(Run::Stop));
    dsp_core_hostport_update_hreq();
}

// [B] UM § 10.2.3.4.3 p. 10-23 : TRDY = TXDE et non HRDF.
void Dsp56001::Core::dsp_core_hostport_update_trdy()
{
	int trdy;

	/* Clear/set TRDY bit */
	S.hostport[CPU_HOST_ISR] &= 0xff-(1<<CPU_HOST_ISR_TRDY);
	trdy = (S.hostport[CPU_HOST_ISR]>>CPU_HOST_ISR_TXDE)
		& ~(S.periph[DSP_SPACE_X][DSP_HOST_HSR]>>DSP_HOST_HSR_HRDF);
	S.hostport[CPU_HOST_ISR] |= (trdy & 1)<< CPU_HOST_ISR_TRDY;
}

void Dsp56001::Core::dsp_core_hostport_update_hreq()
{
	// [B] UM tableau 10-2 p. 10-19 : RXDF validé par RREQ, TXDE par TREQ.
	if ((S.hostport[CPU_HOST_ICR] & S.hostport[CPU_HOST_ISR]) & 0x3) {
		S.hostport[CPU_HOST_ISR] |= 1<<CPU_HOST_ISR_HREQ;
		dsp_host_interrupt(1);
	} else {
		S.hostport[CPU_HOST_ISR] &= 0x7f;
		dsp_host_interrupt(0);
	}
}


/* Host port transfer ? (dsp->host) */
void Dsp56001::Core::dsp_core_dsp2host()
{
	/* RXDF = 1 ==> host hasn't read the last value yet */
	if (S.hostport[CPU_HOST_ISR] & (1<<CPU_HOST_ISR_RXDF)) {
		return;
	}

	/* HTDE = 1 ==> nothing to tranfert from DSP port */
	if (S.periph[DSP_SPACE_X][DSP_HOST_HSR] & (1<<DSP_HOST_HSR_HTDE)) {
		return;
	}

	S.hostport[CPU_HOST_RXL] = S.dsp_host_htx;
	S.hostport[CPU_HOST_RXM] = S.dsp_host_htx>>8;
	S.hostport[CPU_HOST_RXH] = S.dsp_host_htx>>16;

	/* Set HTDE bit to say that DSP can write */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= 1<<DSP_HOST_HSR_HTDE;
	dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, 1);

	/* Set RXDF bit to say that host can read */
	S.hostport[CPU_HOST_ISR] |= 1<<CPU_HOST_ISR_RXDF;
	dsp_core_hostport_update_hreq();
}

// Une lecture HRX est datée au début de l’instruction DSP. Un accès du 68030
// porte la date demandée à runUntil : le DSP peut déjà avoir fini l’instruction
// qui chevauche cette date. Les deux horloges sont exprimées en Tc du DSP.
void Dsp56001::Core::traceHostWord(const char* event, uint32_t value, uint64_t cycle)
{
    if (!hostTraceStarted && S.pc != hostTracePc) return;
    hostTraceStarted = true;
    --hostTraceLeft;
    std::fprintf(stderr, "DSP-HOST %llu %s %06X pc=%04X cursor=%llu TXDE=%u HRDF=%u\n",
                 (unsigned long long)cycle, event, unsigned(value), unsigned(S.pc),
                 (unsigned long long)S.cycles,
                 unsigned((S.hostport[CPU_HOST_ISR] >> CPU_HOST_ISR_TXDE) & 1),
                 unsigned((S.periph[DSP_SPACE_X][DSP_HOST_HSR] >> DSP_HOST_HSR_HRDF) & 1));
}

/* Host port transfer ? (host->dsp) */
void Dsp56001::Core::dsp_core_host2dsp()
{
	/* TXDE = 1 ==> nothing to tranfert from host port */
	if (S.hostport[CPU_HOST_ISR] & (1<<CPU_HOST_ISR_TXDE)) {
		return;
	}

	/* HRDF = 1 ==> DSP hasn't read the last value yet */
	if (S.periph[DSP_SPACE_X][DSP_HOST_HSR] & (1<<DSP_HOST_HSR_HRDF)) {
		return;
	}

	S.dsp_host_rtx = S.hostport[CPU_HOST_TXL];
	S.dsp_host_rtx |= S.hostport[CPU_HOST_TXM]<<8;
	S.dsp_host_rtx |= S.hostport[CPU_HOST_TXH]<<16;

	/* Set HRDF bit to say that DSP can read */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= 1<<DSP_HOST_HSR_HRDF;
	dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 1);

	/* Set TXDE bit to say that host can write */
	S.hostport[CPU_HOST_ISR] |= 1<<CPU_HOST_ISR_TXDE;
	dsp_core_hostport_update_hreq();

	dsp_core_hostport_update_trdy();
}

void Dsp56001::Core::dsp_core_hostport_dspread()
{
	/* Clear HRDF bit to say that DSP has read */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= 0xff-(1<<DSP_HOST_HSR_HRDF);
	dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 0);

	dsp_core_hostport_update_trdy();
	dsp_core_host2dsp();
}

void Dsp56001::Core::dsp_core_hostport_dspwrite()
{
	/* Clear HTDE bit to say that DSP has written */
	S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= 0xff-(1<<DSP_HOST_HSR_HTDE);
	dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, 0);

	dsp_core_dsp2host();
}

// [B] UM § 10.2.3.6 p. 10-25 : seule la lecture de RXL libère le mot.
// Garder sa valeur avant de promouvoir le mot éventuellement en attente dans HTX.
uint8_t Dsp56001::Core::dsp_core_read_host(int addr)
{
	uint8_t value;

	value = S.hostport[addr];
	if (addr == CPU_HOST_TRXL) {
		/* Clear RXDF bit to say that CPU has read */
		S.hostport[CPU_HOST_ISR] &= 0xff-(1<<CPU_HOST_ISR_RXDF);
		dsp_core_dsp2host();
		dsp_core_hostport_update_hreq();
	}
	return value;
}

// NeoST : le chargement simulé de Hatari (dsp_core.c:1085-1090 et 1125-1141 @ a03cd7c3 :
// mots écrits directement en P: tant que `running` vaut 0, démarrage sur HF0 ou au
// 512ᵉ mot) est retiré. La ROM de bootstrap tourne vraiment et lit ces mots par HRX.
void Dsp56001::Core::dsp_core_write_host(int addr, uint8_t value)
{
	switch(addr) {
		case CPU_HOST_ICR: {
			// [B] UM § 10.2.3.2.3 p. 10-19 : le bit 2 se lit à zéro.
			S.hostport[CPU_HOST_ICR]=value & 0xfb;
			/* Set HF1 and HF0 accordingly on the host side */
			S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= 0xff-((1<<DSP_HOST_HSR_HF1)|(1<<DSP_HOST_HSR_HF0));
			S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= S.hostport[CPU_HOST_ICR] & ((1<<DSP_HOST_HSR_HF1)|(1<<DSP_HOST_HSR_HF0));
			// [B] UM § 10.2.2.2.7 et § 10.2.3.4.7 p. 10-14 et 10-24.
			// Les indicateurs décrivent le mode choisi, même sans transfert.
			const bool dma = value & ((1 << CPU_HOST_ICR_HM0) | (1 << CPU_HOST_ICR_HM1));
			auto& hsr = S.periph[DSP_SPACE_X][DSP_HOST_HSR];
			auto& isr = S.hostport[CPU_HOST_ISR];
			hsr = (hsr & ~(1 << DSP_HOST_HSR_DMA)) | (int(dma) << DSP_HOST_HSR_DMA);
			isr = (isr & ~(1 << CPU_HOST_ISR_DMA)) | (int(dma) << CPU_HOST_ISR_DMA);
			// [B] UM tableau 10-4 p. 10-21 : INIT ne vide que les voies
			// sélectionnées. TREQ + RREQ en DMA est illégal. [F] NeoST vide
			// alors les deux voies. À vérifier sur DSP isolé en relevant HSR et
			// ISR après INIT avec les deux files pleines.
			if (S.hostport[CPU_HOST_ICR] & (1<<CPU_HOST_ICR_INIT)) {
				if (S.hostport[CPU_HOST_ICR] & (1<<CPU_HOST_ICR_RREQ)) {
					S.hostport[CPU_HOST_ISR] &= ~(1<<CPU_HOST_ISR_RXDF);
					S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= (1<<DSP_HOST_HSR_HTDE);
					dsp_set_interrupt(DSP_INTER_HOST_TRX_DATA, 1);
				}
				if (S.hostport[CPU_HOST_ICR] & (1<<CPU_HOST_ICR_TREQ)) {
					S.hostport[CPU_HOST_ISR] |= (1<<CPU_HOST_ISR_TXDE);
					S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= ~(1<<DSP_HOST_HSR_HRDF);
					dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 0);
				}
				S.hostport[CPU_HOST_ICR] &= ~(1<<CPU_HOST_ICR_INIT);
				dsp_core_hostport_update_trdy();
			}
			dsp_core_hostport_update_hreq();
			break;
		}
		case CPU_HOST_CVR:
			// [B] UM § 10.2.3.3.1–3 p. 10-22 : HC et les cinq bits de HV.
			S.hostport[CPU_HOST_CVR]=value & 0x9f;
			/* if bit 7=1, host command . HSR(bit HCP) is set*/
			if (value & (1<<7)) {
				S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= (1<<DSP_HOST_HSR_HCP);
				/* Is there an interrupt to send ? */
				dsp_set_interrupt(DSP_INTER_HOST_COMMAND, 1);
			}
			else{
				S.periph[DSP_SPACE_X][DSP_HOST_HSR] &= 0xff - (1<<DSP_HOST_HSR_HCP);
				dsp_set_interrupt(DSP_INTER_HOST_COMMAND, 0);
			}
			break;
		case CPU_HOST_ISR:
		case CPU_HOST_TRX0:
			/* Read only */
			break;
		case CPU_HOST_IVR:
			S.hostport[CPU_HOST_IVR]=value;
			break;
		case CPU_HOST_TRXH:
			if (hostTraceLeft) traceHostWord("TXH", value, hostSyncCycle);
			S.hostport[CPU_HOST_TXH]=value;
			break;
		case CPU_HOST_TRXM:
			if (hostTraceLeft) traceHostWord("TXM", value, hostSyncCycle);
			S.hostport[CPU_HOST_TXM]=value;
			break;
		case CPU_HOST_TRXL:
			/* NeoST, trace : TX encore plein (TXDE à 0) et HRX plein : le mot précédent est
			   écrasé (l'hôte va plus vite que le DSP ne lit). */
			if (traceFrom != ~uint64_t(0) && !(S.hostport[CPU_HOST_ISR] & (1<<CPU_HOST_ISR_TXDE))
			    && (S.periph[DSP_SPACE_X][DSP_HOST_HSR] & (1<<DSP_HOST_HSR_HRDF)))
				std::fprintf(stderr, "DSP %llu host TX overrun at P:%04X\n", (unsigned long long)S.cycles, S.pc);
			if (hostTraceLeft) {
                const uint32_t word = (uint32_t(S.hostport[CPU_HOST_TXH]) << 16)
                                    | (uint32_t(S.hostport[CPU_HOST_TXM]) << 8) | value;
                traceHostWord("TXL", word, hostSyncCycle);
            }
			S.hostport[CPU_HOST_TXL]=value;

			// [B] UM § 10.2.3.4.3 et § 10.2.3.7 p. 10-24/25 : TXL
			// valide les trois octets. Si TRDY est posé, HRX les reçoit aussitôt.
			if (S.hostport[CPU_HOST_ISR] & (1<<CPU_HOST_ISR_TRDY)){
				S.dsp_host_rtx = S.hostport[CPU_HOST_TXL];
				S.dsp_host_rtx |= S.hostport[CPU_HOST_TXM]<<8;
				S.dsp_host_rtx |= S.hostport[CPU_HOST_TXH]<<16;

				/* Set HRDF bit to say that DSP can read */
				S.periph[DSP_SPACE_X][DSP_HOST_HSR] |= 1<<DSP_HOST_HSR_HRDF;
				dsp_set_interrupt(DSP_INTER_HOST_RCV_DATA, 1);
			}
			else{
				/* Clear TXDE to say that CPU has written */
				S.hostport[CPU_HOST_ISR] &= 0xff-(1<<CPU_HOST_ISR_TXDE);
				dsp_core_hostport_update_hreq();
			}
			dsp_core_hostport_update_trdy();
			dsp_core_host2dsp();
			break;
	}
}

/*
	SSI INTERFACE processing
*/

/* Set PortC data register : send a frame order to the DMA in handshake mode */
void Dsp56001::Core::dsp_core_setPortCDataRegister(uint32_t value)
{
	/* if DSP Record is in handshake mode with DMA Play */
	if ((S.periph[DSP_SPACE_X][DSP_PCDDR] & 0x10) == 0x10) {
		if ((value & 0x10) == 0x10) {
			S.ssi.waitFrameRX = 0;
			if (ssiLink) ssiLink->dspSsiPlayRequest();
		}
	}

	/* if DSP Play is in handshake mode with DMA Record, high or low frame sync */
	/* to allow / disable transfer of the data */
	if ((S.periph[DSP_SPACE_X][DSP_PCDDR] & 0x20) == 0x20) {
		if ((value & 0x20) == 0x20) {
			S.ssi.dspPlay_handshakeMode_frame = 1;
			S.ssi.waitFrameTX = 0;
		}
		else {
			S.ssi.dspPlay_handshakeMode_frame = 0;
			if (ssiLink) ssiLink->dspSsiRecordFrame(false);
		}
	}
}

// NeoST : demandes d'interruption du SSI, recalculées des drapeaux à chaque changement.
// [B] DSP56000/DSP56001 User's Manual, Motorola 1990 (extern/datasheets/
// DSP56000_DSP56001_UM_1990.pdf, SHA-256 036102ba…218ae36a), § 11.3.2.2.14-15 p. 11-81
// (PDF 349) : « Transmit data with exceptions […] TIE=1, TDE=1, and TUE=1 ; Transmit data
// without exceptions […] TIE=1, TDE=1, and TUE=0 », de même RIE/RDF/ROE en réception ;
// § 11.3.2.3.5-6 p. 11-82/83 : TUE et ROE « do not cause any interrupts; however, [they]
// cause a change in the interrupt vector ». Les demandes sont des NIVEAUX : § 8.2.5
// p. 8-19/8-20 (PDF 163-164) : « Peripheral interrupt requests that need a read/write
// action to some register do not receive this signal [l'acquittement], and those
// interrupts will remain pending until their registers are read/written ». TIE/RIE
// masquent (interrupt_mask, write_memory de CRB). Une demande montée par TDE déjà posé
// part donc dès que TIE est mis, sans attendre un créneau ; elle bascule d'un vecteur à
// l'autre si ROE/TUE changent pendant qu'elle attend.
// [D] Hatari dsp_core.c:767-771 et 861-865 @ 36a8acf0 lève toujours le vecteur sans
// exception (« hack: DATA_E is replaced by DATA for now, else there's no sound »,
// commit c4fb6dff ; émission depuis 8a0d2212, « Willie's adventure works again » ;
// réception depuis a345e248) et ne pose jamais ROE ni TUE : non retenu.
void Dsp56001::Core::ssiIrq()
{
	const uint32_t sr = S.periph[DSP_SPACE_X][DSP_SSI_SR];
	const bool rdf = (sr >> DSP_SSI_SR_RDF) & 1, roe = (sr >> DSP_SSI_SR_ROE) & 1;
	const bool tde = (sr >> DSP_SSI_SR_TDE) & 1, tue = (sr >> DSP_SSI_SR_TUE) & 1;
	dsp_set_interrupt(DSP_INTER_SSI_RCV_DATA, rdf && !roe);
	dsp_set_interrupt(DSP_INTER_SSI_RCV_DATA_E, rdf && roe);
	dsp_set_interrupt(DSP_INTER_SSI_TRX_DATA, tde && !tue);
	dsp_set_interrupt(DSP_INTER_SSI_TRX_DATA_E, tde && tue);
}

// Reset matériel ou logiciel du SSI : SSISR = TDE seul ([B] UM tableau 8-9 p. 8-33 ;
// ROE et TUE effacés, § 11.3.2.3.5-6), séquences d'effacement oubliées.
void Dsp56001::Core::ssiResetFlags()
{
	S.periph[DSP_SPACE_X][DSP_SSI_SR] = 1<<DSP_SSI_SR_TDE;
	S.ssi.tsrSlot = 0;
	S.ssi.roeArmed = 0;
	S.ssi.tueArmed = 0;
	S.ssi.rxLatch = 0;
	ssiIrq();
}

// Lecture de SSISR par le programme : première moitié des séquences d'effacement.
// [B] UM § 11.3.2.3.5 p. 11-83 : « TUE is also cleared by reading the SSISR with TUE set,
// followed by writing TX or TSR » ; § 11.3.2.3.6 p. 11-83 : « ROE is also cleared by
// reading the SSISR with ROE set, followed by reading the RX » ; § 11.3.6 p. 11-92/93
// (PDF 360-361), même texte ; relu le 2026-12-05 avec § 11.3.2.3.5-6 p. 11-82/83 et le tableau
// 11-8 p. 11-89 : rien sur un accès intercalé. [F] Un autre accès entre les deux moitiés
// rompt-il la séquence ? NeoST la garde jusqu'à la seconde moitié (comme l'effacement de
// OR/PE/FE du SCI, Dsp56001Sci.cpp). Sonde dsp.ssi_clear_sequence_interrupted : un autre
// registre du SSI lu ou écrit entre les deux moitiés (ssiClearSeqAccess). Tranché par un
// programme qui lit SSISR, lit CRB, puis RX, sur un Falcon en débordement.
uint32_t Dsp56001::Core::ssiReadSr()
{
	const uint32_t sr = S.periph[DSP_SPACE_X][DSP_SSI_SR] & 0xff;
	if ((sr >> DSP_SSI_SR_ROE) & 1) {
		if (!S.ssi.roeArmed) { S.ssi.roeArmed = 1; ++effects; }
		roeOther = false;
	}
	if ((sr >> DSP_SSI_SR_TUE) & 1) {
		if (!S.ssi.tueArmed) { S.ssi.tueArmed = 1; ++effects; }
		tueOther = false;
	}
	return sr;
}

// Sonde seulement : accès à un registre du SSI ($FFEC-$FFEF) autre que les deux moitiés
// d'une séquence d'effacement armée (cf. ssiReadSr).
void Dsp56001::Core::ssiClearSeqAccess(uint32_t reg, bool write)
{
	if (S.ssi.roeArmed && !(reg == DSP_SSI_RX && !write) && !(reg == DSP_SSI_SR && !write)) roeOther = true;
	if (S.ssi.tueArmed && !(write && (reg == DSP_SSI_TX || reg == DSP_SSI_TSR)) && !(reg == DSP_SSI_SR && !write))
		tueOther = true;
}

/* SSI set TX register */
void Dsp56001::Core::dsp_core_ssi_writeTX(uint32_t value)
{
	/* Clear SSI TDE bit ; NeoST : TUE aussi si SSISR a été lu avec TUE posé (ssiReadSr). */
	S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_TDE);
	if (S.ssi.tueArmed) {
		if (tueOther) NEOST_F("dsp.ssi_clear_sequence_interrupted");
		S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_TUE);
		S.ssi.tueArmed = 0;
	}
	ssiIrq();

	S.ssi.TX = value;
	S.ssi.tsrSlot = 0;

	/* if DSP Play is in handshake mode with DMA Record, send frame sync */
	/* to allow transfer of the data */
	if (S.ssi.dspPlay_handshakeMode_frame) {
		if (ssiLink) ssiLink->dspSsiRecordFrame(true);
	}
}

/* SSI set TDE register (dummy write) */
void Dsp56001::Core::dsp_core_ssi_writeTSR()
{
	/* Dummy write : Just clear SSI TDE bit (NeoST : et TUE, même séquence que TX) */
	S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_TDE);
	if (S.ssi.tueArmed) {
		if (tueOther) NEOST_F("dsp.ssi_clear_sequence_interrupted");
		S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_TUE);
		S.ssi.tueArmed = 0;
	}
	ssiIrq();
	/* NeoST : [B] UM § 11.3.2.3.13 p. 11-84 : TSR « behaves like an alternative transmit
	   data register, except that, rather than transmitting data, the transmit data pin is in
	   the high-impedance state for that time slot ». Hatari ne fait qu'effacer TDE : le
	   créneau réémettait TX. Consommé par le créneau suivant (dsp_core_ssi_Receive_SCK). */
	S.ssi.tsrSlot = 1;
}

/* SSI get RX register */
uint32_t Dsp56001::Core::dsp_core_ssi_readRX()
{
	/* Clear SSI RDF bit ; NeoST : ROE aussi si SSISR a été lu avec ROE posé (ssiReadSr). */
	S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_RDF);
	if (S.ssi.roeArmed) {
		if (roeOther) NEOST_F("dsp.ssi_clear_sequence_interrupted");
		S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_ROE);
		S.ssi.roeArmed = 0;
	}
	ssiIrq();

	return S.ssi.RX;
}

// Renverse l'ordre des `bits` bits de poids faible de `value`.
static uint32_t reverseBits(uint32_t value, unsigned bits)
{
	uint32_t out = 0;
	for (unsigned i = 0; i < bits; i++) {
		out = (out << 1) | ((value >> i) & 1);
	}
	return out;
}

// NeoST : SHFD. [B] UM § 11.3.2.2.7 p. 11-79 : SHFD = 1 fait sortir et entrer les
// bits poids faible d'abord. Vu du Crossbar, qui sérialise poids fort d'abord, le
// mot de WL bits est retourné. [D] Hatari dsp_core.c:751-759 et 845-852 @ a03cd7c3
// retourne les WL bits de poids FAIBLE du mot déjà cadré à gauche en réception, et
// décale une fois de trop (« temp <<= 1 » après le dernier bit) : un 25ᵉ bit peut
// apparaître dans RX. Corrigé ; seul un programme qui pose SHFD le voit.
void Dsp56001::Core::dsp_core_ssi_Receive_SC0()
{
	uint32_t value;

	/* NeoST : SSI en reset individuel (broches de PCC 3-8 en E/S générales) : aucune
	   activité série ([B] UM § 11.3.5 p. 11-88, cf. ssiIndividualReset). */
	if (!ssiPinsActive()) { S.ssi.rxLatch = 0; reFellInWord = false; return; }

	/* Receive data from crossbar to SSI */
	value = S.ssi.received_value & S.ssi.cra_word_mask;

	/* if bit SHFD in CRB is set, swap received data */
	if (S.ssi.crb_shifter) {
		value = reverseBits(value, S.ssi.cra_word_length);
	}

	/* adjust value to receive size word */
	value <<= (24 - S.ssi.cra_word_length);
	value &= 0xffffff;

	/* NeoST : mot complet dans le registre à décalage de réception.
	   [B] UM § 11.3.2.3.6 p. 11-83 (PDF 351) : ROE « is set when the serial receive shift
	   register is filled and ready to transfer to the receiver data register (RX) and RX is
	   already full (i.e., RDF = 1). The receiver shift register is not transferred to RX » ;
	   § 11.3.7.3.2 p. 11-124 (PDF 392) : « the data in the receiver shift register will not
	   be transferred and will be lost ». Le mot est PERDU, RX garde le mot non lu ; RDF
	   reste posé ; la demande passe au vecteur P:$000E (ssiIrq).
	   [D] Hatari dsp_core.c:763-777 @ 36a8acf0 écrase RX et ne pose pas ROE : non retenu. */
	uint32_t& sr = S.periph[DSP_SPACE_X][DSP_SSI_SR];
	/* NeoST : récepteur en service pour ce mot. [B] UM § 11.3.2.2.13 p. 11-80 (PDF 348) :
	   « When this bit [RE] is cleared, the receiver will be disabled by inhibiting data
	   transfer into RX. If data is being received while this bit is cleared, the remainder of
	   the word will be shifted in and transferred to the SSI receive data register » ; en mode
	   réseau, « clearing RE and setting it again will disable the receiver after reception of
	   the current data word ». Un mot commencé RE posé passe donc même si RE tombe avant sa fin
	   (ssiRxWordStart, appelé par le Crossbar au début de chaque mot en flux continu).
	   [F] RE posé en cours de mot (mode normal ; en réseau l'attente de trame s'applique) : le
	   manuel ne dit rien. Le lire au début aussi (le mot serait perdu) casse Chaos A.D. (DNT
	   Crew : RE posé puis coupé à chaque VBL autour d'un flux DMA → DSP ; trame 6000 bloquée
	   sur l'écran « intel » au lieu du plasma, mesuré le 2026-12-05) : NeoST garde le mot,
	   comme avant. Sonde dsp.ssi_re_set_mid_word ; tranché par une capture de SC0/SRD et de
	   l'écriture de CRB sur un Falcon. Sans début connu (horloge gatée du handshake), RE est
	   lu à la fin du mot. */
	const bool enabled = (S.ssi.crb_re || S.ssi.rxLatch == 2) && S.ssi.waitFrameRX == 0;
	if (S.ssi.rxLatch == 1 && enabled) NEOST_F("dsp.ssi_re_set_mid_word");
	if (enabled) {
		if (sr & (1<<DSP_SSI_SR_RDF)) {
			sr |= 1<<DSP_SSI_SR_ROE;
		} else {
			S.ssi.RX = value;
			/* [B] § 11.3.2.3.8 p. 11-83 : « RDF is set when the contents of the receive
			   shift register are transferred to the receive data register ». */
			sr |= 1<<DSP_SSI_SR_RDF;
		}
	} else {
		/* NeoST : récepteur coupé (RE = 0) ou en attente de trame (mode réseau). [B] UM
		   § 11.3.2.2.13 p. 11-80 (PDF 348) : « the receiver will be disabled by inhibiting
		   data transfer into RX » ; RDF n'est posé que par ce transfert (§ 11.3.2.3.8) :
		   RX, RDF et ROE ne bougent pas. La note « RE does not inhibit RDF or receiver
		   interrupts » se lit comme : effacer RE n'efface ni RDF ni la demande en cours.
		   [D] Hatari dsp_core.c:773-777 @ 36a8acf0 met RX à 0 et pose RDF : non retenu.
		   [F] Horloge gatée (handshake de la lecture DMA → DSP) : le début du mot n'est pas
		   daté, RE est lu à la fin ; un mot dont RE tombe pendant sa réception est perdu ici.
		   Tranché par la date de l'écriture de CRB contre SC0 sur un Falcon en handshake. */
		if (reFellInWord && !S.ssi.rxLatch) NEOST_F("dsp.ssi_re_cleared_mid_word");
	}
	reFellInWord = false;
	S.ssi.rxLatch = 0;
	ssiIrq();
}

// Début d'un mot reçu (flux continu) : RE et l'attente de trame pris à cet instant ; une
// synchro de trame sur ce mot lève l'attente (dsp_core_ssi_Receive_SC1, appelé à la fin du
// mot). Cf. dsp_core_ssi_Receive_SC0.
void Dsp56001::Core::ssiRxWordStart(bool frame)
{
	if (!ssiPinsActive()) { S.ssi.rxLatch = 0; return; }
	S.ssi.rxLatch = (S.ssi.crb_re && (S.ssi.waitFrameRX == 0 || frame)) ? 2 : 1;
}

// NeoST : [B] UM § 11.3.2.2.12-13 p. 11-80 : « When TE is set and a frame sync is
// detected, the transmit portion of the SSI is enabled for that frame » — en mode
// normal comme en mode réseau. [D] Hatari dsp_core.c:788-800 et 811-823 @ a03cd7c3
// ne lève l'attente de trame qu'en mode réseau : en mode normal l'SSI n'émet ni ne
// reçoit jamais. Corrigé : un début de trame lève l'attente dans les deux modes.
void Dsp56001::Core::dsp_core_ssi_Receive_SC1(uint32_t value)
{
	if (!ssiPinsActive()) return;   /* reset individuel : RFS reste à 0 */
	/* SSI runs in network mode ? */
	if (S.ssi.crb_mode) {
		if (value) {
			/* Beginning of a new frame */
			S.periph[DSP_SPACE_X][DSP_SSI_SR] |= (1<<DSP_SSI_SR_RFS);
			S.ssi.waitFrameRX = 0;
		}else{
			S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_RFS);
		}
	}else{
		/* SSI runs in normal mode */
		S.periph[DSP_SPACE_X][DSP_SSI_SR] |= (1<<DSP_SSI_SR_RFS);
		if (value) {
			S.ssi.waitFrameRX = 0;
		}
	}
}

void Dsp56001::Core::dsp_core_ssi_Receive_SC2(uint32_t value)
{
	if (!ssiPinsActive()) return;   /* reset individuel : TFS reste à 0 */
	/* SSI runs in network mode ? */
	if (S.ssi.crb_mode) {
		if (value) {
			/* Beginning of a new frame */
			S.periph[DSP_SPACE_X][DSP_SSI_SR] |= (1<<DSP_SSI_SR_TFS);
			S.ssi.waitFrameTX = 0;
		}else{
			S.periph[DSP_SPACE_X][DSP_SSI_SR] &= 0xff-(1<<DSP_SSI_SR_TFS);
		}
	}else{
		/* SSI runs in normal mode */
		S.periph[DSP_SPACE_X][DSP_SSI_SR] |= (1<<DSP_SSI_SR_TFS);
		if (value) {
			S.ssi.waitFrameTX = 0;
		}
	}
}

void Dsp56001::Core::dsp_core_ssi_Receive_SCK()
{
	uint32_t value;

	value = S.ssi.TX;

	/* NeoST : reset individuel : rien n'est transféré, STD n'est pas une sortie du SSI. */
	if (!ssiPinsActive()) { S.ssi.transmit_value = kSsiHighZ; return; }

	/* Transfer data from SSI to crossbar*/

	/* adjust value to transnmit size word */
	value >>= (24 - S.ssi.cra_word_length);
	value &= S.ssi.cra_word_mask;

	/* if bit SHFD in CRB is set, swap data to transmit */
	if (S.ssi.crb_shifter) {
		value = reverseBits(value, S.ssi.cra_word_length);
	}

	/* Transmit the data */
	uint32_t& sr = S.periph[DSP_SPACE_X][DSP_SSI_SR];
	if (S.ssi.crb_te && S.ssi.waitFrameTX == 0) {
		/* NeoST : début d'un créneau d'émission, TX passe au registre à décalage.
		   Sous-alimentation : [B] UM § 11.3.2.3.5 p. 11-82 (PDF 350) : « TUE is set when the
		   serial transmit shift register is empty (no new data to be transmitted) and a
		   transmit time slot occurs. When a transmit underrun error occurs, the previous
		   data (which is still present in the TX) will be retransmitted » ; § 11.3.7.3.1
		   p. 11-122 (PDF 390) : « Failing to reload TX (or writing to the TSR) before the
		   transmit shift register is finished shifting (empty) will cause a transmitter
		   underrun ». « Pas de donnée nouvelle » = TDE encore posé : ni TX ni TSR écrits
		   depuis le transfert précédent. TX n'a pas bougé : `value` est le mot précédent.
		   Juste après un créneau désactivé par TSR, c'est encore TX qui repart : TSR n'écrit
		   pas TX ([B] § 11.3.2.3.13 p. 11-84 : « TSR is effectively a null data register […]
		   behaves like an alternative transmit data register, except that […] the transmit
		   data pin is in the high-impedance state for that time slot ») et le mot réémis est
		   « still present in the TX » (§ 11.3.2.3.5).
		   Mode à la demande, sans donnée : § 11.3.7.4.1 p. 11-127/128 (PDF 395-396) : « Data
		   transmission that is data driven is enabled by writing data into TX […] transmit
		   and receive underruns are impossible for on-demand transmission and are
		   disabled » : rien ne part, STD reste en haute impédance (kSsiHighZ, lue 0 par la
		   matrice), TDE reste posé. Avant le 2026-12-05, NeoST réémettait TX.
		   [F] Le même paragraphe exige une synchro d'émission interne (« requires that the
		   transmit frame sync be internal (output) ») ; sur le Falcon la matrice tient SC2 :
		   configuration hors du manuel, créneaux de la matrice gardés. Sonde
		   dsp.ssi_on_demand_no_data ; tranché par une capture de STD sur un Falcon. */
		const bool onDemand = S.ssi.crb_mode && S.ssi.cra_frame_rate_divider == 1;
		const bool noData = (sr & (1<<DSP_SSI_SR_TDE)) != 0;
		if (noData) {
			if (!onDemand) {
				sr |= 1<<DSP_SSI_SR_TUE;
			} else {
				NEOST_F("dsp.ssi_on_demand_no_data");
			}
		}
		/* Créneau désactivé par TSR : STD en haute impédance ([B] § 11.3.2.3.13 p. 11-84,
		   kSsiHighZ). */
		S.ssi.transmit_value = (S.ssi.tsrSlot || (onDemand && noData)) ? kSsiHighZ : value;
		S.ssi.tsrSlot = 0;
		/* [B] § 11.3.2.3.7 p. 11-83 : TDE « is set when the contents of the transmit data
		   register are transferred to the transmit shift register ». */
		sr |= 1<<DSP_SSI_SR_TDE;
	} else {
		/* NeoST : émetteur coupé (TE = 0) ou en attente de trame. [B] UM § 11.3.2.2.12
		   p. 11-80 (PDF 348) : « The serial output is three-stated, and any data present in
		   TX will not be transmitted (i.e., data can be written to TX with TE cleared; TDE
		   will be cleared, but data will not be transferred to the transmit shift
		   register) » : rien n'est transféré, TDE ne remonte pas, pas de TUE. STD en haute
		   impédance, lue 0 par la matrice (Crossbar::dspXmitLoad). [D] Hatari
		   dsp_core.c:867-871 @ 36a8acf0 pose TDE à chaque créneau : non retenu. */
		S.ssi.transmit_value = 0;
	}
	ssiIrq();
}


// NeoST : reset individuel du SSI. [B] DSP56000/DSP56001 UM 1990 § 11.3.4-11.3.5 p. 11-88
// (PDF 356) : « During program execution, CC8-CC3 may be cleared, causing the SSI to stop
// serial activity and enter the individual reset state. All status bits of the interface will
// be set to their reset state; however, the contents of CRA and CRB are not affected » ; le
// SSI « will become active only when at least one of the SSI I/O pins is programmed as not
// general-purpose I/O » ; tableau 11-8 p. 11-89, colonne IR : SSISR = TDE seul. Au reset
// matériel PCC vaut 0 : le SSI est en reset individuel jusqu'à ce que le programme pose un
// de ces bits. Déduction : TE et RE déjà posés attendent la synchro de trame suivante, comme
// après leur front montant (§ 11.3.2.2.12-13).
// [D] Hatari dsp_core.c @ 36a8acf0 ignore PCC pour le SSI.
void Dsp56001::Core::ssiIndividualReset()
{
	ssiResetFlags();
	S.ssi.waitFrameTX = 1;
	S.ssi.waitFrameRX = 1;
}

void Dsp56001::Core::ssiPccChanged(uint32_t oldPcc)
{
	const bool was = (oldPcc & 0x1f8) != 0, is = ssiPinsActive();
	if (was && !is) ssiIndividualReset();
	if (was != is) ssiIntSchedule();
}

// Période d'un bit de l'horloge interne, en cycles de l'oscillateur (S.cycles, 32 MHz sur
// le Falcon). [B] UM § 11.3.2.1.1 et 11.3.2.1.4 p. 11-72/76, tableau 11-9 p. 11-92 (PDF 360) :
// « BPS = fosc ÷ (4 × (7(PSR)+1) × (PM+1)) » ; « The maximum internally generated bit clock
// frequency is fosc/4, the minimum […] fosc/4/8/256 ».
uint64_t Dsp56001::Core::ssiBitCycles() const
{
	const uint32_t cra = S.periph[DSP_SPACE_X][DSP_SSI_CRA];
	const uint64_t psr = (cra >> 15) & 1, pm = cra & 0xff;
	return 4 * (7 * psr + 1) * (pm + 1);
}

// NeoST : horloge interne du SSI, quand le DSP en est la source. [B] UM § 11.3.2.2.6 p. 11-79
// (SCKD : « When SCKD is set, the internal clock source becomes the bit clock for the transmit
// shift register and word length divider and is the output on the SCK pin ») ; [B]
// Toolkit (DevDoc 1993-01-25) Hardware.28 (PDF p. 56) : « To use these pins to talk directly
// with the DSP you need to take care to avoid contention with the communication matrix by
// tri-stating the communication matrix outputs through the appropriate OS call », Sound.6
// (dsptristate : « (0) Tristate, (1) Enable »). Le DSP n'est donc maître de son horloge que
// si la matrice ne pilote pas SCK : émission du DSP débranchée ($FF8930 bit 7 = 0). Ses mots
// partent vers le connecteur DSP (rien n'y est branché dans NeoST) ; SRD, tiré à la masse
// ([B] schéma rév. A f. 8, RP3), donne des zéros en réception synchrone.
// Trame : DC + 1 mots de WL bits (§ 11.3.2.1.2-3) ; en mode réseau chaque mot est un créneau,
// en mode normal seul le premier transfère (« In normal mode, this ratio determines the word
// transfer rate »). Synchro de trame d'émission interne si SCD2 = 1 (sortie, § 11.3.2.2.5 p. 11-77) ;
// SCD2 = 0 : SC2 est une entrée que rien ne pilote, aucune trame, TE attend toujours.
// [F] Phase : le premier mot commence un mot après la mise en marche (le vrai diviseur tourne
// sans arrêt) ; tranché par une capture de SCK après l'écriture de CRB sur un Falcon.
// [F] SCKD = 1 avec la matrice branchée : conflit sur SCK (Hardware.28), la matrice est
// gardée ; sonde dsp.ssi_clock_contention.
// [F] Réception asynchrone (SYN = 0) à horloge interne (SCD0 = 1) : non modélisée, sonde
// dsp.ssi_internal_rx_async.
// À vérifier sur Falcon : SYN=0, SCD0=1, matrice débranchée, piloter la synchro
// de réception en entrée et relever la date de RDF par rapport à SC0.
void Dsp56001::Core::ssiIntSchedule()
{
	const bool sckd = S.ssi.crb_src_clock != 0;
	if (sckd && S.ssi.matrixTx && ssiPinsActive()) NEOST_F("dsp.ssi_clock_contention");
	const bool active = sckd && !S.ssi.matrixTx && ssiPinsActive() && S.run != uint8_t(Run::Stop);
	if (!active) {
		S.ssi.intNext = kSciNever;
		S.ssi.intWord = 0;
		S.ssi.intSlot = 0;
		return;
	}
	if (S.ssi.intNext == kSciNever) {
		S.ssi.intNext = S.cycles + uint64_t(S.ssi.cra_word_length) * ssiBitCycles();
		S.ssi.intSlot = 0;
		S.ssi.intWord = 0;
	}
}

void Dsp56001::Core::ssiIntRun()
{
	while (S.ssi.intNext != kSciNever && S.ssi.intNext <= S.cycles) {
		++effects;
		const uint32_t crb = S.periph[DSP_SPACE_X][DSP_SSI_CRB];
		const bool network = S.ssi.crb_mode != 0;
		const bool sync = S.ssi.crb_synchro != 0;
		const bool fsOut = (crb >> 4) & 1;                 // SCD2
		const unsigned slots = S.ssi.cra_frame_rate_divider ? S.ssi.cra_frame_rate_divider : 1;
		const uint64_t word = uint64_t(S.ssi.cra_word_length) * ssiBitCycles();
		// Fin du mot en cours : réception synchrone (horloge et trame de l'émission).
		if (S.ssi.intWord) {
			const bool frame = fsOut && S.ssi.intSlot == 0;
			if (sync && !S.ssi.matrixRx && (network || S.ssi.intSlot == 0)) {
				dsp_core_ssi_Receive_SC1(frame ? 1 : 0);
				S.ssi.received_value = 0;              // SRD tiré à la masse
				dsp_core_ssi_Receive_SC0();
			} else if (!sync && !S.ssi.matrixRx && ((crb >> 2) & 1)) {   // SCD0 : horloge de réception interne
				NEOST_F("dsp.ssi_internal_rx_async");
			}
			S.ssi.intSlot = uint16_t((S.ssi.intSlot + 1) % slots);
		}
		// Début du mot suivant : synchro de trame, transfert de TX.
		const bool frame = fsOut && S.ssi.intSlot == 0;
		if (sync && !S.ssi.matrixRx && (network || S.ssi.intSlot == 0)) ssiRxWordStart(frame);
		if (network || S.ssi.intSlot == 0) {
			dsp_core_ssi_Receive_SC2(frame ? 1 : 0);
			dsp_core_ssi_Receive_SCK();
		}
		S.ssi.intWord = 1;
		S.ssi.intNext += word;
	}
}

/* SSI initialisations and state management */
void Dsp56001::Core::dsp_core_ssi_configure(uint32_t address, uint32_t value)
{
	uint32_t crb_te, crb_re;

	switch (address) {
		case DSP_SSI_CRA:
			S.periph[DSP_SPACE_X][DSP_SSI_CRA] = value;
			/* get word size for transfers */
			switch ((value>>DSP_SSI_CRA_WL0) & 3) {
				case 0:
					S.ssi.cra_word_length = 8;
					S.ssi.cra_word_mask = 0xff;
					break;
				case 1:
					S.ssi.cra_word_length = 12;
					S.ssi.cra_word_mask = 0xfff;
					break;
				case 2:
					S.ssi.cra_word_length = 16;
					S.ssi.cra_word_mask = 0xffff;
					break;
				case 3:
					S.ssi.cra_word_length = 24;
					S.ssi.cra_word_mask = 0xffffff;
					break;
			}

			/* Get the Frame rate divider ( 2 < value <32) */
			S.ssi.cra_frame_rate_divider = ((value >> DSP_SSI_CRA_DC0) & 0x1f)+1;
			break;
		case DSP_SSI_CRB:
			/* NeoST : l'ancien TE/RE est celui de l'état décodé. [D] Hatari
			   dsp_core.c:909-910 @ a03cd7c3 relit periph[CRB], que write_memory_raw
			   (dsp_cpu.c:1360) vient d'écraser : le front de TE/RE n'est jamais vu et
			   l'attente de trame n'est pas réarmée. [B] UM § 11.3.2.2.12-13 p. 11-80 :
			   TE (ou RE) remis à 1 attend le début de la trame suivante. */
			crb_te = S.ssi.crb_te;
			crb_re = S.ssi.crb_re;
			S.periph[DSP_SPACE_X][DSP_SSI_CRB] = value;

			S.ssi.crb_src_clock = (value>>DSP_SSI_CRB_SCKD) & 1;
			S.ssi.crb_shifter   = (value>>DSP_SSI_CRB_SHFD) & 1;
			S.ssi.crb_synchro   = (value>>DSP_SSI_CRB_SYN) & 1;
			S.ssi.crb_mode      = (value>>DSP_SSI_CRB_MOD) & 1;
			S.ssi.crb_te        = (value>>DSP_SSI_CRB_TE) & 1;
			S.ssi.crb_re        = (value>>DSP_SSI_CRB_RE) & 1;
			S.ssi.crb_tie       = (value>>DSP_SSI_CRB_TIE) & 1;
			S.ssi.crb_rie       = (value>>DSP_SSI_CRB_RIE) & 1;

			if (crb_te == 0 && S.ssi.crb_te) {
				S.ssi.waitFrameTX = 1;
			}
			if (crb_re == 0 && S.ssi.crb_re) {
				S.ssi.waitFrameRX = 1;
			}
			if (crb_re && !S.ssi.crb_re) {
				reFellInWord = true;
			}
			break;
	}
	ssiIntSchedule();
}

// =============================================================================
//  Interface publique
// =============================================================================

Dsp56001::Dsp56001() : core_(std::make_unique<Core>()) {
    if (const char* e = neost::env::get("NEOST_DSP_TRACE")) {
        char* end = nullptr;
        core_->traceFrom = std::strtoull(e, &end, 10);
        core_->traceLeft = (end && *end == ':') ? std::strtoull(end + 1, nullptr, 10) : 100000;
    }
    if (const char* e = neost::env::get("NEOST_DSP_HOST_TRACE")) {
        char* end = nullptr;
        const auto pc = std::strtoul(e, &end, 16);
        if (end != e && pc <= 0xffff && *end == ':') {
            const char* count = end + 1;
            const auto limit = std::strtoull(count, &end, 10);
            if (*count >= '0' && *count <= '9' && *end == '\0') {
                core_->hostTracePc = unsigned(pc);
                core_->hostTraceLeft = limit;
            }
        }
    }
    powerOn();
}

Dsp56001::~Dsp56001() = default;

void Dsp56001::powerOn() {
    core_->powerOnClear();
    reset();
}

void Dsp56001::reset() {
    setResetLine(true);
    setResetLine(false);
}

void Dsp56001::setResetLine(bool asserted) {
    Core& c = *core_;
    if (asserted) {
        c.hardwareReset();
    } else if (c.S.run == uint8_t(Run::Reset)) {
        c.leaveReset();
    }
}

Dsp56001::Run Dsp56001::runState() const { return Run(core_->S.run); }

void Dsp56001::Core::spinKey(SpinKey& k) const {
    std::memset(&k, 0, sizeof k);
    std::memcpy(k.registers, S.registers, sizeof k.registers);
    std::memcpy(k.periph, S.periph, sizeof k.periph);
    k.loop_rep = S.loop_rep; k.pc_on_rep = S.pc_on_rep;
    k.interrupt_status = S.interrupt_status; k.interrupt_enable = S.interrupt_enable;
    k.interrupt_mask = S.interrupt_mask;
    std::memcpy(k.interrupt_mask_level, S.interrupt_mask_level, sizeof k.interrupt_mask_level);
    k.interrupt_edgetriggered_mask = S.interrupt_edgetriggered_mask;
    k.pc = S.pc; k.interrupt_state = S.interrupt_state;
    k.interrupt_instr_fetch = S.interrupt_instr_fetch; k.interrupt_save_pc = S.interrupt_save_pc;
    k.interrupt_IplToRaise = S.interrupt_IplToRaise; k.interrupt_pipeline_count = S.interrupt_pipeline_count;
    k.agu_move_indirect_instr = S.agu_move_indirect_instr;
    std::memcpy(k.agu_pipeline_reg, S.agu_pipeline_reg, sizeof k.agu_pipeline_reg);
    std::memcpy(k.agu_pipeline_val, S.agu_pipeline_val, sizeof k.agu_pipeline_val);
    std::memcpy(k.hostport, S.hostport, sizeof k.hostport);
    k.run = S.run; k.bootMapped = S.bootMapped; k.bootMapTarget = S.bootMapTarget;
    k.bootMapDelay = S.bootMapDelay; k.hreqLine = S.hreqLine;
}

// Boucles d'attente. Dans runUntil, rien d'extérieur ne change : le port hôte côté
// 68030 et le SSI ne bougent qu'entre deux appels (l'appelant synchronise le DSP avant
// chaque échange). Si l'interpréteur repasse par le même PC avec le même état (SpinKey)
// sans aucun effet entre-temps (Core::effects inchangé), il répétera exactement la même
// séquence de période P cycles jusqu'au prochain événement extérieur : on avance donc
// le compteur de k périodes entières d'un coup. Le résultat est identique, cycle et
// état compris, à l'exécution pas à pas (vérifié par le selftest) ; c'est ce qui rend
// gratuite l'attente de la ROM de bootstrap ou d'un `jclr #0,x:HSR,*`.
void Dsp56001::runUntil(uint64_t dspCycle) {
    Core& c = *core_;
    c.hostSyncCycle = dspCycle;
    // Instructions entre deux instantanés : grand devant une boucle d'attente (2 à 6
    // instructions), petit devant le coût d'un instantané (~900 octets copiés).
    constexpr unsigned kProbeEvery = 64;
    Core::SpinKey& key = c.spinKeyRef;
    bool haveKey = false;
    uint64_t keyCycles = 0;
    uint32_t keyEffects = 0;
    unsigned countdown = kProbeEvery;
    if (c.bpHit) return;   // arrêt du débogueur : le DSP reste figé (cf. resumeFromBreak)
    while (c.S.cycles < dspCycle) {
        // SCI et horloge interne du SSI : échéances atteintes avant l'instruction.
        if (c.S.cycles >= c.periphNext()) c.periphRun();
        // Un saut de boucle d'attente s'arrête à la prochaine échéance du SCI ou du SSI.
        const uint64_t bound = std::min<uint64_t>(dspCycle, c.periphNext());
        if (c.spinSkip && c.S.run == uint8_t(Run::Normal)) {
            if (haveKey) {
                if (c.effects != keyEffects) {
                    haveKey = false;
                    countdown = kProbeEvery;
                } else if (c.S.pc == key.pc && c.S.cycles > keyCycles) {
                    Core::SpinKey& now = c.spinKeyNow;
                    c.spinKey(now);
                    if (std::memcmp(&now, &key, sizeof now) == 0) {
                        const uint64_t period = c.S.cycles - keyCycles;
                        if (bound > c.S.cycles) {
                            c.S.cycles += (bound - c.S.cycles) / period * period;
                            ++c.spinSkips;
                        }
                    }
                    haveKey = false;
                    countdown = kProbeEvery;
                    if (c.S.cycles >= dspCycle) break;
                }
            } else if (--countdown == 0) {
                c.spinKey(key);
                haveKey = true;
                keyCycles = c.S.cycles;
                keyEffects = c.effects;
            }
        }
        // Point d'arrêt du débogueur (hors état) : un test par instruction, seulement si
        // un point est posé. En WAIT/STOP le PC ne bouge pas : pas de test.
        // La reprise laisse passer l'instruction de l'arrêt une fois (bpSkip), pas une autre
        // (le pas à pas du débogueur a pu déplacer le PC entre-temps).
        if (c.bpCount && c.S.run == uint8_t(Run::Normal)) {
            const bool skip = c.bpSkip && c.S.pc == c.bpHitPc;
            c.bpSkip = false;
            if (!skip && ((c.bpMap[c.S.pc >> 6] >> (c.S.pc & 63)) & 1)) {
                c.bpHit = true;
                c.bpHitPc = uint16_t(c.S.pc);
                return;
            }
        }
        // Exécution normale sans trace : stepOne() n'y ajoute rien, appel direct.
        unsigned n;
        if (c.S.run == uint8_t(Run::Normal) && !c.traceLeft) {
            c.dsp56k_execute_instruction();
            n = c.S.instr_cycle;
        } else {
            n = c.stepOne();
        }
        if (n == 0) {
            // WAIT sans réveil : le temps passe jusqu'à la prochaine échéance du SCI (sa
            // minuterie peut réveiller le cœur). STOP, RESET : jusqu'à la date demandée.
            if (c.S.run == uint8_t(Run::Wait) && c.periphNext() < dspCycle) {
                if (c.periphNext() > c.S.cycles) c.S.cycles = c.periphNext();
                continue;
            }
            c.S.cycles = dspCycle;
            break;
        }
        c.S.cycles += n;
    }
}

unsigned Dsp56001::step() {
    Core& c = *core_;
    if (c.S.cycles >= c.periphNext()) c.periphRun();
    const unsigned n = c.stepOne();
    c.S.cycles += n;
    return n;
}

uint64_t Dsp56001::cycles() const { return core_->S.cycles; }

uint8_t Dsp56001::hostRead8(unsigned reg) { return core_->dsp_core_read_host(int(reg & 7)); }

void Dsp56001::hostWrite8(unsigned reg, uint8_t v) {
    // [B] DSP56000/DSP56001 UM (1990) § 8.3 p. 8-27 : RESET tenu, les périphériques internes
    // sont remis à zéro et leurs broches repassent en E/S générales ; § 10.1 p. 10-1 : le
    // reset matériel met PBC à 0, port B en entrées. Le port hôte n'est donc pas en service :
    // une écriture du 68030 ne l'atteint pas (sans quoi elle survivait ou non au reset selon
    // qu'une écriture du port A du PSG le rejouait). [F] Pendant le reset, le niveau
    // du bus en lecture est inconnu. NeoST rend les valeurs de reset du
    // tableau 8-8. À vérifier sur Falcon en lisant ISR et IVR sous RESET maintenu,
    // après des motifs différents sur le bus, avec observation de DSPDS et DSACK.
    if (core_->S.run == uint8_t(Run::Reset)) return;
    // Vu du 68030, RXH/M/L et TXH/M/L partagent les index 5-7 ; Hatari range les
    // registres d'émission à 9-11 de hostport[] (dsp_core.h:36-49).
    core_->S.sramOff = 0;                // première écriture hôte : U40 rend les SRAM (cf. extRam)
    core_->dsp_core_write_host(int(reg & 7), v);
}

uint8_t Dsp56001::hostPeek8(unsigned reg) const { return core_->S.hostport[reg & 7]; }

bool Dsp56001::hreq() const {
    return (core_->S.hostport[CPU_HOST_ISR] >> CPU_HOST_ISR_HREQ) & 1;
}

uint8_t Dsp56001::interruptVector() const { return core_->S.hostport[CPU_HOST_IVR]; }

void Dsp56001::setHreqListener(void (*fn)(void*, bool), void* ctx) {
    core_->hreqFn = fn;
    core_->hreqCtx = ctx;
}

void Dsp56001::attachSsi(DspSsiLink* link) { core_->ssiLink = link; }
void Dsp56001::ssiRxFrameSync(bool frame) { core_->dsp_core_ssi_Receive_SC1(frame ? 1 : 0); }
void Dsp56001::ssiTxFrameSync(bool frame) { core_->dsp_core_ssi_Receive_SC2(frame ? 1 : 0); }

void Dsp56001::ssiRxWordStart(bool frame) { core_->ssiRxWordStart(frame); }

void Dsp56001::ssiMatrixDrives(bool tx, bool rx) {
    Core& c = *core_;
    if (c.S.ssi.matrixTx == uint16_t(tx) && c.S.ssi.matrixRx == uint16_t(rx)) return;
    c.S.ssi.matrixTx = tx;
    c.S.ssi.matrixRx = rx;
    c.ssiIntSchedule();
}

void Dsp56001::ssiReceive(uint32_t word) {
    core_->S.ssi.received_value = word & 0xffffff;
    core_->dsp_core_ssi_Receive_SC0();
}

unsigned Dsp56001::ssiNetworkSlots() const {
    return core_->S.ssi.crb_mode ? core_->S.ssi.cra_frame_rate_divider : 0u;
}

bool Dsp56001::ssiPlayRequestHeld() const {
    const uint32_t* p = core_->S.periph[DSP_SPACE_X];
    return (p[DSP_PCDDR] & 0x10) && (p[DSP_PCD] & 0x10);
}

uint32_t Dsp56001::ssiTransmit() {
    core_->dsp_core_ssi_Receive_SCK();
    return core_->S.ssi.transmit_value;
}

uint32_t Dsp56001::reg(unsigned index) const { return core_->S.registers[index & 63]; }

void Dsp56001::setReg(unsigned index, uint32_t value) {
    Core& c = *core_;
    index &= 63;
    if (index == DSP_REG_SSH || index == DSP_REG_SSL) {
        c.S.stack[index == DSP_REG_SSH ? 0 : 1][c.S.registers[DSP_REG_SP] & 15] = value & 0xffff;
        c.dsp_compute_ssh_ssl();
        return;
    }
    if (index == DSP_REG_SP) {
        c.S.registers[DSP_REG_SP] = value & 63;
        c.dsp_compute_ssh_ssl();
        return;
    }
    c.S.registers[index] = index == DSP_REG_LCSAVE ? value & 0xffff
                         : value & BITMASK(registers_mask[index] ? registers_mask[index] : 24);
    if (index == DSP_REG_OMR) {
        c.S.bootMapped = (value & 3) == 1;
        c.S.bootMapTarget = c.S.bootMapped;
        c.S.bootMapDelay = 0;
    }
}

uint16_t Dsp56001::pc() const { return core_->S.pc; }
void Dsp56001::setPc(uint16_t pc) { core_->S.pc = pc; }

uint32_t Dsp56001::peek(Space space, uint16_t address) const {
    return core_->peek_memory(int(space), address);
}

void Dsp56001::poke(Space space, uint16_t address, uint32_t value) {
    Core& c = *core_;
    value &= 0xffffff;
    if (space == P) {
        if (address < 0x200) c.S.ramint[DSP_SPACE_P][address] = value;
        else c.S.ramext[address & (DSP_RAMSIZE - 1)] = value;
        return;
    }
    if (address >= 0xffc0 && space == X) {
        c.S.periph[space][address - 0xffc0] = value;
        return;
    }
    if (address < 0x100) {
        c.S.ramint[space][address] = value;
        return;
    }
    uint16_t a = address & ((DSP_RAMSIZE >> 1) - 1);
    if (space == X) a |= DSP_RAMSIZE >> 1;
    c.S.ramext[a] = value;
}

void Dsp56001::skipBootstrap() {
    Core& c = *core_;
    c.S.registers[DSP_REG_OMR] = (c.S.registers[DSP_REG_OMR] & ~3u) | 2;
    c.S.bootMapped = 0;
    c.S.bootMapTarget = 0;
    c.S.bootMapDelay = 0;
    c.S.sramOff = 0;
    c.S.pc = 0;
    c.S.run = uint8_t(Run::Normal);
}

unsigned Dsp56001::warnings() const { return core_->warnings; }
void Dsp56001::setSpinSkip(bool on) { core_->spinSkip = on; }

void Dsp56001::setBreakpoint(uint16_t pc, bool on) {
    Core& c = *core_;
    if (c.bpMap.empty()) c.bpMap.assign(65536 / 64, 0);
    uint64_t& w = c.bpMap[pc >> 6];
    const uint64_t bit = uint64_t{1} << (pc & 63);
    if (bool(w & bit) == on) return;
    w ^= bit;
    if (on) ++c.bpCount; else --c.bpCount;
}
bool Dsp56001::hasBreakpoint(uint16_t pc) const {
    const Core& c = *core_;
    return c.bpCount && ((c.bpMap[pc >> 6] >> (pc & 63)) & 1);
}
void Dsp56001::clearBreakpoints() {
    Core& c = *core_;
    c.bpMap.assign(65536 / 64, 0);
    c.bpCount = 0;
    c.bpHit = c.bpSkip = false;
}
std::vector<uint16_t> Dsp56001::breakpoints() const {
    std::vector<uint16_t> out;
    const Core& c = *core_;
    for (size_t w = 0; w < c.bpMap.size() && out.size() < c.bpCount; ++w)
        for (int b = 0; b < 64; ++b)
            if ((c.bpMap[w] >> b) & 1) out.push_back(uint16_t(w * 64 + size_t(b)));
    return out;
}
bool Dsp56001::breakHit() const { return core_->bpHit; }
uint16_t Dsp56001::breakHitPc() const { return core_->bpHitPc; }
void Dsp56001::resumeFromBreak() {
    Core& c = *core_;
    if (!c.bpHit) return;
    c.bpHit = false;
    c.bpSkip = true;
}
uint64_t Dsp56001::spinSkips() const { return core_->spinSkips; }

void Dsp56001::serialize(StateArchive& ar, bool withSramOff, bool withSciFrame) {
    Core::State& s = core_->S;
    ar(s.instr_cycle); ar(s.pc);
    ar.raw(s.registers, sizeof s.registers);
    ar.raw(s.stack, sizeof s.stack);
    ar.raw(s.ramext, sizeof s.ramext);
    ar.raw(s.ramint, sizeof s.ramint);
    ar.raw(s.periph, sizeof s.periph);
    ar(s.dsp_host_htx); ar(s.dsp_host_rtx);
    ar.raw(s.hostport, sizeof s.hostport);
    Core::Ssi& q = s.ssi;
    ar(q.cra_word_length); ar(q.cra_word_mask); ar(q.cra_frame_rate_divider);
    ar(q.crb_src_clock); ar(q.crb_shifter); ar(q.crb_synchro); ar(q.crb_mode);
    ar(q.crb_te); ar(q.crb_re); ar(q.crb_tie); ar(q.crb_rie);
    ar(q.TX); ar(q.RX); ar(q.transmit_value); ar(q.received_value);
    ar(q.waitFrameTX); ar(q.waitFrameRX); ar(q.dspPlay_handshakeMode_frame);
    ar(q.tsrSlot);                       // v81
    ar.check(q.tsrSlot <= 1, "Dsp56001: SSI TSR slot");
    ar(q.roeArmed); ar(q.tueArmed);      // v85
    ar(q.rxLatch);                       // v86
    ar(q.intNext); ar(q.intSlot); ar(q.intWord); ar(q.matrixTx); ar(q.matrixRx);   // v87
    ar.check(q.roeArmed <= 1 && q.tueArmed <= 1 && q.rxLatch <= 2, "Dsp56001: SSI flags");
    ar.check(q.intSlot < 32 && q.intWord <= 1 && q.matrixTx <= 1 && q.matrixRx <= 1,
             "Dsp56001: SSI internal clock");
    // SCI (v78), placé avant les champs de fin dont les bancs connaissent la position.
    Core::State::Sci& k = s.sci;
    ar(k.anchor); ar(k.timerNext); ar(k.txTdreAt); ar(k.txEndAt); ar(k.rxIdleAt); ar(k.rxQuietFrom);
    ar(k.next);
    ar(k.stx); ar(k.stxAddr); ar(k.srx); ar(k.txKind); ar(k.txShift); ar(k.txShiftAddr);
    ar(k.preamble); ar(k.ssrRead); ar(k.idleArmed);
    if (withSciFrame) {
        ar(k.breakPending); ar(k.rxInFlight); ar(k.rxStartAt);
    } else if (ar.loading()) {
        // Avant v110, le récepteur de banc consultait RE à la fin de la trame.
        k.breakPending = 0;
        k.rxInFlight = (k.txKind == 1 || k.txKind == 3)
                    && (s.periph[DSP_SPACE_X][DSP_SCI_SCR] & 0x100)
                    && !(s.periph[DSP_SPACE_X][DSP_SCI_SCCR] & 0x4000);
        k.rxStartAt = Core::kSciNever;
    }
    ar.check(k.breakPending <= 1 && k.rxInFlight <= 1
             && k.txKind <= (withSciFrame ? 4 : 3) && k.stxAddr <= 1 && k.txShiftAddr <= 1 && k.preamble <= 1
             && k.ssrRead <= 1 && k.idleArmed <= 1, "Dsp56001: SCI flags");
    if (withSramOff) { ar(s.sramOff); ar.check(s.sramOff <= 1, "Dsp56001: SRAM enable latch"); }   // v101
    else if (ar.loading()) s.sramOff = 0;
    ar(s.loop_rep); ar(s.pc_on_rep);
    ar(s.interrupt_state); ar(s.interrupt_instr_fetch); ar(s.interrupt_save_pc);
    ar(s.interrupt_IplToRaise); ar(s.interrupt_pipeline_count);
    ar(s.interrupt_status); ar(s.interrupt_enable); ar(s.interrupt_mask);
    ar.raw(s.interrupt_mask_level, sizeof s.interrupt_mask_level);
    ar(s.interrupt_edgetriggered_mask);
    ar(s.agu_move_indirect_instr);
    ar.raw(s.agu_pipeline_reg, sizeof s.agu_pipeline_reg);
    ar.raw(s.agu_pipeline_val, sizeof s.agu_pipeline_val);
    ar(s.cur_inst_len); ar(s.cur_inst); ar(s.access_to_ext_memory);
    ar(s.run); ar(s.bootMapped); ar(s.bootMapTarget); ar(s.bootMapDelay); ar(s.hreqLine);
    ar(s.cycles);
    {
        // Échéances : absentes, ou à moins de 2^32 cycles devant (la plus longue trame du
        // SCI : 11 bits × 64 × 8 × 4096 Tc), et jamais plus d'une instruction derrière (elles
        // sont servies avant chaque instruction) : une échéance forgée très ancienne ferait
        // rejouer des millions de trames. L'origine du générateur n'est jamais devant.
        constexpr uint64_t never = Core::kSciNever, far = uint64_t(1) << 32;
        auto ok = [&](uint64_t t) { return t == never || (t <= s.cycles + far && t + 65536 >= s.cycles); };
        // Même borne pour l'horloge interne du SSI : ssiIntRun rattrape mot par mot.
        ar.check(ok(q.intNext), "Dsp56001: SSI internal clock schedule");
        ar.check(k.anchor <= s.cycles && ok(k.timerNext) && ok(k.txTdreAt) && ok(k.txEndAt)
                 && ok(k.rxStartAt) && (k.rxStartAt == never || k.rxStartAt < k.txEndAt)
                 && ok(k.rxIdleAt) && k.rxQuietFrom <= s.cycles + far
                 && k.next == std::min({k.timerNext, k.txTdreAt, k.txEndAt, k.rxIdleAt, k.rxStartAt}),
                 "Dsp56001: SCI schedule");
    }
    // Bornes de tout ce qui sert d'index ou de décalage.
    ar.check(s.run <= uint8_t(Run::Reset), "Dsp56001: run state");
    ar.check(s.bootMapped <= 1 && s.bootMapTarget <= 1 && s.bootMapDelay <= 3 && s.hreqLine <= 1,
             "Dsp56001: bootstrap map");
    ar.check(s.registers[DSP_REG_SP] < 64, "Dsp56001: SP");
    ar.check(s.interrupt_state <= DSP_INTERRUPT_LONG && s.interrupt_pipeline_count <= 5
             && s.interrupt_IplToRaise <= 3, "Dsp56001: interrupt state");
    ar.check(q.cra_word_length == 8 || q.cra_word_length == 12 || q.cra_word_length == 16
             || q.cra_word_length == 24, "Dsp56001: SSI word length");
    ar.check(s.agu_pipeline_reg[0] < 64 && s.agu_pipeline_reg[1] < 64, "Dsp56001: AGU pipeline");
    // Sources d'interruption : bits 0-18 et 31 (DSP_INTER_*). Un bit hors domaine échappait
    // à la chaîne de priorité et servait de décalage (1u << masque), indéfini.
    constexpr uint32_t kInterBits = 0x8007FFFFu;
    bool interOk = !(s.interrupt_status & ~kInterBits) && !(s.interrupt_enable & ~kInterBits)
                   && !(s.interrupt_mask & ~kInterBits) && !(s.interrupt_edgetriggered_mask & ~kInterBits);
    for (uint32_t level : s.interrupt_mask_level) interOk = interOk && !(level & ~kInterBits);
    ar.check(interOk, "Dsp56001: interrupt sources out of range");
}
