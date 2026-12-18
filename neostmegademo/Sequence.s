; Scènes du spectacle hors du vol. Les 3 pages sont espacées de 156 blocs de 256.
    ifd ESSAI_CALDEIRA
Temps dc.w 20592
    else
Temps dc.w 0
    endc
Instant dc.w 0
FaunePrete dc.w 0
Autre
    cmp.w #21800,Instant
    bhs .direct
    cmp.w #20592,Instant
    bhs Caldera
    move.w #3,zoneInitiale
    cmp.w #3000,Instant
    blo .dessin
    cmp.w #13524,Instant
    blo.s .prepare
    cmp.w #17524,Instant
    blo Gratitude
    cmp.w #19592,Instant
    bhs .dessin
    tst.w ErreurCube
    beq.s .lu
    jmp SortieFinale
.lu
    tst.w SouvenirPret
    bne .dessin
    st SouvenirPret
    lea CubeLZ,a0
    lea Facettes,a1
    bsr Ouvre
    bra .dessin
.prepare
    cmp.w #4250,Instant
    blo .charge
    cmp.w #7274,Instant
    blo Corniche
    cmp.w #8274,Instant
    blo .dessin
    ; Les animaux occupent le cache, les fontes suivent pendant le vortex.
    cmp.w #12274,Instant
    bhs.s .fontes
    tst.w FaunePrete
    bne .dessin
    st FaunePrete
    lea FauneLZ,a0
    lea Facettes,a1
    bsr Ouvre
    bra .dessin
.fontes
    clr.w FaunePrete
    tst.l Progres
    bne.s .forge
    lea PoliceLZ,a0
    lea Fonte,a1
    bsr Ouvre
.forge
    bsr PrepareForge
    bra .dessin
.charge
    bsr PrepareRoute
.dessin
    move.l toile,a0
    cmp.w #750,Instant
    blo.s .titre
    cmp.w #19592,Instant
    blo.s .direct
    cmp.w #20592,Instant
    bhs.s .direct
    ; Le logo final revient dans le cache, puis spectacle.c gère les pages.
    tst.w SouvenirPret
    beq.s .direct
    clr.w SouvenirPret
    lea LogoLZ,a0
    lea black_ticker,a1
    bsr Ouvre
.direct
    bsr Dessin
    bra Publie
.titre
    lea Haut,a1
    lea 640(a0),a0
    move.w #479,d7
.haut
    move.l (a1)+,(a0)+
    dbra d7,.haut
    lea 25280(a0),a0
    move.w #199,d7
.basTitre
    move.l (a1)+,(a0)+
    dbra d7,.basTitre
    move.l toile,a0
    lea 28800(a0),a0
    moveq #0,d0
    move.w #799,d7
.vide
    move.l d0,(a0)+
    dbra d7,.vide
    bsr Dessin
    bra Publie
Dessin
    pea Memoire
    pea Facettes
    pea Affiche
    pea Tables
    move.w Instant,-(sp)
    move.l toile,-(sp)
    jsr Spectacle
    lea 22(sp),sp
    rts
    include "Spectrum.s"
Horloge
    tst.w Demande
    beq.s .tic
    cmp.w #576,Attente
    bls .ok
    subq.w #1,Attente
    bsr Volets
    bra .ok
.tic
    ifd ESSAI_CALDEIRA
    ; Reprendre le combat avant la transition photo, sans réinitialiser le cache.
    cmp.w #21743,Temps
    bne.s .avance
    move.w #20592,Temps
    bra .ok
.avance
    endc
    addq.w #1,Temps
    move.w Temps,d0
    ; L’horloge logique des tableaux reste indépendante des interludes.
    cmp.w #20592,d0
    bne.s .recherche
    clr.w Temps
    bra.s .ok
.recherche
    ; Les solides pleins prolongent le papillon, avant la photo du vortex.
    cmp.w #12274,d0
    bne.s .liste
    move.w #21800,Temps
    bra.s .ok
.liste
    lea Transitions,a0
.candidat
    move.w (a0)+,d1
    beq.s .ok
    cmp.w d0,d1
    beq.s .photo
    addq.l #4,a0
    bra.s .candidat
.photo
    move.w (a0)+,Demande
    move.w (a0),ModePhoto
    move.w #624,Attente
    tst.w ModePhoto
    bmi.s .fixe
    add.w #288,Attente
.fixe
    subq.w #1,Temps
.ok
    tst.w Rideau
    beq.s .palette
    ; Aucun raster ni nouvelle palette sur la dernière page du tableau précédent.
    bsr Noir
    moveq #1,d0
    rts
