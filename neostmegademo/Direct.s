; Lecteur autonome : réserver le terrain et les trois écrans en BSS.
    section text
    include "systeme.i"
    ifd SHOW
Ecart equ 39936
    else
Ecart equ 32000
    endc
Demarre
    btst #1,$ffff8260.w
    bne.s .mono
    move.l sp,usp
    move.w #$2700,sr
    bsr SauveSysteme
    clr.b $fffffa09.w
    bsr CoupeIkbd
    bclr #3,$fffffa17.w
    move.b #2,$ffff820a.w
    lea $ffff8201.w,a0
    move.l #screen_buffer+255,d0
    clr.b d0
    move.l d0,face
    lsr.l #8,d0
    movep.w d0,0(a0)
    move.l face,d0
    add.l #Ecart,d0
    move.l d0,dos
    add.l #Ecart,d0
    move.l d0,reserve
    jmp Finale
.mono
    rts
StopMusic
    rts
exit
    jsr StopVol
    bsr RendIkbd
    ifd SHOW
    ; L'écran du TOS a porté les illustrations : le rendre vide.
    move.l $44e.w,a0
    move.w #7999,d0
.efface
    clr.l (a0)+
    dbra d0,.efface
    endc
    move.l usp,sp
    bsr RendSysteme
    move.w #$2300,sr
    rts
_patch_music_stop dc.l 0
    include "Kinetic.s"
    section bss
EtatSysteme ds.b 64
face ds.l 1
dos ds.l 1
toile ds.l 1
Bascule ds.w 1
Memoire ds.b 3*376
reserve ds.l 1
piste ds.l 1
courant ds.l 1
ruban ds.l 1
phase ds.w 1
pret ds.w 1
screen_buffer ds.b 3*Ecart+256
black_ticker ds.b 311040
    end
