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
    ; Les deux premières pistes en fin de page dos : palettes compactées et fin
    ; des bits. Les six autres vont droit dans l'écran du TOS, lignes 1 à 173.
    ; Les préparations se glissent entre deux pistes, pendant que le lecteur
    ; attend le secteur 1 de la suivante (moins d'un tour chacune).
    clr.w PhotoPerdue
    move.l dos,a5
    lea Tampon(a5),a5
    moveq #1,d6
    bsr .lit
    tst.w d0
    bne .echec
    move.w d7,-(sp)
    bsr Prepare512
    move.w (sp)+,d7
    move.l $44e.w,a5
    lea 160(a5),a5
    moveq #0,d6
    bsr .lit
    tst.w d0
    bne .echec
    move.l a5,-(sp)
    move.w d7,-(sp)
    bsr Sombres512
    move.w (sp)+,d7
    move.l (sp)+,a5
    moveq #4,d6
    bsr .lit
    tst.w d0
    bne .echec
    bra .lu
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
    ifd LENT
    ; Essai d'un lecteur lent (show.sh avec OPTIONS=-DLENT=n) : n/200 s de plus par piste.
    move.l $4ba.w,d0
    add.l #LENT,d0
.lent
    cmp.l $4ba.w,d0
    bhi.s .lent
    moveq #0,d0
    endc
    lea 4608(a5),a5
    addq.w #1,d7
    dbra d6,.piste
.retour
    rts
.echec
    ; Ne jamais montrer des données partielles : l'image reste noire.
    st PhotoPerdue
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
    ; Les deux niveaux clairs vont dans la page fermée par les volets.
.volets
    tst.w Rideau
    bne.s .clairs
    stop #$2300
    bra.s .volets
.clairs
    move.l dos,a0
    move.l reserve,a1
    move.l dos,a3
    lea BLOC(a3),a3
    move.l face,a4
    lea BLOC(a4),a5
    bsr Clairs
    lea Niveaux,a0
    move.l reserve,d0
    move.l d0,(a0)+
    add.l #BLOC,d0
    move.l d0,(a0)+
    move.l dos,d0
    add.l #BLOC,d0
    move.l d0,(a0)+
    move.l face,d0
    move.l d0,(a0)+
    add.l #BLOC,d0
    move.l d0,(a0)+
    move.l dos,(a0)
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
    bhs .bas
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
.bas
    ; Remerciements : la bordure du bas est ouverte et la page montre 47 lignes
    ; de plus. Elles se ferment d'abord, douze par pas, avant les volets.
    cmp.w #13524,Temps
    blo .fin
    cmp.w #17524,Temps
    bhs .fin
    cmp.w #104,d0
    bhs .fin
    sub.w #100,d0
    mulu #12*160,d0
    move.l face,a0
    adda.l #32000,a0
    adda.l d0,a0
    moveq #0,d2
    move.w #12*40-1,d1
.sous
    move.l d2,(a0)+
    dbra d1,.sous
    rts
Rayon
    move.w Attente,d0
    cmp.w Duree,d0
    bne.s .image
    ; Première trame : l'écran du TOS porte l'illustration, prise en compte à la
    ; trame suivante. Le noir tient jusque-là.
    move.l $44e.w,d0
    lsr.l #8,d0
    lea $ffff8201.w,a0
    movep.w d0,0(a0)
    bsr Noir
    bra .son
.image
    move.w #576,d0
    sub.w Duree,d0
    cmp.w Duree,d0
    bls.s .index
    move.w Duree,d0
.index
    ; Fondu : six niveaux de quatre trames à chaque extrémité. Au niveau 0, les
    ; registres restent nuls depuis Noir ou depuis la bordure du bas.
    lsr.w #2,d0
    beq.s .son
    tst.w PhotoPerdue
    bne.s .son
    cmp.w #6,d0
    bls.s .niveau
    moveq #6,d0
.niveau
    subq.w #1,d0
    lsl.w #2,d0
    lea Niveaux,a0
    move.l 0(a0,d0.w),a4
    bsr Affiche512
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

; Palettes d'une illustration : 199 lignes de 48 mots puis 16 mots nuls (BLOC
; octets). Le fondu en garde six jeux : les niveaux 1 à 5 puis les couleurs.
BLOC equ 199*96+32
; Les deux dernières pistes lues finissent la page dos.
Tampon equ Ecart-9216
; Place des palettes compactées en tête des pistes lues (gallery.py).
FLUX equ 9216-(31840-6*4608)
Niveaux ds.l 6
PhotoPerdue dc.w 0