.palette
    move.w Temps,d0
    move.l #Balayage,$120.w
    move.w #30,Palier
    cmp.w #21800,d0
    bhs Solides
    cmp.w #20592,d0
    bhs Magma
    cmp.w #750,d0
    blo.s .acier
    cmp.w #2000,d0
    blo.s .normal
    cmp.w #3000,d0
    blo.s .corail
    cmp.w #4250,d0
    blo LacPalette
    cmp.w #7274,d0
    blo RoutePalette
    cmp.w #8274,d0
    blo Portrait
    cmp.w #12274,d0
    blo Plasma
    cmp.w #13524,d0
    blo Vortex
    cmp.w #17524,d0
    blo.s .mega
    cmp.w #19592,d0
    blo Portrait
.acier
    movem.l Acier,d1-d4
    movem.l d1-d4,$ffff8250.w
    lsr.w #2,d0
    and.w #14,d0
    lea Eclat,a0
    move.w 0(a0,d0.w),$ffff825a.w
.normal
    moveq #0,d0
    rts
.corail
    movem.l Corail,d1-d4
    movem.l d1-d4,$ffff8250.w
    bra.s .normal
.mega
    movem.l Fiesta,d0-d7
    movem.l d0-d7,$ffff8240.w
    move.l #BordBas,$120.w
    move.b #199,$fffffa21.w
    move.b #8,$fffffa1b.w
    moveq #1,d0
    rts
Palier dc.w 30
Acier dc.w $002,$114,$236,$357,$567,$667,$677,$777
Corail dc.w $201,$401,$612,$723,$744,$756,$776,$777
Eclat dc.w $467,$467,$567,$677,$777,$677,$567,$467
Fiesta dc.w $001,$577,$245,$777,$102,$214,$336,$457,$577,$777,$201,$412,$721,$753,$775,$777
; Sur la dernière ligne PAL, encadrer la décision du GLUE par un passage à 60 Hz.
BordBas
    ; Attendre le front suivant pour s'affranchir de la durée du MOVEM interrompu.
    move.l a0,-(sp)
    move.l d0,-(sp)
    lea $fffffa21.w,a0
    move.w #199,d0
.attend
    cmp.b (a0),d0
    beq.s .attend
    clr.b $fffffa1b.w
    move.b #0,$ffff820a.w
    rept 12
    nop
    endr
    move.b #2,$ffff820a.w
    move.l (sp)+,d0
    move.l (sp)+,a0
    rte
RoutePalette
    movem.l Crepuscule,d0-d7
    movem.l d0-d7,$ffff8240.w
    move.w #$334,$ffff8242.w
    move.w #$746,$ffff8244.w
    move.l #Asphalte,$120.w
    move.b #96,$fffffa21.w
    move.b #8,$fffffa1b.w
    bra DefileSeulement
Asphalte
    clr.b $fffffa1b.w
    move.l #$1020334,$ffff8248.w
    move.l #$7360777,$ffff824c.w
    move.l #$1030324,$ffff8250.w
    move.l #$7350777,$ffff8254.w
    move.l #$1130223,$ffff8258.w
    move.l #$7250777,$ffff825c.w
    move.l #BasCouleur,$120.w
    move.b #85,$fffffa21.w
    move.b #8,$fffffa1b.w
    rte
LacPalette
    movem.l Crepuscule,d1-d7
    movem.l d1-d7,$ffff8240.w
    move.l Crepuscule+28,$ffff825c.w
    move.l #Onde,$120.w
    move.b #93,$fffffa21.w
    move.b #8,$fffffa1b.w
    bra DefileSeulement
Onde
    clr.b $fffffa1b.w
    movem.l d0-d5,-(sp)
    movem.l Lagune,d0-d5
    movem.l d0-d5,$ffff8248.w
    move.l #BasCouleur,$120.w
    ; Changer de palette dans la marge vide, après les 180 lignes du lac.
    move.b #88,$fffffa21.w
    move.b #8,$fffffa1b.w
    movem.l (sp)+,d0-d5
    rte
; Une palette par animal. La couleur zéro suit un dégradé de trente bandes
; qui s'éteint pendant les métamorphoses.
Solides
    sub.w #21800-3000,d0
    cmp.w #3999,d0
    bls.s Faune
    move.w #3999,d0
    bra.s Faune
Animaux
    sub.w #9274,d0
Faune
    moveq #0,d1
    move.w d0,d1
    divu #1000,d1
    move.w d1,d2
    swap d1
    move.w #999,d3
    sub.w d1,d3
    cmp.w d3,d1
    bls.s .proche
    move.w d3,d1
