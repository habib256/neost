; Les 142 lignes de route occupent 272640 octets. L'atlas prend la suite
; des tables de décalage. Un modèle à chaque image après la préparation du sol.
AtlasBord equ black_ticker+273728
PrepareBord
    sub.w #142,d0
    cmp.w #15,d0
    bhs .fin
    addq.w #1,Rangs
    lsl.w #3,d0
    lea Modeles,a0
    adda.w d0,a0
    lea Modeles+120,a1
    adda.w (a0)+,a1
    moveq #0,d1
    move.w (a0)+,d1
    lea AtlasBord,a2
    adda.l d1,a2
    move.w (a0)+,d6
    move.w (a0),d7
    moveq #0,d5
.phase
    move.l a1,a0
    move.l a2,a3
    move.w d6,d1
    mulu #6,d1
    adda.w d1,a3
    move.l a3,a4
    adda.w d1,a4
    move.w d6,d4
    subq.w #1,d4
.ligne
    moveq #2,d3
.plan
    move.l (a0)+,d0
    move.w d0,d1
    lsr.l d5,d0
    moveq #16,d2
    sub.w d5,d2
    lsl.w d2,d1

    cmp.w #2,d3
    bne.s .pixels
    not.l d0
    not.w d1
.pixels
    move.w d0,(a3)+
    swap d0
    move.w d0,(a2)+
    cmp.w #3,d7
    bne.s .deux
    move.w d1,(a4)+
.deux
    dbra d3,.plan
    dbra d4,.ligne
    move.l a3,a2
    addq.w #1,d5
    cmp.w #3,d7
    bne.s .suite
    move.l a4,a2
.suite
    cmp.w #16,d5
    blo .phase
.fin
    rts

; Les couples gauche/droite sont indexés en distance dans le monde.
; Les paires vides dégagent la vue à l’approche du sommet.
Station dc.w 0
Quartiers
    ; Le relief et les virages déterminent la succession des motifs.
    ; 0 palmier, 1 panneau NeoST, 2 chevrons, 3 dégagement.
    dc.b 3,3,0,3,3,1, 3,3,0,0,3,0, 3,3,2,3,0,0, 3,3,1,3,3,0
    dc.b 3,3,0,3,2,3, 3,3,3,0,3,1, 3,3,0,2,1,3, 3,3,3,0,2,3
    dc.b 3,3,0,0,1,3, 3,3,3,1,0,3, 3,3,2,3,3,0, 3,3,0,3,3,1
    dc.b 3,3,0,3,3,1
BordRoute
    move.w Station,d6
    add.w d7,d6
    add.w d6,d6
    lea Quartiers,a2
    adda.w d6,a2
    move.w d2,d1
    sub.w d0,d1
    move.b (a2)+,d6
    bsr Objet
    move.w d2,d1
    add.w d0,d1
    move.b (a2),d6
Objet
    cmp.b #3,d6
    beq .fin
    cmp.w #-15,d1
    blt .fin
    cmp.w #335,d1
    bge .fin
    movem.l d0-d7/a2-a3,-(sp)
    and.w #255,d6
    ; Le sommet progresse en continu. Seule la largeur du feuillage
    ; et du panneau change avec le niveau de détail.
    move.w d3,d0
    tst.w d6
    bne.s .poteau
    lsr.w #2,d0
    sub.w d0,d3
    bra.s .sommet
.poteau
    lsr.w #2,d3
.sommet
    move.w d5,d0
    sub.w #14,d0
    cmp.w d0,d3
    ble.s .limite
    move.w d0,d3
.limite
    add.w d3,d3
    bsr Luminaire
    ; Renforcer le tronc vers la caméra, en conservant la position
    ; du premier pixel même lors du franchissement d'un mot de 16 bits.
    tst.w d6
    bne.s .unique
    cmp.w #60,d3
    blo.s .unique
    subq.w #1,d1
    bsr Luminaire
    addq.w #1,d1
.unique
    lsr.w #1,d3
    sub.w d3,d5
    move.w 14(sp),d3
    mulu #40,d6
    cmp.w #23,d3
    blo.s .taille
    addq.w #8,d6
    cmp.w #31,d3
    blo.s .taille
    addq.w #8,d6
    cmp.w #43,d3
    blo.s .taille
    addq.w #8,d6
    cmp.w #58,d3
    blo.s .taille
    addq.w #8,d6
.taille
    lea Bornes,a3
    move.w d6,d0
    mulu #12,d0
    adda.w d0,a3
    lea Modeles,a0
    adda.w d6,a0
    moveq #0,d0
    move.w 2(a0),d0
    lea AtlasBord,a1
    adda.l d0,a1
    move.w 4(a0),d7
    lsr.w #1,d7
    add.w d7,d5
    move.w 4(a0),d7
    move.w 6(a0),d6
    subq.w #8,d1
    cmp.w #3,d6
    bne.s .petit
    subq.w #8,d1
.petit
    move.w d1,d0
    asr.w #4,d1
    and.w #15,d0

.phase
    move.w d0,d4
    mulu #6,d4
    adda.w d4,a3
    mulu d6,d0
    move.w d7,d4
    mulu #6,d4
    mulu d4,d0
    adda.w d0,a1
    sub.w d7,d5
    addq.w #1,d5
    move.l toile,a0
    move.w d5,d0
    mulu #160,d0
    adda.w d0,a0
    move.w d1,d0
    lsl.w #3,d0
    adda.w d0,a0
    subq.w #1,d6
.col
    moveq #0,d2
    moveq #0,d3
    move.b (a3)+,d2
    move.b (a3)+,d3
    beq .hors
    cmp.w #20,d1
    bhs .hors
    move.w d2,d0
    mulu #160,d0
    lea 0(a0,d0.w),a2
    move.l a1,-(sp)
    move.w d2,d0
    mulu #6,d0
    adda.w d0,a1
    add.w d5,d2
    cmp.w #70,d2
    bge.s .trace
    move.l a2,(a4)+
    move.w #69,d0
    sub.w d2,d0
    cmp.w d3,d0
    blo.s .court
    move.w d3,d0
    subq.w #1,d0
.court
    move.w d0,(a4)+
    move.w #160,(a4)+
.trace
    move.w #98,d7
    sub.w d2,d7
    ble.s .sol
    cmp.w d3,d7
    ble.s .haut
    move.w d3,d7
.haut
    sub.w d7,d3
    subq.w #1,d7
.ciel
    move.w (a1)+,d0
    and.w d0,(a2)+
    and.w d0,(a2)+
    and.w d0,(a2)+
    and.w d0,(a2)+
    move.l (a1)+,d0
    or.l d0,-8(a2)
    lea 152(a2),a2
    dbra d7,.ciel
.sol
    subq.w #1,d3
    bmi.s .suivante
    ; Les deux plans mobiles de l'accotement sont déjà à zéro.
.pixels
    addq.l #2,a1
    move.l (a1)+,d0
    or.l d0,(a2)
    lea 160(a2),a2
    dbra d3,.pixels
.suivante
    move.l (sp)+,a1
.hors
    adda.w d4,a1
    addq.w #1,d1
    addq.l #8,a0
    dbra d6,.col
    movem.l (sp)+,d0-d7/a2-a3
.fin
    rts
    section data
Modeles incbin "export/riviera.bin"
    include "out/tailles.i"
    section text
