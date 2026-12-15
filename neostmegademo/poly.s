| Boucles internes des animaux, convention C avec entiers de 16 bits.
    .include "out/decalages.s"
    .text
    .globl facettes,triples,efface,vide,lignes,projection
| Champs de Tableau, au début de la zone de travail.
    .equ ECRAN,0
    .equ FACES,4
    .equ NORMALES,8
    .equ DIRECTIONS,12
    .equ MOTIFS,16
    .equ NF,20
    .equ FRONT,22
    .equ LUMIERE,24
| Variables locales de facettes.
    .equ W,0
    .equ RANG,4
    .equ CHAINE,8
    .equ MOTIF,12
    .equ LOCAL,16

| Un côté du polygone. Entrée : (d0,d1) vers (d2,d3), sortie : d0-d1 = d2-d3.
| Chaque arête est toujours parcourue de haut en bas : pas de jour entre faces.
    .macro cote
    move.w  (%a1)+,%d4
    movem.w (%a0,%d4.w),%d2-%d3
    move.w  %d3,%d7
    sub.w   %d1,%d7
    beq.s   9f
    bmi.s   1f
    cmp.w   %d6,%d1
    bge.s   2f
    move.w  %d1,%d6
2:  move.w  %d2,%d4
    sub.w   %d0,%d4
    add.w   %d1,%d1
    lea     (%a4,%d1.w),%a5
    bsr     trace
    bra.s   9f
1:  neg.w   %d7
    cmp.w   %d6,%d3
    bge.s   3f
    move.w  %d3,%d6
3:  move.w  %d0,%d4
    sub.w   %d2,%d4
    move.w  %d2,%d0
    move.w  %d3,%d1
    add.w   %d1,%d1
    lea     (%a3,%d1.w),%a5
    bsr     trace
9:  move.w  %d2,%d0
    move.w  %d3,%d1
    cmp.w   %d5,%d3
    ble.s   4f
    move.w  %d3,%d5
4:
    .endm

| Une ligne du polygone, trame dans \p et \q.
    .macro ligne p,q,vide
    move.w  (%a1)+,%d0
    move.w  (%a2)+,%d1
    cmp.w   %d0,%d1
    ble     \vide
    lsl.w   #3,%d0
    lsl.w   #3,%d1
    move.l  4(%a4,%d0.w),%d2
    move.l  4(%a4,%d1.w),%d3
    move.w  (%a4,%d0.w),%d0
    move.w  (%a4,%d1.w),%d1
    lea     (%a0,%d0.w),%a3
    sub.w   %d0,%d1
    beq.s   7f
    move.l  (%a3),%d0
    eor.l   \p,%d0
    and.l   %d2,%d0
    eor.l   \p,%d0
    move.l  %d0,(%a3)+
    move.l  (%a3),%d0
    eor.l   \q,%d0
    and.l   %d2,%d0
    eor.l   \q,%d0
    move.l  %d0,(%a3)+
    subq.w  #8,%d1
    beq.s   3f
2:  move.l  \p,(%a3)+
    move.l  \q,(%a3)+
    subq.w  #8,%d1
    bne.s   2b
3:  move.l  %d3,%d2
    bne.s   6f
    bra.s   8f
7:  not.l   %d2
    and.l   %d3,%d2
6:  move.l  (%a3),%d0
    eor.l   \p,%d0
    and.l   %d2,%d0
    eor.l   %d0,(%a3)+
    move.l  (%a3),%d0
    eor.l   \q,%d0
    and.l   %d2,%d0
    eor.l   %d0,(%a3)
8:  lea     160(%a0),%a0
    .endm

| Intervalle vide : la sentinelle marque la fin du polygone.
    .macro creux
    cmp.w   #0x7fff,%d0
    beq     termine
    lea     160(%a0),%a0
    .endm

| Sommet suivant de la face : ajoute sa profondeur à d6, laisse 4*indice dans d0.
    .macro sommet
    move.w  (%a0)+,%d0
    add.w   (%a2,%d0.w),%d6
    .endm

| void facettes(Faune *w). Tri par profondeur puis tracé du fond vers l'avant.
facettes:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l  48(%sp),%a6
    lea     -LOCAL(%sp),%sp
    move.l  %a6,W(%sp)
    lea     TETE(%a6),%a3
    move.l  %a3,%a0
    moveq   #0,%d0
    moveq   #7,%d1
1:  .rept   8
    move.l  %d0,(%a0)+
    .endr
    dbra    %d1,1b
    move.l  %a0,RANG(%sp)
    lea     SUIVANT(%a6),%a4
    move.l  FACES(%a6),%a0
    lea     PTS(%a6),%a1
    lea     PROF(%a6),%a2
    moveq   #0,%d7
