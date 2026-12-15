; Deux plans mobiles et seize positions par largeur. Les deux autres plans
; séparent les tons lointains de ceux du premier plan sans blitter STE.
Rangs dc.w 0
DemiPas dc.w 0
PagesVille dc.w 3
LecturePiste dc.l Bandes
PrepareRoute
    ; Une image sur deux pour les courbes, l'autre pour la piste.
    not.w DemiPas
    beq .sol
    ; Produire la table de courbure en mémoire pendant le lac.
    move.w Rangs,d0
    cmp.w #157,d0
    bhs .fin
    mulu #160,d0
    lea Courbes,a1
    adda.l d0,a1
    move.w Rangs,d1
    sub.w #80,d1
    moveq #-80,d2
    moveq #0,d3
    cmp.w #156,Rangs
    bne.s .x
    moveq #4,d3
    ; Partie entière de (d1*d2+40)/80, quotient et reste suivis pas à pas.
    ; Le produit initial est un multiple de 80.
.x
    move.w d1,d0
    neg.w d0
    moveq #40,d2
    move.w #159,d4
    moveq #80,d5
.colonne
    move.b d0,(a1)+
    add.w d1,d2
    bpl.s .haut
    add.w d5,d2
    subq.w #1,d0
    bra.s .suivante
.haut
    cmp.w d5,d2
    blt.s .suivante
    sub.w d5,d2
    addq.w #1,d0
.suivante
    dbra d4,.colonne
    addq.w #1,d1
    dbra d3,.x
    rts
.sol
    move.w Rangs,d0
    cmp.w #142,d0
    bhs PrepareBord
    tst.w d0
    bne.s .suite
    move.l #Bandes,LecturePiste
    lea black_ticker+273400,a2
    moveq #-80,d1
.decale
    move.w d1,d2
    and.w #15,d2
    mulu #120,d2
    move.w d1,d3
    asr.w #4,d3
    lsl.w #2,d3
    sub.w d3,d2
    move.w d2,(a2)+
    addq.w #1,d1
    cmp.w #80,d1
    ble.s .decale
.suite
    addq.w #1,Rangs
    mulu #1920,d0
    lea black_ticker,a1
    adda.l d0,a1
    move.w Rangs,d0
    addq.w #7,d0
    lsl.w #2,d0
    lea black_ticker+272792,a0
    lea 20(a1),a2
    move.l a2,0(a0,d0.w)
    move.l LecturePiste,a0
    lea Dalles,a2
    moveq #29,d7
.base
    moveq #0,d1
    move.b (a0)+,d1
    cmp.w #253,d1
    blo.s .court
    sub.w #253,d1
    lsl.w #8,d1
    move.b (a0)+,d1
.court
    lsl.w #2,d1
    move.l 0(a2,d1.w),(a1)+
    dbra d7,.base
    move.l a0,LecturePiste
    moveq #14,d7
.phase
    moveq #1,d6
.plan
    lea -120(a1),a0
    move.l a1,a2
    moveq #0,d1
    lsr.w #1,d1
n set 0
    rept 30
    move.w n(a0),d1
    roxr.w #1,d1
    move.w d1,n(a2)
n set n+4
    endr
    addq.l #2,a1
    dbra d6,.plan
    lea 116(a1),a1
    dbra d7,.phase
.fin
    rts

Corniche
    moveq #0,d7
    move.w Instant,d7
    sub.w #4250,d7
    ; Courbure signée variable, commune au bitume et aux objets.
    lea Caps,a0
    moveq #0,d0
    move.b 0(a0,d7.w),d0
    mulu #160,d0
    lea Courbes+80,a0
    adda.l d0,a0
    move.l a0,Direction
    ; Déplacement latéral du regard, pondéré par la profondeur.
    lea Tables,a0
    move.w d7,d0
    and.w #510,d0
    move.w 0(a0,d0.w),d2
    asr.w #2,d2
    lea black_ticker+272640,a2
    moveq #0,d1
    moveq #75,d0
.derive
    move.w d1,d3
    asr.w #8,d3
    move.b d3,(a2)+
    move.b d3,(a2)+
    add.w d2,d1
    dbra d0,.derive
    lea black_ticker+272640,a2
    move.l d7,d0
    divu #336,d0
    swap d0
    lea Pieds,a5
    move.w d0,d4
    lsl.w #3,d4
    adda.w d4,a5
    mulu #216,d0
    lea Profils,a3
    adda.l d0,a3
    move.l a3,a6
    moveq #72,d6
.horizon
    cmp.b #255,(a3)
    bne.s .ville
    addq.l #2,a3
    addq.w #1,d6
    bra.s .horizon
.ville
    move.l toile,a1
    ; Chaque page conserve, après la ligne 200, les seules zones du ciel
    ; masquées par les palmes et les panneaux. Ne jamais réutiliser la liste du lac.
    lea 32000(a1),a4
    tst.w PagesVille
    bne.s .propre
    move.l toile,a1
    lea Tables+CIEL,a0
    move.l a0,d2
    sub.l a1,d2
    move.l a4,a0
.restaure
    move.l (a0)+,d1
    beq.s .propre
    move.l d1,a2
    add.l d2,d1
    move.l d1,a1
    move.w (a0)+,d0
    move.w (a0)+,d3
.bloc
    move.l (a1),(a2)
    move.l 4(a1),4(a2)
    adda.w d3,a2
    adda.w d3,a1
    dbra d0,.bloc
    bra.s .restaure
