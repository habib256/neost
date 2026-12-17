; Décompression LZ4 en avant. A0 pointe sur la longueur suivie des octets.
Ouvre
    move.l (a0)+,d3
    move.l a0,a3
    adda.l d3,a3
.suite
    moveq #0,d4
    move.b (a0)+,d4
    moveq #0,d0
    move.w d4,d0
    lsr.w #4,d0
    beq.s .distance
    bsr.s .taille
    subq.l #1,d0
.litteraux
    move.b (a0)+,(a1)+
    dbra d0,.litteraux
    cmpa.l a3,a0
    beq.s .retour
.distance
    moveq #0,d1
    move.b (a0)+,d2
    move.b (a0)+,d1
    lsl.w #8,d1
    move.b d2,d1
    move.l a1,a2
    suba.l d1,a2
    moveq #15,d0
    and.w d4,d0
    bsr.s .taille
    addq.l #3,d0
.copie
    move.b (a2)+,(a1)+
    dbra d0,.copie
    sub.l #65536,d0
    bpl.s .copie
    bra.s .suite
.taille
    cmp.w #15,d0
    bne.s .retour
    moveq #0,d1
.plus
    move.b (a0)+,d1
    add.l d1,d0
    cmp.b #255,d1
    beq.s .plus
.retour
    rts

SouvenirPret dc.w 0
TexturesPretes dc.w 0
ErreurCube dc.w 0
Demande dc.w 0
Attente dc.w 0
Duree dc.w 0
ModePhoto dc.w 0
Transitions
    ; Fin, début suivant, illustration sur disque ou négative en mémoire.
    dc.w 750,7274,-2,8274,750,0
    dc.w 3000,3000,1,4250,4250,2,7274,20592,3
    dc.w 21744,8274,4,22808,12274,5,13524,13524,6
    dc.w 17524,17524,7,19592,19592,8,0
Projection
    clr.l Memoire
    clr.l Memoire+PAGE
    clr.l Memoire+2*PAGE
    move.w #3,zoneInitiale
    clr.w Amorced
    ; Le titre passe au portrait après la fermeture courte, sans chargement.
    cmp.w #-2,ModePhoto
    bne.s .illustration
.attend
    stop #$2300
    cmp.w #576,Attente
    bhi.s .attend
    move.w Demande,Temps
    clr.w Demande
    bra BoucleK
.illustration
    move.l $114.w,AncienC
    move.l #TopC,$114.w
    bset #5,$fffffa09.w
    ; Les sept premiers tableaux sont précédés d'un cylindre de textures.
    ; Le lecteur passe directement du fragment à la photo adjacente.
    move.w ModePhoto,d7
    cmp.w #7,d7
    bhs.s .seule
    mulu #10,d7
    add.w #66,d7
    tst.w TexturesPretes
    bne.s .saute
    move.w ModePhoto,d6
    mulu #9216,d6
    lea CubeLZ,a5
    adda.l d6,a5
    moveq #1,d6
    bsr .lit
    tst.w d0
    bne.s .perdu
    cmp.w #6,ModePhoto
    bne.s .photo
    st TexturesPretes
    bra.s .photo
.perdu
    st ErreurCube
    move.w ModePhoto,d7
    mulu #10,d7
    add.w #66,d7
.saute
    addq.w #2,d7
    bra.s .photo
.seule
    lsl.w #3,d7
    add.w #80,d7
.photo
    move.l dos,a5
    moveq #7,d6
    bsr.s .lit
    tst.w d0
    bne.s .echec
    bra.s .lu
.lit
.piste
    move.w #9,-(sp)
    move.w d7,d0
    and.w #1,d0
    move.w d0,-(sp)
    move.w d7,d0
    lsr.w #1,d0
    move.w d0,-(sp)
    move.w #1,-(sp)
    clr.w -(sp)
    clr.l -(sp)
    move.l a5,-(sp)
    move.w #8,-(sp)
    trap #14
    lea 20(sp),sp
    tst.w d0
    bne.s .retour
    lea 4608(a5),a5
    addq.w #1,d7
    dbra d6,.piste
.retour
    rts
.echec
    ; Ne jamais interpréter des données partielles comme des palettes.
    move.l dos,a1
    move.w #9199,d0
.vide
    clr.l (a1)+
    dbra d0,.vide