tri:
    addq.w  #1,%d7
    cmp.w   NF(%a6),%d7
    bgt     trace_tout
    addq.l  #2,%a4
    moveq   #0,%d6
    sommet
    movem.w (%a1,%d0.w),%d1-%d2
    cmp.w   FRONT(%a6),%d1
    bgt.s   rejet
    sommet
    movem.w (%a1,%d0.w),%d3-%d4
    sommet
    lea     (%a1,%d0.w),%a5
    sub.w   (%a5)+,%d1
    sub.w   (%a5),%d2
    sommet
    lea     (%a1,%d0.w),%a5
    sub.w   (%a5)+,%d3
    sub.w   (%a5),%d4
    muls.w  %d4,%d1
    muls.w  %d3,%d2
    move.w  %d7,%d5
    moveq   #8,%d0
    sub.l   %d2,%d1
    bpl.s   2f
    tst.b   2(%a0)
    beq.s   perdu
    neg.l   %d1
    neg.w   %d5
2:  cmp.l   %d0,%d1
    blt.s   perdu
    asr.w   #8,%d6
    move.b  3(%a0),%d0
    ext.w   %d0
    add.w   %d0,%d6
    add.w   #64,%d6
    bpl.s   3f
    moveq   #0,%d6
3:  cmp.w   #127,%d6
    ble.s   4f
    moveq   #127,%d6
4:  add.w   %d6,%d6
    move.w  (%a3,%d6.w),(%a4)
    move.w  %d5,(%a3,%d6.w)
perdu:
    addq.l  #4,%a0
    bra     tri
rejet:
    lea     10(%a0),%a0
    bra     tri

trace_tout:
    move.l  RANG(%sp),%a0
5:  move.w  -(%a0),%d0
    bne.s   6f
    cmpa.l  %a3,%a0
    bhi.s   5b
    lea     LOCAL(%sp),%sp
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts
6:  move.l  %a0,RANG(%sp)
chaine:
    move.w  %d0,%d7
    bpl.s   1f
    neg.w   %d0
1:  move.w  %d0,%d1
    add.w   %d1,%d1
    lea     SUIVANT(%a6),%a0
    move.w  (%a0,%d1.w),CHAINE(%sp)
    subq.w  #2,%d1
    add.w   %d1,%d1
    move.l  FACES(%a6),%a1
    adda.w  %d1,%a1
    add.w   %d1,%d1
    adda.w  %d1,%a1
    add.w   %d1,%d1
    move.l  NORMALES(%a6),%a0
    moveq   #0,%d0
    move.b  (%a0,%d1.w),%d0
    move.w  %d0,%d1
    add.w   %d0,%d0
    add.w   %d1,%d0
    move.l  DIRECTIONS(%a6),%a0
    adda.w  %d0,%a0
    move.b  (%a0)+,%d0
    ext.w   %d0
    muls.w  LUMIERE(%a6),%d0
    move.b  (%a0)+,%d1
    ext.w   %d1
    muls.w  LUMIERE+2(%a6),%d1
    add.w   %d1,%d0
    move.b  (%a0),%d1
    ext.w   %d1
    muls.w  LUMIERE+4(%a6),%d1
    add.w   %d1,%d0
    lea     GAUCHE(%a6),%a3
    lea     DROITE(%a6),%a4
    moveq   #0,%d1
    move.b  8(%a1),%d1
    tst.w   %d7
    bpl.s   2f
    neg.w   %d0
    move.b  9(%a1),%d1
    exg     %a3,%a4
2:  lsl.w   #8,%d1
    asr.w   #5,%d0
    add.w   #5*16,%d0
    bpl.s   3f
    moveq   #0,%d0
3:  cmp.w   #15*16,%d0
    ble.s   4f
    move.w  #15*16,%d0
4:  and.w   #0xf0,%d0
    add.w   %d1,%d0
    move.l  MOTIFS(%a6),%a0
    adda.w  %d0,%a0
    move.l  %a0,MOTIF(%sp)
    lea     PTS(%a6),%a0
    lea     INVERSE(%a6),%a2
    lea     fin(%pc),%a6
    move.w  6(%a1),%d4
    movem.w (%a0,%d4.w),%d0-%d1
    move.w  %d1,%d5
    move.w  %d1,%d6
    cote
    cote
    cote
    cote
    sub.w   %d6,%d5
    ble     5f
    move.l  W(%sp),%a4
    move.l  (%a4),%a0
    move.w  %d6,%d0
    mulu.w  #160,%d0
    adda.l  %d0,%a0
    move.w  %d6,%d0
    add.w   %d0,%d0
    lea     GAUCHE(%a4),%a1
    adda.w  %d0,%a1
    lea     DROITE(%a4),%a2
    adda.w  %d0,%a2
    add.w   %d5,%d5
    move.w  #0x7fff,(%a1,%d5.w)
    lea     BORD(%a4),%a4
    move.l  MOTIF(%sp),%a5
    btst    #1,%d0
    movem.l (%a5),%d4-%d7
    bne     impaire
