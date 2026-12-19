/* Banc des lignes DWARF de NeoST (tests/debugger_tools_logic.cpp, tools/run_gui_windows.py) :
   une routine de VBL compilée par m68k-elf-gcc, liée à $30000 ; recette dans build.sh. */
extern int add(int a, int b);

int counter;

void __attribute__((interrupt_handler)) vbl(void)
{
    volatile unsigned short *color0 = (unsigned short *)0xFF8240;
    counter = add(counter, 1);
    *color0 = (unsigned short)counter;
}