; Après les deux premières pistes : ligne 0 vide et fin des bits dans l'écran du
; TOS, palettes complètes au début de la page dos. Rien dans la page affichée.
Prepare512
    move.l $44e.w,a1
    moveq #39,d0
.haut
    clr.l (a1)+
    dbra d0,.haut
    move.l $44e.w,a1
    lea 160+6*4608(a1),a1
    move.l dos,a0
    adda.l #Tampon+FLUX,a0
    move.w #(31840-6*4608)/4-1,d0
.bits
    move.l (a0)+,(a1)+
    dbra d0,.bits
    move.l dos,a0
    lea Tampon(a0),a0
    move.l dos,a1
    bra Palettes512
; Puis, après la piste suivante, les niveaux sombres.
Sombres512
    move.l dos,a0
    move.l reserve,a1
    lea BLOC(a1),a2
    move.l dos,a3
    lea BLOC(a3),a3
    bra Sombres

; Décompacter les palettes. A0 : flux, A1 : sortie (BLOC octets).
; Flux : un mot, décalage des octets depuis le début du flux ; puis des bits par
; mots longs, poids fort d'abord ; puis un octet par couleur, rrrgggbb, dont le
; dernier bit du bleu suit dans les bits. Ligne 1 : les 45 couleurs (les
; registres 0, 16 et 32 restent noirs). Lignes suivantes : un bit par registre,
; 1 si sa couleur change, suivi alors de la couleur.
Palettes512
    move.w (a0)+,d0
    lea -2(a0,d0.w),a2
    move.l #$80000000,d5
    moveq #2,d6
.premiere
    clr.w (a1)+
    moveq #14,d7
.registre
    bsr.s .couleur
    dbra d7,.registre
    dbra d6,.premiere
    move.w #197,d4
.ligne
    moveq #2,d6
.palette
    clr.w (a1)+
    moveq #14,d7
.suivant
    add.l d5,d5
    bne.s .lu
    move.l (a0)+,d5
    addx.l d5,d5
.lu
    bcs.s .change
    move.w -96(a1),(a1)+
    dbra d7,.suivant
    dbra d6,.palette
    dbra d4,.ligne
    bra.s .fond
.change
    bsr.s .couleur
    dbra d7,.suivant
    dbra d6,.palette
    dbra d4,.ligne
.fond
    moveq #7,d0
.nul
    clr.l (a1)+
    dbra d0,.nul
    rts
.couleur
    moveq #0,d0
    move.b (a2)+,d0
    move.w d0,d1
    and.w #$e0,d1
    lsl.w #3,d1
    move.w d0,d2
    and.w #$1c,d2
    lsl.w #2,d2
    or.w d2,d1
    and.w #3,d0
    add.l d5,d5
    bne.s .bit
    move.l (a0)+,d5
    addx.l d5,d5
.bit
    addx.w d0,d0
    or.w d1,d0
    move.w d0,(a1)+
    rts

; Niveaux du fondu, deux couleurs par mot long, sans retenue entre composantes.
; A0 : couleurs c. Sorties : A1 c/4, A2 c/2 - c/4, A3 c/2.
Sombres
    move.l #$06660666,d6
    move.l #$02220222,d5
    move.w #BLOC/4-1,d7
.long
    move.l (a0)+,d0
    and.l d6,d0
    lsr.l #1,d0
    move.l d0,(a3)+
    move.l d0,d1
    and.l d5,d1
    lsr.l #1,d1
    move.l d1,(a1)+
    sub.l d1,d0
    move.l d0,(a2)+
    dbra d7,.long
    rts
; A0 : c, A1 : c/4, A3 : c/2. Sorties : A4 c - c/2, A5 c - c/2 + c/4.
Clairs
    move.w #BLOC/4-1,d7
.long
    move.l (a0)+,d0
    sub.l (a3)+,d0
    move.l d0,(a4)+
    add.l (a1)+,d0
    move.l d0,(a5)+
    dbra d7,.long
    rts

    include "Ligne512.s"

Noir
    lea $ffff8240.w,a1
    moveq #0,d0
    rept 8
    move.l d0,(a1)+
    endr
    rts