paire:
    ligne   %d4,%d5,paire_vide
impaire:
    ligne   %d6,%d7,impaire_vide
    bra     paire
paire_vide:
    creux
    bra     impaire
impaire_vide:
    creux
    bra     paire
termine:
5:  move.l  W(%sp),%a6
    move.w  CHAINE(%sp),%d0
    bne     chaine
    lea     TETE(%a6),%a3
    bra     trace_tout

| void lignes(const void **liste) : couples source, destination de 160 octets.
lignes:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l  48(%sp),%a6
    bra.s   2f
1:  move.l  (%a6)+,%a1
    movem.l (%a0)+,%d0-%d7/%a2-%a5
    movem.l %d0-%d7/%a2-%a5,(%a1)
    movem.l (%a0)+,%d0-%d7/%a2-%a5
    movem.l %d0-%d7/%a2-%a5,48(%a1)
    movem.l (%a0)+,%d0-%d7/%a2-%a5
    movem.l %d0-%d7/%a2-%a5,96(%a1)
    movem.l (%a0)+,%d0-%d3
    movem.l %d0-%d3,144(%a1)
2:  move.l  (%a6)+,%d0
    move.l  %d0,%a0
    bne.s   1b
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

| void vide(U *ecran,I lignes), sur toute la largeur.
vide:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l  48(%sp),%a0
    move.w  52(%sp),%d0
    ble.s   2f
    move.w  %d0,%d1
    mulu.w  #160,%d1
    adda.l  %d1,%a0
    subq.w  #1,%d0
    moveq   #0,%d1
    moveq   #0,%d2
    moveq   #0,%d3
    moveq   #0,%d4
    moveq   #0,%d5
    moveq   #0,%d6
    moveq   #0,%d7
    move.l  %d1,%a1
    move.l  %d1,%a2
    move.l  %d1,%a3
    move.l  %d1,%a4
    move.l  %d1,%a5
    move.l  %d1,%a6
1:  movem.l %d1-%d7/%a1-%a6,-(%a0)
    movem.l %d1-%d7/%a1-%a6,-(%a0)
    movem.l %d1-%d7/%a1-%a6,-(%a0)
    move.l  %d1,-(%a0)
    dbra    %d0,1b
2:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

| void efface(U *coin,I lignes,I groupes) : largeur paire, de 6 à 20 groupes de 8 octets.
efface:
    cmp.w   #20,10(%sp)
    beq     vide
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    move.l  48(%sp),%a0
    move.w  52(%sp),%d7
    ble     9f
    move.w  54(%sp),%d0
    move.w  %d7,%d1
    mulu.w  #160,%d1
    adda.l  %d1,%a0
    move.w  %d0,%d1
    lsl.w   #3,%d1
    adda.w  %d1,%a0
    lea     -160(%a0),%a0
    subq.w  #1,%d7
    subq.w  #6,%d0
    add.w   %d0,%d0
    lea     8f(%pc),%a1
    adda.w  (%a1,%d0.w),%a1
    move.l  %a1,-(%sp)
    moveq   #0,%d1
    move.l  %d1,%d2
    move.l  %d1,%d3
    move.l  %d1,%d4
    move.l  %d1,%d5
    move.l  %d1,%d6
    move.l  %d1,%a1
    move.l  %d1,%a2
    move.l  %d1,%a3
    move.l  %d1,%a4
    move.l  %d1,%a5
    move.l  %d1,%a6
    rts
8:  .word   ef6-8b,0,ef8-8b,0,ef10-8b,0,ef12-8b,0,ef14-8b,0,ef16-8b,0,ef18-8b
ef6:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    lea     -112(%a0),%a0
    dbra    %d7,ef6
    bra     9f
ef8:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4,-(%a0)
    lea     -96(%a0),%a0
    dbra    %d7,ef8
    bra     9f
ef10:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2,-(%a0)
    lea     -80(%a0),%a0
    dbra    %d7,ef10
    bra     9f
ef12:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    lea     -64(%a0),%a0
    dbra    %d7,ef12
    bra     9f
ef14:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4,-(%a0)
    lea     -48(%a0),%a0
    dbra    %d7,ef14
    bra     9f
ef16:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2,-(%a0)
    lea     -32(%a0),%a0
    dbra    %d7,ef16
    bra     9f
