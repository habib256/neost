/*
 * hatari_stubs.c — le strict nécessaire pour lier dsp_cpu.c et dsp_core.c de Hatari
 * hors de Hatari (banc tools/dsp_lockstep). Traces et débogueur coupés.
 * (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré.
 */
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>

FILE *TraceFile = NULL;
uint64_t LogTraceFlags = 0;
int ExceptionDebugMask = 0;

void Log_Printf(int nType, const char *psFormat, ...) { (void)nType; (void)psFormat; }
void Log_Trace(const char *format, ...) { (void)format; }
void Log_ResetMsgRepeat(void) { }
void DebugUI(int reason) { (void)reason; }

void dsp56k_disasm_init(void) { }
uint16_t dsp56k_disasm(int mode, FILE *fp) { (void)mode; (void)fp; return 1; }
const char *dsp56k_getInstructionText(void) { return ""; }
void dsp56k_disasm_reg_save(void) { }
void dsp56k_disasm_reg_compare(FILE *fp) { (void)fp; }

/* Lien SSI vers le Crossbar : compté par le banc. */
int hatari_sc1_calls = 0;
int hatari_sc2_calls = 0;
uint32_t hatari_sc2_last = 0;
void DSP_SsiTransmit_SC1(void) { hatari_sc1_calls++; }
void DSP_SsiTransmit_SC2(uint32_t frame) { hatari_sc2_calls++; hatari_sc2_last = frame; }
