; NeoST Megademo — Kinetic. Les positions et vitesses ont six bits fractionnaires.
NB equ 12
; Taille de Page dans spectacle.c.
PAGE equ 376
; Panorama du lac dans Tables, repris derrière la corniche.
CIEL equ 14528
Finale
    move.w #$2700,sr
    move.l usp,sp
    clr.b $fffffa19.w
    clr.b $fffffa1b.w
    clr.b $fffffa07.w
    jsr StopMusic
    jsr YmSilent
    ifeq CLASSIC
    clr.b $ffff8901.w
    clr.b $ffff8265.w
    endc
    move.b #0,$ffff8260.w
    move.l face,a0
    move.l dos,a1
    move.l reserve,a3
    ifd SHOW
    lea LogoLZ,a0
    lea black_ticker,a1
    bsr Ouvre
    move.l reserve,a3
    move.l face,a0
    move.l dos,a1
    lea black_ticker,a2
    else
    lea Stage,a2
    endc
    move.w #7999,d0
.init
    move.l (a2)+,d1
    move.l d1,(a0)+
    move.l d1,(a1)+
    move.l d1,(a3)+
    dbra d0,.init
    ; Le bandeau reste indépendant des trois tampons 3D pendant le chargement.
    move.l #Texte,ProchaineColonne
    move.l #Matrices,courant
    move.l #black_ticker,piste
    move.l #Balayage,$120.w
    move.l #Vertical,$70.w
    bset #0,$fffffa13.w
    bset #0,$fffffa07.w
    jsr InitVol
    move.l #StopVol,_patch_music_stop
    move.w #$2300,sr
    pea Matrices
ConstruitVol
    pea Orbes
    pea CacheBilles
    pea Relief
    pea black_ticker
    jsr Paysage
    lea 20(sp),sp
; Une page publiée n'empêche pas de commencer la suivante : l'ancienne page
; affichée est libre dès qu'une trame entière a suivi la dernière bascule.
BoucleK
    tst.b pret
    beq.s .dos
    ifd SHOW
    tst.w Demande
    bne.s BoucleK
    ifd PAS
    bra.s BoucleK
    endc
    tst.w Bascule
    beq.s BoucleK
    move.l reserve,d0
    tst.b pret
    bne.s .prend
    else
    bra.s BoucleK
    endc
.dos
    move.l dos,d0
.prend
    move.l d0,toile
    ifd SHOW
    tst.w Demande
    bne Projection
    ifd PAS
    ; Essais : une image toutes les seize trames, à des dates reproductibles.
    move.w Temps,d0
    cmp.w Instant,d0
    beq BoucleK
    and.w #15,d0
    bne BoucleK
    endc
    move.w Temps,Instant
    cmp.w #750,Instant
    bhs.s .suite
    tst.l Progres
    beq.s .suite
    clr.l Progres
    clr.w Rangs
    move.w #3,PagesVille
    move.w #3,PagesForge
    clr.l -(sp)
    bra ConstruitVol
.suite
    cmp.w #750,Instant
    blo Autre
    cmp.w #3000,Instant
    bhs Autre
    endc
    ; L'écran contient la vue d'il y a trois pas. Effacer sa seule emprise.
    move.l toile,a0
    move.l zone0,d0
    move.l zone1,zone0
    move.l zone2,zone1
    move.l courant,a1
    lea 124(a1),a1
    cmp.l #FinMatrices,a1
    bne.s .zone
    lea Matrices,a1
.zone
    move.l 120(a1),zone2
    move.w d0,d7
    swap d0
    adda.w d0,a0
    moveq #0,d0
    moveq #0,d1
    moveq #0,d2
    moveq #0,d3
    moveq #0,d4
    moveq #0,d5
    moveq #0,d6
    move.l d0,a1
    move.l d0,a2
    move.l d0,a3
    move.l d0,a4
    move.l d0,a5
    tst.w zoneInitiale
    beq.s .nettoie
    subq.w #1,zoneInitiale
    move.l toile,a0
    ; Effacer aussi les marges du bandeau, occupées par la photo précédente.
    move.w #7999,d7
.vide
    move.l d0,(a0)+
    dbra d7,.vide
    bra.s .copie
.nettoie
    movem.l d0-d6/a1-a5,-(a0)
    movem.l d0-d6/a1-a5,-(a0)
    lea 256(a0),a0
    dbra d7,.nettoie
.copie
    move.l piste,a0
    move.l toile,a1
    move.w #89,d7
.plan
n set 4
    rept 40
    move.w (a0)+,n(a1)
n set n+8
    endr
    lea 320(a1),a1
    dbra d7,.plan
    cmp.l #black_ticker+201600,a0
    bne.s .avance
    lea black_ticker,a0
.avance
    move.l a0,piste
    lea CacheBilles,a1
    move.l a1,-(sp)
    move.l courant,a0
    move.l a0,-(sp)
    lea 124(a0),a0
    cmp.l #FinMatrices,a0
    bne.s .rotation
    lea Matrices,a0