ef18:
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    movem.l %d1/%d2/%d3/%d4/%d5/%d6/%a1/%a2/%a3/%a4/%a5/%a6,-(%a0)
    lea     -16(%a0),%a0
    dbra    %d7,ef18
    bra     9f
9:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

| void triples(I *table,I *colonne,I debut,I n) : debut*m, trois lignes de la matrice.
triples:
    movem.l %d2-%d6,-(%sp)
    movem.l 24(%sp),%a0-%a1
    move.w  32(%sp),%d0
    move.w  34(%sp),%d6
    subq.w  #1,%d6
    move.w  (%a1),%d3
    move.w  6(%a1),%d4
    move.w  12(%a1),%d5
    move.w  %d0,%d1
    move.w  %d0,%d2
    muls.w  %d3,%d0
    muls.w  %d4,%d1
    muls.w  %d5,%d2
1:  move.w  %d0,(%a0)+
    move.w  %d1,(%a0)+
    move.w  %d2,(%a0)+
    addq.l  #2,%a0
    add.w   %d3,%d0
    add.w   %d4,%d1
    add.w   %d5,%d2
    dbra    %d6,1b
    movem.l (%sp)+,%d2-%d6
    rts

| Abscisses de d7 lignes vers a5, depuis d0 avec un écart total d4.
trace:
    add.w   %d7,%d7
    muls.w  (%a2,%d7.w),%d4
    move.w  %d7,%d1
    add.w   %d7,%d7
    add.w   %d1,%d7
    neg.w   %d7
    pea     (%a6,%d7.w)
    move.l  %d4,%d7
    swap    %d7
    move.w  #0x8000,%d1
    rts
    .rept   180
    move.w  %d0,(%a5)+
    add.w   %d4,%d1
    addx.w  %d7,%d0
    .endr
fin:
    rts

| void projection(I *s,Point *p,I *z,I *milieu,U *rec,I ns,I distance,I x,I y,I nh)
| Coordonnées déjà multipliées par huit, pas des tables de produits. Les tables
| de x et de z encadrent celle de y, à 2048 octets.
projection:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a4
    move.w  76(%sp),%d0
    move.w  68(%sp),%d7
    sub.w   %d7,76(%sp)
    add.w   %d0,%d0
    add.w   %d0,%d0
    move.w  %d0,68(%sp)
    tst.w   %d7
    beq     5f
    subq.w  #1,%d7
    lea     -2048(%a3),%a5
    lea     2048(%a3),%a6
1:  movem.w (%a0)+,%d0-%d2
    movem.w (%a5,%d0.w),%d3-%d5
    add.w   (%a3,%d1.w),%d3
    add.w   2(%a3,%d1.w),%d4
    add.w   4(%a3,%d1.w),%d5
    movem.w (%a6,%d2.w),%d0-%d2
    move.w  %d7,-(%sp)
    move.w  %d5,%d6
    sub.w   %d2,%d6
    add.w   %d5,%d2
    move.w  %d3,%d5
    sub.w   %d0,%d5
    add.w   %d3,%d0
    move.w  %d4,%d3
    sub.w   %d1,%d3
    add.w   %d4,%d1
    asr.w   #2,%d2
    move.w  %d2,(%a2)
    asr.w   #5,%d2
    add.w   72(%sp),%d2
    and.w   #-2,%d2
    move.w  (%a4,%d2.w),%d2
    muls.w  %d2,%d0
    swap    %d0
    add.w   74(%sp),%d0
    move.w  %d0,(%a1)
    muls.w  %d2,%d1
    swap    %d1
    add.w   76(%sp),%d1
    move.w  %d1,2(%a1)
    move.w  70(%sp),%d7
    asr.w   #2,%d6
    move.w  %d6,(%a2,%d7.w)
    asr.w   #5,%d6
    add.w   72(%sp),%d6
    and.w   #-2,%d6
    move.w  (%a4,%d6.w),%d6
    muls.w  %d6,%d5
    swap    %d5
    add.w   74(%sp),%d5
    move.w  %d5,(%a1,%d7.w)
    muls.w  %d6,%d3
    swap    %d3
    add.w   76(%sp),%d3
    move.w  %d3,2(%a1,%d7.w)
    addq.l  #4,%a1
    addq.l  #4,%a2
    move.w  (%sp)+,%d7
    dbra    %d7,1b
5:  move.w  76(%sp),%d7
    beq     3f
    subq.w  #1,%d7
    lea     -2048(%a3),%a5
    lea     2048(%a3),%a6
    move.w  70(%sp),%d6