.lu
    ; Couper le timer C sous IPL 7. Effacé dans IERB pendant que le 68000 prend
    ; déjà son interruption, il laisse le MFP sans requête au cycle IACK : le
    ; processeur prend alors le vecteur 24 (MC68901 § 2.2.2) et le TOS termine
    ; le programme, vecteurs détournés encore en place.
    move.w sr,-(sp)
    or.w #$0700,sr
    bclr #5,$fffffa09.w
    move.l AncienC,$114.w
    move.w (sp)+,sr
.montre
    ; La troisième page reste hors affichage jusqu’au prochain tableau.
    ; Elle reçoit les palettes intermédiaires, calculées une seule fois.
    move.l reserve,a0
    move.l a0,Nuancier
    move.l dos,a1
    lea 32000(a1),a1
    move.w #2399,d7
.degrade
    move.w (a1)+,d0
    move.w d0,d1
    and.w #$666,d1
    lsr.w #1,d1
    move.w d1,d2
    and.w #$222,d2
    lsr.w #1,d2
    clr.w (a0)
    move.w d2,4800(a0)
    move.w d1,d3
    sub.w d2,d3
    move.w d3,9600(a0)
    move.w d1,14400(a0)
    sub.w d1,d0
    move.w d0,19200(a0)
    add.w d2,d0
    move.w d0,24000(a0)
    addq.l #2,a0
    dbra d7,.degrade
.pause
    cmp.w #576,Attente
    bhi.s .pause
    move.w #576,Duree
.repos
    stop #$2300
    tst.w Duree
    bne.s .repos
    bra BoucleK

AncienC dc.l 0
TopC
    addq.l #1,$4ba.w
    rte

Nuancier dc.l 0
Rideau dc.w 0
; Fermer les volets par rangées symétriques pendant la lecture. Le VBL
; écrit sur la page figée avant le début de la zone visible.
Volets
    move.w Attente,d0
    sub.w #576,d0
    tst.w ModePhoto
    bmi.s .court
    sub.w #24,d0
    bmi .ferme
    and.l #65535,d0
    divu #3,d0
    cmp.w #100,d0
    bhs .fin
    moveq #0,d6
    bra.s .rangee
.court
    subq.w #4,d0
    bmi .ferme
    cmp.w #40,d0
    bhs .fin
    lsr.w #1,d0
    mulu #5,d0
    moveq #4,d6
.rangee
    move.w #99,d1
    sub.w d0,d1
    mulu #160,d1
    move.l face,a0
    adda.l d1,a0
    move.l face,a1
    lea 32000(a1),a1
    suba.l d1,a1
    moveq #0,d2
.ligne
    rept 40
    move.l d2,(a0)+
    move.l d2,-(a1)
    endr
    dbra d6,.ligne
.fin
    rts
.ferme
    st Rideau
    rts
Rayon
    move.w Attente,d0
    cmp.w Duree,d0
    bne.s .image
    move.l dos,d0
    move.l reserve,dos
    move.l face,reserve
    move.l d0,face
    lsr.l #8,d0
    lea $ffff8201.w,a0
    movep.w d0,0(a0)
    bsr Noir
    bra .son
.image
    move.l face,a0
    lea 32000(a0),a0
    move.w #576,d0
    sub.w Duree,d0
    cmp.w Duree,d0
    bls.s .index
    move.w Duree,d0
.index
    lsr.w #2,d0
    cmp.w #6,d0
    bhs.s .plein
    move.l Nuancier,a0
    mulu #4800,d0
    adda.l d0,a0
.plein
    lea $ffff8240.w,a1
    clr.w (a1)
    lea $ffff8209.w,a2
    moveq #49,d7

    moveq #0,d0
    moveq #16,d1
.sync
    move.b (a2),d0
    beq.s .sync
    sub.w d0,d1
    lsl.w d1,d0
    rept 72
    nop
    endr
.bloc
rang set 0
    rept 4
    rept 3
    movem.l (a0)+,d0-d6/a4
    movem.l d0-d6/a4,(a1)
    rept 4
    nop
    endr
    endr
    iflt rang-3
    lea -96(a0),a0
    nop
    nop
    nop
    else
    nop
    nop
    dbra d7,.bloc
    endc
rang set rang+1
    endr
.son
    jsr JoueVol
    jsr LitClavier
    bne SortieFinale
.fin
    subq.w #1,Duree
    bne.s .rte
    bsr Noir
    st Rideau
    move.w Demande,Temps
    clr.w Demande
.rte
    movem.l (sp)+,d0-d7/a0-a6
    rte

Noir
    lea $ffff8240.w,a1
    moveq #0,d0
    rept 8
    move.l d0,(a1)+
    endr
    rts