.rotation
    move.l a0,courant
    move.l a0,-(sp)
    pea Billes
    move.l toile,-(sp)
    jsr Moteur
    lea 20(sp),sp
    ifd SHOW
Publie
    endc
    ; Le vol avance d'un pas par image : le garder à deux trames exactement.
    tst.b pret
    bne.s Publie
    cmp.w #750,Instant
    blo.s .montre
    cmp.w #3000,Instant
    bhs.s .montre
    tst.w Bascule
    beq.s Publie
.montre
    ifd PAS
.date
    move.w Temps,d0
    and.w #15,d0
    cmp.w #14,d0
    blo.s .date
    endc
    st pret
    ifd SHOW
    bra BoucleK
    include "Sequence.s"
    else
    bra BoucleK
    endc

Vertical
    movem.l d0-d7/a0-a6,-(sp)
    clr.b $fffffa1b.w
    ifd SHOW
    tst.w Duree
    bne Rayon
    endc
    movem.l Couleurs,d0-d7
    movem.l d0-d7,$ffff8240.w
    addq.w #2,phase
    and.w #254,phase
    lea Rubans,a0
    add.w phase,a0
    add.w phase,a0
    add.w phase,a0
    move.l a0,ruban
    ifd SHOW
    bsr Horloge
    bne.s .sans
    endc
    move.b #6,$fffffa21.w
    move.b #8,$fffffa1b.w
    bsr Defilement
.sans
    addq.w #1,Bascule
    tst.b pret
    beq.s .son
    clr.w Bascule
    move.l dos,d0
    ; Ne réutiliser un écran qu’après la trame de prise en compte de sa base.
    move.l reserve,dos
    move.l face,reserve
    move.l d0,face
    lsr.l #8,d0
    lea $ffff8201.w,a0
    movep.w d0,0(a0)
    sf pret
    ifd SHOW
    ; La base écrite pendant ce VBL sera visible au VBL suivant.
    clr.w Rideau
    endc
.son
    jsr JoueVol
    btst #0,$fffffc00.w
    beq.s .fin
    move.b $fffffc02.w,d0
    cmp.b #$39,d0
    beq SortieFinale
.fin
    movem.l (sp)+,d0-d7/a0-a6
    rte

SortieFinale
    move.w #$2700,sr
    clr.b $fffffa1b.w
    clr.b $fffffa07.w
    jmp exit

Balayage
    subq.w #1,Palier
    beq BasCouleur
    move.l a0,-(sp)
    move.l ruban,a0
    move.l (a0)+,$ffff8242.w
    move.w (a0)+,$ffff8248.w
    lea 12(a0),a0
    move.l a0,ruban
    move.l (sp)+,a0
    rte

    include "Replay.s"
    include "Bandeau.s"
zoneInitiale dc.w 3
zone0 dc.l 0
zone1 dc.l 0
zone2 dc.l 0
Couleurs
    dc.w $001,$577,$235,$777,$225,$677,$356,$777
    dc.w $102,$204,$416,$625,$742,$764,$776,$777
Billes
    ; Aucune vitesse initiale.
    dc.w -2176,-1856,-1408,0,0,0
    dc.w -2176,-1856,1408,0,0,0
    dc.w -2176,1152,-1408,0,0,0
    dc.w -2176,1152,1408,0,0,0
    dc.w 0,-1856,-1408,0,0,0
    dc.w 0,-1856,1408,0,0,0
    dc.w 0,1152,-1408,0,0,0
    dc.w 0,1152,1408,0,0,0
    dc.w 2176,-1856,-1408,0,0,0
    dc.w 2176,-1856,1408,0,0,0
    dc.w 2176,1152,-1408,0,0,0
    dc.w 2176,1152,1408,0,0,0
    ifd SHOW
Paysage incbin "out/decor.bin"
    else
Paysage incbin "out/land.bin"
    endc
Moteur incbin "out/cube.bin"
    even
    SECTION DATA
Relief incbin "export/land.bin"
    ifd SHOW
LogoLZ incbin "out/title.lz"
    even
FauneLZ incbin "out/faune.lz"
    even
Haut incbin "export/title.bin",640,1920
BasTitre incbin "export/title.bin",27840,800
Tables incbin "export/tables.bin"
Orbes incbin "export/orbs.bin"
Affiche incbin "export/pilote.bin"
Facettes equ black_ticker
    section bss
CubeLZ ds.b 64512
    section data
    even
    else
Stage incbin "export/stage.bin"
Orbes incbin "export/orbs.bin"
    endc
Rubans incbin "export/raster.bin"
Matrices incbin "export/matrices.bin"
    dcb.b 384*(124-40)
FinMatrices
    SECTION TEXT
    ifne CLASSIC
CacheBilles equ black_ticker+201600
    else
    section bss
CacheBilles ds.b 109440
    section text
    endc