2:  movem.w (%a0)+,%d0-%d2
    movem.w (%a5,%d0.w),%d3-%d5
    add.w   (%a3,%d1.w),%d3
    add.w   2(%a3,%d1.w),%d4
    add.w   4(%a3,%d1.w),%d5
    add.w   (%a6,%d2.w),%d3
    add.w   2(%a6,%d2.w),%d4
    add.w   4(%a6,%d2.w),%d5
    asr.w   #2,%d5
    move.w  %d5,(%a2)
    addq.l  #4,%a2
    asr.w   #5,%d5
    add.w   %d6,%d5
    and.w   #-2,%d5
    move.w  (%a4,%d5.w),%d5
    muls.w  %d5,%d3
    swap    %d3
    add.w   72(%sp),%d3
    move.w  %d3,(%a1)+
    muls.w  %d5,%d4
    swap    %d4
    add.w   74(%sp),%d4
    move.w  %d4,(%a1)+
    dbra    %d7,2b
3:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

    .globl semis,tourne,fond,aretes,melange,produits

| void semis(U *ecran,I *liste,I n,Faune *w). Liste : x, y, 32*taille.
semis:
    movem.l %d2-%d7/%a2-%a5,-(%sp)
    movem.l 44(%sp),%a0-%a1
    move.l  %a0,%a3
    move.l  %a1,%a0
    move.w  52(%sp),%d3
    move.l  54(%sp),%a1
    lea     RANGEE(%a1),%a2
    lea     SAUT(%a1),%a4
    move.l  SEMIS(%a1),%a5
    move.w  #296,%d6
    move.w  #171,%d7
    moveq   #-8,%d5
    moveq   #15,%d4
    subq.w  #1,%d3
1:  move.w  (%a0)+,%d0
    subq.w  #4,%d0
    cmp.w   %d6,%d0
    bhi.s   3f
    move.w  (%a0)+,%d1
    subq.w  #4,%d1
    cmp.w   %d7,%d1
    bhi.s   4f
    add.w   %d1,%d1
    move.w  (%a2,%d1.w),%d1
    move.w  %d0,%d2
    addq.w  #1,%d0
    lsr.w   #1,%d0
    and.w   %d5,%d0
    add.w   %d0,%d1
    lea     (%a3,%d1.w),%a1
    addq.w  #4,%d2
    and.w   %d4,%d2
    add.w   %d2,%d2
    add.w   (%a0)+,%d2
    move.w  (%a4,%d2.w),%d2
    jsr     (%a5,%d2.w)
    dbra    %d3,1b
2:  movem.l (%sp)+,%d2-%d7/%a2-%a5
    rts
3:  addq.l  #2,%a0
4:  addq.l  #2,%a0
    dbra    %d3,1b
    bra.s   2b

| void produits(I *table,I a,I b,I n,I colonnes) : i*a et i*b, i centré sur zéro.
produits:
    movem.l %d2-%d4,-(%sp)
    move.l  16(%sp),%a0
    movem.w 20(%sp),%d0-%d3
    move.w  %d2,%d4
    lsr.w   #1,%d4
    neg.w   %d4
    subq.w  #1,%d2
    subq.w  #2,%d3
    beq     2f
    muls.w  %d0,%d4
    lsr.w   #3,%d2
1:  .rept   8
    move.w  %d4,(%a0)+
    add.w   %d0,%d4
    .endr
    dbra    %d2,1b
    bra.s   4f
2:  move.w  %d4,%d3
    muls.w  %d0,%d3
    muls.w  %d1,%d4
    lsr.w   #3,%d2
3:  .rept   8
    move.w  %d3,(%a0)+
    move.w  %d4,(%a0)+
    add.w   %d0,%d3
    add.w   %d1,%d4
    .endr
    dbra    %d2,3b
4:  movem.l (%sp)+,%d2-%d4
    rts

| void fond(Sommet *a,Sommet *b,I *sortie,I *produits) : a+(b-a)*k sur 320 points.
fond:
    movem.l %d2/%a2-%a3,-(%sp)
    movem.l 16(%sp),%a0-%a3
    lea     512(%a3),%a3
    move.w  #319,%d2
1:  .rept   3
    move.w  (%a0)+,%d0
    move.w  (%a1)+,%d1
    sub.w   %d0,%d1
    add.w   %d1,%d1
    move.w  (%a3,%d1.w),%d1
    asr.w   #7,%d1
    add.w   %d1,%d0
    move.w  %d0,(%a2)+
    .endr
    dbra    %d2,1b
    movem.l (%sp)+,%d2/%a2-%a3
    rts

| void tourne(Sommet *a,I *liste,Faune *w,I taille) : taille < 0, selon la profondeur.
tourne:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a2
    move.w  60(%sp),%d6
    lea     NIVEAU+512(%a2),%a6
    lea     TZ+512(%a2),%a3
    lea     TY+256(%a2),%a4
    lea     TD+512(%a2),%a5
    lea     TX+512(%a2),%a2
    move.w  #319,%d7