.proche
    lsr.w #4,d1
    cmp.w #7,d1
    bls.s .niveau
    moveq #7,d1
.niveau
    mulu #128,d1
    lea CielFaune,a0
    adda.w d1,a0
    move.w d2,d1
    mulu #1024,d1
    adda.w d1,a0
    lsl.w #5,d2
    lea PaletteFaune,a1
    adda.w d2,a1
    movem.l (a1),d0-d7
    movem.l d0-d7,$ffff8240.w
    ; Couples teinte, hauteur. La hauteur écrite sert à la bande d'après.
    move.w (a0)+,$ffff8240.w
    move.w (a0)+,d0
    move.b d0,$fffffa21.w
    move.b #8,$fffffa1b.w
    move.w (a0)+,TeinteSuivante
    move.w (a0)+,d0
    bne.s .bandes
    ; Ciel uni : une seule échéance, la ligne 180.
    move.l #BasCouleur,$120.w
    bra DefileSeulement
.bandes
    move.b d0,$fffffa21.w
    move.l a0,Ciel
    move.l #BandeCiel,$120.w
    bra DefileSeulement
Ciel dc.l 0
; La teinte est déjà dans l'instruction : elle doit atteindre le Shifter avant
; la ligne suivante, même derrière un MOVEM d'effacement.
BandeCiel
    move.w #0,$ffff8240.w
TeinteSuivante equ BandeCiel+2
    move.l a0,-(sp)
    move.l Ciel,a0
    move.w (a0)+,TeinteSuivante
    tst.w (a0)+
    beq.s .fin
    move.b -1(a0),$fffffa21.w
    move.l a0,Ciel
    move.l (sp)+,a0
    rte
.fin
    ; Dernière bande entamée : la prochaine échéance est la ligne 180.
    move.l (sp)+,a0
    move.l #BasCouleur,$120.w
    rte
    section data
    include "out/faune.i"
    section text
Plasma
    cmp.w #9274,d0
    bhs Animaux
    movem.l Lueurs,d0-d7
    movem.l d0-d7,$ffff8240.w
    bra Fixe
Portrait
    movem.l Peinture,d0-d7
    movem.l d0-d7,$ffff8240.w
    bra Fixe
Vortex
    and.l #65535,d0
    sub.w #12274,d0
    ; Courte poussée sur chaque noire du YM, sans rupture de phase.
    move.l d0,d7
    divu #24,d7
    moveq #0,d6
    move.w d7,d6
    swap d7
    cmp.w #4,d7
    blo.s .impact
    moveq #4,d7
.impact
    lsr.w #1,d0
    lsl.w #1,d6
    add.w d6,d0
    lsr.w #1,d7
    add.w d7,d0
    divu #12,d0
    swap d0
    add.w d0,d0
    lea Spirale,a0
    cmp.w #12899,Temps
    blo.s .roue
    lea Azur,a0
.roue
    add.w d0,a0
    movem.l (a0),d1-d6
    movem.l d1-d6,$ffff8248.w
    move.w #$246,$ffff8244.w
Fixe
    move.l #BasCouleur,$120.w
    move.b #180,$fffffa21.w
    move.b #8,$fffffa1b.w
DefileSeulement
    bsr Defilement
    moveq #1,d0
    rts
Crepuscule dc.w $001,$577,$235,$777,$102,$213,$325,$436
    dc.w $635,$735,$743,$753,$764,$775,$776,$777
Lagune dc.w $001,$102,$113,$225,$335,$434,$524,$634,$743,$754,$765,$777
Lueurs dc.w $001,$577,$205,$777,$014,$127,$547,$757
    dc.w $126,$257,$367,$677,$437,$557,$677,$777
Spirale
    rept 2
    dc.w $001,$103,$214,$425,$636,$746,$777,$477,$157,$036,$024,$012
    endr
Azur
    rept 2
    dc.w $001,$013,$024,$045,$056,$277,$777,$575,$257,$136,$114,$002
    endr
Peinture dc.w $001,$577,$026,$777,$102,$215,$336,$547,$301,$512,$733,$754,$766,$134,$157,$775
BasCouleur
    clr.b $fffffa1b.w
    movem.l d0-d7,-(sp)
    movem.l Encre,d0-d7
    movem.l d0-d7,$ffff8240.w
    movem.l (sp)+,d0-d7
    rte
Encre dc.w $001,$367,$616,$777,$135,$157,$377,$677,$424,$735,$746,$757,$743,$754,$775,$777
    include "Caldera.s"
    include "Route.s"
    include "Forge.s"
    section data
    even
Spectacle incbin "out/show.bin"
    even
    section text