.propre
    move.l toile,a1
    lea Tables+CIEL,a0
    move.w d6,d5
    tst.w PagesVille
    beq.s .pret
    subq.w #1,PagesVille
    ; La page du bolide a occupé les 200 lignes, bandeau compris.
    lea 28800(a1),a2
    moveq #0,d2
    move.w #799,d1
.marge
    move.l d2,(a2)+
    dbra d1,.marge
    lea 98*160(a1),a2
    lea Nuances,a4
    moveq #81,d1
.fond
    move.l (a4)+,d2
n set 4
    rept 20
    move.l d2,n(a2)
n set n+8
    endr
    lea 160(a2),a2
    dbra d1,.fond
    bra.s .dessin
.pret
    lea 70*160(a1),a1
    lea 70*160(a0),a0
    sub.w #70,d5
.dessin
    ; La ville reste fixe. Le terrain vient cacher sa base au sommet des côtes.
    cmp.w #94,d6
    bls.s .ok
    sub.w d6,d5
    add.w #94,d5
.ok
    subq.w #1,d5
.ciel
    rept 40
    move.l (a0)+,(a1)+
    endr
    dbra d5,.ciel
    move.w d6,d0
    sub.w #95,d0
    bmi.s .route
    moveq #0,d1
.quai
    moveq #39,d2
.noir
    move.l d1,(a1)+
    dbra d2,.noir
    dbra d0,.quai
.route
    lea black_ticker+272640,a2
    lea black_ticker+273560,a4
    move.w #179,d5
    sub.w d6,d5
    move.l Direction,a6
    moveq #0,d3
.ligne
    moveq #0,d0
    move.b (a3)+,d0
    move.b (a3)+,d1
    ext.w d1
    move.b 0(a6,d1.w),d1
    add.b 0(a2,d0.w),d1
    lsl.w #2,d0
    lea 152(a2),a0
    move.l 0(a0,d0.w),a0
    ext.w d1
    add.w d1,d1
    adda.w 0(a4,d1.w),a0
    cmp.w #82,d5
    blo .pres
n set 0
    rept 20
    move.l (a0)+,n(a1)
    move.l d3,n+4(a1)
n set n+8
    endr
    bra .avance
.pres
n set 0
    rept 20
    move.l (a0)+,n(a1)
n set n+8
    endr
.avance
    lea 160(a1),a1
    dbra d5,.ligne
    lea 3200(a1),a4
    move.l toile,a3
    lea 98*160(a3),a3
    divu #28,d7
    moveq #0,d1
    move.w d7,d1
    ; Réutiliser les 36 stations, chacune avec trois objets en anticipation.
.modulo
    cmp.w #36,d1
    blo.s .station
    sub.w #36,d1
    bra.s .modulo
.station
    move.w d1,Station
    swap d7
    move.w #128,d4
    sub.w d7,d4
    moveq #3,d7
.lampe
    moveq #0,d5
    move.b 0(a5,d7.w),d5
    beq .suite
    move.l #2400,d3
    divu d4,d3
    move.b 4(a5,d7.w),d2
    ext.w d2
    move.b 0(a6,d2.w),d2
    lea black_ticker+272640,a2
    add.b 0(a2,d3.w),d2
    ext.w d2
    add.w #160,d2
    move.w d3,d0
    ; Les décors longent le trottoir avec une marge pour le feuillage.
    lsr.w #2,d0
    add.w d3,d0
    addq.w #2,d0
    bsr BordRoute
.suite
    sub.w #28,d4
    dbra d7,.lampe
    clr.l (a4)
    bra Publie
Luminaire
    cmp.w #320,d1
    bhs .fin
    movem.l d0-d3,-(sp)
    move.l toile,a0
    move.w d5,d2
    mulu #160,d2
    adda.w d2,a0
    move.w d1,d2
    lsr.w #4,d2
    lsl.w #3,d2
    adda.w d2,a0
    and.w #15,d1
    move.w #$8000,d2
    lsr.w d1,d2
    lsr.w #1,d3
    move.w d5,d0
    subq.w #2,d0
    cmp.w d0,d3
    ble.s .hauteur
    move.w d0,d3
.hauteur
    ; Dérouler les mâts par huit lignes sur les longues montées.
    move.w d3,d0
    and.w #7,d0
    lsr.w #3,d3
    beq.s .queue
    subq.w #1,d3
.mat
n set 2
    rept 8
    or.w d2,n(a0)
n set n-160
    endr
    lea -1280(a0),a0
    dbra d3,.mat
.queue
    or.w d2,2(a0)
    lea -160(a0),a0
    dbra d0,.queue
    move.l a0,d0
    sub.l toile,d0
    divu #160,d0
    cmp.w #70,d0
    bhs .sans
    neg.w d0
    add.w #69,d0
    move.l a0,(a4)+
    move.w d0,(a4)+
    move.w #160,(a4)+
.sans
    movem.l (sp)+,d0-d3
.fin
    rts
    include "Riviera.s"
    section data
Direction dc.l 0
Caps incbin "export/caps.bin"
    section bss
Courbes ds.b 161*160
    section data
Nuances incbin "export/nuances.bin"
Pieds incbin "export/pieds.bin"
Bandes incbin "export/piste.bin"
Profils incbin "export/profils.bin"
    even
Dalles incbin "export/virages.bin"
    section text