1:  movem.w (%a0)+,%d0-%d2
    add.w   %d0,%d0
    add.w   %d0,%d0
    move.w  (%a2,%d0.w),%d3
    move.w  2(%a2,%d0.w),%d4
    add.w   %d2,%d2
    add.w   %d2,%d2
    add.w   (%a3,%d2.w),%d3
    add.w   2(%a3,%d2.w),%d4
    asr.w   #7,%d3
    add.w   #160,%d3
    move.w  %d3,(%a1)+
    asr.w   #7,%d4
    add.w   %d4,%d4
    add.w   %d1,%d1
    move.w  (%a4,%d1.w),%d5
    add.w   (%a5,%d4.w),%d5
    asr.w   #7,%d5
    add.w   #90,%d5
    move.w  %d5,(%a1)+
    move.w  (%a6,%d4.w),(%a1)+
    dbra    %d7,1b
    tst.w   %d6
    bmi.s   3f
    move.w  #319,%d7
    lea     -320*6+4(%a1),%a1
2:  move.w  %d6,(%a1)
    addq.l  #6,%a1
    dbra    %d7,2b
3:  movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

| void aretes(B *lumieres,Point *p,I *liste,I *sinus,I phase,I front)
| Une lumière glisse entre deux sommets. À gauche du front, elle est déjà surface.
aretes:
    movem.l %d2-%d7/%a2-%a3,-(%sp)
    movem.l 36(%sp),%a0-%a3
    move.w  52(%sp),%d7
    neg.w   %d7
    move.w  #319,%d6
1:  moveq   #0,%d4
    move.b  640(%a0),%d4
    moveq   #0,%d5
    move.b  320(%a0),%d5
    lsl.w   #2,%d5
    movem.w (%a1,%d5.w),%d2-%d3
    moveq   #0,%d5
    move.b  (%a0)+,%d5
    lsl.w   #2,%d5
    movem.w (%a1,%d5.w),%d0-%d1
    sub.w   %d0,%d2
    sub.w   %d1,%d3
    muls.w  %d4,%d2
    muls.w  %d4,%d3
    asr.w   #6,%d2
    asr.w   #6,%d3
    add.w   %d2,%d0
    add.w   %d3,%d1
    cmp.w   54(%sp),%d0
    bgt.s   2f
    moveq   #-1,%d0
2:  move.w  %d0,(%a2)+
    move.w  %d1,(%a2)+
    moveq   #0,%d0
    move.b  %d7,%d0
    add.w   %d0,%d0
    moveq   #96,%d1
    tst.w   (%a3,%d0.w)
    ble.s   3f
    add.w   #32,%d1
3:  move.w  %d1,(%a2)+
    addq.w  #2,%d7
    dbra    %d6,1b
    movem.l (%sp)+,%d2-%d7/%a2-%a3
    rts

| void melange(I *liste,I *vers,I k) : rapproche x et y de k/128.
melange:
    movem.l %d2-%d4,-(%sp)
    move.l  16(%sp),%a0
    move.l  20(%sp),%a1
    move.w  24(%sp),%d4
    move.w  #319,%d3
1:  .rept   2
    move.w  (%a0),%d0
    move.w  (%a1)+,%d1
    sub.w   %d0,%d1
    muls.w  %d4,%d1
    asr.l   #7,%d1
    add.w   %d1,%d0
    move.w  %d0,(%a0)+
    .endr
    addq.l  #2,%a0
    addq.l  #2,%a1
    dbra    %d3,1b
    movem.l (%sp)+,%d2-%d4
    rts

    .globl enveloppe,fonce,fil3
| void enveloppe(I *gauche,I *droite,I x,I pas,I n) : x en 1/64, n+1 lignes.
enveloppe:
    move.l  4(%sp),%a0
    move.l  8(%sp),%a1
    move.l  %d2,-(%sp)
    move.l  %d3,-(%sp)
    movem.w 20(%sp),%d0-%d2
1:  move.w  %d0,%d3
    asr.w   #6,%d3
    cmp.w   (%a0)+,%d3
    bge.s   2f
    move.w  %d3,-2(%a0)
2:  cmp.w   (%a1)+,%d3
    ble.s   3f
    move.w  %d3,-2(%a1)
3:  add.w   %d1,%d0
    dbra    %d2,1b
    move.l  (%sp)+,%d3
    move.l  (%sp)+,%d2
    rts

| void fonce(U *ligne,I *gauche,I *droite,I n) : encre 4, bornes incluses.
fonce:
    movem.l %d2-%d7/%a2-%a4,-(%sp)
    movem.l 40(%sp),%a0-%a2
    move.w  52(%sp),%d7
    subq.w  #1,%d7
    bmi.s   9f
    moveq   #15,%d6
    move.l  #0xffff0000,%d5
