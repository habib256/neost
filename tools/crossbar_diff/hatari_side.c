/* hatari_side.c — crossbar.c de Hatari compilé seul, piloté par le banc
   tools/crossbar_diff. Inclut crossbar.c (copié par build.sh) pour lire son état
   statique : paires écrites dans le tampon DAC, lignes SNDINT/SOUNDINT.
   Horloge : 1 cycle Hatari = 1 unité NeoST (CPU_Freq_Emul = 8 000 000).
   (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de développement, non livré. */
#include "crossbar.c"

int nVBLs, nHBL, nAudioFrequency = 44100;
MACHINECLOCKS MachineClocks = {8000000};
uint64_t CyclesGlobalClockCounter;
int PendingInterruptCount;
MFP_STRUCT* pMFP_Main;
int16_t AudioMixBuffer[AUDIOMIXBUFFER_SIZE][2];

static uint8_t io[0x100];
static uint8_t* ram;
static uint32_t ramSize;
static int64_t now, next25 = INT64_MAX, next32 = INT64_MAX;

uint64_t Cycles_GetClockCounterOnWriteAccess(void) { return (uint64_t)now; }
void CycInt_AddRelativeInterrupt(int c, int t, interrupt_id h) {
    (void)t;
    if (h == INTERRUPT_CROSSBAR_25MHZ) next25 = now + c;
    else if (h == INTERRUPT_CROSSBAR_32MHZ) next32 = now + c;
}
void CycInt_AcknowledgeInterrupt(void) { }
uint8_t IoMem_ReadByte(uint32_t a) { return io[a & 0xff]; }
void IoMem_WriteByte(uint32_t a, uint8_t v) { io[a & 0xff] = v; }
uint16_t IoMem_ReadWord(uint32_t a) { return (uint16_t)(io[a & 0xff] << 8 | io[(a + 1) & 0xff]); }
void IoMem_WriteWord(uint32_t a, uint16_t v) { io[a & 0xff] = (uint8_t)(v >> 8); io[(a + 1) & 0xff] = (uint8_t)v; }

static int sndint = 1, tai = 1, sndEdges, taiEdges;
void MFP_GPIP_Set_Line_Input(MFP_STRUCT* m, uint8_t l, uint8_t b) { (void)m; (void)l; if (b != sndint) { sndint = b; ++sndEdges; } }
void MFP_TimerA_Set_Line_Input(MFP_STRUCT* m, uint8_t b) { (void)m; if (b != tai) { tai = b; ++taiEdges; } }
void Sound_Update(uint64_t c) { (void)c; }
int Microphone_Start(int f) { (void)f; return 0; }
uint16_t STMemory_DMA_ReadWord(uint32_t a) { return a + 1 < ramSize ? (uint16_t)(ram[a] << 8 | ram[a + 1]) : 0xffff; }
uint8_t STMemory_DMA_ReadByte(uint32_t a) { return a < ramSize ? ram[a] : 0xff; }
void STMemory_DMA_WriteWord(uint32_t a, uint16_t v) { if (a + 1 < ramSize) { ram[a] = (uint8_t)(v >> 8); ram[a + 1] = (uint8_t)v; } }
void STMemory_DMA_WriteByte(uint32_t a, uint8_t v) { if (a < ramSize) ram[a] = v; }
int DMA_MaskAddressHigh(void) { return 0xff; }
uint32_t DSP_SsiReadTxValue(void) { return 0; }
void DSP_SsiWriteRxValue(uint32_t v) { (void)v; }
void DSP_SsiReceive_SC0(void) { }
void DSP_SsiReceive_SC1(uint32_t v) { (void)v; }
void DSP_SsiReceive_SC2(uint32_t v) { (void)v; }
void DSP_SsiReceive_SCK(void) { }
void DmaSnd_Info(FILE* fp, uint32_t d) { (void)fp; (void)d; }
bool Config_IsMachineFalcon(void) { return true; }
void MemorySnapShot_Store(void* p, int n) { (void)p; (void)n; }

/* ---- API du banc ---- */
typedef struct { int64_t date; int16_t l, r; } hx_pair;
static hx_pair* pairs;
static int pairCount, pairCap;
static uint32_t lastW;

void hx_init(uint8_t* r, uint32_t n) { ram = r; ramSize = n; }

void hx_reset(void) {
    memset(&crossbar, 0, sizeof crossbar); memset(&dmaPlay, 0, sizeof dmaPlay);
    memset(&dmaRecord, 0, sizeof dmaRecord); memset(&dac, 0, sizeof dac);
    memset(&adc, 0, sizeof adc); memset(&dspXmit, 0, sizeof dspXmit);
    memset(&dspReceive, 0, sizeof dspReceive); memset(io, 0, sizeof io);
    now = 0; next25 = next32 = INT64_MAX;
    sndint = tai = 1; sndEdges = taiEdges = 0;
    Crossbar_Reset(true);
    pairCount = 0;
    lastW = dac.writePosition;
}

static void track(void) {
    while (lastW != dac.writePosition) {
        if (pairCount == pairCap) { pairCap = pairCap ? 2 * pairCap : 4096; pairs = realloc(pairs, (size_t)pairCap * sizeof *pairs); }
        pairs[pairCount].date = now;
        pairs[pairCount].l = dac.buffer_left[lastW];
        pairs[pairCount].r = dac.buffer_right[lastW];
        ++pairCount;
        lastW = (lastW + 1) % DACBUFFER_SIZE;
    }
}

void hx_write8(uint32_t a, uint8_t v) {
    io[a & 0xff] = v;
    switch (a & 0xff) {
        case 0x00: Crossbar_BufferInter_WriteByte(); break;
        case 0x01: Crossbar_DmaCtrlReg_WriteByte(); break;
        case 0x03: Crossbar_FrameStartHigh_WriteByte(); break;
        case 0x05: Crossbar_FrameStartMed_WriteByte(); break;
        case 0x07: Crossbar_FrameStartLow_WriteByte(); break;
        case 0x0f: Crossbar_FrameEndHigh_WriteByte(); break;
        case 0x11: Crossbar_FrameEndMed_WriteByte(); break;
        case 0x13: Crossbar_FrameEndLow_WriteByte(); break;
        case 0x20: Crossbar_DmaTrckCtrl_WriteByte(); break;
        case 0x21: Crossbar_SoundModeCtrl_WriteByte(); break;
        case 0x30: case 0x31: Crossbar_SrcControler_WriteWord(); break;
        case 0x32: case 0x33: Crossbar_DstControler_WriteWord(); break;
        case 0x35: Crossbar_FreqDivInt_WriteByte(); break;
        case 0x36: Crossbar_TrackRecSelect_WriteByte(); break;
        default: break;
    }
    lastW = dac.writePosition;   /* un recalcul d'horloge ne crée pas de paire */
}

void hx_run(int64_t to) {
    for (;;) {
        const int64_t t = next25 < next32 ? next25 : next32;
        if (t > to) break;
        now = t;
        CyclesGlobalClockCounter = (uint64_t)t;
        if (next25 <= next32) { next25 = INT64_MAX; Crossbar_InterruptHandler_25Mhz(); }
        else { next32 = INT64_MAX; Crossbar_InterruptHandler_32Mhz(); }
        track();
    }
    now = to;
}

int hx_pairs(const hx_pair** p) { *p = pairs; return pairCount; }
int hx_snd_edges(void) { return sndEdges; }
int hx_tai_edges(void) { return taiEdges; }
uint8_t hx_ctrl(void) { return io[0x01]; }
