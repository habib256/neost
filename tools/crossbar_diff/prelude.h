/* prelude.h — remplace les en-têtes de Hatari pour compiler crossbar.c seul (banc
   différentiel tools/crossbar_diff). Chaque nom est l'interface que crossbar.c appelle
   @ a03cd7c3 ; les corps sont dans hatari_side.c. (c) 2026 VERHILLE Arnaud — NeoST. */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LOG_TRACE(...) do { } while (0)
#define LOG_WARN 1
#define TRACE_CROSSBAR 0
static inline void Log_Printf(int level, const char* fmt, ...) { (void)level; (void)fmt; }

extern int nVBLs, nHBL, nAudioFrequency;
typedef struct { int CPU_Freq_Emul; } MACHINECLOCKS;
extern MACHINECLOCKS MachineClocks;

extern uint64_t CyclesGlobalClockCounter;
uint64_t Cycles_GetClockCounterOnWriteAccess(void);

typedef int interrupt_id;
#define INT_CPU_CYCLE 1
#define INTERRUPT_CROSSBAR_25MHZ 1
#define INTERRUPT_CROSSBAR_32MHZ 2
#define INTERRUPT_DMASOUND_MICROWIRE 3
#define INT_CONVERT_FROM_INTERNAL(cyc, type) (cyc)
extern int PendingInterruptCount;
void CycInt_AddRelativeInterrupt(int CycleTime, int CycleType, interrupt_id Handler);
void CycInt_AcknowledgeInterrupt(void);

uint8_t IoMem_ReadByte(uint32_t a);
void IoMem_WriteByte(uint32_t a, uint8_t v);
uint16_t IoMem_ReadWord(uint32_t a);
void IoMem_WriteWord(uint32_t a, uint16_t v);

typedef struct MFP_STRUCT MFP_STRUCT;
extern MFP_STRUCT* pMFP_Main;
#define MFP_GPIP_LINE7 7
#define MFP_GPIP_STATE_HIGH 1
void MFP_GPIP_Set_Line_Input(MFP_STRUCT* m, uint8_t line, uint8_t bit);
void MFP_TimerA_Set_Line_Input(MFP_STRUCT* m, uint8_t bit);

#define AUDIOMIXBUFFER_SIZE 8192
#define AUDIOMIXBUFFER_SIZE_MASK (AUDIOMIXBUFFER_SIZE - 1)
extern int16_t AudioMixBuffer[AUDIOMIXBUFFER_SIZE][2];
void Sound_Update(uint64_t clock);
int Microphone_Start(int freq);

uint16_t STMemory_DMA_ReadWord(uint32_t a);
uint8_t STMemory_DMA_ReadByte(uint32_t a);
void STMemory_DMA_WriteWord(uint32_t a, uint16_t v);
void STMemory_DMA_WriteByte(uint32_t a, uint8_t v);
int DMA_MaskAddressHigh(void);

uint32_t DSP_SsiReadTxValue(void);
void DSP_SsiWriteRxValue(uint32_t value);
void DSP_SsiReceive_SC0(void);
void DSP_SsiReceive_SC1(uint32_t value);
void DSP_SsiReceive_SC2(uint32_t value);
void DSP_SsiReceive_SCK(void);

void DmaSnd_Info(FILE* fp, uint32_t dummy);
bool Config_IsMachineFalcon(void);
void MemorySnapShot_Store(void* p, int n);