1:  move.w  (%a1)+,%d0
    move.w  (%a2)+,%d1
    cmp.w   %d0,%d1
    blt.s   8f
    move.w  %d0,%d2
    and.w   %d6,%d2
    moveq   #-1,%d3
    lsr.w   %d2,%d3
    move.w  %d1,%d4
    and.w   %d6,%d4
    sub.w   %d6,%d4
    neg.w   %d4
    moveq   #-1,%d2
    lsl.w   %d4,%d2
    asr.w   #4,%d0
    asr.w   #4,%d1
    sub.w   %d0,%d1
    lsl.w   #3,%d0
    lea     (%a0,%d0.w),%a3
    tst.w   %d1
    bne.s   2f
    and.w   %d2,%d3
    bra.s   4f
2:  or.w    %d3,4(%a3)
    not.w   %d3
    and.w   %d3,(%a3)+
    and.w   %d3,(%a3)+
    addq.l  #2,%a3
    and.w   %d3,(%a3)+
    subq.w  #2,%d1
    bmi.s   5f
    moveq   #0,%d0
3:  move.l  %d0,(%a3)+
    move.l  %d5,(%a3)+
    dbra    %d1,3b
5:  move.w  %d2,%d3
4:  or.w    %d3,4(%a3)
    not.w   %d3
    and.w   %d3,(%a3)
    and.w   %d3,2(%a3)
    and.w   %d3,6(%a3)
8:  lea     160(%a0),%a0
    dbra    %d7,1b
9:  movem.l (%sp)+,%d2-%d7/%a2-%a4
    rts

| void fil3(U *ecran,Point a,Point b) : a.x <= b.x, plans 0, 1 et 3.
fil3:
    movem.l %d2-%d7,-(%sp)
    move.l  28(%sp),%a0
    movem.w 32(%sp),%d0-%d3
    move.w  #160,%d7
    sub.w   %d0,%d2
    sub.w   %d1,%d3
    bpl.s   1f
    neg.w   %d3
    neg.w   %d7
1:  mulu.w  #160,%d1
    adda.l  %d1,%a0
    move.w  %d0,%d1
    and.w   #15,%d0
    lsr.w   #4,%d1
    lsl.w   #3,%d1
    adda.w  %d1,%a0
    move.w  #0x8000,%d4
    lsr.w   %d0,%d4
    cmp.w   %d3,%d2
    blt.s   5f
    move.w  %d2,%d5
    move.w  %d2,%d6
    lsr.w   #1,%d5
2:  or.w    %d4,(%a0)
    or.w    %d4,2(%a0)
    or.w    %d4,6(%a0)
    ror.w   #1,%d4
    bcc.s   3f
    addq.l  #8,%a0
3:  sub.w   %d3,%d5
    bpl.s   4f
    add.w   %d2,%d5
    adda.w  %d7,%a0
4:  dbra    %d6,2b
    bra.s   9f
5:  move.w  %d3,%d5
    move.w  %d3,%d6
    lsr.w   #1,%d5
6:  or.w    %d4,(%a0)
    or.w    %d4,2(%a0)
    or.w    %d4,6(%a0)
    adda.w  %d7,%a0
    sub.w   %d2,%d5
    bpl.s   7f
    add.w   %d3,%d5
    ror.w   #1,%d4
    bcc.s   7f
    addq.l  #8,%a0
7:  dbra    %d6,6b
9:  movem.l (%sp)+,%d2-%d7
    rts

    .globl reflet
| void reflet(void **liste,I *vue,U *ecran,I *sinus,I t,I haut,I bas,I g0,I groupes,I parite)
| La ligne i lit 93-i+(sin(9i-2t)+sin(5i+t))*(1+i/32)/128. L'ondulation avance sur
| une ligne sur deux à chaque passage, 0 ou -1 ; le reflet du cube suit toujours.
reflet:
    movem.l %d2-%d7/%a2-%a6,-(%sp)
    movem.l 48(%sp),%a0-%a3
    move.w  64(%sp),%d7
    move.w  %d7,%d6
    add.w   %d6,%d6
    neg.w   %d6
    add.w   %d7,%d7
    add.w   %d6,%d6
    lea     94*160(%a2),%a4
    moveq   #93,%d5
    move.w  74(%sp),%d4
1:  not.w   %d4
    bmi.s   2f
    move.w  (%a1),%d1
    bmi.s   2f
    addq.l  #2,%a1
    bra.s   5f
