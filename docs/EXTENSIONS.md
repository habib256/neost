# Extensions NeoST — matériel d'époque que l'ST n'avait pas d'origine

Matériel optionnel que NeoST ajoute à l'Atari : modem Hayes, EtherNEC et NetUSBee avec leur NAT
intégré, appareils MIDI de l'hôte, anneau MIDI, UltraSatan, clés du port cartouche et périphériques
des ports. Chaque section donne le modèle, ses options (headless, GUI, `neost.cfg`), ses sources et
ses bancs. L'ouvrir pour brancher, corriger ou tester l'une de ces extensions. Le détail USB du
NetUSBee est dans [NETUSBEE.md](NETUSBEE.md), l'installation de STinG dans [Réseau — installer STinG (EtherNEC + NAT, modem)](TEST_SOFTWARE.md#réseau--installer-sting-ethernec--nat-modem).

La [Nova ET4000](NOVA.md) occupe le bus VME. Les services virtuels [NatFeats](WORKSTATION.md)
ont leurs propres options et pilotes.

> **Statut commun.** Toutes **inactives par défaut**, sans effet sur les étalons (aucune
> n'ouvre de socket depuis `tools/run_all.py`). Hatari n'a aucun équivalent ; UltraSatan et
> NetUSBee sont consignés comme divergences délibérées dans
> [HATARI_DIVERGENCES § 16](HATARI_DIVERGENCES.md#16-extensions-neost-sans-équivalent-hatari).
> Le cœur (`neost_core`) ne fait que *signaler* ; l'I/O réelle vit dans `neost_net` (frontends),
> et celles qui ouvrent des sockets ne sont construites qu'avec `NEOST_WITH_NET`.
>
> Toutes reproduisent du matériel que les Atariens ont réellement branché :
>
> | Extension | Nature | Réalité matérielle |
> |-----------|--------|--------------------|
> | [UltraSatan](#ultrasatan--interface-sdmmc-sur-le-bus-acsi---ultrasatan-gui-hard-disks) | stockage SD sur ACSI | **matériel réel** (Jookie) |
> | [NetUSBee](#netusbee--ne2000--hôte-usb-isp1160-sur-le-port-cartouche---netusbee-gui-network) | Ethernet + USB, port cartouche | **matériel réel** |
> | [EtherNEC](#ethernec--ne2000-sur-le-port-cartouche---ethernec-gui-network) | NE2000, port cartouche | **matériel réel** (montage T. Redelberger) |
> | [Modem Hayes](#modem-hayes-sur-rs-232---modem-gui-network) | pont RS-232 → TCP | équivalent des modems WiFi ESP8266 vendus pour ST |
> | [Appareils MIDI hôtes](#appareils-midi-de-lhôte--le-câble-din-du-st-vers-du-vrai-matériel) | expandeur/clavier branché sur la machine | **c'est le câble DIN du ST** |
> | [Anneau MIDI](#anneau-midi-réseau--midimaze-en-ligne---midi-net-hpl) | MIDIMaze sur UDP | transpose un câblage MIDI réel |
> | [Clés Steinberg et C-Lab](#clés-du-port-cartouche--steinberg-cubase-et-c-lab-notator---dongle-gui-dongles) | PAL16R8 / EPLD sur /ROM3 | **matériel réel** (clés noire et rouge de Cubase, clé Notator) |
> | [Périphériques des ports](#périphériques-des-ports--un-par-port--clés-joystick--série-dac-pro-sound-boutons---plug-gui-dongles) | clés joystick/RS-232, DAC parallèle, boutons Multiface/URC | **matériel réel** (11 adaptateurs, inventaire Steem SSE) |
>
> Le [NAT intégré](#nat-intégré---nat-gui-network) n'est pas un matériel : c'est le câble hôte de
> la NE2000 (EtherNEC, NetUSBee).

## Modem Hayes sur RS-232 (`--modem`, GUI Network)

Un modem émulé sur l'USART MFP : les commandes `AT` ouvrent de vraies connexions TCP
(`ATDT hôte:port` → `CONNECT`, pont transparent octets ↔ socket ; `+++`/`ATH` pour
raccrocher ; `DCD` suit la porteuse). C'est le grand débloqueur du logiciel d'époque —
terminaux, BBS, et les piles TCP/IP historiques **STiK/STinG en SLIP/PPP**. Repose sur
`Mfp::receiveByte` (injection RX **cadencée** au débit série via `Scheduler::SERIAL_RX`,
IRQ RxFull par octet — un pilote qui compte sur le rythme du fil ne perd aucun octet).
Vérifié : `dev/netdemo/MODMTEST.C` (binaire `MODMTEST.TOS` produit par `build.sh`) ↔ serveur TCP local (`CONNECT 9600`, bannière reçue), et
**bout-en-bout sur Internet** (2026-08-22) — `tools/make_net_test.py` génère une disquette
dont l'`AUTO\NETTEST.PRG` compose `ATDT theoldnet.com:80`, envoie une requête HTTP à la
main et affiche la réponse : en-têtes (`Content-Length`, `X-Powered-By: Express`) puis le
HTML. C'est le chemin qui marche **sans pile TCP/IP côté ST** (le modem est un pont
transparent octets ↔ socket) ; interactivement, `UNITERM.PRG` fait la même chose.

```sh
python3 tools/make_net_test.py /tmp/nettest.st theoldnet.com /
./build/neost-headless roms/etos192us.img --machine megast --mem 1m --mono \
    --modem --disk /tmp/nettest.st --frames 2500 --screenshot out.ppm
```

Les deux pièges du programme de test (compteur 200 Hz `$4BA` en mémoire basse protégée, d'où
`Super(0)` ; console ST qui n'enroule pas les lignes, d'où le repli à 78 colonnes) sont expliqués
dans `tools/make_net_test.py`. Code du modem : `src/net/HayesModem.cpp`.

**Numérotation asynchrone** : résolution DNS et connexion (délai 5 s) tournent
sur un fil hôte ; `CONNECT` ou `NO CARRIER` arrive à la trame qui suit l'issue, sans geler
le fil d'émulation ni le GUI. Tout caractère reçu pendant la numérotation l'abandonne
(`NO CARRIER`, [B] Hayes 44-012, p. D-13). NeoST tolère le caractère de saut de ligne S4 et NUL pour laisser
passer les fins de ligne doubles. Le fil hôte d'une numérotation abandonnée vit jusqu'à
l'issue de sa connexion : au-delà de quatre numérotations en vol (2026-12-08), `ATD` répond
`NO CARRIER` et le journal le dit. **DTR** (PSG port A bit 4, actif bas ; [D] Hatari `psg.c:96-97` @ f0736b24, « IOA4 : connected to RS232C port DTR » ; le sens actif bas n'y figure pas, [E], à lire sur le schéma 520ST au pilote de ligne de DTR) est suivi par
`AT&Dn` sur un **front** active → inactive : `&D0` ignore, `&D1` repasse en mode commande,
`&D2` (défaut) raccroche et rend `OK`, `&D3` réinitialise. Le **reset du ST** remet le port A du PSG au
repos : DTR retombe et un appel en cours est raccroché sous `&D2`, comme sur le fer — le
modem lui-même n'a pas de ligne de reset. Un logiciel qui ne touche jamais à DTR garde un
modem utilisable. **Échappement `+++` avec temps de garde** : silence, trois
`+`, silence, chacun de S12 trames émulées (50 par défaut, 1 s à 50 Hz, ~0,83 s à 60 Hz ; 0 : sans silence). S2 choisit le
caractère, S3 à S5 la fin de ligne, le saut de ligne et l'effacement ;
`OK` arrive à la fin du silence final. Sans temps de garde, tout `+++` d'un
transfert binaire (ZMODEM, archive) avalerait ses trois octets et passerait en mode
commande au milieu du flux. Les `+` d'un échappement avorté repartent comme données, dans
l'ordre. Les lignes `AT` enchaînent plusieurs commandes (`AT&FE0&D2`) ; `Sn?`
rend la valeur gardée, d'usine au départ ; seuls `S0` et `S25` agissent. `V0/V1`, `Q0` à `Q2` et
`X0` à `X4` règlent les codes de résultat, encadrés de CR LF sous `V1`. `ATZ` ignore le reste de la
ligne, `ATO` sans appel répond `ERROR`, `ATH1` décroche. `&D1` et `&D2` attendent `S25` ; `&D3`
réinitialise aussitôt et sans code ([B] Hayes 44-012, p. 1-6, 1-13 à 1-15, 1-18, 1-28 à 1-36). Les espaces sont admis dans les commandes de base. `ATE` accepte
0 ou 1. Au-delà de 200 caractères (préfixe compris), le modem répond `ERROR` au
retour chariot et écarte la ligne entière. NeoST fixe la limite à 200 ; les espaces,
la commande d’écho et le traitement du dépassement sont de grade [B].
[UIT-T V.250 (07/2003), §§ 5.2.1, 5.5 et 6.2.4](https://www.itu.int/rec/T-REC-V.250-200307-I/en).
Les autres comportements Hayes ci-dessus sont de grade [B] : Hayes, *Technical Reference for
Hayes Modem Users*, réf. 44-012 (1993), p. 1-18 (`&D`), 1-34 (`S0`), 1-53 (`+++`), D-13
(abandon) ; c'est la référence d'une famille, pas d'un modèle. Le défaut `&D2` est un choix de NeoST, pour qu'un logiciel qui raccroche par DTR marche sans réglage ; Hayes livre `&D0` (p. 1-26 et B-9), que rend `AT&D0`. Contrôle local : `tests/hayes_modem_logic.cpp`
(cible `neost-modem-test`, palier `fast`, écouteur TCP sur 127.0.0.1).

### Ports du modem

En headless : `--modem-port st` (USART du MFP, défaut), `serial1`
(USART du second MFP du TT, trois fils) ou `modem2` (canal B du SCC du Mega STE, du TT
et du Falcon). Sur `modem2`, le modem maintient DSR active sur /SYNC (RR0 D4 en asynchrone ; [B] Zilog, *SCC/ESCC User Manual* UM010902-0609, p. 59 et RR0 D4 p. 176, pages imprimées, soit p. 66 et 183 du PDF ; DSR sur /SYNC : [B] schéma Mega STE rév. 2 du 25 avril 1990, f. 10, UA04, broches 12 et 33 sur les nets DSRA* et DSRB* ; pour le TT, C301762-001 f. 9, et le Falcon, rév. L f. 10, la citation vient de `src/io/Scc.hpp` et ces deux feuilles n'ont pas été rouvertes ici).
La porteuse pose l'entrée /DCD du canal (RR0 D3 ; [B] même manuel, p. 176-177 imprimées), DTR se lit
dans WR5 D7 ([B] même manuel, p. 152 imprimée) à chaque trame et le flux entrant s'arrête à la file de 256 octets du canal
(4 096 côté MFP). RI n'est câblée que sur le TT (GPIP3 du MFP2 ; [B] Atari, *TT030 Hardware Reference Manual*, juin 1990, § V, p. 30 du PDF : « GPIP3 Ring Indicator (SCC B) ») ; la broche du Mega STE
et du Falcon reste [F]. Écart : `src/core/Machine.hpp` (`setModem2RingIndicator`) cite depuis [B] la GPIP6 du MFP pour le Falcon (Service Guide C303062-001 § 2.3.3, broche 106) et un récepteur à sortie libre pour le Mega STE (schéma rév. 2 f. 10), et le code câble la RI du Falcon. Le GUI les offre sur la page Network (liste *Modem port*, les seuls
ports de la machine) ; la clé `modem_port=` est relue par `--from-cfg`. Un port absent de la
machine courante (Serial 1 hors TT, Modem 2 sans SCC) branche l'USART du MFP sans changer la
clé, et le GUI le dit.

### Appel entrant

`--modem-listen [127.0.0.1:|0.0.0.0:]PORT` (local par
défaut) : une connexion TCP au port fait sonner le modem — `RING`, et RI assertée pendant
100 trames sur 300 (2 s sur 6 à 50 Hz, cadence nord-américaine, [E] ; [B] 47 CFR § 68.306 (d)(3), éd. 1998, n'en donne que les bornes) ; `ATA` décroche,
`ATS0=n` décroche seul à la n-ième sonnerie, `ATS0?` relit le registre. Un appel
non décroché au bout de dix sonneries est rejeté. Un appel en cours laisse le suivant en
file d'attente TCP. Numéroter pendant qu'un appel sonne prend la ligne : l'appelant est
rejeté (2026-12-08). La liste blanche de domaines ne filtre que les appels sortants.
Banc : `tools/run_tt_serial.py` (TT, Modem 2). GUI : champ *Answer calls* de la page Network
(clé `modem_listen=`, relue par `--from-cfg` quand `modem=1`), port écouté affiché.

## EtherNEC — NE2000 sur le port cartouche (`--ethernec`, GUI Network)

Émulation de la carte réseau NE2000 vue par le port ROM (montage
[EtherNEC](https://github.com/EmmanuelKasper/ethernec) de Dr. Thomas Redelberger), pour
faire tourner les pilotes libres **STinG (`.STX`), MiNTnet (`.XIF`) et MagiCNet SANS
modification**. Le port cartouche étant en lecture seule et sans ligne A0, tout est
encodé dans l'adresse :

* **lire** le registre `n` : lecture à `$FA0000 + n*512` (/ROM4) ;
* **écrire** `d` dans `n` : *fausse lecture* à `$FB0000 + n*512 + d*2` (/ROM3).

Source : `BUSENEC.I` du pilote de l'auteur du montage (`getBUS` lit via `rom4=$FA0000`, `putBUS`
écrit via `rom3=$FB0000`) ; ce fichier n'est ni épinglé ni rouvert ici, [E]. Le même câblage se lit en [D] MiSTery `atarist/atarist_sdram.sv:1081-1089` @ a00deb5b : lecture sous /ROM4, écriture sous /ROM3, registre sur A13-A9, donnée sur A8-A1. ⚠ Les selftests partagent leurs constantes avec l'émulation : seul le
vrai `ENEC.STX` (bancs STinG du NAT, plus bas) prouve le sens des deux fenêtres.

Décodé dans `Bus::read8Slow` (`src/io/Ne2000.cpp`). Modèle DP8390 classique (pages 0/1,
anneau de réception avec en-tête 4 octets, Remote DMA, filtrage MAC/broadcast). Backend
physique = interface `NetBackend` (boucle locale, ou NAT intégré avec `--nat` ; pcap = point d'extension). **Exclusif d'une cartouche montée** (conflit de
fenêtre $FA0000 — le montage est refusé avec message). Auto-test : `--enec-selftest`
(palier `fast`, qui vérifie aussi la PROM et sa lecture seule).

**Fidélité à la fiche DP8390D** ([B] National, juillet 1995, § 10) :

* **Un accès mot est un seul cycle /ROM.** L'effet de bord (écriture registre, avance du
  Remote DMA, `TXP`) joue une fois ; la carte ne pilote que D8-D15, l'octet impair rend
  `$FF`. Un `move.w` au port données consomme un octet, un `move.w` de `CR=$26` émet la
  trame une fois.
* **Lectures de la page 0** : `TSR` (PTX après émission), `NCR` = 0, `RSR` (PRX, PHY pour
  broadcast/multicast, MPA, DIS en mode moniteur), compteurs `CNTR0-2` effacés à la
  lecture.
* **Page 2** : elle relit `PSTART/PSTOP/TPSR/RCR/TCR/DCR/IMR` ; ses écritures sont
  ignorées.
* **Réception** : rien n'entre carte stoppée (`STP`, état de mise sous tension) ; `TXP`
  sous `STP` n'émet rien. `RCR` est honoré : broadcast si `AB`, multicast si `AM` et que le
  hachage CRC désigne un bit posé des `MAR`, adresse physique si `PRO` ou égale aux `PAR` ;
  mode moniteur (`MON`) : rien n'est rangé, `CNTR2` compte. Un pilote doit donc démarrer
  la carte et poser `AB` pour recevoir ARP et DHCP, comme sur le fer.

**La puce est une RTL8019AS** ([B] Realtek, spécification LS003.8 du
2000-08-20, rapatriée par `tools/setup_silicon_refs.sh`) — celle du NetUSBee et des cartes
NE2000 les plus courantes sur l'EtherNEC. Là où elle s'écarte de la DP8390D, elle l'emporte :

* **Identifiants** : `$0A/$0B` de la page 0 se lisent `$50`/`$70` (« P », « p »).
* **`CLDA0/1`** (page 0, `$01/$02`) : fin de la trame lue après une émission
  (`TPSR·256 + TBCR`), `CURR·256 + 4` après une réception (la DMA locale finit par
  l'en-tête), `CURR·256` après un rejet.
* **Page 2** en lecture seule : les pointeurs internes de la DP8390D (Remote/Local Next
  Packet Pointer, Address Counter) n'existent pas sur la RTL8019AS (`$03`, `$05-$0B`
  réservés). `RCR`, `TCR` et `DCR` s'y relisent avec leurs bits « Always 1 » ; `DCR.LAS`
  vaut 1 à la mise sous tension.
* **Paquets courts (`AR`)** : une trame de moins de 64 octets (FCS compris) est rejetée
  sauf `AR`. L'émetteur bourre : le NAT, STinG et MiNTnet le font ; seul un bouclage
  d'une trame trop courte en produit une. Le câble virtuel ne transporte
  pas les erreurs physiques qui permettraient d’exercer `SEP`.
* **Page 3** : `9346CR` (modes normal, auto-load, programmation, écriture de
  configuration), `BPAGE`, `CONFIG0-4`, `CSNSAV` = 0, `INTR`. Les `CONFIG` ne s'écrivent
  qu'en mode `EEM=11`, sur les seuls bits que la fiche ouvre (`VERID`, `IRQEN`,
  `PL/BSELB`, `SLEEP/PWRDN`) ; l'auto-load (`EEM=01`) les recharge et remet `CR` à `$21` ;
  le port reset ne les touche pas. `PWRDN` coupe émission et réception ; `EEM=10` coupe
  la DMA. Mode RT jumperless : le readme du NetUSBee fait couper la piste de `JP` une
  fois l'EEPROM programmée.
* **Bits de statut** [B] Les essais de la fiche Realtek p. 46–47 départagent
  les descriptions contradictoires des pages 10 et 14. Après succès en
  mode 3, TSR vaut $03. Dans les tests de CRC, RSR vaut $01 ou $02.
* Restent [F] le contenu et la programmation de la 9346, les lectures des
  registres réservés, la durée de l’auto-load et le mode 2 de HLTCLK.
  Les mesures à faire figurent dans `src/io/Ne2000.cpp`.

**PROM d'adresse station** : 32 octets visibles à RSAR=0 par Remote
DMA. La MAC y est doublée (octets 0-11) et la signature `WW` ($57) occupe les octets
28-31, celle que teste `ne.c`. Une PROM 8 bits câblée sur les deux moitiés du bus donne
cette disposition, la même que QEMU. [B] Realtek LS003.8, § 6.3, p. 38 du PDF, ne donne que l'« NE2000 IDPROM » de 14 octets, adresse Ethernet en tête ; le doublement et la signature `WW` restent [E] : `ne.c` de Linux et `ne2000.c` de QEMU sont nommés sans ligne ni révision, à épingler et citer. Elle est en lecture seule : une écriture Remote DMA
n'y change rien. Comme sur une vraie NE2000, la puce ne charge pas les PAR depuis la PROM :
c'est le pilote qui la lit et recopie la MAC. **MAC par défaut `02:4E:53:54:00:01`** :
adresse localement administrée (bit 1 du premier octet, « NST » en ASCII), fixe pour que
les runs restent déterministes. Aucun OUI de fabricant n'est documenté pour l'EtherNEC, qui
accepte n'importe quelle carte ISA NE2000, ni pour le NetUSBee ; une adresse inventée ne
doit pas usurper un OUI réel.

### Diagnostics de la RTL8019AS : bouclage, FIFO, CRC, interruptions

Le banc `--enec-selftest` accède aux registres par le port cartouche du ST.
Les trois sources [B] sont consultables sous `extern/datasheets/`. Les numéros
de page sont ceux des documents imprimés.

* Realtek, *RTL8019AS*, LS003.8 du 20 août 2000, SHA-256 `c6147648…`.
* National Semiconductor, *DP8390D/NS32490D*, juillet 1995, SHA-256 `14476839…`.
* National Semiconductor, *Guide to Loopback Using the DP8390 Chip Set*,
  AN-858, octobre 1992, SHA-256 `035e3d9a…`.

| Vérification | Comportement contrôlé | Preuve |
|---|---|---|
| 1. Trajet | DCR.LS à zéro et TCR.LB à 1 ou 2 isolent le câble. En mode 3, la trame sort et le trafic entrant peut modifier le résultat. | Realtek p. 13, 44–45 |
| 2. FIFO | La réception commence en case zéro. Les huit cases conservent les cinq derniers octets et le compteur bas, haut, haut. Le compteur reboucle à 2 048. | Realtek p. 45, AN-858 p. 4, fig. 5–6 |
| 3. Génération du CRC | En bouclage avec TCR.CRC à zéro, la puce ajoute le FCS. Sur adresse reconnue, le vérificateur indisponible se traduit par une erreur CRC. | Realtek p. 13 et 46, test 3A, AN-858 p. 5 |
| 4. Vérification du CRC | En bouclage interne avec TCR.CRC à un, le pilote fournit les quatre octets dans TBCR. Une inversion d’un bit suffit à lever RXE. | Realtek p. 46, test 2B |
| 5. Filtrage | Un destinataire refusé masque l’erreur CRC. L’adresse de groupe `01:00:5E:00:00:01` sélectionne FB31. Le banc essaie aussi FB30 seul. | Realtek p. 46, test 3B, DP8390D p. 3, 29 et 32 |
| 6. Réception de diagnostic | Une trame correcte met PRX dans RSR. ISR.PRX reste nul et CURR ne bouge pas, puisqu’aucun paquet ne rejoint la mémoire de réception. | Realtek p. 46 |
| 7. Compteur d’erreurs | CNTR1 monte sur erreur CRC, déclenche CNT au passage à 128, plafonne à 192 puis s’efface à la lecture. | Realtek p. 12 et 14, DP8390D p. 29 et 32 |
| 8. Interruptions | Masquer la dernière source libère IRQ en conservant la demande dans ISR. Acquitter une seule de deux sources actives maintient IRQ. | Realtek p. 12–13, DP8390D p. 20–21 |
| 9. Arrêt et débordement | RST ne s’acquitte pas par écriture. START libère le reset après STOP. En cas de manque de place, OVW, RXE et RST sont observables. Avancer BNRY libère les tampons. | Realtek p. 12 et 14, DP8390D p. 10 et 20 |
| 10. Anneau normal | La longueur comprend le FCS. L’en-tête occupe quatre octets supplémentaires en RAM. Avec 250 octets avant FCS sur la dernière page, deux octets du FCS reviennent à PSTART. | DP8390D p. 3 et 10–11 |

**Lecture des diagnostics** pour une destination physique après effacement
d’ISR, avant tout franchissement du seuil des compteurs.

| TCR | FCS | ISR | RSR |
|---|---|---|---|
| `$04` | produit par la puce | `$06` | `$02` |
| `$05` | fourni, correct | `$02` | `$01` |
| `$05` | fourni, erroné | `$06` | `$02` |

La recette Realtek p. 46 prime sur la description contradictoire du sens
de TCR.CRC dans *Receiver Actions*, DP8390D p. 31. Sur une trame de 64 octets
FCS inclus, la première lecture de la FIFO donne le compteur bas. Sur une
trame de 261 octets, elle donne le dernier octet avant le FCS. L'état sauvegardé
conserve les huit cases et la position de lecture dans un bloc de taille fixe.

**Limites.** Le câble virtuel transporte des trames sans FCS. NeoST le
recalcule à la réception. Pour tester un FCS volontairement faux, utiliser
les modes internes. Le mode 3 dépend du retour fourni par le réseau virtuel.
Les défauts électriques de câble et les collisions ne sont pas simulés.
[F] Le rebouclage à PSTOP en écriture distante reprend la règle de lecture.
Sur NetUSBee, écrire quatre octets à deux octets de la borne et relever
CRDA avant de relire la mémoire. L’essai émulé ne tranche pas ce point.

## NAT intégré (`--nat`, GUI Network)

Le NetUSBee/EtherNEC utilise le **NAT intégré de NeoST** (`extern/nat`), issu de
POM2 ; dernière reprise des correctifs amont : `4625ec82547118918bfafc795f6b7128cdb616ae`.
`NatBackend` (`src/net/NatBackend.cpp`) adapte les trames à `NetBackend` ;
aucune dépendance libslirp/GLib. Le NAT est construit avec `NEOST_WITH_NET`
(par défaut sur bureau, coupé sur Android et WASM). La case **Real Internet
for the NE2000** de la page **Network**, ou `--nat`, branche le câble à chaud.
Le pilote ST garde la même carte : ST `10.0.2.15/24`, passerelle `10.0.2.2`,
DNS `10.0.2.3`. `--slirp`, `--slirp-restricted` et `--slirp-selftest` restent
des alias ; les anciens profils `slirp=1` sont relus, les nouveaux écrivent `nat=1`.

Le backend fournit ARP, DHCP, ping des services virtuels, relais TCP/UDP,
fragmentation/réassemblage IPv4/IPv6 bornés, sondes TCP de fenêtre nulle et DNS
A/AAAA/MX/TXT/PTR/SRV. IPv6 : préfixe `fd00:2::/64`, routeur `fe80::2`,
passerelle `fd00:2::2`, DNS `fd00:2::3` (ND et SLAAC). Les DNS A passent par
le résolveur hôte ; les autres types par les API DNS natives, sur des tâches
bornées hors du thread d'émulation. Les réponses A sont gardées en cache 60 s (le TTL
annoncé à l'invité), les échecs 30 s ; la mise sous tension de la carte vide ce cache.
Le réseau réel reste hors déterminisme
et hors save-state. Aucun autre ICMP n'est relayé sur Internet.

Les options `--nat-restricted` et `--nat-allow-loopback` correspondent à
`nat_restricted=` et `nat_allow_loopback=`. Le mode restreint conserve les
services virtuels mais refuse les relais et les publications. L'accès aux
services loopback de l'hôte est désactivé par défaut.

### Liste blanche de domaines (`--net-allow-domains`)

Coupée par défaut : `--net-allow-domains L`,
clé `net_allow_domains=` (rejouée par `--from-cfg`), champ **Allowed domains** de la page
Network. Elle vaut pour les deux backends sortants : le NAT et le modem Hayes.
`L` liste des domaines ou des adresses IPv4, séparés par virgules, points-virgules ou
blancs (64 au plus) ; `example.org` couvre `example.org` et `www.example.org`, pas
`badexample.org` ; `*.example.org` s'écrit aussi. Une liste invalide fait échouer
l'ouverture du NAT, laisse le modem coupé (tout appel en cours est raccroché) et fait
sortir `neost-headless` en erreur, sans liste partielle. Le GUI ne l'écrit pas dans
`neost.cfg` : la dernière liste valide y reste.

- **NAT** : le DNS virtuel répond `REFUSED` (RCODE 5, [B] RFC 1035 § 4.1.1) à tout nom
  hors liste, en A comme en natif, sans interroger l'hôte. Le trafic TCP/UDP que l'invité
  engage ne sort que vers une adresse que ce DNS a rendue pour un nom de la liste, depuis
  la dernière mise sous tension de la carte, ou vers une adresse IPv4 listée. Une adresse
  écrite en dur par l'invité est refusée : RST en TCP, datagramme jeté en UDP. Les services
  virtuels, les publications de ports (trafic entrant) et le loopback de l'hôte, qui a son
  propre interrupteur (`nat_allow_loopback`), ne sont pas filtrés.
- **Modem** : `ATD` vers un hôte hors liste répond `NO CARRIER` sans résolution ni
  connexion.
- **Journal** (stderr, en anglais) : `DNS query for "x" refused — not in the domain
  allowlist` pour les 16 premiers noms distincts, `guest TCP to a.b.c.d:p refused — not an
  address of a domain in the allowlist` une fois par session, `modem dial to x refused` à
  chaque numérotation. Le nom du backend annonce `domain allowlist of N`.
- **Limite** : une adresse partagée (CDN, hébergement mutualisé) ouvre tous les sites
  qu'elle sert ; NeoST ne lit ni l'en-tête HTTP `Host` ni le SNI TLS. La liste filtre des
  noms et des adresses, pas des contenus.

Code : `extern/nat/NatAllowlist.*` (adaptation locale, cf. `extern/nat/README.md`).
Tests : `neost-nat-test` cas [15] (analyse, appariement, DNS refusé, adresse apprise,
adresse en dur refusée en UDP et TCP, oubli au reset de la carte, loopback),
`neost-modem-test` cas 6.

### Publication de ports (`--nat-forwards`)

Publication explicite de services, également réglable dans la page Network :

```sh
./build/neost-headless roms/etos256us.img --ethernec --nat \
  --nat-forwards 'tcp:0.0.0.0:6502:23;udp:0.0.0.0:6503:6502' --frames 1500
```

Format : `tcp|udp:adresse-hôte:port-hôte:port-ST`, règles séparées par `;`,
32 maximum, avec adresse de publication IPv4. `127.0.0.1` réserve l'accès à
l'hôte ; `0.0.0.0` publie sur le LAN.
La clé `nat_forwards=` est rejouée par `--from-cfg`, avec les autres options NAT.
Une liste invalide ou un port indisponible fait échouer l'ouverture, sans liste
partiellement appliquée. Deux ST peuvent garder `10.0.2.15` : chacun contacte
l'adresse LAN de l'autre ordinateur et son **port hôte**. Ce n'est pas un pont
Ethernet : les broadcasts et protocoles non-IP ne traversent pas les NAT.

### Bancs NAT et STinG (`--nat-selftest`, `run_nat_sting`, `make_sting_test`)

`--nat-selftest` pilote la NE2000 au niveau fil : ARP, OFFER DHCP, compteurs
et aller-retour UDP sur une socket loopback locale. Les tests `neost-nat-test`,
`neost-resolver-test` et `neost-nat-adapter-test` couvrent aussi le protocole,
les fragments, IPv6, les redirections entre deux instances et les erreurs de bind.
Ils sont lancés par les paliers `fast`/`full`, sans dépendance à Internet.
`tools/run_nat_sting.py` fait aussi résoudre `localhost` à STinG/ENEC, puis
exécute un GET HTTP vers un serveur local éphémère via `10.0.2.2` : la réponse
est vérifiée sur RS-232 et la requête côté serveur. Le domaine de recherche
STinG est vidé dans une copie temporaire du disque pour éviter un nom externe.
`NEOST_SLIRP_ONLINE=1` garde son nom historique : requête DNS réelle opt-in ;
`NEOST_SLIRP_DNS=a.b.c.d[:port]` choisit sa cible. Ces contrôles ne qualifient
pas toutes les piles Atari ni un LAN entre deux ordinateurs physiques.

Bout en bout côté ST : STinG 1.26 et `ENEC.STX` sur `disks/sting_ethernec.st`, dont
`STGTEST.PRG` configure le port, résout un nom et fait un GET HTTP, verdict recopié sur RS-232.
Contenu du disque, commande headless et verdict attendu : [Réseau — installer STinG (EtherNEC + NAT, modem)](TEST_SOFTWARE.md#réseau--installer-sting-ethernec--nat-modem).
`python3 tools/make_sting_test.py OUT.st <dossier sting126> <dossier ENEC.STX>` régénère la
disquette (URL des archives freeware et GPL dans son en-tête).

Sans réseau, le 2026-11-04, le pilote charge et le port s'active sous TOS 1.02 et 1.04 sur ST, TOS 1.62 sur STE, TOS 2.06 sur Mega STE et EmuTOS. TOS 2.06 attend au démarrage, sur plus de 4000 trames : SPACE passe cette attente, et les étapes sortent en moins de 2500 trames.

**Trace du fil** : `NEOST_SLIRP_TRACE=1` journalise sur stderr, au passage entre la NE2000 et le
NAT, chaque requête DNS de l'invité (`id`, nom, type), sa réponse (RCODE, nombre de réponses, délai
en ms) et les SYN/RST TCP. STinG rend `err -17` pour toute réponse DNS inutilisable : la trace en
donne la cause — RCODE 2 (SERVFAIL à l'échéance de 8 s ou faute de jeton), 3 (NXDOMAIN de l'hôte),
5 (`REFUSED` de la liste blanche), ou aucune réponse. theoldnet.com répond `403 Forbidden` à une
requête sans `User-Agent`, celle de `STGTEST.PRG` (relevé du 2026-11-12, `200 OK` le 2026-11-04)
→ TODO, item « Banc STinG → theoldnet.com ». L'échec DNS isolé du 2026-11-04 (`err -17` au premier
run, non reproduit) est suivi dans les [études de cas](CASE_STUDIES.md).

### Disquette STinG livrée et avis de carte réseau (`gui/NetDiskNotice`)

`disks/sting_ethernec.st` est livrée dans les paquets, avec ses licences dans
`licenses/THIRD-PARTY.txt`. Contenu, auteurs et mode d'emploi : [Réseau — installer STinG (EtherNEC + NAT, modem)](TEST_SOFTWARE.md#réseau--installer-sting-ethernec--nat-modem).

**« This disk needs the network card » (bureau, `gui/NetDiskNotice`).** Quand l'image
montée en A: change, le bureau relit son catalogue FAT12 (`io/FloppyCatalog`, par les secteurs
logiques du FDC, sans effet sur la machine) et cherche le **pilote** de l'EtherNEC : `ENEC.STX`
(STinG) ou `ENEC.XIF`, `ENEC3.XIF` (MiNTnet), à la racine, dans `\AUTO` ou dans un dossier de la
racine — jamais le nom de l'image ni du titre (`etherNecDriverOnFloppy`). Carte absente, une
fenêtre le dit ; « Plug in the network card and restart » pose les requêtes de la page Network
(EtherNEC, qui redémarre la machine quand elle change, puis NAT) ; « Not now » vaut pour cette
image jusqu'à la fin de la session ; port cartouche pris (cartouche, clé Steinberg) : la fenêtre
le dit, sans bouton. Rien si la carte (EtherNEC ou NetUSBee) est déjà là. Règle pure
`netCardAdvice`, testée par `neost-selftest` ; parcours `net-disk-decline`, `net-disk-plug`,
`net-disk-port-taken` de `tools/run_gui_windows.py`. Un pilote placé plus profond que le premier
niveau de dossiers (ex. `\MINT\1-19-CUR\`) n'est pas vu.

## Appareils MIDI de l'hôte — le câble DIN du ST vers du vrai matériel

Le port virtuel « NeoST MIDI OUT » (CoreMIDI / séquenceur ALSA) est une **source
passive** : un FluidSynth ou un DAW s'y abonne, mais un expandeur, une groovebox ou un
clavier maître ne s'abonne à rien. Il fallait donc un patchbay tiers pour relier NeoST à
du matériel. NeoST **choisit désormais lui-même** ses deux extrémités :

### Backends CoreMIDI, ALSA, winmm et identifiants

Trois backends, un seul comportement visible — `src/audio/MidiWinmm.hpp` porte les
particularités de Windows :

| | macOS | Linux | Windows |
|---|---|---|---|
| Backend | CoreMIDI | séquenceur ALSA | **winmm** |
| Destinations matérielles | ✅ | ✅ | ✅ |
| Sources matérielles | ✅ | ✅ | ✅ |
| Identifiant unique | `kMIDIPropertyUniqueID` | **adresse USB de la carte** (nom long) | **chemin d'interface USB** |
| Port virtuel « NeoST MIDI OUT » | ✅ | ✅ | ❌ — **pilote tiers** (loopMIDI) |
| Ouverture concurrente d'un port | multiplexée | multiplexée | **EXCLUSIVE** |

Deux différences de Windows méritent d'être connues avant de câbler un studio :

- **Aucun port virtuel n'est possible en natif.** Ni winmm ni WinRT MIDI 1.0 ne savent
  créer un port que les autres applications voient — il y faut un **pilote** (loopMIDI,
  LoopBe1). Une fois installé, son port apparaît dans les listes ci-dessous comme
  n'importe quel appareil, **en destination et en source** : le câblage vers un DAW est
  alors complet, sans que NeoST ait à s'en mêler. Sous Windows 11 avec **Windows MIDI
  Services**, une **paire de bouclage** créée dans l'application *MIDI Settings* tient
  le même rôle sans pilote tiers ; héberger soi-même un port n'y est pas envisagé (cf.
  *Port virtuel sous Windows* ci-dessous).
- **Un port MIDI est exclusif.** Là où ALSA et CoreMIDI multiplexent, un DAW ouvert sur
  le clavier empêche NeoST de l'ouvrir : `MMSYSERR_ALLOCATED`, journalisé en clair
  (`device busy - another application holds it`), une fois. NeoST le re-tente à 1 Hz sans
  toucher aux appareils déjà ouverts.

L'**identifiant unique**, lui, existe : `DRV_QUERYDEVICEINTERFACE`
rend le chemin d'interface du périphérique
(`\\?\usb#vid_1235&pid_0139&mi_00#6&33d600c&0&0000#{...}`), dont la partie médiane est
le chemin **physique** — hub et prise. Deux appareils du même modèle branchés ensemble
sont donc discernables, comme sous CoreMIDI. ⚠ Corollaire : **changer de prise USB change
l'identifiant** ; le repli par nom rattrape le cas, avec son avertissement au journal.
Les synthés logiciels du système (« Microsoft GS Wavetable Synth ») ne sont pas des
périphériques et rendent une chaîne vide : identifiant vide, repli par nom.

**Sous Linux, l'adresse de la carte.** Le séquenceur ALSA n'a pas d'identifiant
d'appareil (`client:port` change à chaque branchement) : deux claviers du même modèle
n'étaient discernables que branchés **ensemble**, et un seul branché allait à la
première ligne homonyme de la config, avec le canal ou le masque de l'autre. Mais un
client noyau appartient à une carte (`snd_seq_client_info_get_card`, alsa-lib ≥ 1.1.2),
et le nom long d'une carte USB se termine par son adresse — `Keystation 88 at
usb-0000:00:14.0-2, full speed` (Linux `sound/usb/card.c`, `usb_audio_make_longname`).
L'identifiant est cette adresse plus le numéro de port : `alsa:usb-0000:00:14.0-2/0`.
Même régime que sous Windows : stable tant qu'on garde la prise, appris à la première
ouverture, repli par nom (avec avertissement) si l'on change de prise. Un client
logiciel (FluidSynth, un DAW) ou un pilote qui pose un nom long sans adresse garde un
identifiant vide. Énumération commune aux deux sens : `src/audio/MidiAlsa.hpp` ;
extraction de l'adresse : `alsaBusAddress`/`alsaUid` (`MidiEndpoint.hpp`, fonctions
pures éprouvées par `neost-selftest`). ⚠ Non vérifié sur un Linux avec un
appareil réel (compilé en CI, job GUI, `libasound2-dev`) → TODO, item « ALSA : identifiants réels ».

### Clés `midi_out_devices=` et `midi_in_devices=`

| Réglage | `neost.cfg` (UNE ligne, comme toute autre clé) | Effet |
|---|---|---|
| Destinations | `midi_out_devices=nom\|1,2,10-12;autre\|3` | chaque appareil reçoit les canaux nommés |
| Sources | `midi_in_devices=nom\|1;autre\|2` | chaque appareil entre dans le MIDI IN, forcé sur ce canal (0 = tel quel) |

Enregistrements séparés par `;`, champs par `|`, et ces caractères sont échappés par
`\` dans les noms. Compatibilité : les anciennes clés répétables `midi_out_device=` et
`midi_in_device=` (une fois par appareil) sont encore LUES, jamais écrites. ⚠ Une clé, une
ligne, une affectation : `parseConfigLine` est partagé avec les **profils nommés**, qui
s'appliquent *par-dessus* la config courante — là où une clé scalaire remplace, une clé
répétable AJOUTE, si bien que charger un profil dupliquerait chaque appareil.

GUI : Configuration → **MIDI**. La sortie est une **matrice** appareils × 16 canaux (un
clic par affectation, `all` / `none` par ligne) ; l'entrée, une liste d'appareils avec le
canal forcé de chacun. Headless : `--midi-list` énumère les entrées,
`--midi-in-device NAME` (**répétable**, fusionnées) et `--midi-in-channel N` (s'applique
à l'appareil précédent). Il n'y a pas de `--midi-out-device` côté headless :
`--midi-dump` capture déjà ce que le ST émet, sans dépendre du matériel branché — c'est
ce qu'un test veut.

### Aiguillage de sortie, fusion et canal forcé en entrée

**La sortie est un AIGUILLAGE, pas un Thru box.** Chaque destination porte le masque des
canaux qu'elle reçoit : « instrument 1 de Cubase vers le piano logiciel, instrument 2
vers la groovebox » se règle chez NeoST, sans toucher au réglage des appareils. Un même
canal peut partir vers plusieurs destinations (superposition). ⚠ Les messages **système**
(horloge, start/stop, SysEx) n'ont pas de canal et vont à **toutes** les destinations :
les filtrer désynchroniserait le studio.

**L'entrée est un boîtier de FUSION.** Le ST n'a qu'une prise MIDI IN ; plusieurs
appareils y sont réunis. Un tel boîtier ne mélange pas des octets, il entrelace des
**messages** : deux claviers joués ensemble émettent `90 3C 40` et `90 40 40` au même
instant, et entrelacés octet par octet ils donneraient `90 90 3C 40 40 40`, du charabia.
D'où un décodeur par source (`MidiMessageParser`, partagé avec la sortie). Le statut
n'est ré-émis dans le flux fusionné que s'il a **changé** : une source seule garde son
running status, deux sources qui alternent le voient correctement réinséré. Il est
pourtant rappelé tous les seize messages et après 300 ms de silence : le programme ST
lancé (ou remis à zéro) après coup, ou qui a perdu l'octet, retrouve le fil.

**Canalisation — sans elle, pas d'enregistrement multipiste.** Deux claviers émettent
tous deux sur le canal 1 par défaut : un séquenceur ne peut alors pas les séparer et
tout atterrit sur la même piste. Forcés sur 1 et 2, ils deviennent enregistrables
simultanément sur deux pistes. Ce que le séquenceur ST en fait le regarde — les Cubase
complets et Notator savent enregistrer plusieurs canaux sur plusieurs pistes, Cubase
Lite non.

Sous Linux, les destinations matérielles sont **adressées explicitement**
(`snd_seq_ev_set_dest`) et NON abonnées comme le ferait `aconnect` : un abonné recevrait
le flux entier, ce qui interdirait le filtrage par canal — c'est-à-dire tout l'intérêt de
l'aiguillage. Choisir une destination fait tout de même exister le port « NeoST MIDI OUT »
même si sa case est décochée : sans port source, il n'y aurait rien d'où émettre.

### Splitter clavier (`--midi-in-zones`)

**Splitter clavier — des zones par source.** Un canal par source ne suffit pas pour
jouer basse et piano sur un seul clavier maître. Chaque source peut donc être découpée
en **zones** : une plage de notes, un canal, une transposition éventuelle, appliquées
après le canal forcé et avant la fusion. Grammaire : `lo-hi:canal[±demi-tons]`, zones
séparées par des virgules, 60 = do central, canal 0 = celui de la source. Exemple :
`0-59:2,60-127:1+12` (main gauche sur le canal 2, main droite sur le canal 1 une octave
plus haut). Règles, choisies et non imitées d'un appareil (`src/audio/MidiZones.hpp`) :

| Message | Routage |
|---|---|
| Note On/Off, pression polyphonique | vers **chaque** zone qui contient la note (chevauchement = superposition), transposée ; hors de toute zone ou hors 0-127 après transposition : **jetée** (sa Note Off aussi, rien ne reste tenu) ; deux zones qui produiraient le même message ne le doublent pas |
| Contrôleurs, pédale, pitch bend, programme, pression de canal | **une fois par canal distinct** des zones : une pédale de maintien qui ne tiendrait que la moitié du clavier serait un piège |
| Système (horloge, SysEx, start/stop) | intact |

Réglage : 4ᵉ champ de `midi_in_devices=` (`nom|canal|uid|zones`), écrit seulement quand
la source a des zones — une config sans splitter garde sa ligne d'avant, octet pour
octet ; un champ illisible est ignoré en entier, avec un message au journal. GUI : champ
*zones* à droite du canal de chaque source (validé par Entrée). Headless :
`--midi-in-zones SPEC`, appliqué au `--midi-in-device` précédent. Éprouvé par
`neost-selftest` (*Splitter clavier*) : grammaire, refus, routage, chemin complet
jusqu'à l'ACIA et persistance.

### Choix de conception

Quatre choix de conception, chacun payé par un piège réel :

- **Désignation par NOM + IDENTIFIANT UNIQUE, jamais par index.** Débrancher un
  périphérique renumérote tous les autres : une config mémorisée en index se serait mise
  à piloter le mauvais appareil au branchement suivant. Mais le nom seul ne suffit pas
  non plus — deux machines du **même modèle** portent exactement le même nom. La config
  mémorise donc un identifiant unique (CoreMIDI, winmm, ALSA : tableau ci-dessus) à côté
  du nom, et l'appariement fait
  deux passes : identifiant d'abord, nom ensuite, en n'attribuant **jamais deux fois le
  même point de terminaison**. Deux claviers identiques s'ouvrent chacun sur le sien,
  y compris sans identifiant (client logiciel), tant que les deux sont branchés. L'identifiant est **appris** à la première ouverture, donc
  une config qui ne connaît qu'un nom devient sûre d'elle-même. Interface : suffixe
  « #1 / #2 » sur les homonymes. Logique d'appariement : `src/audio/MidiEndpoint.hpp`,
  fonction PURE — c'est ce qui la rend testable sans deux appareils identiques sous la
  main.
- **L'absence n'efface pas le réglage.** Un appareil débranché n'est pas une erreur de
  configuration : le nom reste dans `neost.cfg`, la page affiche *(not connected)*, et
  la boucle **re-tente à 1 Hz** — rebrancher le câble USB suffit, sans rouvrir la
  configuration. (C'est la leçon du `midi_out_port` retombé à 0 sans un mot.)
- **Panique avant de couper.** Un synthé ne relâche JAMAIS une note tout seul : fermer
  la destination en plein accord la laisserait tenue indéfiniment dans l'appareil.
  `closeDest_()` envoie donc CC 120/121/123 sur les 16 canaux **avant** de fermer, et au
  seul appareil fermé : reconnecter un appareil ne coupe pas les autres (`keepOpen`,
  `src/audio/MidiEndpoint.hpp`).
- **C'est l'ACIA qui tire, à 31 250 bauds.** CoreMIDI livre ses paquets sur son propre
  thread quand ça lui chante ; `MidiInHost` accumule, et l'ACIA vient prendre un octet
  toutes les 2 560 cycles ([D] Hatari `midi.c:44-48` @ f0736b24 : 10 bits de 256 cycles à 31 250 bauds ; `Scheduler::MIDI_RX`, le pendant de `MIDI_TX` et le même
  patron qu'`IKBD_RX` pour l'ACIA clavier). **40,4 octets/trame
  mesurés en temps réel (~2 885 o/s, 92 % des 3 125 o/s du câble)**.
  Le débordement est celui du **matériel** : si le ST ne lit pas assez vite, le
  6850 perd l'octet **neuf** (garder l'ancien préserve le début des messages entamés ; [B] Motorola MC6850, § Receive Data Register p. 7 et § Receiver Overrun p. 8).
  Éprouvé par `neost-selftest` sur le chemin complet ACIA + Scheduler, sans appareil.
  ⚠ Cette mesure n'est possible que dans le **GUI** : le headless émule ~19 fois plus
  vite que le temps réel, donc une source MIDI réelle y est toujours le facteur limitant.

### Profils d'appareil

Cocher seize cases pour une machine dont le plan de canaux est
public est du travail perdu : `src/audio/MidiDeviceProfiles.hpp` pose le masque d'un clic
pour les appareils connus. Première entrée, le **Novation Circuit Tracks** (*Programmer's
Reference Guide* v3) :

| Piste | Canal | Notes |
|---|---|---|
| Synth 1 / Synth 2 | 1 / 2 | |
| MIDI 1 / MIDI 2 | 3 / 4 | pistes MIDI externes |
| **Drums 1-4** | **10** (les quatre) | 60 = Drum 1, 62 = Drum 2, 64 = Drum 3, 65 = Drum 4 |
| — | 16 | réservé au Project Control |

Les quatre percussions partagent donc **un seul canal** et se distinguent par la **note** :
pour les séquencer depuis le ST, une piste sur le canal 10 avec ces quatre hauteurs.
⚠ Défauts d'usine, réassignables dans le Setup View de la machine — la table du dépôt
n'accepte qu'une source constructeur **citée**, jamais une supposition.

### Avance de livraison (`midi_lead_ms=`)

Curseur 0-100 ms. Chaque octet est reposé à
l'heure hôte correspondant à son cycle 68000, plus cette avance : c'est elle qui tue la
gigue de trame (σ 0,4-1,7 ms mesurée sur l'étalon Cubase), et c'est elle qu'on paie en
latence quand on joue au clavier à travers le ST. Mesuré : 190 ms d'écart de livraison
pour 200 ms commandés. ⚠ Elle ne protège **pas** du cas courant — l'émulation d'une trame
prend moins de temps réel qu'une trame, donc à 0 ms aucun octet n'est en retard sur un run
sain — mais du **rattrapage** quand la boucle GUI décroche (drag de fenêtre, rafale
disque). Le compteur d'octets « sent late » de la page MIDI est le témoin : on baisse
jusqu'à ce qu'il bouge.

### Vérifications sur matériel

| Système | Appareil | Date | Ce qui est prouvé |
|---|---|---|---|
| macOS | deux destinations virtuelles | 2026-08-29 | aiguillage : la panique de fermeture diffuse des CC sur les 16 canaux, et chaque destination n'a reçu que les siens (`B0 78 00…` pour celle du canal 1, `B1 78 00…` pour celle du canal 2, 9 octets chacune sur 48 messages) ; le SysEx de démarrage de MROS est arrivé aux **deux** |
| macOS | Novation Circuit Tracks + appareils virtuels de test | 2026-08-29 | entrée : 255 octets entrés dans l'ACIA depuis une source hôte (0 perdu, contre 2 octets pour un appareil qu'on ne touche pas) ; sortie : SysEx de démarrage de MROS reçu par une destination matérielle **port virtuel coupé**, donc portée par la destination seule |
| Windows 11, matériel réel | Novation Circuit Tracks en USB | 2026-08-31 | `neost-headless --midi-list` énumère l'appareil avec son identifiant d'interface ; `--midi-in-device "Circuit Tracks"` fait entrer **35 octets d'horloge MIDI dans l'ACIA en 1,3 s** (0 perdu ; l'appareil émet son horloge en continu : source de test déterministe, sans les mains) |
| Windows 11, matériel réel | le même, dans le GUI | 2026-08-31 | les deux extrémités s'ouvrent d'un coup (destination + source canalisée), l'**identifiant est appris**, **0 octet en retard** |
| Windows 11, matériel réel | le même, harnais pilotant `MidiOutHost` directement | 2026-08-31 | gamme, SysEx, running status et panique |

Code : `src/audio/MidiInHost.cpp`, `src/audio/MidiOutHost.cpp`. Le backend ALSA n'a pas de ligne :
voir l'avertissement de la section des backends.

**Résolution du minuteur système** (`timeBeginPeriod(1)`, posée tant qu'une sortie est
ouverte) : sans elle Windows réveille le thread de livraison par tranches de ~15,6 ms, et
tout le mécanisme d'horodatage (ancre + `midi_lead_ms`) serait arrondi à cette tranche.
Mesuré A/B sur 40 échéances de 50 ms vers le Circuit Tracks :

| | intervalle moyen | σ | écart max |
|---|---|---|---|
| minuteur 1 ms **posé** | 50,00 ms | **0,30 ms** | 0,90 ms |
| minuteur 1 ms absent | 50,09 ms | 5,34 ms | 13,10 ms |

### Code temporel MTC en sortie (`midi_mtc=`)

Un logiciel hôte qui ne se cale **que** sur un code temporel (Logic Pro ne suit pas
l'horloge MIDI en esclave) ne tire rien de l'horloge que le ST émet. Sur un vrai studio
c'était le travail d'un convertisseur SMPTE — l'Unitor ou le Midex, non émulés (section
suivante). NeoST suit donc le **transport du ST** et en tire du MIDI Time Code, intercalé
dans la livraison horodatée vers **toutes** les sorties hôtes (port virtuel compris) :

- **Format** : Quarter Frames `F1 0nnn dddd` (quatre par image, huit pièces sur deux
  images, le temps codé est celui de la pièce 0) et Full Frame `F0 7F 7F 01 01 hh mm ss
  ff F7` à chaque repositionnement. Cadences 24, 25, 29,97 *drop-frame*, 30.
  [B] MMA, *MIDI 1.0 Detailed Specification* 96.1, chapitre *MIDI Time Code* (Doc 4.2), p. PDF 116-120.
- **Temps** : le temps **émulé** écoulé depuis le départ, exact quel que soit le tempo ;
  le départ est la première horloge `$F8` qui suit Start/Continue. Un Song Position
  Pointer se convertit par l'historique des doubles-croches jouées (exact pour un retour
  en arrière), au-delà par le dernier tempo mesuré (approché si le tempo change).
- **Choix** : origine 00:00:00:00, pas de décalage ; rien n'entre dans la machine, rien
  ne sort si le programme ST n'émet pas d'horloge.
- **Arrêts** : l'horloge qui se tait sans Stop arrête le MTC au bout d'une demi-seconde
  (huit périodes d'horloge à tempo lent) ; si elle reprend, la position repart d'où elle
  s'était tue, avec un Full Frame. Un reset, un état repris ou un retour arrière arrêtent
  le MTC jusqu'au prochain Start ou Continue.

Réglage : page MIDI, *MIDI Time Code out* (`midi_mtc=0|24|25|29|30`, 29 = 29,97 DF ;
coupé par défaut). Code : `src/audio/MidiTimecode.hpp` (pur), injection dans
`MidiOutHost` (messages complets rangés à leur échéance, jamais au milieu d'un message
du ST). Éprouvé par `neost-selftest` (*MIDI Time Code*) : étiquettes drop-frame, pièces,
Full Frame, 200 Quarter Frames en 2 s à 25 i/s datés à la première horloge, retour par
SPP. ⚠ Non vérifié contre un logiciel hôte réel (Logic, Reaper) ni sur un
séquenceur ST réel émettant son horloge → TODO, item « Synchro SMPTE/MTC ».

### Interfaces multi-ports et SMPTE (Unitor, Midex) : ce qui manque pour émuler le boîtier

Reste à faire : TODO, item « Interfaces multi-ports ». Cette section en est la pièce : ce que l'on
sait, ce qui manque, et les sources qui débloqueraient le travail.

Ce qui est émulé de ces boîtiers, c'est la **clé** de l'Unitor-N (`--dongle notator`).
Le boîtier lui-même — ports MIDI supplémentaires, lecteur/générateur SMPTE — ne l'est
pas, faute de **toute** description de son protocole :

| Boîtier | Ce que l'on sait (sources) | Ce qui manque |
|---|---|---|
| C-Lab **Unitor** / Unitor 2 / Unitor-N | 2 MIDI IN (II, III) et 2 MIDI OUT (E, F) en plus de ceux du ST, SMPTE/EBU en lecture et écriture, un « Multi-port » D-15, et un passage du port cartouche pour une clé (notator.atari.org, page Unitor ; *Sound On Sound*, revues Unitor 1989 et Unitor 2 1992, muzines.co.uk). Notator/Creator 3 exige « UNITOR SMPTE/MIDI Unit » pour le mode SMPTE (chaînes de `CREATOR.RSC`, médias privés) | le **plan d'adresses** sur le port cartouche (lecture seule : les écritures passent forcément par les lignes d'adresse, comme NetUSBee et EtherNEC), la puce série des ports E/F (ACIA ? UART ?), le format sous lequel le temps SMPTE parvient au logiciel (registres ou MTC), le rôle du D-15 |
| Steinberg **Midex** / Midex+ | port cartouche, 4 MIDI OUT supplémentaires, lecteur/générateur SMPTE ; pilote M.ROS (`v2.03`) copié sur la disquette Cubase (revue *Midex+*, muzines.co.uk) | idem : plan d'adresses, puces, protocole du pilote M.ROS |

**Ni Hatari ni MAME** n'émulent ces boîtiers (aucune occurrence dans
`extern/hatari/src` ni `extern/mame/src`), et aucune rétro-ingénierie publique n'a été
trouvée (recherche du 2026-11-12). Trois sources débloqueraient le travail, par ordre de
grade :

1. **[B] Schéma ou manuel de service** du boîtier (C-Lab, Steinberg) : plan d'adresses et
   puces d'un coup.
2. **[A] Photographies de la carte** (références des puces) **+ relevé des PAL/GAL** de
   décodage, comme l'a été l'EP600 de la clé Notator.
3. **[C] Désassemblage du pilote** : le module Midex de M.ROS, ou le code Unitor de
   Notator/Creator — le `NOTATOR.PRG` des médias privés ne fait que 41 Ko et ne contient
   pas ces chaînes, le code utile est vraisemblablement chargé ou déchiffré à
   l'exécution (protection de la clé) : il faudrait le capturer en mémoire sous NeoST,
   clé émulée, puis le lire. C'est le chemin le plus accessible sans matériel, mais il ne
   donne que le contrat attendu par le logiciel, pas le silicium.

Sans l'une de ces sources, un « Unitor » serait inventé, et un logiciel qui l'interroge
ne le reconnaîtrait pas.

### Port virtuel sous Windows : Windows MIDI Services

Ni winmm ni WinRT MIDI 1.0 ne créent un port que les autres applications voient. Sous Windows 11
avec **Windows MIDI Services**, une **paire de bouclage** créée dans l'application *MIDI Settings* est
persistante et vue par les applications winmm comme un port ordinaire : NeoST la liste en destination
**et** en source, comme un port loopMIDI, sans une ligne de code. La même pile rend les ports winmm
**multi-clients**, ce qui lève l'exclusivité décrite plus haut là où elle est installée.

**Décision : NeoST n'héberge pas de port.** Il y faudrait le *Windows MIDI Services App SDK* (C++/WinRT,
hors de MinGW-w64), un runtime installé à part et un appareil MIDI 2.0 pour un flux MIDI 1.0. À rouvrir
seulement si Microsoft expose la création de port dans le SDK Windows standard (sans runtime séparé)
avec une interface C, ou si la chaîne Windows de NeoST passe à MSVC ou clang. Évaluation détaillée du
2026-11-12 : [archive](archive/WINDOWS_MIDI_SERVICES_2026-11.md). ⚠ Non vérifié sur un Windows réel
(paire créée dans *MIDI Settings*, vue par `neost-headless --midi-list`) → TODO, item « Port virtuel
sous Windows ».

## Anneau MIDI réseau — MIDIMaze en ligne (`--midi-net H:P[:L]`)

MIDI Maze relie les ST en **anneau** par câbles MIDI (OUT de l’un → IN du suivant).
`MidiAcia::setMidiSink` transmet les octets achevés vers le pair aval : ceux d'une trame
partent ensemble dans **un** datagramme, au `poll()` de fin de trame (ou dès 512 octets).

**Format v1** : `'N' 'M' 'R' 0x01`, session (u32 gros-boutiste, tirée à
l'ouverture), numéro de séquence (u32, +1 par datagramme), puis 1 à 512 octets MIDI. Le
récepteur se verrouille sur la première source valide (adresse + port) et ignore les
autres tant qu'elle parle (relève après 5 s de silence) ; il jette doublons et
datagrammes en retard, compte les trous, et se resynchronise quand la session de sa
source change (pair relancé) ; un datagramme tardif de la session qu'il vient de quitter
est jeté comme doublon au lieu de la rétablir (2026-11-12). L'ancien format — un octet brut par datagramme, sans
en-tête, jamais documenté comme protocole — est **refusé** avec un avertissement : les
deux bouts d'un anneau doivent être à jour. Un datagramme hors ordre est perdu, pas
recousu : un câble MIDI ne réordonne rien.

Les datagrammes amont sont collectés une fois par trame dans le tampon de gigue de `MidiRing` ;
`tryPop` alimente ensuite la source série à **un octet toutes les 2560 cycles** ([D] Hatari `midi.c:44-48` @ f0736b24).
Il n’y a pas d’appel UDP par octet. Le 6850 n’a qu’un seul RDR : si le CPU ne le lit
pas, le caractère suivant est perdu et l’overrun matériel est signalé ([B] Motorola MC6850, § Receive Data Register p. 7 et § Receiver Overrun p. 8). Le tampon
réseau ne constitue pas une extension du RDR.

En headless, un anneau ouvert prend la place des appareils MIDI IN hôtes sur cette
entrée DIN ; si les deux ont été demandés, le choix est signalé dans le journal.

**Dans le GUI** : page *Configuration → MIDI*, section *MIDI ring over UDP* —
on saisit le pair aval `hôte:port[:écoute]` (même grammaire que `--midi-net`, analysée par
`MidiRing::parseSpec`), *Connect* ouvre l'anneau sans redémarrer, *Off* le débranche ; la
saisie est gardée dans `neost.cfg` (`midi_net=`) et rejouée au lancement et au chargement
d'un profil. La page affiche l'état (ou la raison d'un échec : saisie illisible, hôte
inconnu, port d'écoute occupé) et les datagrammes reçus et perdus ; le journal en fait le
bilan à la fermeture. Comme en headless, l'anneau ouvert remplace les appareils MIDI IN
hôtes ; le MIDI OUT part vers l'anneau **en plus** des sorties hôtes (synthés, CoreMIDI,
MT-32). Vérifié le 2026-11-12 : un pair factice (Python, 127.0.0.1) envoie 8 datagrammes
v1 au GUI lancé avec `midi_net=127.0.0.1:47101:47102` → « 8 datagrams in, 0 lost ». Non vérifié
à deux nœuds → TODO, item « Anneau MIDI ».
Le contrôle local `tests/midi_ring_logic.cpp` (cible `neost-midi-ring-test`, lancée
par le palier `fast` quand `NEOST_WITH_NET` est actif) reçoit 20 octets dans l’ordre en
51200 cycles, portés par un seul datagramme (127.0.0.1 uniquement), et rejette doublon,
datagramme réordonné, source étrangère et ancien format brut. Le test historique
`dev/netdemo/MIDITEST.C` (binaire `MIDITEST.TOS` produit par `build.sh`) avait aussi validé le round-trip OUT→UDP→IN→ACIA.
Implémentation : `src/net/MidiRing.cpp`.

## UltraSatan — interface SD/MMC sur le bus ACSI (`--ultrasatan`, GUI Hard disks)

C'est **la** réponse historique de l'écosystème ST au stockage moderne (Jookie, 2009) :
un boîtier ACSI à **deux slots SD/MMC** — chaque slot est une cible ACSI (IDs *n* et
*n+1*, usine 0-1) — et une **horloge temps réel** sauvegardée par pile. Les pilotes
d'époque (HDDRIVER, ICD PRO, AHDI, **EmuTOS sans pilote**) le voient comme deux disques
SCSI ordinaires ; l'outil `US_CONF.TOS` lui parle par des **paquets ICD propres** :

```
octet 0 : (ID << 5) | $1F         marqueur ICD
octet 1 : $20                     groupe 1 (10 octets) — jamais un opcode SCSI utile
octets 2-3 : 'U','S'              signature UltraSatan
octets 4-7 : code ASCII           CurntFW · RdCl/WrCl · RdINQRN/WrINQRN · RdSt/WrSt · RdLog · RdFW/WrFW
octets 8-10 : 3 paramètres        magie 'RTC' (WrCl), $83 $03 $17 (WrSt)
puis UN secteur (512 octets) par DMA, dans le sens de la commande
```

| Élément | NeoST (`src/io/UltraSatan.*`, `Acsi`) | Source de vérité |
|---------|----------------------------------------|------------------|
| INQUIRY | `JOOKIE  ` + nom (10 car., défaut `UltraSatan`) + n° de slot `'1'`/`'2'` + `1.20` + date, bit **RMB** | `scsi6.c SCSI_Inquiry` |
| Slot sans carte | TEST UNIT READY / READ CAPACITY / READ / WRITE → CHECK CONDITION, clé **NOT READY**, ASC `$3A` (medium not present) ; INQUIRY répond quand même | `ReturnStatusAccordingToIsInit` |
| `USCurntFW` | secteur = `UltraSatan v1.20 (NeoST emulation)`, 0-terminé | `special.c` |
| `USRdClRTC` / `USWrClRTC` | `'R','T','C'` + `{année−2000, mois, jour, h, min, s}` binaires ; écriture = magie `RTC` dans le **paquet ET le secteur** | `special.c`, `rtc.c` |
| `USRdINQRN` / `USWrINQRN` | nom INQUIRY (10 octets ; `$00`/`$FF` en tête = nom d'usine) | `special.c` |
| `USRdSt` / `USWrSt` | page de réglages 512 octets (opaque, octet 1 = firmware amorcé) ; écriture **refusée sans la magie** `$83 $03 $17` | `special.c` |
| `USRdLog` | journal de commandes (vide) | `special.c` |
| `USRdFW` / `USWrFW` | **refusés** (CHECK CONDITION) : NeoST n'émule pas la dataflash — impossible de briquer l'appareil | — |
| Horloge | pile propre, **indépendante** du RP5C15 Mega : seedée sur l'hôte, avance avec les **cycles émulés** (comme `Rtc`) | `rtc.c` (année base 2000) |

Sources : firmware v1.20 ([atarijookie/ce-atari `ultrasatan/`](https://github.com/atarijookie/ce-atari/tree/master/ultrasatan)).
[E] Le lien suit la branche `master` et la colonne « Source de vérité » nomme des fichiers sans ligne : rien n'y est rouvrable tel quel. À remplacer par `fichier:ligne` à un commit épinglé de ce dépôt.
Hatari n'a aucun équivalent (disque ACSI générique « Hatari Emulated Harddisk »). Toute
cible qui n'est pas un slot UltraSatan reste **byte-identique** au port de `hdc.c`.

| Où | Comment |
|----|---------|
| Headless | `--ultrasatan` (IDs 0-1), `--ultrasatan-id N`, `--sd1 IMG`, `--sd2 IMG` (`--acsi IMG` = slot 1 quand l'ID est 0) |
| GUI | Configuration → **Hard disks** : case UltraSatan, slot 1 = l'image ACSI, slot 2 à monter ; `neost.cfg` : `ultrasatan=`, `sd2=` (rejoués par `--from-cfg` depuis le 2026-10-20 : cibles 0-1, slot 2 lu seulement si la case est cochée) |
| Code | `machine.enableUltraSatan(firstTarget); machine.fdc.mountAcsi(path, firstTarget + slot);` |

Image de carte SD : n'importe quel dump brut partitionné (Atari ou DOS). `tools/make_usatan_hd.py`
en génère une minimale (16 Mo, une partition GEM FAT16) qu'EmuTOS monte en **C:** sans pilote.

## NetUSBee — NE2000 + hôte USB ISP1160 sur le port cartouche (`--netusbee`, GUI Network)

Le [NetUSBee](https://hardware.atari.org/netusbee/netus.htm) = une **RTL8019AS câblée
exactement comme l'EtherNEC** (pilotes rétro-compatibles — NeoST réutilise `io/Ne2000`
tel quel) + un **ISP1160** (hôte USB 1.1, deux ports) sur le même port cartouche. Le port
étant en lecture seule, 16 bits, sans A0, le pilote FreeMiNT (`sys/usb/src.km/ucd/netusbee/
isp116x.h`, FreeMiNT/USB4TOS 098f002a ; cet en-tête n'est pas sous `extern/` et les noms de macros qui suivent sont [E] ici, repris de `src/io/Isp1160.hpp` et de [NETUSBEE.md § Sources](NETUSBEE.md#sources-b-et-c). [C] Les quatre adresses `$FA0000`, `$FB8000`, `$FBC000` et `$FA8000` se lisent en constantes longues dans `netusbee.prg` de l'archive `extern/usb4tos/usb4tos-1-19-098f002a.zip`, premières occurrences aux décalages `$690`, `$762`, `$6AA` et `$6C0` du fichier) encode tout dans l'adresse :

```
$FA0000 + (b << 1)   LSB_WRITE      : verrouille l'octet b
$FB8000 + (b << 1)   MSB_DATA_WRITE : écrit le MOT (b << 8) | latch dans le port DONNÉES
$FBC000              MSB_CMD_WRITE  : écrit le MOT latch dans le port COMMANDE (index | $80 = écriture)
$FA8000              DATA_READ      : lit un mot 16 bits du port DONNÉES (registres 32 bits : bas puis haut)
```

Le latch `$FA0000` partage une **lecture** du CR Ethernet, sans le modifier ; l'écart avec le
document de conception de 2006 est consigné dans
[NETUSBEE.md § Sources](NETUSBEE.md#sources-b-et-c).

| Où | Comment |
|----|---------|
| Headless | `--netusbee` ; `--usb1 keyboard --usb2 mouse` ou `--usb2 disk:IMAGE` |
| GUI | Configuration → **Network** : NetUSBee puis les deux ports USB |
| Configuration | `netusbee=1`, `usb1=keyboard`, `usb2=disk:IMAGE` (profils et `--from-cfg`) |
| Code | `machine.enableNetUsbee()` puis `machine.isp1160.attach(port, kind, image, ro)` |

Le détail est dans [NETUSBEE.md](NETUSBEE.md) : valeurs de `--usb1` / `--usb2` (`none`, `keyboard`,
`mouse`, `disk:IMAGE`, `disk-ro:IMAGE`) dans [Utilisation](NETUSBEE.md#utilisation), le branchement
se faisant à chaud dans la page **Network** ; périphériques HID et disque, horloge de 1 ms, transferts ATL
et limites (IRQ non câblée, ITL/isochrone non exécutés) dans
[Modèle et limites](NETUSBEE.md#modèle-et-limites) ; références primaires dans
[Sources](NETUSBEE.md#sources-b-et-c) ; pilotes USB4TOS 68000 vérifiés en exécution dans
[Bancs](NETUSBEE.md#bancs--selftest-et-usb4tos). Le passthrough USB de l'hôte n'est pas exécuté.

## Tests UltraSatan + NetUSBee

* `neost-headless --usatan-selftest` — 15 vérifications au niveau **fil** ($FF8604/06, séquence
  **LongRW** de `US_CONF` : A1 bas/haut, bascule R/W + compteur de secteurs AVANT le dernier
  octet, statut après transfert) : INQUIRY des deux slots, slot vide (NOT READY), slot avec
  carte (TEST UNIT READY, READ CAPACITY, READ(6)), `CurntFW`, `RdCl`/`WrCl` (horloge figée),
  `RdINQRN`/`WrINQRN`, `RdSt`/`WrSt`, refus flash/inconnu, **verrouillage** du paquet `'US'`
  aux cibles UltraSatan. Palier `fast` (`tools/etalons.json`, type `usatan_selftest`).
* `neost-headless --netusbee-selftest` — 42 vérifications : les primitives **exactes** du pilote
  FreeMiNT (`raw_read/write_data16/32`, lectures MOT), ID de puce, scratch, reset logiciel,
  registres 32 bits, ATL/EOT, IRQ, coexistence NE2000, énumération, rapports HID, disque
  BOT/SCSI, erreurs et lecture seule, save-state, cadence de 1 ms.
  Palier `fast` (type `netusbee_selftest`).
* `tools/selftests.json` → **`usatan_netusbee`** (2026-08-21 ; palier `fast`, verdict série) : la carte SD
  `disks/etalons/usatan_sd.img` de `tools/make_usatan_hd.py` (16 Mo, partition GEM FAT16, décrite à la
  section UltraSatan), lancée avec EmuTOS 192 Ko et `--ultrasatan --sd1 … --netusbee`, qu'EmuTOS monte en **C:** et dont il lance **`AUTO\USTEST.PRG`** — le programme de test 68000 RELOGEABLE de
  `tools/make_usatan_test.py` (table de relocation TOS générée, `Super()` puis `Pterm0`), qui parle
  à l'UltraSatan **comme `US_CONF`** (séquence LongRW, attente IRQ GPIP5) et au NetUSBee **comme le
  pilote FreeMiNT** (lectures MOT, primitives raw), et vérifie `_drvbits` bit 2. Verdicts `usfw
  usinq usrtc uscdrv nubid nubscr nubnic`. ⚠ Règles EmuTOS apprises ici (`bios/blkdev.c`,
  `bios/disk.c`) : disque dur présent ⇒ disquette non amorcée ; secteur racine exécuté seulement
  sans partition reconnue (`disk_try_dmaboot`) ; FAT12 ou FAT16 selon le nombre de clusters
  (> 4084 ⇒ FAT16, une partition de 2 Mo était lue en FAT12), d'où la carte de 16 Mo. Elles figurent aussi dans
  [DEV § Pièges matériels](../DEV.md#pièges-matériels-vérifiés-en-debug). `make_usatan_test.py OUT.st` produit la **disquette** équivalente
  (`A:\AUTO`) pour tester SANS carte SD : `uscdrv` échoue alors, c'est attendu. **Contrôle
  négatif Hatari** (vérifié 2026-08-21) : la même carte sous l'oracle —
  `hatari --machine st --tos roms/etos192us.img --acsi disks/etalons/usatan_sd.img --rs232-in
  /dev/null --rs232-out OUT --run-vbls 900` — monte C: et lance le PRG (`uscdrv PASS`) mais rend
  **FAIL** sur les six verdicts matériels : Hatari n'a ni UltraSatan ni NetUSBee. Le test
  discrimine donc bien l'émulation des cartes, il ne passe pas « par construction ».
* Save-states : UltraSatan et ISP1160 sont sérialisés. Drapeaux d'en-tête : bit 2 = UltraSatan,
  bit 3 = NetUSBee, bit 4 = clé du port cartouche, bit 5 = au moins une image ACSI montée (cartes
  SD UltraSatan comprises) — les configurations à la sauvegarde et à la reprise doivent concorder.
  L'en-tête porte aussi une empreinte par cible ACSI (chemin + taille) ; un état repris sans
  l'image, avec une autre ou sur une autre cible est refusé avec son motif (`lastStateError`).

## Clés du port cartouche — Steinberg (Cubase) et C-Lab (Notator) (`--dongle`, GUI Dongles)

La protection de Cubase ST : une clé dans le port cartouche, lue en `$FB0000-$FBFFFF`
(/ROM3 — le TOS ne sonde que /ROM4 `$FA0000`, la clé lui est invisible et cohabite avec
le HD GEMDOS). Pas d'écriture possible sur ce port : le **défi** voyage sur les lignes
d'adresse (A1-A8) d'une lecture « fantôme », la **réponse** revient sur D8-D15.

| Clé | Puce | Logiciels | Horloge | Émulation |
|-----|------|-----------|---------|-----------|
| **rouge** (`cubase3`) | EPLD Intel 5C060, 16 bascules T, 1 entrée (A8), 1 sortie (D8) | Cubase 3.10, Cubase Score 2.0x, Cubase Audio Falcon | front montant de **/ROM3** : seuls les accès `$FBxxxx` la font avancer | fidèle (équations du JED décapsulé, décompilé par troed) |
| **noire** (`cubase2`) | PAL16R8, 8 bascules D, A1-A8 → D8-D15 | Cubase 2.01 | **chaque** front montant de /UDS, où que lise le CPU — fetchs compris | « au mieux » : exige le motif bus d'un vrai 68000 (Moira modélise le prefetch) ; crochet `udsDone` dans `NeostMoira` |
| `auto` | — | — | — | heuristique MiSTery : premier accès `$FBxxxx` avec A7..A1 = 0 → rouge, sinon noire |
| **C-Lab** (`notator`) | EP600 (= 5C060), 8 bascules D actives bas + 1 bascule d'armement | Notator, Creator (clé seule ou intégrée à l'Unitor-N) | **armement** : `FEEDB1 := STER` sur /ROM4 (STER = A8..A1 = `$75`, soit `$FA00EA`) ; **données** : désarmée → UDS de chaque cycle (comme la noire), armée → **descente** de /ROM3 (le CPU lit l'état *après* le coup d'horloge) ; resets asynchrones D9 (A4·A2) et D8 (A3·A1) pendant l'accès | fidèle aux équations TPH (JED EP600 décapsulé par Zippy, relevé Unnamed Villain, publié 10/2025 ; transcription C du firmware SidecarTridge `md-notator`) ; tout terme contient STER → l'armement remet les 8 bascules à 0, le motif bus exact ne compte donc pas |

Sources du tableau. Rouge, noire et `auto` : [D] MiSTery @ a00deb5b, `atarist/cubase3_dongle.v:15-147` (5C060, seize équations `^:=`, entrée `a8`, sortie `d8`, front montant de `rom3_n`), `cubase2_dongle.v:4-17` (`A[8:1]` vers `D[15:8]`, front montant de `uds_n`) et `atarist_sdram.sv:1117-1126` (`cubase_sel <= |mbus_a[7:1]`). C-Lab : [E] ici. `src/io/CartridgeKey.cpp:62` cite en [D] `notator_dongle.equ` @ sha256 409856d5 (github robbrownsell/Atari-Notator-Dongle), listing dérivé du relevé TPH et non le relevé ; ce fichier n'est pas sous `extern/` et n'a pas été rouvert. Il repasse en [D] une fois le listing rouvert à cette empreinte. Le type PAL16R8 de la noire et les listes de logiciels sont [E] : ni l'un ni les autres ne figurent dans ces fichiers.

### Oracle : trace de référence et rejeu (`--key-log`, `--key-replay`)

Aucun logiciel à clé n'est dans le dépôt : « fidèle aux équations » est une promesse
tant que rien ne la mesure. L'oracle est une **trace de référence** — une ligne par
signal du port cartouche, telle qu'un analyseur logique ou un SidecarTridge (`md-notator`
voit /ROM3, /ROM4 et A1-A8) peut la produire sur une vraie machine :

```
  R3 <A8..A1 hex> <octet D15..D8 lu>   lecture sous /ROM3 ($FBxxxx)
  R4 <A8..A1 hex>                      lecture sous /ROM4 ($FAxxxx) — armement Notator
  U  <A8..A1 hex>                      cycle /UDS hors fenêtre cartouche (clés cadencées par UDS)
  #  commentaire
```

`neost-headless --dongle MODEL --key-log FILE` écrit cette trace pendant une session ;
`neost-headless --dongle MODEL --key-replay FILE` rejoue n'importe quelle trace (capture
matérielle ou journal NeoST) contre la machine d'état **sans machine** et sort 0 si tous
les `R3` concordent, 1 avec la première ligne en écart. C'est le test qui tranchera les
incertitudes de chronologie (front de /ROM4, ordre UDS↔/ROM4 à l'armement) le jour où une
capture existe — et il vaut pour les trois clés. ⚠ Une clé cadencée par UDS (noire,
Notator) journalise **chaque** cycle bus : ~30 000 lignes par trame. Un auto-test rejoue
une trace écrite par NeoST (0 écart) et une trace altérée (1 écart localisé). La page
Dongles affiche en direct le nombre de sondages, le dernier octet rendu, l'état et
l'armement.

### Recette de capture matérielle (à faire quand une clé et un logiciel sont réunis)

1. Sonder A1-A8, D8-D15, /ROM3, /ROM4, /UDS sur le port cartouche (analyseur logique ≥ 50 MHz,
   ou firmware SidecarTridge dérivé de `md-notator` qui journalise au lieu de répondre).
2. Échantillonner au front montant de /ROM3 (données valides) → `R3`, au front montant de
   /ROM4 → `R4`, au front montant de /UDS hors $FA/$FB → `U`.
3. `neost-headless roms/<tos>.img --dongle notator --key-replay capture.trace`.

Pour la clé C-Lab, les accès `$FAxxxx` du **GEMDOS HD** de NeoST (qui vit sur /ROM4)
**désarment** la clé (`FEEDB1 := 0`) — Notator le tolère s'il réarme à chaque contrôle,
comme le ferait n'importe quel accès cartouche du TOS sur une vraie machine. Un accès
**octet impair** à `$FA00EB` (seul /LDS descend) arme la clé dans le même cycle, sans
cadencer les données : FEEDB1 suit /ROM4, pas /UDS. Le format de trace ne note pas A0 : un `R4 75` rejoué
est toujours un accès pair.

**Reset à chaud** : les clés gardent leurs bascules. [B] Le port cartouche n'a pas de ligne
/RESET — ses 40 broches sont toutes prises (+5 V ×2, D0-D15, A1-A15, /ROM3, /ROM4, /UDS,
/LDS, masse ×3 ; START vol. 1 n° 3, hiver 1986, d'après Abacus « ST Internals » ; ST-Log
n° 27, janv. 1989). Seule la mise sous tension les remet à 0. Source du grade : Atari, *ST Engineering Hardware
Specification*, 7 janv. 1986, § 7, « ROM Port Pin Assignments », p. 26 du PDF (impr. 24), sha256 93b1670a… ; schéma 520ST C070231 rév. M, feuille 2, J1, et Mega STE rév. 2, feuille 2, J202, cités dans `src/core/Machine.hpp`.

Source des équations : [D] cœur FPGA **MiSTery** (`atarist/cubase2_dongle.v`,
`cubase3_dongle.v`, gyurco, @ a00deb5b) — clé noire relevée par force brute sur une clé réelle
(MasterOfGizmo, 2022), clé rouge depuis le JED de la puce décapsulée. Transcription en
C++ dans `src/io/CartridgeKey.cpp` (classe `CartridgeKey`, abonnée au port cartouche via
`core/CartDevice.hpp`), épinglée par `neost-selftest` (propriétés : registres
à 0 à la mise sous tension, motif de reset logiciel `%11011000` → 0 sur la noire, /UDS sans effet sur
la rouge). Une lecture renvoie l'état **courant** (les bascules basculent en fin de
cycle) ; octet faible `$FF`. Sérialisé dans le save-state (drapeau d'en-tête bit 4).

⚠ **Non validée sur logiciel** : aucun Cubase à clé n'est dans le dépôt (Cubase Lite n'en
a pas besoin). Recette quand on en aura un : `neost-headless roms/tos104fr.img --dongle
cubase3 --disk cubase310.st --frames 3000 --screenshot s.ppm` ; si bombes ou « dongle
not found », tracer `--trace` autour des lectures `$FB0000` (la rouge lit avec A7..A1 = 0,
A8 = bit de défi).

---

## Périphériques des ports — un par port : clés joystick / série, DAC Pro Sound, boutons (`--plug`, GUI Dongles)

Tout ce qui se branchait sur un port **autre que la cartouche** pour qu'un logiciel le
sonde. Classe `PortDevices` (`src/io/PortDevices.{hpp,cpp}`) : le modèle est **physique**,
un périphérique optionnel par port — joystick 0, joystick 1, RS-232, imprimante, bouton de
cartouche — et ils **coexistent** (Leader Board dans le joystick 1 + DAC Pro Sound sur
l'imprimante + clé Cubase dans la cartouche, comme sur une vraie machine). Chaque clé ne se
branche que sur le port que sonde son jeu : sur le fer, une clé joystick entre dans les deux
DE-9, mais l'autre port ne sert à rien, et NeoST ne la propose ni ne la branche plus ailleurs
(décision de l'auteur, 2026-11-13 ; `PortDevices::fits`). `--plug PORT=DEVICE`
(répétable) ou `--adapter DEVICE` (port par défaut) en headless ; `joy0=`, `joy1=`,
`rs232=`, `printer=`, `cartbutton=` dans `neost.cfg` (l'ancien `adapter=` est relu) ; page
**Dongles**. `--from-cfg` rejoue ces cinq clés ainsi que `dongle=` et `auto_dongle=` par
les mêmes chemins que `--plug` et `--dongle` (depuis le 2026-10-20). Un identifiant inconnu
est ignoré avec un avertissement, comme le GUI l'oublie. **OFF par défaut**, sans effet sur les étalons. **Sérialisé** dans le
save-state : l'oscillateur de Cricket et la date de Music Master font partie du
déterminisme, et les périphériques branchés sont restaurés avec l'état.

**Branchement automatique** : `disks/dongles.txt` (créé avec les titres connus s'il manque,
éditable) associe un motif du nom d'image à un branchement (`leader board = joy1:leaderboard`,
`notator = cart:notator`). Au montage d'une disquette (GUI, borne, `--disk`), NeoST remplit
les emplacements **vides** seulement — un réglage explicite prime — et l'annonce. `auto_dongle=0`
ou `--no-auto-dongle` pour désactiver. Logique pure dans `io/DongleTable`, auto-testée.

| `DEVICE` | Logiciel | Port sondé | Ce que fait la clé | Source |
|----------|----------|------|--------------------|--------|
| `leaderboard`, `10thframe` | Leader Board, 10th Frame (Access) | joystick 1 | cavalier HAUT+BAS : le jeu lit les deux bits à 1, impossible avec un vrai joystick | Steem `ikbd.cpp`, WinUAE `JOY1DAT == 0x0101` |
| `cricket`, `soccer` | Cricket Captain, Multi Player Soccer Manager (D&H) | joystick 0 | oscillateur : nibble direction `%1100` ↔ `%1101` à chaque sonde IKBD (« must continuously change state ») | Steem, WinUAE |
| `rugby` | Rugby Coach (D&H) | joystick 1 | idem | Steem |
| `bat2` | B.A.T. II (Ubi Soft) | RS-232 | CTS (GPIP2) lu à 0 en permanence (sur ST ; l'Amiga exige une impulsion DTR). ⚠ NeoST et Hatari lisent déjà CTS à 0 au repos : la clé est redondante, gardée pour la cohérence avec Steem | Steem `ior.cpp` |
| `musicmaster` | Music Master (Computer's Dream) | RS-232 | DTR recopié sur DCD (GPIP1) avec **~200 cycles** de retard : la première lecture après le basculement rend encore l'ancienne valeur | Steem « inspired by WinUAE » |
| `jeannedarc` | Jeanne d'Arc (Chip) | RS-232 | DCD assertée quand le mot (RTS\|DTR) **décroît sans s'annuler** : `DCD = !(new && new < old)` | Steem `iow.cpp` |
| `prosound` | Wings of Death, Lethal Xcess (Thalion) | parallèle | **pas une clé** : DAC 8 bits R-2R Pro Sound Designer (Eidersoft) sur le port imprimante — samples sur STF sans son DMA. R15 horodaté, rejoué avec une moyenne pondérée des niveaux dans chaque échantillon et son propre bloc DC (amorcé au branchement, historique restauré avec l'état, repris au niveau courant pour un état qui ne le contient pas) et son **fader** page Sound (`mix_dac=`) | Steem `SSE_DONGLE_PROSOUND` |
| `multiface` | Multiface ST (Romantic Robot) | cartouche + câble moniteur | bouton **freeze** : GPIP7 (détection moniteur) tiré à 0 le temps de l'appui → IRQ niveau 7 prise par la ROM (`--cart`) ; relâché à la VBL suivante. Bouton : page Dongles, `--button-at N` | Steem `run.cpp`/`options.cpp` |
| `urc` | Ultimate Ripper (Gotcha) | cartouche + port série | même idée sur la ligne RI (GPIP6) : l'appui ASSERTE RI (bit 6 → 0, repos à 1 depuis le 2026-10-20), relâchée à la VBL suivante — réaction attendue du logiciel non vérifiée | Steem |

Grade du tableau : [E]. Steem SSE et WinUAE y sont nommés sans `fichier:ligne` ni révision, et aucun des deux n'est épinglé sous `extern/` : rien n'a été rouvert. Une ligne passe en [D] quand sa source est citée à une révision épinglée. Le retard de ~200 cycles de Music Master est une valeur d'émulateur, [F] pour la clé : une capture de DTR et de DCD sur la clé la trancherait. Le DAC Pro Sound est [F] dans `src/core/YM2149.hpp` (« échelle non signée, 0 à 255 : déduite de sorties TTL, sans schéma du boîtier ») : le schéma du boîtier le trancherait.

Câblage NeoST : joystick → `Ikbd::setJoystickProbe` (par-dessus l'état hôte) ; série →
abonné port A du PSG (`Machine`) + crochet de lecture `$FFFA01` (`Mfp::setGpipReadHook`,
B.A.T. II / Music Master sont **sondés**, pas armés en IRQ) ou ligne MFP avec front AER
(Jeanne d'Arc, boutons) ; parallèle → `YM2149::setPortBDac`. `Machine::portsApply` remet
les lignes au repos quand on débranche (DCD repos actif, RI, GPIP7). Auto-tests de logique
pure dans `neost-selftest` (un par protocole, plus connecteurs et coexistence).

⚠ **Validation** : les protocoles sont transcrits de Steem/WinUAE, aucun des jeux à clé
n'est dans le dépôt. Wings of Death (présent, `disks/stx`) prouve seulement que le DAC
atteint le mixeur (`--sound-dump` diffère d'un échelon continu filtré) — l'option « Pro
Sound » du menu du jeu reste à exercer.

### Inventaire des clés ST connues et non émulées

Recherche du 2026-08-23.

| Logiciel | Port | Matériel | Statut |
|----------|------|----------|--------|
| Cubase 2.01, Avalon 2.1, Synthworks Wavestation | cartouche | **clé noire** PAL/GAL16V8 (routine « A » du forum exxos) | Cubase 2 émulé (équations MiSTery) ; Avalon/Synthworks : même famille, **équations distinctes non relevées** |
| Cubase 3.10, Score 2.0x, Audio Falcon | cartouche | **clé rouge** EPLD 5C060 | émulé |
| Notator / Creator (C-Lab), Unitor-N | cartouche | EP600 ; JED extrait par décapsulation (Zippy), équations publiées par TPH en octobre 2025 (atari-forum t=43078, 1er message), transcrites en C dans le firmware SidecarTridge [`md-notator`](https://github.com/MrYoIt/md-notator) (2026) | **émulé** (`--dongle notator`, voir plus haut) |
| Log 3 (Emagic : Notator Logic) | cartouche | EP600 + EP330 (2 puces) ; seule la partie EP600 est publiée | non émulé (EP330 non relevée) |
| Pro-24 / Twenty Four, Proscore | cartouche | GAL16V8 | aucun relevé public (Steem : « failed like an old dog ») ; Pro 24 v2.1 tourne sans clé |
| Music Master (Computer's Dream) | série | — | émulé |
| Zero-X, Virtuoso, SY77 SWS, X-Analyzer, SoundPool (clé + fichier licence) | cartouche | inconnu | aucun relevé |
| Zodiac (astrologie) | joystick 1 | LED clignotante | protocole inconnu |
| Dames Grand-Maître, Italy '90, Logistix, Scala, Striker Manager, Football Director 2 | joystick (Amiga) | résistances/condensateurs sur POTX/POTY | **Amiga seulement** (ports analogiques) — WinUAE |
| Robocop 3 | — | — | sur ST : protection disque + codes du manuel, pas de clé |
| NeoN Grafix 3D | LAN Falcon | boucle TX→RX dans un boîtier de starter | hors périmètre (Falcon) |
| DynaBlaster, Jeanne d'Arc, B.A.T. II, Leader Board, 10th Frame, Cricket Captain, Rugby Coach | joystick / série | voir ci-dessus | émulés sauf DynaBlaster (protocole inconnu) |

Sources : Steem SSE (`steem/headers/stports.h`, `ior.cpp`, `iow.cpp`, `ikbd.cpp`, `run.cpp`,
miroir github.com/mattiasgustavsson/steem-crt), WinUAE `dongle.cpp`, AtariForumWiki
« Dongle protections », atari-forum « Dongle Protections » (t=14437), « Notator Dongle Dump »
(t=43078, équations Notator dans le 1er message), « Cartridge keys and emulation »
(exxosforum t=2781), MiSTery `cubase*_dongle.v`, firmware `md-notator` (`rp/src/notator_dongle.c`).