2:  move.w  %d6,%d0
    and.w   #510,%d0
    move.w  (%a3,%d0.w),%d1
    move.w  %d7,%d0
    and.w   #510,%d0
    add.w   (%a3,%d0.w),%d1
    cmp.w   #61,%d5
    bgt.s   3f
    move.w  %d1,%d0
    add.w   %d1,%d1
    cmp.w   #29,%d5
    bgt.s   3f
    add.w   %d0,%d1
3:  asr.w   #7,%d1
    add.w   %d5,%d1
    cmp.w   #93,%d1
    ble.s   4f
    moveq   #93,%d1
4:  cmp.w   (%a1)+,%d1
    beq.s   5f
    move.w  %d1,-2(%a1)
    mulu.w  #160,%d1
    add.l   %a2,%d1
    move.l  %d1,(%a0)+
    move.l  %a4,(%a0)+
    bra.s   7f
5:  cmp.w   66(%sp),%d1
    blt.s   7f
    cmp.w   68(%sp),%d1
    bge.s   7f
    mulu.w  #160,%d1
    move.w  70(%sp),%d0
    lsl.w   #3,%d0
    add.w   %d0,%d1
    lea     (%a2,%d1.w),%a5
    lea     (%a4,%d0.w),%a6
    move.w  72(%sp),%d0
    subq.w  #1,%d0
6:  move.l  (%a5)+,(%a6)+
    move.l  (%a5)+,(%a6)+
    dbra    %d0,6b
7:  lea     160(%a4),%a4
    add.w   #18,%d6
    add.w   #10,%d7
    subq.w  #1,%d5
    cmp.w   #7,%d5
    bgt     1b
    clr.l   (%a0)
    movem.l (%sp)+,%d2-%d7/%a2-%a6
    rts

    .globl torsion
| I torsion(void **liste,I *vue,U *ecran,I *sinus,U *tube,I t,I base,I depart,I plafond)
| La ligne y lit base+y+5*sin(2y+t)/128. Seules les lignes changées sont listées,
| au plus plafond. Rend la ligne où reprendre à la prochaine image de cette page.
torsion:
    movem.l %d2-%d7/%a2-%a5,-(%sp)
    movem.l 44(%sp),%a0-%a4
    movem.w 64(%sp),%d6-%d7
    add.w   %d6,%d6
    move.w  #510,%d4
    moveq   #7,%d3
    move.w  68(%sp),%d5
    move.l  %a1,-(%sp)
    move.l  %a2,-(%sp)
    move.w  %d5,%d0
    add.w   %d0,%d0
    adda.w  %d0,%a1
    add.w   %d5,%d7
    add.w   %d0,%d0
    add.w   %d0,%d6
    move.w  %d5,%d0
    mulu.w  #160,%d0
    move.l  %a2,%d2
    add.l   %d0,%d2
    move.w  #179,%d0
    sub.w   %d5,%d0
    move.w  %d0,%d5
    move.w  78(%sp),%a5
    bsr.s   8f
    tst.w   %d5
    bpl.s   6f
| Second morceau, du haut de l'écran jusqu'au départ.
    move.l  (%sp),%d2
    move.l  4(%sp),%a1
    sub.w   #180,%d7
    sub.w   #720,%d6
    move.w  76(%sp),%d5
    subq.w  #1,%d5
    bmi.s   5f
    bsr.s   8f
    tst.w   %d5
    bmi.s   5f
6:  move.l  %a1,%d0
    sub.l   4(%sp),%d0
    lsr.w   #1,%d0
    bra.s   7f
5:  move.w  76(%sp),%d0
7:  addq.l  #8,%sp
    clr.l   (%a0)
    movem.l (%sp)+,%d2-%d7/%a2-%a5
    rts
8:  move.w  %a5,%d0
    ble.s   3f
1:  and.w   %d4,%d6
    move.w  (%a3,%d6.w),%d0
    move.w  %d0,%d1
    add.w   %d0,%d0
    add.w   %d0,%d0
    add.w   %d1,%d0
    asr.w   %d3,%d0
    add.w   %d7,%d0
    cmp.w   (%a1)+,%d0
    beq.s   2f
    move.w  %d0,-2(%a1)
    mulu.w  #160,%d0
    add.l   %a4,%d0
    move.l  %d0,(%a0)+
    move.l  %d2,(%a0)+
    subq.w  #1,%a5
    move.w  %a5,%d0
    beq.s   4f
2:  add.l   #160,%d2
    addq.w  #4,%d6
    addq.w  #1,%d7
    dbra    %d5,1b
3:  rts
| Plafond atteint : la ligne suivante ouvrira l'image d'après.
4:  subq.w  #1,%d5
    bpl.s   3b
    moveq   #-1,%d5
    move.w  #0,%a5
    rts
