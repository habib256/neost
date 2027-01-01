# Changelog archivé — NeoST 0.7.0 à 0.7.9
Versions 0.7.9 (2026-12-20) à 0.7.0 (2026-11-29) et leurs chantiers datés du 2026-12-14 au 2026-11-15, dans l'ordre inverse ; texte d'origine, seules les cibles des liens sont recalées.
Registre daté : chemins entre accents graves (depuis la racine du dépôt), symboles et §§ du TODO valent à la date de l'entrée. Version courante et index : [CHANGELOG.md](../../CHANGELOG.md) ; avant : [0.6](CHANGELOG_0.6.md).

## 0.7.9 — Débogueur complet, Paint editor, Workstation en un clic, serveur MCP (2026-12-20)

- **2026-12-20 — Plein écran.** Sur le Web, le bouton **Full screen** et Alt+Entrée
  demandent le plein écran natif du navigateur. Sur le bureau, NeoST vérifie aussi
  les deux touches Alt et tolère les brèves pertes de focus pendant la bascule.

- **Écriture ACSI après une disquette (2026-12-20)**. Après interruption
  d’une écriture de disquette, une commande ACSI pouvait sauter les octets
  déjà lus en RAM et décaler les blocs écrits sur le disque dur. NeoST
  utilise désormais ces octets avant de poursuivre la lecture en RAM.

- **Lecture ACSI après une disquette (2026-12-20)**. Une lecture du disque
  dur pouvait passer devant les octets de disquette encore en attente dans
  la FIFO. NeoST respecte désormais leur ordre et les décompte ensemble.
  L’acquittement ACSI ne masque plus l’erreur de compteur DMA nul.

- **DMA partagé entre disque dur et disquette (2026-12-20)**. Après une
  réponse ACSI courte, une lecture de disquette pouvait écraser jusqu’à
  15 octets de RAM au-delà du compteur. NeoST limite la dernière rafale et
  décompte les octets déjà copiés dans le bloc suivant.

- **DMA ACSI après une réponse courte (2026-12-20)**. Après une commande
  `INQUIRY`, une lecture pouvait écraser des octets au-delà du compteur DMA
  ou échouer à tort en fin de RAM. NeoST tient désormais compte des octets
  déjà transférés dans le bloc courant.

- **Écriture interrompue par le DMA (2026-12-20)**. Changer le sens du DMA
  pendant une écriture pouvait modifier une partie du secteur ou rendre la
  piste illisible tout en signalant une réussite. NeoST abandonne le tampon
  incomplet et signale `LOST DATA`. Une écriture déjà complète reste valide.

- **Changement de disquette pendant une lecture (2026-12-20)**. Après un
  remplacement par l’hôte, le contrôleur pouvait renvoyer un numéro de secteur
  de l’ancienne disquette ou valider une piste vierge. Il recherche désormais
  l’identifiant sur la nouvelle disquette. Une éjection en cours de transfert
  arrête la copie des données de l’ancien disque vers la RAM.

- **Changement de disquette pendant une écriture (2026-12-20)**. Un secteur
  ou une piste en cours d’écriture pouvait être recopié sur une disquette
  nouvellement montée. NeoST interrompt le transfert si l’hôte éjecte ou
  remplace la disquette active, même pendant le CRC du secteur. La sélection
  du lecteur par le logiciel Atari reste dynamique.

- **Protection en écriture des disquettes (2026-12-20)**. Verrouiller puis
  déverrouiller une disquette pendant une écriture pouvait laisser la commande
  modifier le secteur ou reformater la piste. Dès que le transfert détecte la
  protection, il s’arrête avec WPRT et abandonne les données en attente.

- **Index disquette (2026-12-20)**. Moteur lancé, un changement de lecteur,
  de face ou de piste STX au remontage pouvait produire une impulsion d’index
  et une interruption immédiates. NeoST calcule la phase sur la piste active
  après application des écritures sauvegardées. Les petites variations de
  longueur entre pistes STX ne déplacent plus la date du dernier index.
  Choisir ensemble lecteur et face revient à les sélectionner successivement
  au même cycle.
  Au repos, une nouvelle sélection conserve le réveil de surveillance du moteur
  sauf si le contrôleur attend une interruption sur index.
  Les commandes déjà en attente suivent la nouvelle échéance, même sans lecture
  des registres. Après éjection ou désélection pendant l’attente, la lecture et
  l’écriture de piste démarrent au premier index du média de retour.
- **Pistes STX HD et ED (2026-12-20)**. Une écriture en fin de piste pouvait
  réapparaître sur un autre secteur au remontage. NeoST conserve désormais
  la position complète et récupère les anciennes écritures si l’ID est unique.
  Les anciennes versions ne savent pas relire les nouvelles positions longues.
- **Pistes STX reformatées (2026-12-20)**. READ TRACK conserve les écarts entre
  secteurs, les CRC volontairement faux et les octets des pistes sans identifiant.
  Les réécritures de secteurs restent visibles après reprise ou remontage du compagnon.
- **Lecture de piste (2026-12-20)**. Après un formatage partiel sur ST, MSA ou DIM,
  READ TRACK renvoyait encore les données du formatage après un WRITE SECTOR.
  La piste relue tient maintenant compte des secteurs réécrits, de leur marque
  et de leur CRC, y compris après restauration d’un état.
- **États de disquette (2026-12-20)**. Une piste physique en double pouvait en
  masquer une autre à la reprise. NeoST refuse les doublons, les secteurs dont
  la taille ou la position est incohérente et les pistes associées au mauvais
  type de média. Les ID répétés à des positions distinctes restent acceptés.
- **Retour arrière (2026-12-20)**. Deux machines pouvaient attribuer le même numéro
  à des disquettes différentes et ignorer un changement de disque à la reprise.
  NeoST distingue les sessions, respecte les restrictions de recopie du lecteur
  de destination et conserve la nouvelle référence hôte après un remontage explicite.
- **États STX, IPF et CTR (2026-12-20)**. Une reprise partielle pouvait écraser
  le compagnon `.wd1772` et perdre des secteurs. NeoST refuse désormais la reprise
  si un bloc du calque ne peut pas être appliqué. Annuler les changements en
  mémoire seule efface aussi l’alerte de sauvegarde devenue inutile.
- **Disquettes (2026-12-20)**. Le catalogue tient compte des secteurs réécrits sur
  STX, IPF et CTR. Une reprise identique retente les écritures en attente après
  rétablissement des droits ou réactivation de la recopie. Le bureau avertit aussi
  des modifications STT restées en mémoire.

- **Disquettes (2026-12-20)**. Le retour arrière préserve les sauvegardes `.wd1772`
  créées ou modifiées après éjection. Si l’image STX, IPF ou CTR a changé, NeoST
  conserve les écritures en mémoire et avertit avant de les perdre. La reprise d’un
  état autonome ne redimensionne plus une ST, MSA ou DIM formatée en mémoire seule.

- **Disquettes (2026-12-20)**. Le retour arrière refuse de remplacer une autre image
  au même chemin après éjection. Le bureau signale aussi les pistes standard dont
  l’écriture a échoué et conserve l’alerte après restauration. Réactiver les écritures
  dans libretro préserve une copie privée modifiée par une autre session.

- **Disquettes (2026-12-19)**. Un formatage complet de 720 à 800 Ko persiste désormais
  sur l’hôte. Les fichiers copiés restent présents après éjection. Le bureau avertit
  avant de perdre des pistes conservées uniquement en mémoire. Un fichier modifié
  depuis le montage ou la dernière écriture bloque le remplacement. L’alerte reste
  active en cas d’échec, même après retour à la taille initiale. Le catalogue tient
  compte des pistes déjà réécrites pendant un formatage partiel.


Limites du bureau levées avant la sortie (19 décembre 2026) :

- **Selftest instable, cause trouvée** : la comparaison « avec et sans profileur » (et la
  paire du Step Back) construisait deux machines non figées ; la RTC et l'UltraSatan de
  chacune lisaient l'heure de l'hôte à la construction (`Rtc::initFromHostTime`), et une
  seconde tombée entre les deux rendait leurs états différents (« 1903 OK, 2 FAIL »). Preuve :
  une attente forcée du changement de seconde entre les deux constructions donne 8 FAIL
  (empreinte et état sur ST, STE, TT, Falcon) ; avec `freezeHostClocks`, 0 FAIL. Même cause et
  même correction pour la paire « avec et sans journal du faisceau » (`beam_inspect_logic`), vue
  au 13e de 20 passages de contrôle.
- **Workstation : la question d'arrêt propre partout où FreeMiNT perdrait son disque** —
  Load state (raccourci, menu, palette, page Emulation), Apply and restart (pages Machine et
  Workstation) et un autre TOS (fenêtre ROMs, page ROM, TOS déposé puis « Install a TOS »).
  Même dialogue que la fermeture ; la demande retenue est rejouée après l'arrêt propre ou
  l'extinction, sans reposer la question. Banc : `check_workstation_install.py --only-guards`.
- **TOS de l'utilisateur** : le dossier `roms/` personnel où « Install a TOS » range les
  images déposées est parcouru après `roms/` par la page ROM (« Your TOS images »), le choix
  d'un TOS pour un modèle (page Machine, barre d'outils) et le TOS du Mega STE.
- **Paint editor sur TT et Falcon** : à l'arrêt, l'aperçu montre le mode « smear » du TT
  (couleur tenue depuis la couleur 0 au début de la ligne, [B] Manuel TT030 § V, [F] remise à
  zéro au retour horizontal). Les lignes doublées du VIDEL l'étaient déjà : trois parcours
  le gardent. Degas et NEOchrome s'importent et s'exportent sur TT en basse, moyenne et haute
  ST (palette ST = banque TT convertie, [B] TT030 HRM § V) et sur Falcon en mode compatible
  ST (registres ST du VIDEL, [D] Hatari) ; ailleurs le bouton reste grisé, avec la raison.
- **Android, vrai processeur du clavier** : un Ctrl+lettre livré en un seul événement est
  décomposé (Ctrl, la lettre six trames plus tard, puis les relâchements dans l'ordre).
  Compilé avec le NDK 27 ; non essayé sur appareil ni sur l'émulateur Android.
- **macOS : ouvrir avec NeoST** depuis le Finder. L'Info.plist déclare les extensions de
  « Open a file... » en rang Alternate, et `gui/OpenDocuments_mac.mm` reçoit
  `application:openURLs:` que le GLFW du bureau n'implémente pas : la disquette est montée et
  démarrée, NeoST lancé ou non. Linux : `Exec=neost %f` dans le `.desktop`.
- **Deux NeoST en même temps : Alt+Entrée ne sortait plus du plein écran.** Reproduit sur ce
  Mac (`tools/check_fullscreen_two_instances.py`, deux instances isolées) : le plein écran
  exclusif (`glfwSetWindowMonitor`, `GLFW_AUTO_ICONIFY` coupé) restait au-dessus de tout quand
  la seconde instance prenait le clavier ; Alt+Entrée partait à celle-ci, cachée. Plusieurs
  fenêtres d'une seule instance ne reproduisent pas le défaut (parcours
  `fullscreen-many-windows`). Correction : perdre le clavier en plein écran rend la fenêtre ;
  Alt+Entrée est lu avant la carte de chaleur et pose une demande au lieu de l'inverser.

Débogueur :

- **Édition sur place de la mémoire et des registres** (19 décembre 2026). À l'arrêt, un clic
  sur un octet de la vue mémoire (hexadécimal ou ASCII), ou Entrée sur l'octet choisi, ouvre
  une saisie ; Entrée écrit et passe au suivant, Échap annule. RAM seule, tout ou rien, refus
  clair en ROM ou en E/S. Registres D0-A7, PC, SR, USP, SSP : double-clic, une valeur, un
  symbole ou une expression (`a0+$10`, `[sp]`).
- **Assembleur en ligne 68000** : « Assemble here... » (clic droit sur une ligne, ou A) écrit
  l'instruction tapée et passe à la suivante. Syntaxe du listing, symboles acceptés ; jeu du
  68000 seulement (ni 68020+, ni FPU, ni PMMU). Vérifié par aller-retour avec le désassembleur
  sur chaque opcode valide.
- **Plusieurs vues** : Tools › New memory view et New disassembly view, jusqu'à trois de
  chaque, avec leur adresse ou une expression suivie (`a7`, `[sp]`), gardées par les
  dispositions personnelles.
- **Profileur** : Tools › Profiler, Start/Stop ou une trame, cycles et exécutions par adresse
  et par routine, clic vers le code. Ne change pas l'émulation (empreintes identiques sur ST,
  STE, TT et Falcon).
- **Step Back** (Maj+F7) : revient d'une instruction en rechargeant la dernière pause et en
  rejouant ; refusé, sans rien changer, si un périphérique en temps réel (MIDI, réseau) s'en
  est mêlé.
  - **Entrées de l'hôte rejouées** (19 décembre 2026). Touches, souris, joysticks et pads qui
    atteignent l'Atari depuis la dernière pause sont relevés avec l'horloge du bus
    (`Machine::setInputTap`) et rendus au rejeu à la même frontière d'instruction : une course
    arrêtée par Ctrl+Alt+P (Ctrl et Alt vont à l'Atari, comme sur le vrai clavier) ou pendant
    laquelle on a tapé se remonte. Ce que l'hôte tient au moment du retour est rendu à l'IKBD
    (`io/IkbdHeld.hpp`), comme après un retour arrière.
  - **Avec un disque dur** (19 décembre 2026). Les écritures faites depuis la dernière pause
    sont défaites puis rejouées : secteurs des images ACSI, SCSI, IDE, UltraSatan et des clés
    USB (`io/ImageUndo`, nouveau journal par blocs de 512 octets), fichiers du dossier GEMDOS
    (le journal que le cœur libretro tient déjà). Refus dit à l'écran dans les seuls cas que
    les journaux ne couvrent pas : fichier GEMDOS de plus de 4 Mo ou lien, plus de 64 Mo écrits,
    image changée depuis la pause.
  - Empreintes `--arch-hash-every` identiques avant et après sur ST, STE, TT et Falcon ;
    gardes `testDebuggerTools` (entrées relevées et témoin sans relevé, ajout GEMDOS défait
    puis refait une fois, journal des images) et parcours `debugger-stepback` prolongé.
- **Symboles DWARF** : `--symbols prog.elf` lit les symboles et les lignes de source d'un ELF
  68000 ; le listing montre `fichier.c:ligne`, `--break main.c:42` et la liste des points
  d'arrêt acceptent la même saisie.
  - **Essayé sur de vrais ELF** (19 décembre 2026) : m68k-elf-gcc 16.2.0 (DWARF 3 de gas et
    DWARF 5 complet, exécutable et objet relogeable) et vasmm68k_mot 1.9d (`-Felf -dwarf`).
    Corrigé : dans un objet relogeable (`gcc -c`, `vasm -Felf`), les adresses et les noms de
    fichier de DWARF 5 valaient 0 faute d'appliquer `.rela.debug_line`, et toutes les sections
    commençaient à 0 (une étiquette de DATA tombait sur le code) ; elles sont posées bout à
    bout, TEXT, DATA puis BSS. Plusieurs lignes à la même adresse : la dernière vaut, comme
    addr2line ; `fichier:ligne` préfère un début d'instruction de source (is_stmt). Symboles
    absolus (`equ`) sans base. ELF et sources versionnés dans `tests/elf/` (recette
    `build.sh`), parcours `debugger-dwarf-gcc`.

Outils de développement :

- **Tests en parallèle** (19 décembre 2026). Les tests logiques écrivaient sous le dossier
  temporaire à des noms fixes (`neost-state-refusal`, `neost_selftest_dwarf.elf`,
  `neost-selftest-layouts`…) : deux `neost-selftest` lancés ensemble se marchaient dessus.
  Tout passe par `tests/TestTemp.hpp` : un dossier `neost-tests-<pid>` par processus, créé au
  premier usage, effacé à la sortie ; changement mécanique de 55 fichiers de `tests/`. Deux
  fichiers s'écrivaient même dans le dossier courant (trace de la clé Notator, images TOS du
  test des niveaux) : rangés là aussi. Deux `neost-selftest` simultanés, trois fois : 0 FAIL
  chacun (avant : 1 à 3 FAIL sur l'un des deux).
- **Banc web : profils du navigateur effacés aussi en cas d'échec** (19 décembre 2026).
  `check_web_jspi.mjs` laissait ses profils `$TMPDIR/neost-jspi-*` quand le lancement échouait,
  quand une exception sortait du bloc gardé, ou même à la fin normale : le profil était effacé
  juste après `kill()`, pendant que Chrome y écrivait encore (dossiers restés à moitié pleins).
  Il attend maintenant la fin du navigateur (5 s au plus), et l'effacement est aussi fait à
  `process.exit` et aux signaux.

- **Débogage dans `neost-headless --server`** (19 décembre 2026). Nouvelles commandes :
  `break` sur une adresse ou un symbole, `watch` (lecture, écriture, plage), `breaks` et
  `delete`, `cont` jusqu'à l'arrêt avec sa raison, `step`, `next` (par-dessus un appel),
  `finish`, `regs`, `poke` (en RAM seulement), `disasm`, `symbols FICHIER auto` (symboles du
  programme qui tourne, à son adresse de chargement), `sym`, `heat` (zones les plus
  sollicitées) ; `peek` accepte un symbole et `shot` écrit du PNG. Sans point d'arrêt, les
  réponses sont celles d'avant, octet pour octet. Un arrêt au tuyau laisse le même état, au
  bit près, que `--break` en ligne de commande, et s'arrêter puis repartir ne change rien à
  la suite (`tools/run_server_equiv.py`, palier `fast`, avec un fuzz de 308 lignes).
- **Serveur MCP** (19 décembre 2026). `tools/neost_mcp.py` (Python, bibliothèque standard)
  expose ce débogueur à un agent de programmation par MCP, sur stdio, sans socket : lancer
  un programme TOS, s'arrêter sur un symbole, lire registres et mémoire, désassembler,
  avancer, capturer l'écran. Les images disque et dossiers sont copiés avant montage.
  Scénario complet rejoué au palier `fast` (`tools/run_mcp_bridge.py`). Configuration d'un
  client : `docs/SERVER.md` § 12.

Vitesse :

- **NeoST Workstation deux fois moins coûteuse** (18 décembre 2026). Les accès du 68040 à sa
  RAM rapide (et ceux du 68030 à la TT-RAM) prennent un chemin direct quand tous leurs octets
  y tombent : −49 % d'instructions retirées sur le bureau au repos, −51 % pendant le glisser
  d'une fenêtre ; 105 → 182 trames/s au headless avec la première étape seule. Aucun cycle ni
  octet d'état ne change : empreintes `--arch-hash-every` et `--state-hash-every` identiques
  sur ST, STE, Mega STE, Falcon030, Falcon 68040, TT (EmuTOS, TOS 3.06, Linux) et sur la
  Workstation ; test `fastram-fastpath` dans `neost-selftest`. Raccourci fermé quand la carte
  de chaleur, `NEOST_BUS_DIAG` ou `NEOST_WATCH` observent. Détail : `docs/PERFORMANCE.md` § 10.
- **Web : une image par tour d'affichage quand l'hôte peine.** Sous JSPI, la page joue une
  trame par tâche et enchaîne les suivantes au lieu de 4 d'un bloc : le bureau de la
  Workstation passe de 14 à 57 images par seconde dans Chrome, au même débit de son. Le wasm
  coûte 17 ms par trame au lieu de 23,5 sur ce bureau (Mac chargé).

Bureau :

- **Paint editor sur TT et Falcon** (19 décembre 2026). La fenêtre dessine aussi sur TT et
  Falcon, dans tous les formats de leur puce vidéo : 1, 2, 4 et 8 plans (256 couleurs du TT ou
  du VIDEL, seize par rangée de pastilles) et vrai-couleur du Falcon (deux couleurs choisies
  librement, 5-6-5 bits). Le registre de couleur affiché suit la machine ($FF8400 du TT, $FF9800
  du Falcon). « Follow screen » suit la base latchée au début de la trame présentée, et non plus
  le registre, qui peut déjà désigner le tampon suivant. À l'arrêt, l'écran montre les traits
  (aperçu natif) ; une ligne que la trame ne montre pas telle quelle (mode « smear » du TT,
  pixels doublés) attend la reprise, et la fenêtre le dit. L'import et l'export Degas ou
  NEOchrome restent au ST et au STE (palette du Shifter).
- **Installer son TOS sans chercher** (19 décembre 2026). Une image TOS déposée sur la
  fenêtre (ou ouverte par Ctrl+Alt+O) est reconnue par son empreinte (somme connue, taille
  attendue), rangée dans le dossier `roms/` du dossier de configuration de l'utilisateur
  (jamais le paquet ni le dépôt), puis la fenêtre « Install a TOS » propose les modèles qui
  l'acceptent ; un clic redémarre sur l'un d'eux. Une image abîmée est refusée avec sa
  raison ; une image déjà rangée n'est pas copiée deux fois. La fenêtre ROMs liste aussi ce
  dossier. Auparavant, un TOS déposé remplaçait la ROM et redémarrait aussitôt.
- **Bruits du lecteur au choix : Steem SSE ou MAME** (19 décembre 2026). Configuration ›
  Sound › Drive sounds : les échantillons de Steem SSE (vrai lecteur Epson SMD-480L, par
  Stefan jL, défaut) ou ceux du lecteur 3"½ de MAME (CC0 1.0, `samples/floppy` @
  a3d8e865c1e0), qui ajoutent l'arrêt du moteur. Changement à chaud, retenu par
  `drivesound_set=`. Le cœur libretro a la même option (« Drive sound samples ») et lit
  désormais le dossier `system/neost/drivesound/epson_smd480l` livré dans son paquet. La page
  web garde les sons de Steem SSE.
- **« This disk needs the network card »** (19 décembre 2026). Une disquette qui porte le pilote
  de l'EtherNEC (`ENEC.STX` de STinG, `ENEC.XIF` ou `ENEC3.XIF` de MiNTnet), insérée sans la carte,
  ouvre une fenêtre qui le dit, avec « Plug in the network card and restart » (EtherNEC et NAT,
  retenus dans `neost.cfg`) et « Not now », qui ne repose plus la question pour cette image
  jusqu'à la fin de la session. Port cartouche pris : la fenêtre le dit. Rien n'est activé sans
  clic, rien n'est dit si la carte est déjà là. C'est le pilote qui compte, jamais le nom du
  fichier ni du titre ; la disquette `sting_ethernec.st` livrée en profite.
- **Paint editor : rasters, bordures ouvertes et défilement fin à l'arrêt** (19 décembre 2026,
  ST, STE et Mega). L'aperçu de l'écran à l'arrêt repeint chaque ligne touchée là où la trame
  l'a montrée, avec la palette de chaque colonne : rasters et Spectrum 512 (écritures palette
  datées rejouées comme au rendu), bordures ouvertes et défilement fin du STE (adresse lue par
  chaque ligne, d'après le journal de l'inspecteur du faisceau, attaché fenêtre ouverte). Une
  ligne que la trame ne montre pas telle quelle attend toujours la reprise. Observation seule :
  empreintes `--arch-hash-every` d'un démarrage ST, STE, TT et Falcon identiques.

- **Carte de chaleur en grille de tuiles** (18 décembre 2026). La mémoire n'est plus une
  rangée de colonnes à la même échelle : chaque bloc d'1 Mio de ST-RAM et de TT-RAM devient
  une tuile (au-delà de 16 Mio de TT-RAM, des tuiles plus larges de 2, 4… Mio), rangée par
  adresse en étagères dont le nombre suit la forme de la fenêtre. Le TT 4 Mo + 16 Mo n'est
  plus écrasé en bas de la vue par sa TT-RAM, les 14 Mo du Falcon tiennent sur deux étagères
  au lieu de quatorze colonnes filiformes ; à côté de grosses TT-RAM (TT 10 Mo + 64 Mo : tuiles de
  4 Mio), la ST-RAM est groupée en tuiles de même largeur, titrées par adresse, et les étagères
  sont régulières. La tuile ROM / cartouche / E/S prend une largeur
  de ligne propre qui l'amène à la hauteur des autres au lieu de laisser un grand vide. Fond
  à peine teinté par famille (ST-RAM, TT-RAM, périphériques), cadre fin, titre court jamais
  tronqué dans l'en-tête de l'étagère ; l'axe des adresses suit la tuile survolée ou
  sélectionnée, dont le cadre s'éclaircit. Options de `neost.cfg` inchangées. Son clic droit
  propose les entrées de celui du débogueur (Break on execute, read, write, read or write,
  Add to Watch ; le sous-menu « The range » pour une plage) et pose dans sa liste unique et sa
  fenêtre Watch, comme les boutons R / W / RW / Off de l'inspecteur de la carte.

- **Inspecteur du faisceau** (18 décembre 2026, Developer ▸ Beam inspector, ST, STE et Mega).
  L'image de la trame telle que NeoST l'affiche, en onglet de l'écran, avec le faisceau en
  croix à deux tons ; sous le pointeur, les coordonnées, la ligne et le cycle, l'adresse vidéo
  lue et ses mots (sur une ligne sans bordure ouverte ni défilement fin ; sinon l'adresse de
  départ de la ligne). Ligne par ligne : résolution, bordures ouvertes (gauche, droite, haut,
  bas, d'après le modèle de la GLUE), défilement fin du STE, octets lus, palette au début de la
  ligne et les écritures vers le Shifter et la GLUE pendant la ligne, avec leur cycle et le PC ;
  un clic sur une écriture montre ce PC dans le débogueur. Clic droit sur l'image : « Run to this
  beam position » ; boutons Next line, Next frame, Next VBL. Ces courses traitent les points
  d'arrêt de la liste comme l'exécution continue (condition, « laisser passer N », compteur,
  raison dans le bandeau ; lecture, écriture et DSP compris) et laissent la machine dans l'état
  exact d'une exécution continue arrêtée au même point. L'inspecteur observe : le journal
  des écritures ne s'attache au Shifter que fenêtre ouverte, et les empreintes
  `--arch-hash-every` d'un démarrage ST, STE, TT et Falcon sont identiques à celles d'avant ;
  une machine journalisée finit dans le même état qu'une autre (`neost-selftest`). TT et
  Falcon : l'image et la ligne seulement. À l'arrêt en milieu d'une trame à bordures ouvertes,
  ou d'une trame dont la palette a changé au milieu des lignes affichées (Spectrum 512),
  l'écran et l'inspecteur montrent la dernière trame complète au lieu d'une ébauche brouillée,
  et l'inspecteur le dit (ses lignes ne sont justes qu'au rejeu de la GLUE ou au re-rendu de la
  palette en fin de trame).
- **Dispositions personnelles, démarrage en débogage** (18 décembre 2026). Window ▸ Layout
  enregistre la disposition de l'écran sous un nom (« Save layout as... » : fenêtres ouvertes,
  places et ancrages, taille de la fenêtre), la rappelle et la supprime ; elles vivent dans le
  dossier `layouts/` à côté de `neost.cfg`, jamais dans le paquet. « Previous layout » remet
  la disposition d'avant la dernière choisie, prête ou personnelle ; un second appel revient.
  Aussi dans la palette de commandes. Nouvelles options du bureau : `--load-state FICHIER`,
  `--symbols FICHIER`, `--load ADDR:fichier.bin` (binaire copié en RAM après l'état, adresse
  hexadécimale ou symbole, répétable), `--break ADDR|SYMBOLE` (répétable) et `--stop`
  (départ à l'arrêt, débogueur ouvert et au focus). Un codeur relance ainsi sa scène sur son
  binaire frais : `neost --load-state scene.state --load 30000:fx.bin --break 30000 --stop`.
  Fichier absent ou option mal formée : refus avant toute fenêtre (code 2) ; état refusé,
  symbole inconnu ou octet hors RAM : dit sur le terminal et dans la barre du bas.
- **Débogueur au clavier, PC centré** (18 décembre 2026). Quand sa fenêtre a le focus, et
  seulement alors : Espace ou F7 fait un pas, Ctrl+Espace ou F8 passe par-dessus un appel,
  Maj+Espace sort du sous-programme, F5 ou Ctrl+Bas exécute jusqu'à la ligne choisie, Tab
  revient au PC, Haut et Bas choisissent une ligne, Page Haut et Page Bas tournent la page,
  Ctrl+G va à une adresse ou un symbole. Aucune de ces touches ne part alors à l'Atari ;
  l'écran au premier plan, elles y vont comme avant. À chaque arrêt (point d'arrêt,
  surveillance, pause, fin de pas), le débogueur prend le focus et centre la ligne du PC, du
  code au-dessus ; quand la machine repart, le clavier retourne à l'Atari. La molette fait
  défiler ligne par ligne, vers le haut aussi : la remontée du 68000 et du 68030
  (`core/DisasmNav`) ancre le décodage sur le PC, les arrêts passés, les lignes déjà vues et
  les symboles, fait voter les départs possibles sinon, et ne tombe jamais au milieu de
  l'instruction affichée dessous ; une ligne incertaine est grisée. Sur EmuTOS exécuté (ST et
  Falcon, `neost-selftest`), aucune des quelque 28 000 lignes remontées depuis un PC ne coupe une
  instruction exécutée. La disposition Debug donne au débogueur une colonne de toute la
  hauteur, registres à côté du listing ; points d'arrêt, surveillances et symboles se partagent
  une barre sous le listing. Le bandeau « Paused » ne vole plus le focus en apparaissant.
- **Suivre un saut, adresse effective, branchement pris ou non** (18 décembre 2026). Dans le
  listing, Droite suit la cible de la ligne choisie (Bcc, BRA, BSR, DBcc, JMP, JSR ; sur RTS,
  RTE et RTR l'adresse de retour lue sur la pile ; sinon l'adresse de son opérande mémoire),
  Gauche revient d'un cran, Maj+Gauche montre l'appelant (l'adresse de retour au sommet de la
  pile, sur le BSR ou JSR qui la précède). La ligne du PC dit l'adresse effective et la valeur
  de chaque opérande mémoire ((An), (An)+, -(An), (d16,An), (d8,An,Xn), absolu, relatif au
  PC, index complet du 68030 sans indirection), lue sans effet de bord ; dans la zone d'E/S,
  l'adresse sans la valeur ; ce qui n'est pas lu (indirection mémoire du 68030) n'affiche
  rien. Un branchement conditionnel y est « taken » ou « not taken » d'après le CCR (et Dn pour
  DBcc). Étiquettes de symboles en gris ; les drapeaux à 1 du SR restent en couleur.
- **Une seule liste de points d'arrêt, fenêtre Watch, clic droit partout** (18 décembre 2026).
  Exécution, lecture, écriture, lecture ou écriture (un octet ou une plage) et l'ancienne garde
  d'un octet sont dans la même liste, chacun avec sa case d'activation (désactiver sans
  effacer, la condition est gardée), son compteur de passages, « laisser passer N fois » et une
  condition sur registre, lectures et écritures comprises. Le bandeau d'arrêt dit lequel a
  déclenché et pourquoi (« Breakpoint 1: write to $000466 in $000466-$000469 (hit 2) »). Ce qui
  est posé ailleurs (marge, carte de chaleur) y apparaît. Nouvelle fenêtre **Watch** : adresses
  ou symboles en octet, mot, long ou binaire, valeur à l'arrêt, en couleur si elle a changé
  depuis l'arrêt précédent ; elle n'arrête jamais la machine et sa liste est gardée dans
  `neost.cfg` (`watch=`) ; elle ne prend le clavier que si l'on clique dans son champ (Tab, sur
  n'importe quelle fenêtre au premier plan, va à l'Atari au lieu d'y sauter). Le même clic droit (Break on execute, read, write, Add to Watch) sur
  une ligne du listing, sur son opérande quand son adresse ne dépend pas des registres
  (absolue, relative au PC), sur un octet de la vue mémoire et sur une ligne de Watch.
- **Écran à l'arrêt en milieu de trame** : un pas à pas sur ST montrait un écran uni (le fond
  posé au début de chaque trame, déjà le cas en 0.7.8) ; il montre maintenant les lignes déjà
  tracées par-dessus la dernière trame complète.
- **Faisceau, cycles et ralenti dans le débogueur** (18 décembre 2026). Sous les registres :
  ligne et cycle du faisceau dans la trame (512 cycles par ligne à 50 Hz, 508 à 60 Hz, 224 en
  haute résolution), en couleur selon la zone (affichée, bordure gauche ou droite, bordure
  haute ou basse), et le nombre de trames ; sur TT et Falcon la ligne seule. Compteur de
  cycles total, cycles du dernier pas ou de la dernière exécution, et repère « Mark » remis à
  zéro d'un bouton pour mesurer une portion de code. Lecture seule : les empreintes
  `--arch-hash-every` d'un démarrage ST, TT et Falcon sont identiques avant et après.
  Vitesses 1, 5 et 10 % ajoutées, son coupé sous 25 % ; Ctrl+Alt+L bascule entre 100 % et
  la dernière autre vitesse.
- **Paint editor** (18 décembre 2026). Dessin en mémoire sur ST et STE, ellipse, remplissage à
  motifs, texte, sélection et copie interne. Import de PNG, JPEG, BMP, Degas, NEOchrome et
  Spectrum 512 avec aperçu. Cadrage, réduction de palette et tramage réglables. Les imports
  classiques s’annulent avec leur palette. En Spectrum, retouche aux couleurs accessibles,
  export SPU ou SPC et création d’une disquette avec afficheur 68000. Le démarrage demande
  confirmation. Les captures ST et STE du banc sont identiques au décodage du fichier.

- **NeoST Workstation en un clic depuis un paquet.** Choisir Ocean ou Graphite dans le menu
  des modèles installe le profil, s'il manque, depuis le disque de départ livré
  (`workstation/starter.lzma`, 3,69 Mo pour les deux thèmes) dans le dossier de données de
  l'utilisateur (à côté de `neost.cfg`, hors du paquet), sans terminal ni réseau, puis le
  démarre. Jamais d'écrasement ; une installation interrompue ne laisse pas de profil valide.
  Les services sont actifs par défaut : NatFeats, presse-papiers, Ethernet par le NAT intégré,
  dossier `Shared` du profil sur P: en écriture, MIDI (synthé GM intégré quand aucune sortie
  n'est réglée). **Open existing...** désigne un bureau déjà installé (`workstation_dir_…=`
  dans `neost.cfg`). Le disque livré est le profil complet, terminal compris (TOSWIN2,
  bash, coreutils, ping, QED), soit les programmes que la page web sert déjà avec
  `freemint-040.ide.gz`, avec TeraDesk et fVDI ; les sources de FreeMiNT, TeraDesk et fVDI
  accompagnent chaque version (`NeoST-<version>-workstation-sources.zip`, 11,9 Mo). Banc
  `tools/check_workstation_install.py` (palier full) : compte neuf, installation d'Ocean puis
  de Graphite, bash et TOSWIN2 lancés, fichier créé sous FreeMiNT et retrouvé après
  redémarrage.
  **Démarrage accéléré, aide et arrêt propre** (18 décembre 2026). Jusqu'au bureau, la
  machine tourne au rythme de l'hôte, son coupé, puis revient à 100 % : bureau en 8,5 à 10,7 s après le lancement
  au lieu de 31 à 48 s (Ocean et Graphite, trois passes, Mac M1).
  Bureau prêt = XaAES a ouvert l'écran fVDI, puis 2 s émulées sans appel du pilote ni
  commande disque ; garde de 150 s ; une touche ou un clic rend le rythme réel. Mêmes trames
  qu'à 100 % : `cpu=` de `--arch-hash-every` identique jusqu'à la trame 2400. Réglage **Fast
  boot to the desktop** (`workstation_fast_boot=`, `--fast-boot 0|1`). Un bandeau sous l'écran
  Atari suit EmuTOS, FreeMiNT, XaAES et le bureau, puis s'efface ; à l'arrivée, une aide
  (une fois) dit comment agrandir, donner la souris et arrêter. **Machine → Shut down
  Workstation** (et la palette) demande l'arrêt à XaAES (Ctrl+Alt+H, puis OK) : FreeMiNT ferme
  ses programmes, écrit et démonte C:, la machine s'éteint (0,6 s au repos), puis **Start
  again** ou **Close NeoST**. Fermer la fenêtre ou changer de modèle pendant que FreeMiNT
  tourne propose **Shut down cleanly / Power off now / Cancel**. Les quatre avertissements
  normaux des invités (`NF_CONFIG`, `BOOTSTRAP`, polices de fVDI, PMMU) reçoivent une ligne
  « expected on this profile ». Le banc vérifie aussi le démarrage accéléré, le bandeau,
  l'arrêt par la palette et par la fermeture, et le bit « propre » de la FAT de C: après
  chaque arrêt. Détail : `docs/WORKSTATION.md`.
- **Effets CRT actifs au premier lancement** sur un ordinateur de bureau ; éteints sur un
  Raspberry Pi (reconnu par `/proc/device-tree/model`) et dans les runs pilotés des bancs. Un
  `neost.cfg` qui porte déjà une ligne `crt=` garde son réglage ; `--crt-preset off` les coupe
  pour un lancement.

Page web :

- **Plein écran natif** (20 décembre 2026). Le cadre immersif prend le relais quand
  le navigateur refuse le plein écran. Échap quitte le mode. Ctrl+Alt+G ou le bouton
  du milieu rendent la souris sans quitter. Les répétitions d’Entrée restent destinées
  au premier destinataire même si Alt change en cours d’appui. Une réponse tardive
  du navigateur ne rouvre plus le cadre après la sortie.
- **Banc des démos**. Le contrôle réessaie aussi quand le bureau vert apparaît
  pendant le démarrage. Sur un hôte lent, Closure dispose de deux minutes pour
  présenter une image non uniforme et distincte du bureau.
- **Choix des bruits du lecteur** (19 décembre 2026). Menu **Drive:** à côté de **Drive sound**,
  comme au bureau et dans libretro : Steem SSE (défaut) ou MAME (lecteur 3"½, CC0, avec le
  bruit de l'arrêt du moteur ; déplacement de tête de 6 ms, défaut de `DriveSoundMix`). Seul le
  jeu choisi se télécharge, après le démarrage : les cinq fichiers de MAME servis (et sa
  licence) ne partent qu'une fois ce jeu choisi. Choix et marche/arrêt gardés dans le
  navigateur (`neost.driveSoundSet`, `neost.driveSound`). Liste autorisée du job `wasm` élargie
  à ces fichiers. Banc `--only ondemand` : Steem SSE par défaut sans requête MAME, MAME
  téléchargé au choix, moteur, pas, déplacement et arrêt sans erreur, visite suivante sur MAME
  sans requête Steem SSE.
- **Démarrage accéléré de la Workstation : mesuré, et sans JSPI aussi** (19 décembre 2026).
  Mesure dans Chrome 159 sans écran (`?profile=ws-ocean`, Mac à charge ~3) : 1774 trames
  jusqu'au bureau, 29,7 s à 100 %, 14,1 s accéléré (les « 22 s » de la première mesure
  venaient d'un Mac chargé). 99 % du temps est passé DANS les trames (8,1 ms de wasm par
  trame, contre ~5 au bureau natif) ; les trous entre deux tâches font 1,3 %, l'image 0,3 %,
  le son 0,7 % : le goulot est l'émulation en WebAssembly, pas la boucle de la page (profil :
  `Scheduler::runTo` 13,8 %, `Videl::renderPixels` 12,1 %). `-flto` essayé : pas plus rapide
  (8,2 ms), wasm de 7,7 à 10,3 Mo, écarté. Sans JSPI (`?fiber=0`), la case **Fast start** ne
  faisait rien (29,8 s, une trame par tour rAF) : la boucle de repli enchaîne maintenant les
  trames par tranches de 50 ms, 19,5 s sur un Mac à charge ~10. Safari 27.2 : bureau à 13 s
  de l'ouverture de la page ; Firefox 162 sans écran : 41,4 s (23 ms de wasm par trame, sous
  le temps réel sur ce Mac).
- **Navigateurs** (19 décembre 2026). Essayés sur ce Mac : Chrome 159, Firefox 162 et Safari
  27.2 ont tous JSPI ; bureau d'EmuTOS atteint, blit HOG garé (Safari : 245 trames livrées
  pendant le blit, rAF à 60 tours par seconde, onglet vivant), Workstation jusqu'au bureau.
  Un navigateur sans JSPI est prévenu sous l'écran (ce qui manque : un long transfert du
  blitter fige l'onglet jusqu'à sa fin) au lieu de le découvrir. Firefox par le banc
  (`--browser firefox --only firstload,nominal`, vert), Safari par une page sonde servie en
  local (pas d'automatisation de Safari sans réglage de l'utilisateur).

- **Closure ne reste plus sur un écran noir une fois sur soixante** (19 décembre 2026). Lancée
  à hh:mm:38, la démo sautait toutes ses parties, sur la page comme au bureau : NeoST posait
  l'heure de l'ordinateur dans l'horloge du clavier, EmuTOS la lit au démarrage, et le dernier
  octet reçu, les secondes, restait dans l'ACIA ; à 39 s c'est `$39`, la barre d'espace, que
  Closure lit sans attendre de touche. L'horloge du clavier part désormais de zéro, arrêtée,
  comme sur un vrai ST ([C] ROM HD6301V1 $F000-$F009, [D] Hatari `ikbd.c:540-546` @ 36a8acf0) ; un ST
  sans RTC sous EmuTOS n'affiche donc plus la date du jour, les Mega, TT et Falcon gardent
  celle de leur puce d'horloge. Échec du banc web en CI (2 passages sur 3) reproduit à la
  seconde près, puis vert.
  Détail, texte d'origine de l'entrée refermée de `docs/HATARI_DIVERGENCES.md` § 6 (ACIA, IKBD, MIDI) :
  - **Horloge IKBD amorcée sur l'heure hôte** · haute · 2026-12-19 — NeoST posait l'heure de
    l'hôte dans l'horloge du clavier (modèle et vrai 6301) ; [D] Hatari l'efface au démarrage à
    froid (`ikbd.c:540-546` @ 36a8acf0), [C] la ROM HD6301V1 aussi (`extern/mistery/ikbd/rom/IKBD.ASM`
    $F000-$F009 : $88 ≠ $AA → RAM $80-$FF effacée, horloge $82-$87 comprise). L'écart n'était
    pas un confort sans effet : EmuTOS lit l'horloge (`$1C`) au démarrage, le RDR de l'ACIA garde
    le dernier octet reçu, les secondes, et à 39 s c'est `$39`, la barre d'espace. Closure lit
    `$FFFC02` sans regarder RDRF (`move.b $fc02.w,d0 ; cmp.b #$39,d0` en `$25636`), saute toutes
    ses parties et reste sur un écran noir : une fois sur soixante sur la page web (lancement à
    hh:mm:38), le bureau et libretro aussi. Aligné : horloge à zéro et arrêtée à la mise sous
    tension ; `setClock` (headless, rejeux) et le `$1B` de l'Atari la règlent toujours.

- **Les disquettes de l'utilisateur survivent au rechargement** (19 décembre 2026). Une
  image déposée ou chargée dans A: ou B:, avec tout ce que l'Atari y écrit, est gardée dans
  le stockage du navigateur (IndexedDB, base propre aux disquettes) et revient dans son
  lecteur à la visite suivante ; rien n'est envoyé à un serveur. Case **Keep my floppies in
  this browser** (cochée par défaut ; la décocher efface la base) et bouton **Forget this
  floppy** (éjecte puis efface celle choisie). Un stockage plein ou refusé est dit dans la
  page, avec l'espace annoncé par le navigateur. Au passage, le verrou « un seul onglet
  garde » (disquettes et C:/D:) attend jusqu'à 2 s la page que l'on recharge : Chrome le lui
  laissait encore 200 ms, et la page rechargée se croyait doublée par un autre onglet. Banc
  `check_web_jspi.mjs --only fdkeep`.
- **Workstation dans la page : démarrage accéléré et arrêt propre** (19 décembre 2026). Même
  suivi que le bureau (`src/WorkstationBoot.hpp`) : étapes sous l'écran (« Starting NeoST
  Workstation... Loading FreeMiNT (2/4) »), case **Fast start** (son coupé, une touche ou un
  clic rend le rythme réel), bouton **Shut down Workstation** (Ctrl+Alt+H puis OK dans
  XaAES), machine éteinte puis **Start again**. La boucle web joue une trame par tâche : sur un
  Mac chargé, 30 à 35 s → 22 s jusqu'au bureau dans Chrome en trois passes sur quatre (mêmes
  1774 trames ; la quatrième, hôte saturé, n'a rien gagné ; 14 s sur un Mac moins chargé,
  cf. plus haut). Fermer ou recharger l'onglet ne peut pas attendre l'arrêt : le navigateur
  demande seulement confirmation, et rien n'est perdu (le disque de la Workstation de la page
  est temporaire ; C:/D: et disquettes gardés sont recopiés à `visibilitychange` et `pagehide`). Banc `check_web_jspi.mjs --only wsboot`.
- **Vrai processeur du clavier dans la page** (19 décembre 2026). Bloc **Keyboard
  processor** de « More settings » : clavier simulé ou HD6301 réel, avec la ROM que
  l'utilisateur fournit (sélecteur **Keyboard ROM…** ou dépôt d'un fichier de 4 Ko sur
  l'écran). Reconnue comme au bureau (taille et CRC-32) ou refusée, le clavier simulé restant
  alors en place ; gardée dans le navigateur seulement si on le demande. La page ne livre
  jamais cette ROM, et `tools/stage_web_data.py` refuse de la copier dans `wasm/data/`. Banc
  `check_web_jspi.mjs --only ikbdrom`.

Cœur libretro :

- **Noms accentués sur C:, dans les deux sens** (19 décembre 2026). Un nom créé par un
  programme avec un caractère accentué de l'Atari (« A\x84.DAT », ä) était refusé sous Windows
  et macOS (octet brut, pas de l'UTF-8) et écrit tel quel sous Linux. `GemdosHd` convertit
  maintenant le jeu de caractères de l'Atari en UTF-8 (NFC) à la création, et présente au
  programme un nom hôte UTF-8 sous sa forme Atari (« CAFÉ.TXT » = « CAF\x90.TXT »), forme
  décomposée de macOS comprise ([B] table ATARIST.TXT de l'Unicode Consortium ; ≙ [D]
  `hatari/src/str.c:396` @ 36a8acf0, conversion facultative chez Hatari, toujours faite ici). Un
  nom hôte qui n'est pas de l'UTF-8 (dossier Linux écrit avant) ou dont un caractère manque à
  l'Atari reste tel quel : les fichiers déjà écrits gardent leur nom. Vaut pour tous les
  frontends (bureau, headless, web). Fonctions pures `hostpath::atariToUtf8` et `utf8ToAtari`
  (`util/HostPath`), cas ajouté à l'autotest de `GemdosHd`. Banc `tools/run_libretro.py` :
  `gemdos_high_byte_names` durci (deux fichiers « Aä.DAT » et « Aö.DAT », relecture « 1111 »)
  et `gemdos_accented_host_name` (fichier NFD ouvert sous « CAF\x90.TXT ») ; les deux échouent
  avec le module de `main` et passent avec le nouveau sous macOS. Windows : par la CI
  (`libretro-windows`), chemin `u8::path` désormais toujours en UTF-8 valide.

- **Vrai processeur du clavier** (19 décembre 2026). Option *Keyboard processor* (catégorie
  Input) : *Simulated* ou *Real (needs ikbd.rom)*, avec la ROM du HD6301 que le joueur pose
  dans `system/neost/ikbd.rom` (jamais livrée ; le paquet la refuse). Reconnue comme ailleurs
  (4 Ko et CRC-32) ; absente ou refusée, un message le dit et le clavier simulé reste. L'état
  du 6301 est dans l'état sauvegardé, dont la taille annoncée ne bouge pas ; un état pris avec
  l'autre clavier se reprend en changeant de mode (retour arrière, anticipation, netplay), et
  un état du vrai processeur sans la ROM est refusé avec un message, la partie intacte. Clavier
  virtuel, souris, toucher et manettes passent par le 6301. Six cas `ikbd_*` de
  `tools/run_libretro.py`.
- **Prêt pour la chaîne de libretro.** `.gitlab-ci.yml` sur les modèles CMake de
  `libretro-infrastructure/ci-templates` (Windows, Linux x86_64 et aarch64, macOS x86_64 et
  arm64, Android arm64, iOS et tvOS) ; option `NEOST_LIBRETRO_ONLY` (le cœur seul : ni SDL2,
  ni GUI, ni réseau) ; `.info` au format de libretro-core-info, contrôlé par
  `tools/check_libretro_info.py` ; `libretro.h` de libretro-common 0dba3604. Construit sans
  avertissement sur macOS, MinGW, Android, iOS et tvOS ; iOS et tvOS jamais lancés, et le
  `.gitlab-ci.yml` n'a pas encore tourné sur git.libretro.com. Brouillons de la page
  libretro/docs et du message de présentation dans `packaging/libretro/`.
- **EmuTOS intégré en version britannique** (50 Hz, QWERTY) pour le ST et le STE, au lieu de
  la française ; le choix automatique la préfère aussi parmi les EmuTOS installés. Un état
  refusé pour sa ROM le dit à l'écran, avec le fichier qui le relirait (`etos192fr.img` ou
  `etos256fr.img` pour un état pris avec l'EmuTOS intégré de la 0.7.8).
- **Le dossier du joueur n'est jamais écrit.** Un `.prg` ou un dossier `.gem` est copié une
  fois dans `saves/neost/programs/` (option *Program folder writes* pour écrire à côté du
  programme), avec ses dossiers vides et ses dates. Un dossier mis à jour par le joueur reçoit
  une nouvelle copie où passent les fichiers que le jeu avait écrits ; un fichier changé des
  deux côtés n'est jamais écrasé et un message dit où il reste.
- **Les fichiers écrits sur C: suivent les états.** L'anticipation, le retour arrière et le
  netplay ne les écrivent plus deux ou trois fois, et la seconde instance de l'anticipation
  n'écrit plus dans les fichiers, la disquette ni le disque dur de la première. Reprendre un
  état de la session rend à C: son contenu d'alors, comme pour une disquette ; ce que le jeu
  avait écrit est d'abord copié dans `saves/neost/undone/` et un message le dit. Une reprise
  défait tout ou rien : si un fichier ne peut pas être gardé (plus de 4 Mio), C: reste tel
  quel.
- **Netplay et états d'un programme sur C:.** L'état de l'hôte n'est plus refusé parce que
  l'invité range sa copie de C: ailleurs, et les états de la 0.7.8 pris avec un programme se
  reprennent. Quand les deux copies de C: viennent de dossiers différents, l'écran le dit.
  Les options qui décident d'une trame doivent être les mêmes chez les deux joueurs
  (RetroArch ne les transmet pas).
- **Un état pris pendant le lancement d'un programme** (`#AUTO:`) se reprend dans une autre
  instance : le programme démarre, au lieu d'un bureau vide.
- **Triches et succès après un redémarrage automatique** (STE, plus de mémoire) : la RAM
  publiée par la carte mémoire reste valide ; un frontend qui gardait l'ancienne adresse
  lisait de la mémoire libérée.
- **Noms de fichiers.** Chemins UTF-8 sous Windows dans tout le cœur et le module ; une
  archive à nom non ASCII s'extrait de nouveau quand le frontend pose une locale UTF-8, et
  l'ordre des disquettes sœurs ne dépend plus de la locale. Sous Windows, un
  fichier de C: ouvert ou mis en lecture seule par le programme n'empêche plus une reprise
  d'état. Un nom de C: avec un caractère accentué de l'Atari est créé en UTF-8 (cf.
  « Noms accentués sur C: »). Le mode « x » de `fopen`, que seul l'UCRT comprend, n'est plus
  utilisé.
- **Dossier mis à jour deux fois : la bonne copie précédente** (19 décembre 2026). Les fichiers
  sauvegardés se reprennent de la copie privée la plus récente du même dossier ; elle était
  désignée par la date du dossier, qui a montré l'avant-dernière sur un runner Windows (cas
  `content_folder_updated`, un passage sur plusieurs). Chaque copie porte maintenant un rang
  écrit à sa création (`.neost-gen`) ; la date ne départage plus que les copies antérieures.
- **Restes de copies interrompues effacés** : dossiers `.tmp-N` d'une copie privée et
  fichiers `.part-N` d'une extraction d'archive, au chargement suivant.
- **Premier contact** : le message de démarrage annonce L3 (clavier, aide), les options
  courantes passent en tête de leur catégorie, les variables `NEOST_*` de l'environnement
  sont ignorées (deux joueurs du netplay émulent la même machine). Journaux à leur niveau :
  diagnostics du cœur en DEBUG, échecs (« could not », « refused »…) en WARN.

Cœur libretro, récits datés retirés de `docs/LIBRETRO.md` (texte d'origine ; ce document ne garde que la
règle en vigueur, le symbole et le cas du banc) :

- **Noms accentués sur C:** (2026-12-19), complément à l'entrée ci-dessus : avant, l'octet brut du nom
  « A\x84.DAT » était refusé sous Windows (`u8::widen`) et macOS (EILSEQ). Reste du TODO : « Noms accentués
  sur C: : casse et Windows ».
- **Le lecteur GEMDOS** (C: d'un programme ou d'un dossier, 2026-12-17) écrit dans des
  fichiers de l'hôte, hors de l'état. Avant, une reprise les laissait tels que les trames
  défaites les avaient écrits, et la trame rejouée écrivait une seconde fois : sous
  anticipation de deux trames, un ajout en fin de fichier était fait trois fois (600 octets
  attendus, 1 788 écrits) et une relecture voyait le futur. Le module active le **journal**
  de `GemdosHd` (`setHostJournal`) : entre deux états, l'état d'avant de chaque chemin touché
  (contenu jusqu'à 4 Mio, droits, date, attributs) et les renommages. Chaque état produit
  est associé à son point du journal par son identité (CRC inscrits,
  `Machine::stateWithMediaIdentity`) ; le reprendre rend d'abord aux fichiers leur état
  d'alors, puis charge l'état — refusé, les fichiers reviennent au présent. Vaut pour
  l'anticipation, le retour arrière, le retour en arrière du netplay et les emplacements
  d'états de la session ; un état d'une autre session ou d'un autre joueur laisse les
  fichiers tels quels, comme avant. Borné (64 Mio, 65 536 points). Une reprise défait tout
  ou rien : avant de toucher un fichier, elle vérifie que chaque chemin à défaire pourra
  être retenu ; un fichier de plus de 4 Mio (ou un lien) dans l'intervalle, ou au présent,
  et elle ne défait rien (avertissement « host files could not be taken back » au
  journal), l'état se charge sur les fichiers tels qu'ils sont. Les fichiers sont rendus en
  place (même inode : les descripteurs de la session restent valides si l'état est
  refusé) ; une restitution interrompue par l'arrêt du processus laisse un fichier mêlé.
  Cas `gemdos_rollback_all_or_nothing` (il échoue sur le module d'avant : un fichier rendu,
  l'autre resté au présent). **Seconde instance** de l'anticipation (états
  reçus en `RUNAHEAD_SAME_BINARY`, jamais produits par elle) : ses écritures sur le même
  dossier C: sont défaites à la fin de chacune de ses trames, sinon l'instance principale
  les lisait. Cas `gemdos_runahead_writes` (ajout, relecture, Dcreate/Frename/Fattrib/
  Fdelete/Ddelete sous anticipation) et `gemdos_second_instance` (deux copies du module
  dans un processus) ; ils échouent sur le module d'avant.
  **Disquettes et disques durs de la seconde instance** (2026-12-17) : elle monte les mêmes
  copies privées que la première. Ses secteurs écrits en avance allaient droit dans la
  disquette (174 ajouts seul, 175 avec elle) et son calque de disque dur dans la copie à sa
  destruction. Dès son premier état reçu en `RUNAHEAD_SAME_BINARY` sans en avoir produit,
  elle n'écrit plus rien sur l'hôte (`applyLiveOptions`, `g_s.secondary`). Si elle produit
  ensuite un état, ou en reçoit un dans un autre contexte, elle redevient principale : la
  disquette entière est rendue à l'hôte (`Fdc::persistDisk`), le calque le sera à la fin.
  Cas `second_instance_media` (copies identiques avec ou sans seconde instance ; instance
  promue = 600 trames d'une instance seule) : il échoue sur le module d'avant et sur une
  variante où l'instance reste seconde.
  **Reprise demandée par le joueur** (2026-12-17) : RetroArch ne distingue pas un
  emplacement d'état du retour arrière, tous deux en contexte `NORMAL` ([D] RetroArch
  `tasks/task_save.c`, `content_deserialize_state` → `core_unserialize`, sans
  `REQUEST_SPECIAL_SAVESTATE` @ master du 2026-12-17). Défaire sans recours la sauvegarde
  qu'un jeu vient d'écrire n'est juste que pour l'anticipation et le netplay, qui rejouent
  aussitôt. En `NORMAL`, en contexte inconnu ou sans `GET_SAVESTATE_CONTEXT`, la reprise
  défait donc toujours (même conduite que la disquette et le disque dur, dont l'état porte le
  contenu), mais copie d'abord chaque fichier qu'elle efface et que le programme avait
  écrit dans `saves/neost/undone/<dossier monté>/<AAAAMMJJ-HHMMSS>/<chemin>`, hors de C: ;
  un message le dit. `<chemin>` est relatif au dossier monté pris sous sa forme physique,
  liens résolus (monté par `/var` → `/private/var` sous macOS ou `/sdcard` sous Android,
  la forme lexicale donnait `../..` et confondait `A\LOG` et `B\LOG` ; cas
  `gemdos_keep_nested`) ; un chemin hors du montage, et la reprise ne défait rien. Seul le contenu venu du programme est copié, et les reprises à moins de
  deux secondes l'une de l'autre forment un **épisode**, un seul dossier où la première copie
  d'un chemin reste : un retour arrière tenu une minute (une reprise et une trame rejouée par
  trame de l'hôte, comme RetroArch) ne garde que le présent, une fois, et non les versions que
  les trames rejouées récrivent (avant : un dossier par seconde, et la borne de nombre
  effaçait le présent au bout de 32 secondes). Bornes : 32 épisodes et 256 Mio pour les
  anciens d'un même dossier monté, effacés du plus ancien ; 256 Mio par épisode, au-delà la
  reprise ne défait plus rien. Limite : deux reprises voulues à moins de deux secondes
  partagent un épisode, la seconde ne copie pas un chemin déjà copié. Si la copie échoue,
  rien n'est défait ; sans dossier de sauvegardes, rien n'est défait non plus. Avec *Original folder*, la reprise touche le
  dossier du joueur, la copie va dans les sauvegardes. Limite : un fichier de C: modifié sur
  l'hôte entre l'état et sa reprise n'est pas copié. Disquette et disque dur, eux, reviennent
  sans copie, l'état portant le disque entier (cf. plus haut). Cas `gemdos_manual_load_keeps`
  (il échoue sur le module d'avant : rien gardé).
- **États d'un C: monté ailleurs** (2026-12-17) : l'état inscrit la racine absolue de
  chaque lecteur GEMDOS. Chaque joueur monte la copie privée sous son dossier de sauvegardes,
  et le module 0.7.8 montait le dossier du joueur lui-même : l'état d'un autre joueur
  (netplay) ou de la 0.7.8 était refusé (« drive root … changed »), le netplay d'un `.prg` ne
  démarrait pas. Au chargement seulement, une racine qui ne diffère que par son emplacement
  est rebasée sur le montage courant, avec tous les chemins qui suivent
  (`GemdosHd::serialize`, `stateRebase`). Le nom comparé est celui du dossier monté : son
  dernier composant, les deux derniers sur un montage partitionné (`JEU/C`), séparateurs
  `/` et `\` (un état pris sous Windows). Deux jeux partitionnés différents ne se
  confondent donc pas. Si les deux copies privées de C: ont des empreintes différentes
  (autre version du dossier, joueur qui a d'autres fichiers), l'état se reprend et un
  message le dit une fois (netplay : « this C: folder differs from the host's; the game may
  desync »). Limite : même empreinte de copie, mais des sauvegardes différentes écrites
  depuis : rien ne le signale. Relevé le 2026-12-17 : 12 états d'un module bâti depuis le tag
  0.7.8 (ST, STE, TT, Falcon × disquette, disque dur, dossier GEMDOS) se reprennent et
  donnent la même RAM 120 trames plus loin (ST et STE : TOS `etos192fr`/`etos256fr` choisi,
  cf. EmuTOS britannique). Limite : les fichiers de C: sont hors de l'état ; deux joueurs
  dont les C: diffèrent (l'hôte a déjà joué et sauvé) divergent dès que le programme les
  lit. Cas `gemdos_state_other_player` (il échoue sur le module d'avant : état refusé).
- **Chaîne de libretro.** État au 2026-12-17. Le buildbot de libretro lit un miroir
  GitLab du dépôt et son `.gitlab-ci.yml` (précédent : hatariB, miroir
  `git.libretro.com/libretro/hatarib`, créé par un administrateur ; procédure dans la page
  « Add your core to Libretro infrastructure » de libretro/docs).
  - **`.gitlab-ci.yml`** (racine) : modèles CMake de `libretro-infrastructure/ci-templates`
    relus le 2026-12-17 (`linux-cmake`, `windows-cmake-mingw`, `osx-cmake-x86`,
    `osx-cmake-arm64`, `android-cmake`, `ios-cmake`, `tvos-cmake`). Chacun bâtit
    `${CORENAME}_libretro` et prend le module à la racine du dossier de construction.
    Planchers : macOS 10.15 et iOS/tvOS 13 (`std::filesystem`), GCC ≥ 10 (C++20 de Moira) :
    Linux x86_64 sur l'image `backports` avec GCC 14 (précédent : cœur dolphin) et libstdc++
    liée en statique (`NEOST_STATIC_LIBSTDCXX`), l'image par défaut n'ayant que GCC 9 ;
    aarch64 sur l'image par défaut `aarch64-ubuntu:latest` (version de GCC non vérifiée). Rien n'a tourné sur
    git.libretro.com : iOS et tvOS sont compilés ici (SDK 26.2, sans avertissement, 25
    exports), macOS x86_64 à 10.15 aussi, Windows par `x86_64-w64-mingw32-g++` 16.2 ; Linux et
    Android sont bâtis par la CI GitHub (Android : configuration vérifiée ici avec le NDK 27).
  - **Simulation des modèles** (2026-12-17, `git clone` neuf sans sous-modules, sous un chemin
    à espace et accent, seule option `-DNEOST_LIBRETRO_ONLY=ON`, lignes `cmake` des modèles
    reprises telles quelles) : macOS arm64, macOS x86_64 (`minos 10.15`), iOS 13, tvOS 13
    (`RelWithDebInfo`, `-DIOS`), Android arm64 (NDK 27.2 au lieu de 29, API 21,
    `c++_static`), Windows (mingw-w64 16.2 UCRT au lieu de l'image MXE) : tous bâtis, **aucun
    avertissement**. Non simulés : les images Linux de
    libretro (GCC exact de `aarch64-ubuntu:latest` non vérifié), ni l'image MXE elle-même.
- **Essais dans RetroArch 1.22.2** (macOS, M1, Vulkan, configuration isolée, commandes réseau
  sur le port 55355) : sauvegarde et reprise d'état (`_frclock` à `$466` revenu à la valeur
  sauvée), retour arrière (−98 trames en 2 s), changement de disquette par Disc Control, pause,
  arrêt puis rechargement avec reprise d'un état de la session précédente, anticipation de deux
  trames en seconde instance. `QUIT` doit être envoyé deux fois (`quit_press_twice`) ; une
  instance restée vivante garde le port et la suivante n'a plus d'interface de commande.

Android :

- **Vrai processeur du clavier** (19 décembre 2026). Page ROM du menu, section KEYBOARD :
  *KEYBOARD PROCESSOR* bascule entre simulé et HD6301 réel, *LOAD KEYBOARD ROM...* ouvre le
  sélecteur de fichiers d'Android pour que l'utilisateur choisisse SA ROM, copiée dans le
  stockage privé de l'application (`files/data/ikbd.rom`) si elle est reconnue (4 Ko et
  CRC-32), refusée sinon. Le choix est gardé (`keyboard.cfg`) ; une ROM absente au lancement
  ramène le clavier simulé. Changer de clavier vide l'anneau du retour arrière. L'APK ne
  contient jamais cette ROM (`build_apk.sh` le vérifie). Joué sur l'émulateur Android (refus
  d'un faux fichier, souris et frappe à travers le HD6301), pas encore sur un appareil.
  **Recette jouée le 2026-12-19** sur l'émulateur (APK debug de ce poste, JDK 17, ROM de l'auteur
  poussée dans `Download/` puis effacée) : un faux fichier de 4 Ko choisi au sélecteur est refusé
  (logcat « keyboard ROM refused », rien gardé, mode simulé) ; la vraie ROM est acceptée
  (`ikbd.rom` et `keyboard.cfg` = `real` dans le stockage privé, « keyboard: real HD6301 processor
  (LLE) ») ; RESTART à froid puis le bureau EmuTOS 192 US : la souris au doigt ouvre le menu File et
  sélectionne DISK A, la boîte NEW FOLDER reçoit `AQWZM12` tapé par `input keyevent` ; relance de
  l'application : le vrai processeur revient ; bascule en simulé puis retour au réel par *REPLACE*.
  La limite vue ce jour-là (accord `input keycombination -t 200 CTRL O`, marqueur [F]) reste écrite
  en entier dans `packaging/android/README.md` § « Vrai processeur du clavier ».

NeoST Megademo et Spectrum 512 :

- **Caldeira, le tir vertical, redessiné** (`neostmegademo/caldera.py`, `Caldera.s`) : l'intercepteur
  survole une fonderie au milieu de la lave, huit travées où alternent turbines de 48 × 48 pixels
  et grilles de 32 × 32, pont aux tons sombres de l'acier. `OPTIONS=-DESSAI_CALDEIRA=1 sh show.sh`
  rejoue cette scène en boucle pour la mettre au point. Programme de 243 586 octets ;
  `verify.sh` vert sur ST et STE.
- **Titre en lettres chromées, polices libres.** « NeoST Megademo » n'est plus la petite police
  du bandeau agrandie : Rubik gras, chrome par rangée, liseré sombre et ombre. Les remerciements
  passent d'Arial Black (police de macOS) à Nunito ; les deux polices, sous licence OFL 1.1, sont
  jointes dans `neostmegademo/polices/`, et la démo se reconstruit sans Mac.
- **Sortie des remerciements : plus de reste du bandeau.** Cet écran ouvre la bordure du bas et
  montre 47 lignes de plus ; les volets n'en fermaient que 200, et le bas du bandeau « NeoST »
  restait affiché pendant la lecture de l'image suivante. Ces lignes se ferment maintenant
  d'abord (`Volets`, `neostmegademo/Spectrum.s`).
- **Planètes à anneau et clavier du 1040 ST retouchés** (`neostmegademo/retouche.py`). Dans le
  portrait du titre et « NeoST en orbite », l'anneau passait devant la planète sur tout son
  tour : planète et anneau sont repeints par le calcul, moitié arrière cachée, ombres portées.
  Le clavier dessiné était celui d'un PC : bloc Help, Undo, Insert, Clr Home et flèches,
  pavé `( ) / *` et Enter, légendes corrigées.
- **Les neuf illustrations refaites, 48 couleurs par ligne.** L'ancien convertisseur partageait
  ses palettes entre quatre lignes, découpait l'image en trois zones et interdisait presque
  toutes les couleurs près des bascules : pavés de couleur et carrés noirs. Écart moyen à
  l'original après un flou d'un pixel, mesuré sur les captures NeoST : de 6,3 à 8,8 sur 255
  avant, de 2,1 à 2,9 après. Chaque pixel affiché égale le décodage du `.SPU` (contrôlé par
  `neostmegademo/check.py`, ST et STE). Même disposition de la disquette, huit pistes par
  image : seules les couleurs qui changent d'une ligne à la suivante sont stockées. Les bits
  passent par l'écran du TOS, les six jeux de palettes du fondu par les trois pages.
- **Convertisseur Spectrum 512 réutilisable** (`src/util/Spectrum512`, outil
  `tools/spectrum512.cpp`) : image RVB de 320 × 199 vers bits planaires et 48 couleurs par
  ligne, règle de position du `.SPU` ou table d'un autre afficheur, lecture et écriture du
  `.SPU`, tramage réglable, calcul entier reproductible. Autotest dans `neost-selftest`.
  Servira l'import d'images du Paint editor.
- **Afficheur `neostmegademo/Ligne512.s`** : règle du format à chaque pixel sur ST (états de
  réveil 1 à 4) et STE, mesurée par `neostmegademo/regle.py` dans NeoST.
- **La Megademo dans les paquets bureau** (19 décembre 2026). macOS, Windows, Linux et Raspberry Pi
  livrent `disks/neost_megademo.st`, la disquette de la page web sous le même nom
  (`packaging/stage_free_data.sh`) ; les six gardes du contenu des paquets de `release.yml` l'admettent.
  La fenêtre d'accueil la propose en tête des démos (1040 ST, 1 Mo, EmuTOS 192 Ko à 50 Hz), et la
  bibliothèque prévient qu'elle revient au bureau avec 512 Ko (constat NeoST, ST et EmuTOS 192 Ko UK).
  Correctif au passage : la fenêtre d'accueil cherchait les démos sous `disks/etalons/`, chemin de
  l'arbre des sources ; un paquet les pose à plat dans `disks/`, et la rubrique « Watch a demo »
  y restait vide. Elle cherche maintenant les deux. Parcours `welcome-megademo` de
  `tools/run_gui_windows.py` (disposition d'un paquet), démo ajoutée au passage sous sanitizers de
  `tests.yml`.

Publication :

- `docs/release-notes/0.7.8.md` et `0.7.9.md` ajoutés ; `check_release.py` vérifie que le bandeau du README
  et les notes suivent la dernière release.

## 0.7.8 — MegaDemo : page web légère et tactile, wakestate du ST au choix (2026-12-17)

- Page web légère : elle démarrait après 12,3 Mo compressés (`index.data` de 10,9 Mo : banque
  MIDI 5,6 Mo, démos 3,7 Mo, six EmuTOS 0,9 Mo), elle démarre désormais après 1,54 Mo (ST ;
  1,58 Mo STE, 1,62 Mo Falcon ; mesure du 2026-12-17) : le module, la ROM de la machine demandée et la disquette de
  démarrage. Plus d'`index.data` : ROM, disquettes, banque GM et bruits du lecteur sont
  servis dans `wasm/data/`, décrits par un
  manifeste (taille, SHA-256, CRC-32, URL versionnée `?v=`) que `tools/stage_web_data.py`
  injecte dans `index.html` ; `index.js` et `index.wasm` sont versionnés de même, pour que le
  cache de GitHub Pages (max-age 600) ne mêle jamais deux constructions. La page appelle
  `main()` elle-même quand la ROM choisie par le cœur (`neost_pick_boot_rom`, qui lit les
  en-têtes du manifeste pour le TOS d'un modèle) et la disquette sont là. Les menus listent
  tout, téléchargé ou non ; démos, Cubase, autres ROM, disquettes du menu, archives Falcon et
  disque Ocean passent par le même chargeur, qui partage une demande déjà en cours, montre la
  progression sous l'écran (jamais sur l'image du ST), refuse un fichier tronqué, une page
  d'erreur ou un octet altéré, et propose **Retry** sans toucher à la machine. La banque GM
  (5,7 Mo) n'arrive qu'au premier octet MIDI, sans arrêter la machine ni le son ; les réglages
  de voie reçus entre-temps (programme, contrôleurs, plage du bend) s'appliquent à son arrivée,
  sans les notes de l'attente (`GmSynth`, selftest « ouverture tardive »). Bruits du lecteur :
  une seconde après le démarrage, actifs dès leur arrivée. Mesure (Chrome 159, serveur gzip,
  cache coupé) : en « Slow 4G » de Chrome, la page est prête en 9,9 s au lieu de 69,9 s
  et le bureau d'EmuTOS paraît en 15,4 s au lieu de 75,4 s ; la banque s'ouvre en 14 ms à son
  arrivée. Banc `check_web_jspi.mjs --only firstload,ondemand` (budget de 2,5 Mo, menus complets, une requête par fichier, 503 puis Retry, fichiers altérés, MIDI
  tardif entendu, chaque modèle démarre), lancé par le workflow Artefacts ; celui-ci refuse
  aussi tout fichier de `wasm/data/` hors liste autorisée. Une demande remplacée pendant son
  téléchargement ne passe plus (disquette lente arrivée après une autre insérée ensuite, qui la
  remplaçait ; ROM abandonnée en échec qui affichait son Retry) ; un Retry réussi n'en reste plus
  à « Retrying… » ; un fichier d'une autre construction resté dans le cache HTTP sous la même URL
  versionnée (page en cache pendant une mise en ligne, retour arrière du site) est redemandé
  une fois sans le cache. L'archive du disque dur d'une démo Falcon ou d'un lien de cours (`?hd=`) qui ne se
  télécharge pas propose Retry à son tour (il fallait recharger la page), et des lecteurs gardés remontés n'en
  effacent plus le message (`check_web_jspi.mjs --only hdui`). La banque MIDI, téléchargée seule au premier octet
  MIDI, ne retire plus le Retry d'un autre fichier en échec, dont le message restait affiché sans bouton. Page ouverte en `file://`, ou dossier sans « / » final servi sans
  redirection : un message dit quoi faire au lieu de « Emulator crashed » ou d'un chargement
  sans fin.
- Page web sur téléphone : les commandes tactiles ne recouvrent plus jamais l'image. Un seul
  mode à la fois, choisi dans une barre **Mouse | Joystick | Keyboard** sous l'écran et gardé
  dans le navigateur ; changer de mode relâche tout ce qui était tenu. En page normale, l'en-tête
  se resserre et le pupitre est sous l'image ; le bouton **⛶ Full screen** est dans la barre.
  En plein écran (ou repli immersif), le portrait met le logo, les modes et ✕ en haut, l'image
  sur toute la largeur et le pupitre dessous ; le paysage centre l'image à pleine hauteur et
  pose les commandes dans les marges (pavé ou L à gauche, FIRE, 2, SPACE ou R à droite), en
  rétrécissant l'image si une marge serait trop étroite. Tourner le téléphone recalcule la
  disposition, sans quitter le plein écran, et relâche les commandes tenues. Mouse : pavé
  tactile et gros boutons L et R. Joystick : pavé flottant (un pouce posé hors du pavé le
  recentre), FIRE, bouton **2** et SPACE ; 2 est l'autre ligne de bouton de l'IKBD, le bouton
  gauche de la souris quand le joystick est au port 1, le droit au port 0 ([B] Falcon030 Service
  Guide, brochage du port souris ; [C] ROM de l'IKBD $F186), un pouce posé entre FIRE et 2 presse
  les deux. Keyboard : clavier compact à deux couches (10 colonnes, touches d'au moins 28 px de large dès
  320 px et de 44 px de haut ; Esc, ⌫ et ⏎ sur la rangée du bas) sur écran étroit, clavier complet
  ailleurs ; banc à 320 et 344 px, sur les deux couches, en page et en plein écran. Cibles de 44 px, zones sûres de l'encoche, 100dvh.
  Sur ordinateur, rien ne change hors du pupitre ouvert, désormais sous l'écran et plus en bas de
  la fenêtre. Rien de la page ne se pose plus sur l'image, bordures comprises : plus d'infobulle
  (title) dans l'écran, le cadre du glisser-déposer passe autour de l'image (aucun en plein
  écran), le logo du plein écran tactile disparaît avant que l'image rétrécisse pour lui. Banc `check_web_jspi.mjs --only touch` : 360×740, 412×915 et leurs paysages, page
  normale, vrai plein écran et repli immersif, auto zoom coupé, recouvrement de l'image par
  N'IMPORTE QUEL élément visible de la page, commandes dans la fenêtre par rectangles,
  direction + FIRE + 2 ensemble, relâchements ; sous Firefox, la disposition seule. Le test
  « clavier et joystick partagent Espace » devient « ouvrir le joystick ferme le clavier et
  relâche son Espace ».
  Appui tactile bref (moins d'une trame) sur FIRE, 2, L ou R : désormais tenu au moins deux
  trames (`util/TouchHold.hpp`). En mode joystick, l'IKBD ne lit boutons et joystick qu'à sa
  scrutation de 150000 cycles : le bouton 2 bref était perdu à chaque fois, FIRE une fois sur
  douze à 60 Hz et une sur cinq à 71 Hz (selftest `touch-hold`). Quitter la fenêtre relâche
  aussi L et R ; en paysage court, les modes passent en ligne au-dessus du clavier au lieu
  d'être recouverts ; FIRE et 2 ne se chevauchent plus avec une encoche ; ✕ et le logo
  suivent un texte agrandi. Deux touches du clavier tactile au même code (⏎ des deux couches) :
  chaque doigt compte, la touche n'est relâchée qu'au départ du dernier (relâcher l'une
  relâchait l'autre).
- Entrée tenue à travers une reprise d'état, un retour arrière ou un reset (bureau, web,
  Android) : un état pris bouton de souris enfoncé, rechargé bouton lâché, laissait le GEM tenir
  le bouton jusqu'au prochain mouvement ; une touche tenue à la sauvegarde se répétait sans fin
  (le TOS n'avait jamais son code de relâchement) ; sur la page web, un doigt posé pendant un reset
  ou un changement de ROM n'était plus vu par l'IKBD, qui remet ses boutons à zéro. Le frontend
  relève désormais ce que l'hôte tient avant de remplacer l'état et le rend ensuite à l'IKBD, un
  événement par écart (`io/IkbdHeld.hpp`) ; la frappe de la borne ou de la page clavier Android en
  attente de relâche garde ainsi son MAKE. Rien dans le cœur : l'exécution anticipée et le netplay
  de libretro rejouent leur entrée trame par trame ; libretro, dont l'état garde le bouton envoyé, le relâche dès
  la première trame (cas `mouse_released_after_state` de `run_libretro.py`). Selftest `ikbd-held`,
  avec l'IKBD réel : bouton, touches, joystick et reset (12 contrôles rouges sans la règle).
- Manette physique et joystick au clavier (bureau, web, Android) : ils sont lus une fois par tour
  de boucle ; un appui vu par une seule lecture, ou une touche (flèches, Alt droit) enfoncée et
  lâchée entre deux tours, pouvait ne jamais atteindre la scrutation de l'IKBD (150000 cycles) :
  perdu à chaque fois quand aucune trame ne tournait avant la lecture suivante, une fois sur
  douze en une trame à 60 Hz, une sur cinq à 71 Hz. Tout appui vu est tenu deux trames
  (`JoyHold`, `util/TouchHold.hpp`) ; les touches du joystick au clavier (GLFW) et les boutons
  et le stick de la manette Android (événements SDL) sont latchés à l'événement. Un appui que
  l'hôte ne rapporte jamais reste perdu : GLFW et l'API Gamepad du navigateur ne donnent que
  l'état des manettes, sans événement. Selftest `touch-hold`, 8 contrôles nouveaux. Un demi-tour
  bref (gauche vue une lecture, puis droite) n'envoie plus gauche et droite ensemble pendant deux
  trames : une direction pressée finit le maintien de son opposée, et une touche latchée dont
  l'opposée est tenue ne s'ajoute pas (un vrai joystick ne ferme jamais deux contacts opposés) ;
  selftest `touch-hold`, 3 contrôles rouges sans la règle. Le relâchement est tenu de même
  (`Holds`) : maintenir le seul appui faisait d'un tir automatique de 25 Hz ou plus, ou de tout
  tir en vitesse ralentie, un feu tenu en continu (un appui vu sur deux secondes ; 0.7.7 en
  laissait passer une partie). Chaque changement reste deux trames, au plus un appui et un
  relâchement en attente : plafond 12,5 appuis/s à 50 Hz, 15 à 60, 17,75 à 71, traîne ≤ 4
  trames. Mêmes règles pour L, R et 2 de la page. Selftest `touch-hold`, 14 contrôles rouges sans.
- Débogueur du bureau : Step Over d'un appel qui atterrit sur sa propre adresse de retour
  (`bsr` vers l'instruction suivante, qui dépile ensuite son PC) ne finissait jamais : il
  s'arrête à l'arrivée. Step Out ne prend plus pour la sortie le retour d'un appel fait depuis
  son départ, même quand le sous-programme a dépilé sa propre adresse de retour avant (il
  s'arrêtait trop tôt) ; il s'arrête aussi à l'arrivée à l'adresse de retour lue au départ
  (retour par `JMP`), et au RTE d'un gestionnaire d'exception, qu'il ignorait ; le RTE d'une exception (TRAP,
  interruption, erreur de bus ou d'adresse du 68000 dont la trame de sept mots est retirée avant le RTE) prise après
  que le sous-programme a dépilé sa propre adresse de retour n'est plus pris pour la sortie (l'arrêt tombait dans le
  sous-programme). Sur une ligne sans
  point d'arrêt, le menu dit « Stop here if... » : la condition pose le point d'arrêt ; « Remove
  condition » le garde, sans condition (bulle d'aide). Une ligne du désassembleur ou une ROM de
  « This game won't start » dont le nom contient « ## » n'est plus tronquée (ImGui y voyait le
  début de l'identifiant). Selftest `watchrange` (cinq cas nouveaux) ; parcours
  `run_gui_windows` « debugger-condition » et « debugger-symbol-hash ».
- Page web, C: et D: gardés dans le navigateur : un fichier que le ST récrit en place (Fopen puis
  Fwrite, le TOS garde alors sa date) n'atteignait jamais IndexedDB, et la visite suivante rendait
  l'ancien contenu ; la page écrit désormais tout fichier modifié, date gardée ou non. Deux onglets
  ouverts ne s'effacent plus l'un l'autre : le premier garde les lecteurs, les suivants le disent à
  côté de la case et ne gardent rien. Décocher puis recocher la case pendant une écriture
  n'efface plus la base ni le programme du boot. Une archive .zip qui échoue à mi-copie laisse
  les lecteurs intacts au lieu de les vider (et la cause s'affiche, au lieu de « undefined »).
  Un lien de cours zippé comme dossier (« Course/C/ », « Course/D/ ») remplaçait D: même quand
  l'étudiant choisissait de garder ses fichiers. Une archive chargée ou déposée qui remplacerait
  un lecteur rempli demande d'abord, comme « Empty D: ». Banc `check_web_jspi.mjs --only hdkeep,hdui`.

- Delirious Demos IV, écran *Vodka* : le plantage vient du disque, pas de NeoST. Le menu lit
  exactement les 78 secteurs que son catalogue indique (piste 19, secteur 6, face 1) ; le fichier,
  chiffré puis compacté par Atomik 3.5, annonce 39 912 octets, la bonne longueur. Rejoué hors
  émulation sur les octets de l'image, le dépacteur du menu rend exactement les 13 autres fichiers
  du disque A, mais déraille au troisième bloc de Vodka (secteurs T23 S3 à T24 S6 environ).
  L'image est celle du TOSEC (CRC32 `dcc5d30d`, sans marque [b]) ; les copies no-fragments et
  Fujiology sont les mêmes ; Hatari plante donc au même endroit. *Fulltrax* (disque B) : à deux
  lecteurs, son chargeur relit le lecteur A en dur et tombe en `$400A`, comme le ferait un vrai
  ST ; à un lecteur, disquette changée à la demande, il tourne si une touche autre qu'Espace a été
  frappée pendant le chargement (TODO § 3.1). 20 Years STE Megademo : le changement de disquette
  du menu mène à *Visual Unity*. [Études de cas](../CASE_STUDIES.md).
- Snork (Futur Minds), écran *T.S.K.* : l'écran de pixels colorés puis noir vient du disque 2, pas de NeoST. Les secteurs chargés sont ceux de l'image ; rejoué hors émulation, le dépacteur du menu rend 17 des 18 fichiers du catalogue mais déraille au quatrième bloc de T.S.K. et écrase le lecteur de musique du menu, que la VBL exécute ensuite. Les copies connues sont les variantes TOSEC [a] ([études de cas](../CASE_STUDIES.md)). Overdrive (Phalanx), écran *Dragon* : bords du damier et bas de l'image relus dans la RAM, conformes à ce que la démo dessine ; aucun défaut établi, comparaison à Hatari et au fer au TODO.
- Wakestate vidéo du ST et du Mega ST, comme Hatari : affiché dans la barre du bas (« WS3 »), juste après la fréquence
  vidéo, absent des autres modèles ; et réglable dans Configuration › Machine (« Video wake state », WS1 à WS4, WS3 par
  défaut ; grisé hors ST et Mega ST, valeur gardée), appliqué au redémarrage à froid comme sur le fer. Clé `wakestate=`
  de `neost.cfg` (profils et réglages par jeu compris), option `--wakestate N` du headless, que `--from-cfg` reprend.
  `NEOST_WS` l'emporte pour la session sans être écrit. Un état pris sous un autre wakestate est désormais repris au
  bureau en l'adoptant pour la session (il était refusé), sans récrire la configuration ; une mise sous tension revient
  au réglage, et vide alors le retour arrière pris sous l'autre (il butait sur « State refused »). Un STE demandé sous
  un TOS de ST (qui tourne en ST) n'a plus le réglage grisé. Un état illisible dont le réglage ne diffère que par le
  wakestate est refusé avec sa raison, au lieu de proposer « Switch and load » (qui récrivait `neost.cfg` et refaisait la
  machine pour échouer de nouveau ; parcours « wakestate-broken-state »). « Switch and load » vers un autre modèle
  garde le wakestate configuré : il prenait celui du réglage d'accompagnement de l'état et le récrivait dans `neost.cfg`
  (parcours « wakestate-switch-keeps-setting »). `run_wsdetect.py` retrouve 162, 54 et 204 octets quand la
  valeur vient de la clé ou de l'option ; parcours `run_gui_windows` « wakestate-st », « -ws1 », « -ste », « -config »,
  « -ste-page », « -tos-st-page », « -state », « -rewind-reset », « -broken-state », « -switch-keeps-setting » ; selftest de la clé. Le journal de la barre suit le
  segment tracé : le retirer du dessin fait rougir « wakestate-st ».
- Lemmings : le niveau 2 (« Only floaters can survive this ») est joué jusqu'au bout avec des
  Floaters, « You rescued 50% », code du niveau 3 ; nouveau parcours `lemmings_level2_floater`,
  0,0 % contre Hatari à 10400, 11200 et 12000.
- NeoST Megademo : démo ST et STE de dix minutes vingt, sources dans `neostmegademo/`. Elle
  ouvre le menu « Games and demos » de la page web, en ST 1 Mo sous EmuTOS 192 Ko FR.
- NeoST Megademo, trois défauts de la démo (pas de NeoST), tels qu'un vrai ST les aurait :
  Espace pendant la lecture d'une illustration rendait un bureau sans timer C (vecteur $114
  laissé dans le programme terminé, `_hz_200` figé, double-clic mort) : le vecteur est rendu à
  la sortie. La fin de chaque lecture coupait le timer C dans l'IERB sous IPL 3 ; pris au même
  cycle, il laissait le MFP sans requête au cycle IACK : vecteur 24, programme terminé
  vecteurs détournés, puis redémarrage ([B] MC68901 § 2.2.2 ; reproduit après un reset à chaud
  pendant une lecture) : coupure sous IPL 7. La VBL lisait un octet de l'ACIA par trame : un
  paquet de souris de 57 pixels ($39) quittait la démo, et Espace se perdait quand la souris ou
  le joystick bougeait : souris et joysticks coupés par l'IKBD pendant la démo et rendus au
  bureau, ACIA vidée à chaque VBL. Contrôle `neostmegademo/sortie.sh` (appelé par `verify.sh`),
  rouge sur l'ancienne disquette ; banc de la course : 400 000 coupures du timer C, 168
  vecteurs 24 sans masque, 0 avec. Rejouée en entier sur ST, STE, Mega ST et Mega STE, TOS
  1.02 à 2.06 et EmuTOS, WS1 à WS4, lecteur B absent, disquette protégée, deux boucles.
- Page web : le logo de l'en-tête ouvre la page de téléchargement de la dernière version, dans un
  nouvel onglet ; la machine en cours n'est pas touchée (`check_web_jspi.mjs --only icons`).
- NeoST Megademo, billes du cube : le bas de chaque bille était peint en bandes horizontales et son
  bord en orange, ce qui coupait l'ombre en deux. Vu sur la vidéo d'un 1040 STE réel, et identique dans
  NeoST : défaut du dessin (`finalgen.py`), remplacé par un seul dégradé.
- Livraison : THIRD-PARTY.txt n'annonce plus shforstv, retirée de la page le 2026-12-12, et
  décrit Doom shareware dans BadMooD, l'image FreeMiNT 040 et le disque Ocean ; le job wasm
  vérifie que chaque disquette, archive Falcon et disque servi par la page y a son entrée.
  `stage_web_data.py` ne vide plus `wasm/data/` quand `--data-dir` est donné par un autre
  chemin, et un lien symbolique posé dans `wasm/data/` est retiré au lieu d'être suivi (sa cible,
  hors de l'arbre, était effacée ou récrite). `rerun-runners.yml` ne relance qu'un job resté sans runner (aucune étape), jamais un
  run remplacé par un plus récent ; `pi-borne.yml` déclare ses permissions.
- CI : un job que GitHub n'a attribué à aucun runner (manque de runners macOS arm64) est
  relancé seul, deux fois au plus, par `.github/workflows/rerun-runners.yml`. Une vraie
  casse n'est jamais relancée.
- Banc `fat32` (palier `full`) : le pilote FAT32 de TOS d'Anders Granlund
  (`agranlund/tos-fat32`, téléchargé à l'épingle) monte une partition FAT32 sous EmuTOS, sur
  ACSI (ST, TT), SCSI (TT, Falcon) et IDE (Falcon, disque formaté sur PC). Un programme forgé
  y fait 15 opérations GEMDOS et écrit son compte rendu sur C:, sans NatFeats ; l'hôte relit
  le volume par mtools et fsck. Sans le pilote, le même disque échoue à la première étape.
- Page web : C:, D: et le programme lancé au boot sont gardés dans le navigateur (IndexedDB) et
  reviennent à la visite suivante. La case « Keep C:/D: in this browser » les efface sur un poste
  partagé. Un lien de cours dont l'archive remplit un lecteur gardé demande quelle copie garder.
  Le banc `check_web_jspi.mjs --only hdkeep` le vérifie sous Chrome.
- Steem SSE, second témoin : une mire de timing date le Timer B et la HBL dans l'image
  (`tools/steem_timing.py`). NeoST et Hatari @ 36a8acf0 donnent les mêmes dates en ST et STE.
  Sous Steem, la mire ne montre aucune bascule et le module n'expose pas sa RAM : le workflow
  Steem ne juge que les barres de couleur, identiques en ST et STE.
  Premier passage du workflow Steem sous Windows, 2026-12-15 : sans périphérique audio, `retro_init` ouvre une
  boîte « Steem Engine DirectSound Error » et attend un clic (run 49524982465). `run_steem.py` la ferme et
  l’inscrit au journal ; un chien de garde de 240 s dit l’étape bloquée et les fenêtres ouvertes.
  Sous Steem SSE 4.2.1 R2, la mire de timing montre ses repères mais aucune bascule, en ST comme en STE
  (runs 49541160961, 49542098956 et 49598299804, 2026-12-15). Le module n'expose pas sa RAM par
  `retro_get_memory_data` : les compteurs d'interruptions servies du programme restent illisibles. La mire de
  timing est retirée du workflow Steem le 2026-12-15 ; seules les barres de couleur y sont jugées. [F] Cause
  inconnue, Timer B et HBL non servis ou couleur non rafraîchie dans la ligne : une capture dans RetroArch,
  hors workflow, la trancherait ([Steem § Mire de timing](../STEEM_DIVERGENCES.md#mire-de-timing)).
- Doom shareware (BadMooD) : l'écran de fin de niveau gardait la dernière vue du jeu et, en
  bas, un reste de l'illustration du titre. BadMooD dessine ce fond avec ses images `INTn_320`
  (VGA) et `INTn_384` (RGB, TV), que l'archive n'extrayait pas de `BM102U.WAD`.
  `make_badmood_shareware.py` les ajoute ; le cache BMC change de nom avec elles (`0202E329`).
  Défaut de l'archive, pas de l'émulation. L'archive passe de 4,8 à 6,6 Mo.
- Banc web, démos sur disque dur : la capture attend le programme lancé par GEMDOS. Doom
  n'avait que 3 s, avant même l'autostart (5,5 s) : son contrôle échouait depuis son ajout. La
  démo elle-même tournait ; la capture tombe désormais sur le titre de BadMooD. Le workflow
  Artefacts lance désormais `hdkeep`, `hdui`, `gemdos` et `demos` sur le bundle livré.
- La bibliothèque regroupe les disquettes identifiées d'une même édition. Le bouton
  du lot déplie les autres disquettes, chacune avec ses propres actions. Le regroupement ne
  passe plus par `std::regex` : il gelait l'interface et l'émulation à chaque relevé de la
  bibliothèque, toutes les deux secondes (22 ms pour 1 000 images, 190 ms pour 10 000 ; 26 ms
  désormais). Selftest `media-ui` : mêmes lots que l'expression sur 6 000 noms tirés au hasard.
- La campagne locale de démarrage compare les captures ST et STE avec Hatari.
  Huit démarrages de quatre jeux rejoignent le palier complet, avec des images repères.
- Neuf séquences vidéo surveillent chacune 32 trames de suite, bordures comprises.
  Les références sont des empreintes de NeoST. Voir [le banc](../../DEV.md#campagnes-locales-st-et-ste).
- L'[audit des 41 annotations E](../AUDIT_E_078.md) en laisse 33 à documenter.

- Le palier `full` rejoue les parties disponibles contre Hatari. Il distingue les parcours
  exécutés des médias manquants et laisse les diagnostics hors du verdict.
- Dans la bibliothèque, « This game won't start » propose des configurations ST et STE selon les
  ROM disponibles. Le joueur peut mémoriser le choix pour la disquette ou l’oublier. La ROM
  retenue se retrouve comme `rom=`, même quand NeoST est lancé depuis un autre dossier (le jeu
  était sinon refusé, « Setup ROM unavailable ») ; parcours `run_gui_windows` « saved-game-setup ».
- Douze sauvegardes EmuTOS des versions 0.7.5 à 0.7.7 couvrent le ST, le STE, le TT et le Falcon.
  Trois parcours vérifient les menus avec la ROM privée du HD6301.
- Les parcours de menus bornés se font hors écran avec une sortie audio virtuelle.
  `run_all.py --headless` exclut tout lancement de l’interface.
- Le palier rapide recense les grades et vérifie les révisions des nouvelles citations D.
  Le banc Steem SSE compare une mire ST et STE dans un workflow Windows distinct.

[Notes de version en anglais](../release-notes/0.7.8.md)

## 0.7.7 — NeoST Workstation et audio STE (2026-12-14)

- **NeoST Workstation** installe FreeMiNT, XaAES et TeraDesk sur un disque personnel.
  Le sélecteur redémarre la machine dans la fenêtre courante avec Ocean en 1440 × 900
  ou Graphite en 1920 × 1080, en 32 bits. Sur le Web, Ocean démarre en 800 × 600
  depuis le disque temporaire livré avec NeoST. Le Web tourne à la cadence de la machine choisie.
- **Échanges avec l’hôte** via NatFeats. Le presse-papiers texte, les dossiers HostFS
  et l’Ethernet virtuel s’activent à la demande. HostFS démarre en lecture seule.
- **Nova ET4000AX** sur TT et Mega STE. Les bancs couvrent 1024 × 768 et les modes
  HiColor RGB555 et RGB565. Les états v100 conservent les verrous VGA.
- **Nova ET4000, RGB565 sous XaAES.** Une lecture incorrecte du registre de commande du RAMDAC donnait un menu bleuté
  en RGB565 malgré la bonne résolution. La règle retenue est dans
  [Nova § HiColor](../NOVA.md#hicolor) : [B] quatre lectures consécutives du masque PEL donnent accès à la commande,
  et la lecture ou l’écriture de cette commande consomme la sélection
  ([Sierra SC11487, « Command Register », p. 3-69](https://www.dosdays.co.uk/media/sierra_semi/SC11485_11487_11489.pdf#page=7)).
  Banc : `tools/run_nova_xaaes.py … --mode rgb565` (gris du menu, vert du bureau).
  Apporté par le commit `9028bed7c` du 2026-12-14.
- **Audio STE et Mega STE**. Le front de Timer A suit le câblage XSINT, avec le retard
  du 74LS164 à la montée. Les extraits retenus à 12,5 et 25 kHz et la cartouche de
  synthèse à 50 kHz vérifient la continuité de la sortie.
- **YM2149**. Le DAC sur le port B retrouve son niveau et l’historique de son filtre
  au chargement d’un état. Le headless exporte le PSG en YM6 avec `--ym-dump`.
  Format d’état v97 : historique du bloc DC du DAC Pro Sound (numéro retiré de `docs/EXTENSIONS.md` ;
  `src/core/Machine.cpp` lit ce champ sous `version >= 97`, `psg.serializePortBDac`).

- **Zoom de l’interface**. Au premier lancement, NeoST choisit une taille selon l’écran.
  Le menu **Display → Interface** permet de régler les textes et les commandes de 75 % à 600 %.
  NeoST garde la valeur choisie au lancement suivant.
- **Panneau Configuration étroit**. L’aide du joystick et les noms de ports
  restent lisibles. Les commandes et boutons MIDI se répartissent sur plusieurs lignes.

[Notes de version en anglais](../release-notes/0.7.7.md)

## 0.7.6 — Falcon au débit du fer, bibliothèque des médias, disquettes Steem STT (2026-12-13)

- **Bibliothèque des médias** : disquettes, disques durs, dossiers et ZIP GEMDOS, cartouches
  et CD-ROM dans une seule fenêtre, avec recherche, favoris et récents. Les médias montés
  figurent en tête, avec leur bouton d’éjection et, pour les disquettes, un cadenas
  qui bascule la protection en écriture vue par l’Atari.
- **Un ZIP de programmes s’ouvre en C:**, sur le bureau comme sur la page web.
- **Images Steem `.stt`** : lecture, écriture de secteurs et formatage de pistes.
- **Vitesse de la machine** de 25 % à 400 %, périphériques compris, dans la barre d’outils,
  sur la page web et par `--speed`.
- **Falcon030** : débits du port DSP et de la ST-RAM calés sur les mesures de machines
  réelles, ralentissement de la ST-RAM par le VIDEL, sortie casque avec la réponse de son
  amplificateur LM386, son sans coupure quand l’hôte ralentit, cadrage automatique d’après le
  VIDEL. Nouveau modèle **Falcon 030 + DFB1** à 50 MHz.
- **TT030 et 68030** : durées de MOVE, des immédiats, des comparaisons et des appels reprises
  des tables de Motorola ; débit de la ST-RAM du TT à 0,12 % du fer.
- **STfm et STE** : bordures PAL conformes aux relevés OSSC, 285 lignes visibles ; pas de ligne et compteur vidéo du
  STE corrigés quand la bordure gauche s’ouvre avec le scroll fin.
- **Son et disquette** : attentes du YM2149 sur `MOVEM` au cycle mesuré, CRC de formatage du WD1772 selon la fiche.
- **Page web** : musique MIDI par le synthé intégré, Cubase Lite, FreeMiNT et Doom shareware
  sur Falcon, changement de modèle qui redémarre vraiment.
- **NetUSBee sous FreeMiNT** : réseau, disque et clavier USB vérifiés sur le Falcon 040.
- **Paquets macOS, Linux et Windows plus rapides** (PGO et LTO) : jusqu’à 26 % de cycles en
  moins sur les démos Falcon, sur Apple M1.
- **Cœur** : Moira suit le master amont `990e3d57`.

Le format d’état passe à **v96**. Les états de la 0.7.5 (v91) se reprennent.
[Détail par puce](../IMPLEMENTED.md) · [Notes de version en anglais](../release-notes/0.7.6.md)

Origine du contrôle « les états de la version précédente se chargent encore » (étape 5 de `docs/RELEASE.md`) :
le 2026-12-13, un champ ajouté à l'état sauvegardé sans tester la version les refusait tous.

## 0.7.5 — TT030 et Falcon030 de plein droit, modèles en un clic, Linux/m68k (2026-12-09)

**Le TT030 et le Falcon030 ne sont plus expérimentaux.**

- **Modèles en un clic** (barre d’outils et page web) : 520 ST, 1040 ST, Mega ST, 520 STE,
  1040 STE, Mega STE, TT030, Falcon 030, Falcon 040. Chaque modèle démarre avec sa
  mémoire, son moniteur, ses coprocesseurs tels que livrés et son TOS d’origine s’il est
  dans `roms/`, sinon l’EmuTOS de sa taille.
- **Résolution de démarrage du Falcon** (*Configuration → Screen*) : modes réels du
  moniteur, PAL et overscan, écrits en NVRAM comme le fait *Set Video*.
- **Linux/m68k** démarre jusqu’au shell sur le Falcon030, le Falcon à 68040 et le TT030,
  avec SSH dans la machine (`linux/`, `tools/run_linux.py`, depuis les sources).
- **Imprimantes Epson 9 aiguilles** sur le port parallèle (FX-80 et six autres modèles) :
  chaque feuille devient une image PNG.
- **Fenêtre Keyboard** : vraie disposition du ST, avec ses dix touches de fonction.
- **Démos Falcon sur la page web** : Sonolumineszenz (Avena), Lockup (Mystic Bytes), Beams
  (tSCc) et Electric Night (Dune), parmi les démos Falcon les mieux notées de la scène,
  chacune dans sa configuration (Falcon030 RGB, EmuTOS 512 Ko) ; l'archive n'est
  téléchargée qu'au lancement. Page web simplifiée : un panneau *Play*, le reste replié.
- **Falcon : quatre défauts trouvés par ces démos, corrigés.** Les modes à lignes doublées
  du VIDEL sortaient aplatis de moitié ; la VBL tombait après le rechargement de l'adresse
  d'écran (saccades, images à moitié dessinées) ; le 68030 n'attendait pas la fin d'un blit
  HOG (Beams plantait) ; l'autozoom ne cadrait pas l'image du Falcon et du TT.
- **Blitter du STE** : les six tests BLiTTER de Cyprian passent au pixel, dont quatre jugés
  sur les photos de son STE réel ; ils entrent dans la validation de chaque version.
  Les sept tests BLiTTER de Cyprian sont bloquants de release depuis la 0.7.5, par décision du mainteneur : ils
  doivent être verts au palier `full`, pas « NON EXÉCUTÉS ». Archives versionnées dans `disks/etalons/cyprian/`
  depuis le 2026-12-10.
- **Cœur** : Moira suit le master amont `8668f3d8`, qui intègre deux correctifs du 68040
  et de la MMU trouvés par Linux (écriture fautive, opérande à cheval sur deux pages).
- **README réécrit** pour le visiteur.

Le format d'état passe à **v91** : un état de la 0.7.2 se reprend avec le binaire qui l'a
créé. [Détail par puce](../IMPLEMENTED.md) ·
[Notes de version en anglais](../release-notes/0.7.5.md)

## 0.7.2 — Falcon à 68040 expérimental, robustesse face aux entrées hostiles (2026-12-08)

**Les profils TT030 et Falcon030 restent expérimentaux.**

- **Falcon030 à 68040 générique**, expérimental : `--falcon-cpu 68040|68lc040`, à 16 ou
  32 MHz, avec RAM rapide. Ce n’est ni une Afterburner040 ni une CT60.
- **TT et Falcon** : changement de CD en cours de session, SSI du DSP56001 d’après le
  manuel, SCC du TT sur son horloge la plus lente. Un programme DSP ne peut plus geler
  l’émulateur.
- **Closure (Sync)** : logos nets sur STE, Mega STE et STF en état de réveil 2.
- **Robustesse** : feuilles `.cue`, archives de disquettes, images STX, états
  sauvegardés, modem Hayes, anneau MIDI et NAT résistent aux entrées forgées trouvées
  par plusieurs passes de relecture adversariale.
- **Interface** : les onglets gardent leur place à travers le plein écran ; une image de
  disque dur ne se monte plus sur deux unités ; l’éditeur de NVRAM suit la machine.
- **Lancement** : `./run.sh` et `./setup.sh` fonctionnent avec le bash 3.2 de macOS.
- **Cœur** : Moira suit le master amont `6fe85982`.

Le format d'état passe à **v89** : un état de la 0.7.1 se reprend avec le binaire qui l'a
créé. [Détail par puce](../IMPLEMENTED.md) ·
[Notes de version en anglais](../release-notes/0.7.2.md)

## 0.7.1 — puces du TT030 et du Falcon030, toujours expérimentaux (2026-12-05)

**Les profils TT030 et Falcon030 restent expérimentaux.** Cette version complète leurs
puces :

- **Falcon030** : VIDEL, DSP56001, matrice sonore, IDE et CD-ROM, SCSI, NVRAM.
- **TT030** : MFP, SCC, SCSI et CD-ROM, TT-RAM.

Le format d'état passe à **v84** : un état de la 0.7.0 se reprend avec le binaire qui l'a
créé. [Détail par puce](../IMPLEMENTED.md) ·
[Notes de version en anglais](../release-notes/0.7.1.md)

## 2026-12-14 — Station de travail

- Profil NeoST Workstation sur Falcon 040, installation automatisée de FreeMiNT, XaAES, TeraDesk et fVDI.
  Le sélecteur de machines propose Ocean en 1440 × 900 et Graphite en 1920 × 1080 avec fonds et icônes couleur en 32 bits. Le Web propose Ocean en 800 × 600 sur disque temporaire.
  Le lanceur protège le disque personnel contre les doubles lancements.

- [NatFeats](../WORKSTATION.md) en option, fVDI en couleur, presse-papiers texte du bureau, partage
  HostFS avec écriture facultative et Ethernet virtuel relié au NAT. Réglages dans Workstation. Banc invité sous EmuTOS et FreeMiNT.
- HostFS Windows accepte l’écriture sur demande. Le banc Windows couvre aussi le refus des liens et la lecture seule.
- [Nova ET4000AX](../NOVA.md) en 1024 × 768 sur TT (16 couleurs) et Mega STE (256 couleurs).
  Correction de la largeur HiColor en RGB555 et RGB565. Bancs XaAES et TeraDesk sur TT.
  Les états v100 conservent aussi les verrous VGA et relisent les états v99.

## 2026-12-14 — Banc au pixel : contrôles de causalité

Récit retiré de `docs/STCPU_BENCH.md` (texte d'origine).

**Contrôles de causalité (2026-12-14).** Deux ROM affichent le même motif et passent en haute
résolution à la ligne 73. Changer le bit 0 de `$FF8240` vingt lignes après l'impulsion changeait
quatre pixels déjà balayés, car le modèle relisait l'encre de fin de trame. Il initialise maintenant
l'encre avec la palette de début de trame et rejoue les écritures à leur date. [D-RTL]
`gstshifter.v:166-173,221-224` et `shifter_video.v:62 @ 4a6db7cc`. La date de l'encre suit CS depuis
le 2026-12-30 ([relevé](../ATARI_FORUM_MESURES.md#cs-et-load-du-shifter-sur-un-vrai-st)). La sonde exige l'égalité des pixels précédant l'écriture et un
changement visible après.

Une deuxième paire de ROM effectue le même accès CPU vers la RAM ou vers `$FF8240`, où la
valeur est déjà présente. Auparavant, la réécriture déclenchait le rejeu de la trame et changeait
vingt pixels près de l'impulsion. Les bascules de résolution compatibles avec le modèle
déclenchent maintenant elles-mêmes le rejeu, même sans bordure déplacée. Les deux images sont
identiques.

Une dernière paire change le premier mot de l'écran après le passage du faisceau, ou effectue la
même écriture dans une autre zone de RAM. Le rejeu déclenché par l'impulsion relisait en fin de trame
la première ligne ordinaire, déjà rendue avant la capture des mots, et modifiait seize pixels.
En basse résolution PAL sur ST/STE, les mots sont désormais capturés dès les premières lignes.
La RAM contiguë passe par une copie directe ; les autres adresses et les changements en pleine
ligne gardent les lectures datées. Les trois sondes comparent des exécutions de NeoST et gardent
les invariants de causalité.

## 2026-12-14 — Essais manuels Falcon : Shower 1.1 (2026-12-14), Fraktal (2026-12-07), INF virtuel de --auto (2026-12-04)

Mentions datées retirées de `docs/TEST_SOFTWARE.md` (texte d'origine).

- Shower 1.1 : « Essai manuel NeoST le 14 décembre 2026, Falcon030, TOS 4.04, 4 Mo, lecteur GEMDOS C: en lecture seule. » (la configuration, les trames et le résultat restent dans TEST_SOFTWARE.md § Shower 1.1 sur Falcon030.)
- Fraktal : « Essai NeoST du 2026-12-07 avec TOS 4.04, 4 Mio, RGB et bureau True Color. » (idem, § Fraktal (Mandelbrot).)
- EPlay, INF virtuel de `--auto` (l. 661-663) : « (Du
  2026-12-04, 1ee68297, au correctif de la même journée, l'INF virtuel prenait le mode de la
  NVRAM, ce que le TOS ne fait pas.) »

## 2026-12-13 — Icône web

- L’en-tête et le favicon de la page web sont désormais générés ensemble à partir de
  l’icône NeoST au masque Fuji. L’en-tête utilisait encore les cinq barres seules.

## 2026-12-13 — Zoom adaptatif et liste des TOS

- En overscan vertical, si le dessin dépasse de huit lignes au plus, le cadre garde une
  marge de huit lignes de ce côté. Au-delà, il conserve toute la bordure. Sur Enchanted Land,
  le score reste visible et le cadre passe de 320 × 229 à 320 × 208. Le plein overscan
  conserve son étendue. Après trois trames ouvertes, il faut trente trames fermées
  consécutives pour resserrer le cadre, même si une démo alterne les deux formats.
- Dans la configuration, les noms de TOS longs se replient et la fréquence passe dessous
  si elle manque de place. La ROM du clavier est exclue du choix manuel et automatique du TOS.

## 2026-12-13 — Interface refaite, ROM et niveaux d’émulation au grand jour

- **Thème** : cinq accents, taille des textes de 75 à 200 %, couleurs qui ont un sens partout (prêt, à savoir, danger).
- **Palette de commandes** (Ctrl+Alt+K) : taper ce que l’on veut faire, réglages, fenêtres et modèles compris.
- **Fenêtre ROMs** : ce que chaque image fait tourner, les images abîmées, les ROM facultatives. 49 TOS reconnus à leur
  somme ([D] MAME).
- **Fenêtre Emulation levels** : ce qui tourne comme une vraie puce et ce que NeoST imite, avec la bascule du clavier et du
  lecteur de disquette ([échelle](../LLE_HLE.md)).
- **Thank you**, à propos et raccourcis ; menus et Configuration rangés par groupes, avec une page Interface ; dispositions
  Play, Music et Debug ; voyants des lecteurs. Registres et mémoire ne s’ouvrent plus d’office.
- **Tests** : `tools/run_gui_windows.py`, dix-neuf parcours à la souris et au clavier.
- **Accueil** au premier lancement : une démo, un fichier ou un modèle en un clic ; aussi dans le menu Help.
- **Ouvrir un fichier** (Ctrl+Alt+O) par le sélecteur du système, pour démarrer dessus ou pour l’insérer en cours de partie.
- **Dix emplacements d’états**, avec image, date et disquette ; l’état rapide (Ctrl+Alt+F5 et F7) est le premier.
- **État d’une autre machine** : un emplacement retient son modèle, sa mémoire, sa ROM et ses disques. NeoST propose d’y
  revenir au lieu de refuser.
- **Enregistrement vidéo** (Ctrl+Alt+V) : écran et son dans un AVI (MJPEG, PCM), par tranches de 2 Go ; le son sert
  d’horloge. Le bruit du lecteur n’y est pas.
- **Bibliothèque** : titres lisibles, tri par colonne, volet de détail avec une image prise après une minute de jeu.
- **Frise du retour arrière** : un moment par seconde, avec son image ; un clic y ramène.
- **Manettes** : les deux ports dessinés, et « appuyer sur un bouton » pour choisir la manette de chacun.
- **Débogueur** : code et registres côte à côte, en chasse fixe ; points d’arrêt dans la marge, registres changés en
  couleur, « Run to this line » au clic droit.
- **Recherche dans Configuration**, reprise par la palette de commandes.
- **Capture d’écran** (Ctrl+Alt+S), en PNG, à côté de `neost.cfg`.
- **Messages** : empilés en bas à gauche, les refus en orange, et gardés dans un journal.
- **Premiers pas** : sans configuration, NeoST démarre en 1040 ST (1 Mo) à 50 Hz, sur l’EmuTOS britannique, ou français
  sur un ordinateur en français. Images `etos*uk` ajoutées, de l’archive officielle 1.4.
- **Souris** : un clic sur l’écran la donne à l’Atari, réglable ; clic du milieu ou Ctrl+Alt+G la reprend.
- **Joystick sans manette** : NeoST propose F11 quand le programme coupe la souris ou réclame le joystick, ou quand le
  joueur insiste sur les flèches.
- **Disquette suivante** (Ctrl+Alt+D, menu File, barre d’état) : reconnaît les disquettes d’un même jeu, archives comprises.
- **Archives privées** : `tools/make_private_archives.py` réunit les ROM et les médias des tests.
- **Corpus Falcon rejoué** : 41 titres sur 41.

## 2026-12-12 — Steem SSE comme second témoin, corrections STE, YM et disquette

- **STE, bordure gauche ouverte avec scroll fin.** Une ligne à retrait gauche long précharge un mot, pas quatre. Le
  compteur vidéo part du cycle 4, ou 0 avec préchargement, et 40 cycles plus tôt pour le retrait court. La règle
  « 2 octets de moins » reprise d’Hatari disparaît. Jugé par `tools/run_stcpu_counter.py` : fx68k et le GSTMCU
  transcrit du schéma ST-4081, 90 lectures, aucun écart.
- **Shifter du STE.** Sur ces mêmes lignes, le mot préchargé décale les plans et la colonne de l’image ; un stabilisateur
  de fin de ligne tenu 16 cycles n’est plus pris pour l’ouverture de la bordure. `tools/run_stcpu_shifter.py` retrouve
  les mots affichés sur une image aléatoire : 20 cas identiques au modèle. Ce qui
  compte est la date du retour en basse résolution (cycle 8, 12 ou 16). La Terre d’E605 (Light, 1992), le félin de
  Big Wobble et l’écran Tekila de Delirious Demos IV s’affichent enfin ; trois nouveaux étalons les gardent. Tekila est
  attestée sur un vrai STE.
- **Compteur vidéo du STE écrit pendant l’affichage.** Les mots restants de la ligne viennent de la nouvelle adresse, la
  largeur de ligne s’ajoute ensuite, et la relecture rend aussitôt la valeur écrite. Une écriture en tout début de
  ligne ne retombe plus sur la ligne précédente. Jugé au pixel sur image aléatoire par
  `tools/run_stcpu_counter_write.py`, 36 cas identiques. Le défileur de Kryos (ICE) est lisible, POV 136 reconnaît le
  STE, et la dernière ligne d’E605 et de Tekila est juste. États au format v94.
- **Le Shifter du STE, période par période.** Les trames truquées du STE ne passent plus par une recopie réglée ligne type
  par ligne type, mais par un modèle de la puce : mots reçus, rechargement, scroll, pixels en route vers l’écran, état
  gardé d’une trame à l’autre. Basse et moyenne résolution cohabitent sur une même ligne : VibeCoding (Defence Force)
  s’affiche comme sur la capture OSSC de son auteur, parasites compris, et les deux moitiés de Double Rez Trouble (DHS)
  sont lisibles. `tools/run_stcpu_lines.py` : 32 formes de lignes, trame entière identique au modèle matériel. États au
  format v95. Les écritures du Shifter se datent au créneau du bus, tous les quatre cycles. Coût : 1,8 ms par trame truquée sur un Mac M1.
- **Le Shifter du ST a lui aussi une mémoire.** Les trames truquées du ST passent par le même modèle, avec l'état dans
  lequel le Shifter se trouve au démarrage (`NEOST_SHIFTER_STATE=1|2`). En état de réveil 2, le plein écran d'Omega Demo
  (1988) s'affiche tel que dessiné, ou comme sur la vidéo d'un vrai ST, une tuile sur deux ; Closure y est nette ou
  brouillée, comme l'annonce son auteur. Chaque ligne est rendue à sa vraie date après des lignes à 60 Hz.
- **Le vrai processeur du clavier, en option.** Avec l'image de 4 Ko de la ROM du clavier (`--ikbd-rom FICHIER`, ou
  « Real keyboard processor » et `roms/ikbd.rom`), NeoST exécute le HD6301 au lieu de l'imiter : `$F1` 65,2 ms après le
  reset comme au banc MiSTery, et les programmes que des démos y envoient tournent pour de bon (*Froggies Over the Fence*,
  *Transbeauce 2*, *Dragonnels*). La ROM appartient à Atari et n'est pas fournie ; sans elle, rien ne change. États au
  format v96.
- **Closure jugée sur un vrai STE.** La capture de la VideoDB de DHS départage NeoST et Hatari : écart de 0,2 pixel pour
  NeoST, 0,8 pour Hatari. La ligne stabilisée en haute résolution n’efface plus ses 11 dernières colonnes.
- **Vidéos de vrais Atari.** `data/dhs_videodb_atari.tsv` recense 252 captures de la VideoDB de DHS faites sur ST, STE, Mega STE
  et Falcon. *Death of the Left Border* sur STE y est identique à NeoST.
- **YM2149.** `MOVEM` paie 4 cycles tous les quatre mots : treize instructions au cycle relevé sur un STF.
- **WD1772.** Chaque `$F5` de `WRITE TRACK` recharge le CRC. Un secteur réécrit apparaît enfin dans la piste brute d’une
  image STX, dont le premier octet de synchro n’est jamais `$A1` sur les disquettes relevées.
- Le code de Steem SSE 4.2.1 est comparé puce par puce ([bilan](../STEEM_DIVERGENCES.md)) et les rustines par titre
  d’Hatari et de Steem sont recensées ([inventaire](../RUSTINES.md)).

## 2026-12-12 — Virtual Escape (Equinox) parmi les étalons

Deux scènes de la démo, aux trames 9600 et 17600, sont identiques à Hatari @ 36a8acf0 sous EmuTOS
192 Ko sur Mega ST. Sous TOS 1.02 sur ST, dix écrans concordent aussi, du titre au générique.
Le chargeur lance l’écran caché si `$FFFC02` vaut `$01` (Échap). Sur un ST, EmuTOS et TOS 2.06 y laissent
les secondes de l’horloge du clavier : une lecture à la seconde 1 suffit à ouvrir cet écran. NeoST, dont
l’horloge est réglée dès la mise sous tension, y tombe au démarrage headless avec deux lecteurs.

## 2026-12-12 — NetUSBee sous FreeMiNT sur le Falcon 040

`tools/run_os_judges.py --media DIR --only mint-netusbee` démarre `mint040` avec la NE2000,
un clavier et un disque USB. Le pilote `ENEC3.XIF` de Thomas Redelberger crée `en0`, trois
`ping` sur trois reviennent et 40 000 octets passent en TCP, MD5 à l’appui. Un fichier écrit
sur le disque USB se relit dans MiNT et dans l’image de l’hôte. Une touche du clavier USB
arrive à `bash`, et n’arrive pas sans `keyboard.udd`. Aucun changement de l’émulation.
[Recette et limites](../NETUSBEE.md#freemint-sur-falcon-040)

## 2026-12-12 — Corpus Falcon et TT téléchargeable

`tools/run_falcon_demos.py --fetch DIR` reconstitue le corpus dans un dossier vide : 43
archives vérifiées par SHA-256, extraction lisible des archives d’Atari, fichiers d’une
disquette MSA compris. Les dossiers et les programmes se trouvent sans tenir compte de la
casse. Essayé sur un volume sensible à la casse : les 41 titres sont en place.

Les empreintes de 34 titres dataient d’avant les corrections des 11 et 12 décembre (68030,
port DSP, contention du VIDEL, bordures PAL) et sont relevées de nouveau. Le binaire du
10 décembre (`d822391f`) retrouve les siennes sur le corpus téléchargé. Comparées image par
image, les deux versions montrent les mêmes scènes dans le même ordre, avec un décalage de
l’animation ; Super Scaler ne change que de hauteur (276 → 285 lignes). Trois trames qui jugeaient
peu de chose sont déplacées : Terrorise Your Soul 5550, Enraged 6080, Autowaschen 4900.
[Corpus](../TEST_SOFTWARE.md#démos-falcon-et-tt-2026-12-04)

## 2026-12-12 — ChuChu Rocket hors du dépôt, CI de nouveau verte

- `NEOST_FALCON_TRACE` est classée parmi les traces dans `tools/env_locks.json`. Son
  absence faisait échouer les paliers `fast` et `full` depuis `52759fc1`.
- ChuChu Rocket quitte `disks/` et `gemdos/` et reste dans `hd/`, hors de Git. Les bancs
  libretro (`run_libretro.py`, `libretro_fuzz.py`) génèrent leur programme d'essai. Les cas
  du programme lancé seul et du ZIP vérifient ses seize couleurs à l'écran, sans
  redémarrage de la machine. `libretro_bench.py`, qui entraîne aussi le PGO des paquets, prend
  ChuChu dans `hd/CHUCHU_L.ZIP` s'il est là, sinon le programme généré, et nomme celui qui a tourné.

## 2026-12-12 — Bibliothèque des médias, STT, vitesse de la machine et ZIP en GEMDOS

- La bibliothèque réunit disquettes, disques durs, GEMDOS, cartouches, CD-ROM et archives, avec
  recherche, favoris et récents. Elle montre les médias montés et choisit le lecteur ou la
  cible du CD-ROM.
- Les images Steem `.stt` se lisent et s’écrivent, secteurs et formatage de piste compris. Les
  pistes non touchées gardent leurs données brutes ; un secteur introuvable sans ambiguïté sur une
  piste brute refuse l’écriture.
- `--speed`, la barre d’outils et la page web règlent la vitesse de toute la machine, de 25 à 400 %.
- Un ZIP de programmes se monte en C: dans le GUI et sur la page web. Le banc web le vérifie
  dans Chromium et dans Firefox.
- `NEOST_FALCON_TRACE` écrit par trame une empreinte du VIDEL, du DMA, du DSP et des pixels.

## 2026-12-12 — Casque et cadrage du Falcon

La sortie casque du Falcon reproduit la contre-réaction de son LM386, calée sur la capture de
Lockup. Le cadrage automatique suit la géométrie programmée dans le VIDEL.
[Guide Falcon](../FALCON_BRINGUP.md)

## 2026-12-12 — Rejeu de Lost Blubb, X-tasie et Agony

- Le banc Falcon/TT pilote le menu de Lost Blubb et le centrage de X-tasie à la souris.
  Il saisit `spread.ntk` puis Retour dans Agony 1.3. Chaque parcours contrôle trois
  captures de scènes avec des empreintes de régression (`snapshot`).
  [Études de cas](../CASE_STUDIES.md#démos-falcon-et-tt--verdicts-titre-par-titre)

## 2026-12-12 — Son de bureau et transferts graphiques de Lockup

- La capture de Lockup sur Falcon030 de série contient des craquements à
  l'entrée de la musique. NeoST restitue le signal de la démo, y compris
  ces transitoires. Les fondus du lecteur audio concernent les coupures
  du périphérique ou de la file du navigateur.
- Le Falcon produit ses échantillons au débit nominal du temps émulé. La sortie
  miniaudio absorbe les écarts de cadence de l’hôte en lisant le flux stéréo avec
  un curseur fractionnaire continu et une correction de vitesse limitée à 1 %.
- Le coussin audio par défaut du Falcon passe à 240 ms. Si le tampon se vide,
  la sortie rejoint zéro par un fondu et reprend après remplissage du coussin.
- La boucle du bureau garde le retard rattrapable du Falcon entre deux tours
  d’affichage, de sorte que plusieurs à-coups brefs ne vident pas la réserve.
- Les bruits mécaniques de disquette ont une sortie hôte indépendante de
  l’audio Atari. Sur le bureau, seuls les accès à un lecteur sélectionné avec
  un média déclenchent un bruit. Les enregistrements ont des fondus aux bords
  et au raccord de la boucle, et les effets simultanés sont limités sans écrêtage franc.
- Le DSP passe au vecteur d’interruption quand le premier saut sur bit
  périphérique a occupé les deux prélectures normales. Le vecteur HTDE de
  Lockup peut ainsi alimenter le port hôte avant la lecture du 68030.

En RGB sous EmuTOS, les cinq premières secondes de **démarrage de la
machine**, avant l'entrée de la musique de Lockup, sont silencieuses.
Sur 12 000 trames, aucun épuisement du tampon ni échantillon jeté malgré
onze pauses injectées de 170 ms. [Mesures et capture du Falcon de série](../CASE_STUDIES.md#lockup--traits-au-transfert-dsp--68030-2026-12-12).

## 2026-12-11 — Moira amont `990e3d57`

Les cinq correctifs 68030 portés par NeoST sont intégrés dans Moira : comparaisons
(#63), appels et retours (#64), inhibition du cache par TT0/TT1 lorsque la pagination
est coupée (#65), allocation sur écriture partielle (#66) et cycles de MOVEP (#67).

## 2026-12-11 — TT030, placement de la pile dans CoreMark

Correction des durées de comparaison, d’appel et de retour du MC68030
d’après les tables Motorola. Les [sondes CoreMark](../PERFORMANCE.md#coremark-du-tt030-en-st-ram)
permettent de varier indépendamment la pile et le bloc de données avec le
même lanceur TOS 3.06 UK.

## 2026-12-11 — Immédiats du 68030 et CoreMark sur TT

Le 68030 compte la lecture de l’immédiat des six opérations vers Dn du
tableau Motorola § 11.6.9. Le banc CoreMark rejoue aussi le lanceur
officiel sous TOS 3.06 UK. Les deux configurations TT encadrent le score
matériel publié. [Mesures et conditions](../PERFORMANCE.md#coremark-du-tt030-en-st-ram)

## 2026-12-11 — Bilan depuis le matin du 10 décembre

Travaux intégrés sur `main` et présents dans la copie de travail au matin du 11,
après la version 0.7.5. Les entrées datées qui suivent donnent les mesures
intermédiaires et leurs conditions de reproduction.

- **STfm et STE.** Le banc OSSC couvre six cas horizontaux, cinq cas verticaux et deux témoins à bordures fermées. À 230 octets, il retrouve les largeurs graphiques des quatre wakestates du STfm et du STE, la phase de −4 px et la largeur du fond au-dessus des lignes élargies. En PAL basse résolution, les 285 lignes restent visibles en plein cadre, y compris les neuf lignes de fond supérieures. Le cadrage adaptatif, le doublage libretro et la reprise des anciens états à 276 lignes ont été vérifiés. Deux disquettes AUTO préparent les mesures physiques du fond gauche à 224 octets et du bas du champ. [Relevés, disquettes et limites](../HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan)
- **Son et blitter.** Le banc HWTST mesure le DMA à 50 066,4 Hz sur STE et 50 066,0 Hz sur Mega STE. Le selftest confronte les 16 niveaux fixes d’une voie YM au relevé de gwEm. Les archives BLiTTER de Cyprian et les photos de son STE sont versionnées avec attribution et contrôlées par empreinte. Les documents ASIC Atari ont été extraits et relus pour la séparation des accès DRAM et le signal SINT. Sa largeur en répétition reste à mesurer sur carte. [Sources matérielles](../HARDWARE_SOURCES.md)
- **68030, TT et Falcon.** MOVE/MOVEA suivent le tableau du 68030. Une lecture en cache passe de 5,03 à 4,02 horloges. CoreMark et NemBench distinguent désormais le débit linéaire de la ST-RAM du coût du programme. Sur TT, NemBench est à 0,12 % du fer tandis que CoreMark reste à +14,2 %. Sur Falcon, les lectures du VIDEL ralentissent désormais la ST-RAM. Le banc de bus errors couvre 14 cas matériels et a permis de corriger les lectures par octet du crayon optique sur Falcon. [Bancs et références](../REFERENCE_LADDER.md)
- **Falcon de série et DSP.** DSPBench 3.0b atteint 2,337 Mo/s de la ST-RAM vers le DSP et 2,748 Mo/s au retour, pour 2,343 et 2,758 mesurés sur Falcon. Le cas 5 restitue les 200 mots dans l’ordre et la première rafale de Warum ses 80 mots. Les quatre démos surveillées se terminent sans écrasement TX signalé. Sur la dernière correction du flux séquentiel, Hangar compte 407 changements de tampon avant et après sur 3 600 intervalles. Le format v92 conserve le mot en attente du cache D, relit la v91 et le banc vérifie le refus explicite de la v90. [Intégrité et mesure dans le jeu](PERFORMANCE_PORT_DSP_2026-12.md#flux-séquentiel-de-mots-vers-le-dsp)
- **DFB1 à 50 MHz.** Le profil est disponible dans les modèles et en headless. Sous BadMooD 2.01, la même rotation dans Hangar donne 6,78 images/s sur le profil de série, 13,17 sur la DFB1 avec ombrage CPU et 12,17 avec la variante DSP. Ce sont des mesures dans NeoST. La comparaison directe avec une DFB1 rév. 5 reste ouverte. [Configuration et parcours](../PERFORMANCE.md#badmood-201-sur-dfb1-à-50-mhz)
- **Performances hôte et paquets.** Le profilage de Sonolumineszenz a conduit à alléger le rattrapage du DSP, avec 7,5 % d’instructions hôte en moins à état identique. Electric Night a été remesurée après démarrage effectif de la démo (−0,8 %). L’entraînement PGO couvre le TT, le Falcon et le mixage audio. Les paquets macOS, AppImage et Windows utilisent PGO et LTO. Sur M1, le gain mesuré avec le nouveau profil atteint 26 % de cycles sur Sonolumineszenz. [Protocole de profilage](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10)
- **Logiciels et harnais.** Le corpus Falcon/TT a été reconstruit à partir de 39 archives vérifiées. Sur 38 titres joués, 34 empreintes ont changé après la correction de MOVE. Le juge FreeMiNT du Falcon 040 vérifie TeraDesk, six empreintes et une écriture IDE de 700 000 octets. Le harnais sait rejouer une étape et compter les cas exécutés ou sautés. Le dernier palier complet passe, avec 82 étalons pixel exécutés et zéro sauté. [Corpus](../TEST_SOFTWARE.md) · [Juge FreeMiNT](../../tools/run_os_judges.py)
- **Documentation et recherche.** Le README présente les usages de NeoST et les disques fournis. Le rapport du 10 décembre rassemble les sources, les relevés de forum et les pièces encore à obtenir. Le TODO les classe selon le niveau de preuve et la carte Graphify a été actualisée après les changements de code. [Rapport de recherche](recherche-2026-12-10/rapport.md)

## 2026-12-11 — Bordures du STfm et du STE contre les relevés OSSC

La capture PAL étendue reproduit aussi la largeur du fond mesurée au-dessus
des lignes à 230 octets. Elle atteint 420 pixels sur STE et 422 à 424 sur
STfm selon le wakestate. La capture précédente remplissait les 432 pixels.

Le rendu du plein écran PAL suit les deux bords graphiques relevés dans les
quatre wakestates du STfm et sur STE. Sur STE, la fin de ligne stabilisée laisse
neuf pixels de fond à droite ; la boucle courte à 224 octets affiche le motif
jusqu’au dernier pixel visible. Le banc contrôle les deux boucles avec un fond
coloré, sur trois cadrages du faisceau. En vertical, le cadre PAL conserve ses 285 lignes, bordure haute
ouverte ou fermée. Il inclut les neuf lignes de fond supplémentaires. Un changement de couleur
en HBL y est visible sur les cinq configurations testées. [Mesures](../HARDWARE_SOURCES.md#les-captures-ossc-des-bordures-doverscan)

## 2026-12-11 — Falcon030 de série, flux de mots vers le DSP

Le transfert ST-RAM → DSP atteint 2,337 Mo/s sous DSPBench 3.0b (2,343 sur Falcon).
Les états v92 conservent le second mot attendu après un remplissage du cache D.
Les états v91 restent lisibles. [Protocole et intégrité](PERFORMANCE_PORT_DSP_2026-12.md#flux-séquentiel-de-mots-vers-le-dsp)

## 2026-12-11 — Falcon030 avec DFB1 à 50 MHz

Le menu des modèles et le headless proposent la DFB1. L'oscillateur du 68030, le décodage de l'Alt-RAM et le pont vers la carte mère permettent de jouer aux deux éditions DFB1 de BadMooD 2.01. [Profil matériel](../FALCON_BRINGUP.md#falcon030-avec-dfb1-à-50-mhz) · [Mesures reproductibles](../PERFORMANCE.md#badmood-201-sur-dfb1-à-50-mhz)

## 2026-12-11 — Falcon030, écritures du 68030 vers le DSP

Le cœur distingue la source du MOVE vers les registres de données du port hôte.
Le transfert de mots depuis la ST-RAM passe de 1,969 à 2,175 Mo/s. Les 80 mots
de Warum et les 200 mots du banc de rafale arrivent dans l’ordre.
[Mesures avant et après](PERFORMANCE_PORT_DSP_2026-12.md#correction-des-écritures-vers-le-dsp-du-falcon-de-série)

## 2026-12-10 — Falcon030, débits du port DSP à 16 MHz

DSPBench 3.0a mesure 2,748 Mo/s en lecture de mots vers la ST-RAM et 1,969 Mo/s
en écriture vers le DSP. Le banc de rafales vérifie les échanges sans poignée de main.
[Mesures et protocole](PERFORMANCE_PORT_DSP_2026-12.md#écriture-st-ram--dsp-sur-falcon030-à-16-mhz)

## 2026-12-10 — Son et vidéo ST/STE, débits mémoire du TT/Falcon contre mesures matérielles

La cadence DMA est mesurée par une cartouche et le Timer A sur STE et Mega STE ;
les 16 niveaux fixes du YM sont confrontés au relevé de gwEm sur Mega ST 2.
La boucle OSSC à 230 octets montre une phase de −4 px modulo 16, avec un écart
de bordures visibles. NemBench retrouve le débit linéaire en ST-RAM du TT ;
sur Falcon, les lectures du VIDEL retardent désormais les accès du 68030 à la ST-RAM.
En RGB 640 × 400 les trois rapports True Color / monochrome passent de 1,000
à 0,835 / 0,792 / 0,803 (fer ≈ 0,75).
Valeurs et commandes dans [l'échelle des références](../REFERENCE_LADDER.md).

L'extraction complète des documents Atari permet de confronter le mémo son
du 4 avril 1988 au schéma ST-4081 rév. A. La table du multiplexeur (feuille 23)
établit la séparation des phases d'accès à la DRAM du STE.

## 2026-12-10 — FreeMiNT et TeraDesk comme test de démarrage du Falcon 040

`tools/run_os_judges.py --media DIR --only mint-falcon040` démarre le noyau
`mint040` de l’instantané `816d5f70`. Le test vérifie le modèle identifié par
FreeMiNT, six empreintes MD5 et une écriture de 700 000 octets sur IDE.
Il exige le chemin de TeraDesk dans le journal XaAES et un PID de `desktop`
observé depuis MiNT. Les cas TT et Falcon 030 gardent leur noyau et leur test SIGBUS.

## 2026-12-10 — Bilan du harnais : rejeu par étape, décompte par cas

- **Rejeu** : chaque étape de `run_all.py` porte un identifiant ; en cas d'échec, le bilan
  donne la commande `python3 tools/run_all.py --tier … --step ID`. Le rejeu de
  `gui-boot-image` refait d'abord la capture du boot.
- **Décompte** : les sous-suites à cas multiples (étalons, auto-tests série, Spectrum 512,
  Cyprian) écrivent une ligne `NEOST_RESULT` (cas exécutés et sautés, `tools/suite_result.py`).
  Le bilan en tire « PARTIELLE » ou « SAUTÉE » au lieu de chercher des phrases dans le journal.
  Un étalon dont la référence manque compte comme sauté seulement s'il est `optional`.
  Garde : `tools/check_suite_result.py` (palier fast).

## 2026-12-10 — MOVE du 68030 au tableau du manuel, port du DSP recalé

- **Défaut** : Moira comptait MOVE et MOVEA du 68030 avec la colonne du 68020, une horloge de
  plus par accès mémoire (225 cases relevées contre les tableaux fea et MOVE du manuel du
  68030). Révélé par NemBench : les lectures servies par le cache de données étaient 20 % trop
  lentes face à un Falcon de série.
- **Correctif** : `Moira::moveCache030` (patch consigné dans `NEOST_VENDOR.md` et
  `CPU_SWAP_GATE.md`) ; `move.w (a0),d2` en cache 5,03 → 4,02 horloges, Entracte toujours dans
  sa fenêtre, CoreMark Falcon 16 MHz en ST haute −7,6 % → −4,8 %. Garde : `testFalconMoveCache`.
- **Port hôte du DSP** : deux attentes par octet au lieu d'une ([F]), la marge d'avant étant
  due à l'horloge de trop de MOVE ; aucun écrasement sur Warum, Autowaschen Verboten,
  Sonolumineszenz et Lockup. Les familles d'instructions restantes, la contention du VIDEL et la
  ST-RAM du TT ont leurs items au `TODO.md` § 10.
- **Corpus Falcon et TT réenregistré** : 39 archives retéléchargées (empreintes vérifiées),
  38 titres joués ; 34 empreintes changent avec la nouvelle cadence. R U Experienced est jugé à la
  trame 3200 et « papa » à 4150, leurs anciennes trames tombant sur un noir de transition.
- **Piège des archives Atari** : leurs entrées n'ont pas de droits Unix (hôte « atr ») et
  `unzip` les crée en mode 000 ; le disque GEMDOS ne les lit pas et la démo s'arrête sur « file
  not found ». `run_falcon_demos.py` refuse désormais un titre aux fichiers illisibles. La mesure
  « Electric Night −0,1 % » de l'allègement du rattrapage DSP, faite sur l'écran d'alerte, est
  remesurée démo démarrée : −0,8 % d'instructions, −0,4 % de cycles, état identique
  (`docs/PERFORMANCE.md`).

**Écarts de la table de Moira et banc BUS030** — texte d'origine retiré de `docs/FALCON_BRINGUP.md`
(dates et valeurs d'avant, du 2026-12-05 au 2026-12-27 ; le dernier paragraphe est un fragment dont le
début n'a pas été transmis) :

Les cas `#,(d16,An)`, `#.L,(An)` et `#.L,-(An)` de la remise du cache de données sont corrigés le 2026-12-05.

Troisième écart, corrigé le 2026-12-10 : MOVE et MOVEA suivent le tableau du 68030 (fea
§ 11.6.1 + MOVE § 11.6.6, `Moira::moveCache030`) et non plus la colonne du 68020, qui comptait
une horloge de plus par accès mémoire (225 cases). [A] Juge : NemBench 2.1 sur un Falcon de série
(« 16bit read (100% hit) », boucle de `move.w (a0),Dn`, ~3,9 horloges). Banc `BUS030.PRG` après
correction (horloges par tour, même convention que le tableau ci-dessous) : 4 × `move.w (a0),d2`
servi par le cache de données 34,18 → 30,16 (4 horloges par lecture, nouveaux cas `dc_rw4`,
`dc_rl4`) ; cache de données coupé, `move.w` 52,29 → 48,27 et `move.l` 68,37 → 64,34 ;
4 × `move.l d2,(a1)` 54,28 → 50,26 ; 4 × `move.w d2,(a1)` 38,20 → 34,18. Entracte : 16 793 tours,
dans sa fenêtre. Le calage initial du port DSP a ensuite été affiné ([Port hôte vu du
68030](../FALCON_BRINGUP.md#port-hôte-vu-du-68030)). Les autres familles courantes ont suivi le 2026-12-27
(`extern/moira/NEOST_VENDOR.md`, « MC68030, autres familles au tableau du manuel ») ; multiplications
et divisions prennent les maxima du manuel, MUL.W excepté (`TODO.md`, « 68030 : durée réelle des multiplications et divisions »).

Juge du fer : la démo Entracte (EXA, 1996) compte une boucle `tst.w $468.w / bne.w /
addq.w / bra.b` sur une trame RGB, caches actifs, et repart au bureau hors de 16 641 à
16 896 tours (19,0 à 19,3 horloges). Le calcul du § 11.3 donne 19 horloges. NeoST en
faisait 13 314 (24,1 horloges), Hatari a03cd7c3 26 637 (12,0). NeoST en fait 16 792
(19,09 horloges) et la démo continue.

`python3 tools/run_bus030_bench.py` rejoue le tableau (et celui du TT) ; sans TOS 4.04, le
Falcon passe par EmuTOS 512 Kio. Le même banc forge la boucle de calibrage d'Entracte, copiée
mot pour mot du code dépacké de la démo (`$1F400-$1F44B`, alignée sur 16 octets, CACR
$3111) et jugée sur sa fenêtre : 16 792 tours sous TOS 4.04, 16 774 sous EmuTOS 512
(2026-12-05) ; 16 794 sous TOS 4.04 avec le modèle du 2026-12-26. La démo elle-même compte 16 793 au `--break $1F2DA`.

[…] reste le seul juge chiffré venu du fer ; sa boucle forgée se rejoue sans le média. Mesuré
après le 2026-12-05 au banc : les boucles du tableau bougent d'au plus 2 tours par trame
(aucune n'a de MOVEM ; seule la VBL de TOS raccourcit).

## 2026-12-10 — CoreMark et NemBench : premiers juges du fer pour le 68030

- **Banc `tools/run_coremark.py`** (palier full) : CoreMark de Christian Zietz, versionné, joué
  sous EmuTOS ; un lanceur en AUTO règle la vitesse du Mega STE (`$FF8E21`) ou du Falcon
  (`$FF8007`) puis lance le programme. ST, Mega STE à 8 et 16 MHz avec et sans cache, Falcon à
  8 MHz : à ±2 % des scores de machines de série.
- **Écarts chiffrés du 68030** : Falcon à 16 MHz −7,6 % en ST haute et +11,6 % en True Color
  (contention du VIDEL absente), TT depuis la ST-RAM +12,3 %. NemBench 2.1, joué sur le Falcon
  de NeoST face au Falcon de série de Xerus, localise le premier : les lectures servies par le
  cache de données sont 20 % trop lentes (environ une horloge de trop par lecture), la ST-RAM
  4 à 5,5 %. Au `TODO.md`, item « Cycles de bus du 68030 sur le Falcon et le TT ».

## 2026-12-10 — NemBench, CoreMark et relevés OSSC versionnés ; trois relevés du blitter

- **Versionnés tels quels, avec attribution** (règle du projet pour les sources sans licence) :
  NemBench 2.1 de Douglas Little (`disks/etalons/nembench/`, retrouvé dans la Fujiology Archive :
  sa référence intégrée est un Falcon de série), CoreMark pour Atari de Christian Zietz
  (`disks/etalons/coremark/`, Apache-2.0) et la page des bordures d'overscan relevées à l'OSSC,
  hébergée par Anders Eriksson (`disks/etalons/ossc_overscan/` ; ses PNG sont des schémas de la
  trame, pas des captures). GemBench 6 (« personal nonprofit usage only ») reste en local.
- **Relevés recueillis** dans les fils d'atari-forum : son DMA du STE entre 50 065 et 50 068 Hz sur
  sept machines (HWTST) ; ligne GPIP3 du blitter inversée sur GSTMCU + blitter intégré
  (`BLITBUG.PRG`, décembre 2026) ; accès bus du blitter du Falcon en 5 horloges (traces
  d'analyseur logique) ; registre de version $0040 ou $003F selon le fondeur. Au `TODO.md` § 3.3
  et § 5, avec la liste des pièces jointes à rapatrier connecté.
  [Tableaux](../HARDWARE_SOURCES.md#hwtst-et-tests-du-blitter--relevés-des-fils-atari-forum)

## 2026-12-10 — Bus errors du TT et du Falcon rejoués, sources de grade A recensées

- **Rejeu** : `run_hatari_suite.py` joue `buserr_b.prg`/`buserr_w.prg` sous EmuTOS 512 sur le TT et
  le Falcon, contre les relevés de vraies machines d'Hatari (`tt_*`, `fal_n_*`, `fal_c_*`). Le mode
  de bus compatible passe par un programme AUTO qui efface le bit 5 de `$FF8007`. 14 verdicts
  `hardware` au lieu de 8.
- **Écart trouvé et corrigé** : sur un vrai Falcon, dans les deux modes de bus, les octets
  `$FF9200-$FF9203` et `$FF9220-$FF9223` se lisent sans bus error. NeoST leur appliquait la règle du
  STE (crayon optique lisible en mot seulement) : réservée désormais aux autres machines
  (`Bus::rdStePads`).
- **Recherche** : inventaire des sources de grade A au-delà des tests de Cyprian, versé dans
  [`docs/HARDWARE_SOURCES.md`](../HARDWARE_SOURCES.md) ; pistes, auteurs à solliciter et recherches
  restées sans réponse au `TODO.md` § 5.

## 2026-12-10 — PGO + LTO pour les paquets macOS, AppImage et Windows

- **Build** : `packaging/pgo_build.sh`, commun à `package_macos.sh`, `build_in_bionic.sh`,
  `build_mingw.sh` et au job AppImage aarch64 : binaire instrumenté, parcours
  `pgo_train.sh`, contrôle des profils (build refusé sans profil du 68000, du bus, du
  Shifter, de Moira et du DSP), recompilation avec profil et LTO dans le même dossier.
  `NEOST_PGO=0` garde le build simple. Délais des quatre jobs portés à 90 minutes.
- **Entraînement** : décompression des démos Falcon par `cmake -E tar` (l'image bionic n'a
  ni unzip ni Python) ; deux charges de mixage du son. 20 charges publiques.
- **Mesure locale** (clang, M1) : −27 % de cycles sur le Falcon sous TOS 4.04, empreintes
  identiques. Web et Android restent en `-O3`.
  [Détail](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10) · [Gains PGO des paquets de bureau](../PERFORMANCE.md#pgo-et-lto-des-paquets-de-bureau)

## 2026-12-10 — Tests BLiTTER de Cyprian versionnés, photos comprises

- **Licence** : Cyprian a confirmé que ses tests BLiTTER STE et les photos de son STE réel
  sont sous licence libre, redistribution sans modification et avec attribution. Les trois
  archives d'origine (`BLIT_TST.zip`, `BLiT_R1.zip`, `BLiT_H6a4h.zip`, octets inchangés)
  entrent dans `disks/etalons/cyprian/`, avec leur `README.txt` (auteur, source, empreintes,
  licence) ; attribution au README. Aucun paquet ne les embarque.
- **Banc** : `run_cyprian_blitter.py` les lit dans ce dossier, sans téléchargement ; une
  archive absente ou altérée y est un échec, plus un « non exécuté ». La CI, qui les sautait
  faute d'archives, les exécute désormais. L'item du TODO qui attendait l'accord est clos.

## 2026-12-10 — Interpréteur du DSP étudié, PGO entraîné sur le Falcon

- **Constat** : le DSP coûte environ 57 cycles par instruction, sans calage ; le temps est
  dans le nombre d'instructions de l'interpréteur. Trois pistes sur ses boucles d'attente
  (`jclr #n,x:HSR,*`, 18,6 % des instructions) éliminées, gain nul ou négatif ; le cache
  de la prochaine date de la matrice gardé (−0,8 % de cycles).
- **Compilation guidée par profil** : le parcours d'entraînement des paquets Pi
  (`pgo_train.sh`) n'avait aucune charge TT ni Falcon ; il compte désormais les bureaux TT
  et Falcon et trois démos Falcon versionnées (18 charges publiques), et le profil du DSP
  est exigé. Mesuré avec clang sur Apple Silicon, PGO + LTO : −26 % de cycles sur
  Sonolumineszenz, −25 % sur Beams (hors entraînement), −22 à −28 % sur ST, STE, TT et
  Falcon ; avec l'ancien parcours, −7 % et −2 %. Empreintes d'état identiques partout ;
  tests BLiTTER de Cyprian exacts au pixel sur ce binaire.
  [Détail](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10)

## 2026-12-10 — Rattrapage du DSP allégé, état inchangé

- **Constat** : sur Sonolumineszenz, 32 millions de rattrapages du DSP pour 1 500 trames,
  7,7 instructions DSP chacun : le 68030 interroge le port hôte en boucle. Le coût fixe d'un
  appel pesait autant que l'interpréteur.
- **Changements** : index d'adresse pour la table MMIO (le port hôte du DSP en était la
  dernière ligne) ; date DSP sans division ; instantanés de boucle d'attente hors de la pile ;
  avance du PC, boucles DO et test d'interruption en ligne dans le cas courant.
- **Mesure** : −7,5 % d'instructions sur Sonolumineszenz, −5,5 % sur Lockup, −3,9 % sur
  Beams, −0,8 % sur Electric Night (remesuré, voir plus haut) ; empreintes d'état identiques sur huit charges, ST et TT compris.
  [Détail](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10)

## 2026-12-10 — Sonolumineszenz au GUI : ralentissements mesurés

- **Signalement** : rares ralentissements de la démo dans le GUI, sur le MacBook Air M1 de
  l'auteur, un jour de forte charge hôte (charge 8 à 11).
- **Mesure** (sous un build parallèle, charge ~5) : ×1,84 du temps réel au pire passage au
  headless, médiane 8,1 ms par trame ; aucun trou du son en 15 000 trames au GUI. La démo
  seule tient le temps réel ; le rattrapage du DSP56001 fait près de la moitié de
  l'émulation. Aucun code modifié. [Recette et profil](../PERFORMANCE.md#8-dsp56001--coût-hôte-du-rattrapage-et-de-linterpréteur-sonolumineszenz-2026-12-10) · [Signalement et passes sous charge](PERFORMANCE_SONOLUMINESZENZ_2026-12.md)

## 2026-12-10 — Tests BLiTTER de Cyprian : six sur six au pixel, bloquants de release

- **Défaut** : sur les tests de Cyprian (exxosforum t=79, 2019-2022), bandes du blitter et
  barres du CPU sortaient décalées : `BLiT_H6a4f` à 18 870 px d'Hatari, barres rouges 60 px à
  droite de la photo de son STE réel ; `BLIT_H6A` 74 836 px, pente fausse ; `BLiT_H6a4h`
  18 704 px ; `BLT_STE2` 24 197 px. Le timing émulé était juste (tranches de 63 écritures,
  période de 520 cycles, comme Hatari) : le défaut était dans le rendu.
- **Causes** (`Shifter::recordColorWrite`) : l'écriture palette du blitter était datée au début
  de son accès, celle du CPU au milieu, et `applyShifterBusAlignment` lisait chaque alternance
  comme une attente de 2 cycles propagée au reste de la trame ; un blit HOG lancé juste après un
  MULU de 62 cycles commence hors de la grille de 4 cycles, et la même propagation décalait de
  4 px toutes les rangées suivantes de `BLT_STE2`.
- **Correctif** : milieu d'accès pour les deux maîtres ; accès du blitter hors grille daté au
  milieu du créneau suivant, sans rien propager (l'horloge live du CPU était déjà juste).
- **Preuve** : [A] photos du STE réel de Cyprian (`BLIT_TST.zip`). `BLiT_H6a4f` : barres à
  −184,4/+72,1 px du centre des chiffres, NeoST −185,8/+71,0 ; `BLT_STE2` : rangées 6-15 à
  +7,9 px, NeoST +8 (12 avant le second correctif) ; `BLIT_H6A` : 1,62 période de bandes sous la
  rangée du haut, NeoST 1,58 (3,1 avant). Cinq tests à 0 px d'Hatari `36a8acf0` ; `BLT_STE2` à
  139 px, sur une ligne où la photo donne raison à NeoST (`HATARI_DIVERGENCES.md`).
  Texte d'origine de l'entrée refermée de `docs/HATARI_DIVERGENCES.md` § 2 (Vidéo) :
  - **Dates des écritures palette du blitter** · moyenne · 2026-12-10 — `recordColorWrite` datait
    l'écriture du blitter au début de son accès, celle du CPU au milieu ; `applyShifterBusAlignment`
    en faisait une attente propagée, +4 cycles par alternance (`BLiT_H6a4f` : 18 870 px d'Hatari,
    barres rouges 60 px à droite de la photo du STE réel). Milieu d'accès pour les deux, et accès du
    blitter hors grille de 4 cycles daté au créneau suivant sans propagation : cinq tests de
    Cyprian à 0 px d'Hatari, `BLT_STE2` à 139 px (écart voulu ci-dessus). [A] photos de Cyprian ;
    [D] `cycles.c:173,182 @ 36a8acf0`.
- **Banc** `tools/run_cyprian_blitter.py` : archives du forum jamais versionnées, cache
  `disks/cyprian/` rempli par `--fetch` (SHA-256 vérifié), références au pixel dans
  `tests/reference/cyprian/` (`hardware` ×4, `hatari` ×2), paliers fast (EmuTOS 256 FR) et full
  (TOS 1.62 UK) ; cache absent → étape NON EXÉCUTÉE. Bloquant de release (`docs/RELEASE.md`).
  [Cas tranché](../CASE_STUDIES.md) · [Catalogue](../TEST_SOFTWARE.md)

## 2026-12-09 — Falcon030 : blitter et 68030, Beams passe le tunnel vert

- **Défaut** : Beams (tSCc 2005) tournait une minute, puis la scène suivante, un tunnel
  vert rempli ligne à ligne par des blits HOG, sortait en lignes brouillées et la démo
  mourait (TOS 4.04 et EmuTOS 512 Ko). Hatari `36a8acf0` y enchaîne le tunnel.
- **Cause** : le crédit de recouvrement CPU/blitter (`blitterOverlap`, port du 68000 CE
  d’Hatari, [D] `blitter.c:1711 @ 36a8acf0`) ne tombe qu’au premier accès au bus, signalé
  par les crochets `willAccessBus`/`didAccessBus` de Moira, émis pour le 68000 seul. Sur
  le 68030, l’horloge restait figée toute la durée d’un blit, écritures d’E/S comprises :
  le blit suivant, daté à +6 cycles, partait après que le CPU eut réécrit source,
  destination et compteurs pour les lignes suivantes (blits de 2 à 13 lignes).
- **Correctif** (`Cpu68k.cpp`) : chaque cycle physique du 68030, du port hôte du DSP et du
  68040 de la carte appelle les deux moitiés des crochets : le premier accès au bus suit la
  fin du blit ([B] MC68030 UM 3e éd. § 7.7, un maître à la fois). Les instructions servies
  par les caches continuent pendant le blit ([B] § 7.5.3 le dit de HALT ; étendu au bus
  cédé, [F]). Le partage
  non-hog du Falcon compte désormais les accès du 68030 ([F], le COMBEL n’a pas de
  document ; avant, une tranche ne reprenait qu’à une réécriture de BUSY).
- **Preuve** : avant, 89 452 écritures de registres sur un blit en attente en 70 trames ;
  après, Y = 1 sur les 159 496 blits de 400 trames, puis tunnel, faisceaux, « the pyramids
  of ibm » et visage jusqu’à la trame 10 200. Empreintes du tunnel et des faisceaux
  ajoutées au cas `beams` de `run_falcon_demos.py` ; garde `neost-selftest`
  `testFalconBlitterCpu030` (quatre blits enchaînés par la boucle de Beams).
  [Cas tranché](../CASE_STUDIES.md)

## 2026-12-09 — VBL du Falcon au VBB, format d’état v91

- Signalé dans le GUI : le titre de Sonolumineszenz 1.2 défilait par saccades et Electric
  Night montrait ses objets 3D et ses remerciements à moitié dessinés.
- Cause : la VBL du Falcon tombait au début de la trame, 64 cycles après le rechargement du
  compteur vidéo depuis la base. Une base écrite par la VBL attendait donc une trame de
  plus que le défilement fin et LOF, latchés à chaque ligne. Sonolumineszenz reculait de
  16 pixels une trame sur 16 ; Electric Night montrait une image sur trois prise dans le
  tampon en cours de dessin (199 trames isolées sur 600).
- La VBL tombe désormais au début de la première ligne où le compteur vertical atteint
  VBB, avant le repli où la base est relue ([D] Falcon_MiSTer `03d7ec28`, [B] spécification
  Falcon de 1992 § 4.2, [C] code des deux démos) ; au début de la trame si le champ n'atteint
  pas VBB. Ligne 307 sur 313 en RGB 50 Hz sous TOS. Après : 798 trames sur 799 à +1 pixel
  dans Sonolumineszenz, aucune trame isolée dans Electric Night. Hatari (`36a8acf0`) rend
  l'image d'un bloc avant sa VBL et ne montre aucun des deux défauts.
- Reste [F] : une trame sur 850 du titre de Sonolumineszenz, quand la routine de musique
  du Timer A retarde la VBL au-delà du repli. Le cas complet est dans
  [`docs/CASE_STUDIES.md`](../CASE_STUDIES.md).
- Le format d’état passe à **v91** (`Machine::vblDone_`).

## 2026-12-09 — Moira amont `8668f3d8`, format d’état v90

- Dirk W. Hoffmann a fusionné les PR #61 et #62 : les deux correctifs du 68040
  et de la MMU écrits pour Linux/m68k (écriture fautive qui termine l’instruction,
  opérande à cheval sur deux pages) sont désormais amont. Les patches locaux
  correspondants sont retirés, ainsi que le correctif du bit `ci` posé le matin
  même pour la CI : la version amont initialise `ci` correctement.
- Par rapport à la copie locale, l’amont ne prend le chemin « à cheval » qu’à une
  vraie frontière de page (et non à chaque bloc de 256 octets), découpe l’accès en
  cycles mot et octet, prend le défaut à la frontière d’instruction suivante et
  garde une trace en attente (bit CT). Le TT et le Falcon retrouvent à l’identique
  les empreintes d’avant les patches locaux.
- Le format d’état passe à **v90** : les écritures gardées du 68040 entrent dans
  l’état. Linux/m68k démarre toujours jusqu’au SSH sur les trois machines.

## 2026-12-09 — Modèles en un clic, résolution de démarrage du Falcon

- **Menu des modèles** (barre d'outils du GUI, sous *File*, et page web) : 520 ST,
  1040 ST, Mega ST, 520 STE, 1040 STE, Mega STE, TT030, Falcon 030, Falcon 040 (68040 à 32 MHz).
  Le bouton porte le nom court ; le menu ouvert ajoute la configuration de chaque modèle.
  Un choix pose le modèle, la ST-RAM, la RAM rapide, le processeur du Falcon et le
  moniteur livré, prend la ROM d'origine du modèle dans `roms/` (EmuTOS de sa taille ou
  TOS Atari qui le démarre ; EmuTOS 512 Ko seul pour le 68040), puis reconstruit et
  relance la machine. Table unique dans le cœur (`core/MachinePresets`), lue par le GUI,
  par la page web (exports `neost_preset_*`, `?profile=ID` développé au démarrage) et par
  le selftest. La page web gère le Falcon à 68040 (`?falconcpu=`, `?mhz=`, RAM rapide).
- **Résolution de démarrage du Falcon** (page Screen) : liste des modes réels du moniteur
  choisi, d'après le dialogue d'EmuTOS ([C] `desk/deskrez.c` @ 05285e51), options PAL et
  overscan sur RGB/TV. Le mot Vsetmode va dans la NVRAM, comme *Set Video*, puis reset.
  Vérifié dans le GUI piloté : 640 × 480 en 256 couleurs (VGA), 768 × 480 en 256 couleurs
  PAL overscan (RGB).
- **Coprocesseurs tels que livrés** : 68882 de série sur le TT030 ([B] Field Service
  Manual rév. B § 2.2.2), FPU dans le 68040 du Falcon 040, support vide sur le Mega STE
  ([E]) et le Falcon030 ([B] Service Guide C303062-001 § 1.0-1.1), aucune FPU sur les ST
  et STE ; DSP56001 de série sur le Falcon. Le menu les affiche ; un Falcon030 dont le
  support est peuplé n'est plus reconnu comme le modèle d'usine. Page web : `?fpu=1`.
- **TOS, moniteur et résolution de chaque modèle** : le modèle démarre sur son TOS d'Atari
  d'origine s'il est dans `roms/` (1.04 pour les ST, 1.62 pour les STE, 2.06 pour le Mega
  STE, 3.06 pour le TT, 4.04 pour le Falcon ; pays de la ROM courante), sinon sur l'EmuTOS
  de sa taille (`pickTosForPreset`, selftest sur un inventaire calqué sur `roms/`). Le
  Falcon reçoit 640 × 480 en 16 couleurs dans sa NVRAM (`$001A`), écrit après la
  reconstruction puis repris par un reset à chaud ; page web `?vmode=`, `neost_boot_rom`
  pour le menu ROM. Sous TOS 4.04, le bureau sans `NEWDESK.INF` revient en ST basse ([C],
  `docs/FALCON_BRINGUP.md`) ; EmuTOS et les programmes du dossier AUTO suivent la NVRAM.
- **TT030 et Falcon030 ne sont plus expérimentaux** (décision de l'auteur) : mention
  retirée du GUI, de la page web, de l'APK, du headless et de la doc ; ils peuvent figurer
  dans le README et les notes de version.
- **README réécrit** pour le visiteur : essai dans le navigateur, paquets, compilation en
  trois commandes, une table par famille de machines, ce que livrent les paquets 0.7.2
  et ce que seules les sources actuelles contiennent.
- La rangée « Presets » de la fenêtre Configuration cède la place au menu des modèles.
- TODO : cinq chantiers proposés en tête, et l'item « Kit de mesure pour les possesseurs
  de TT, Falcon et Mega STE ».
- Bancs : `check_web_jspi.mjs --only profiles` (liste tirée du cœur, `?profile=falcon040`
  démarré avec 64 Mo de RAM rapide, choix du 520 ST) ; selftest de la table.

## 2026-12-09 — Linux/m68k sur Falcon030, Falcon à 68040 et TT030

Linux 7.3 démarre en mode graphique sur les trois profils, jusqu'au shell BusyBox, avec
des mémoires de machines réelles : Falcon030 de série (14 Mio), 68040 à 32 MHz avec 64 Mio
de FastRAM, TT030 à 10 + 16 Mio. Le dossier versionné `linux/` porte ataboot, le noyau
allégé d'Hatari, une initramfs BusyBox et leurs sources ; `tools/run_linux.py` lance le
GUI sur une configuration isolée ou vérifie les trois machines en headless. Le GUI gagne
`--auto PRG`, comme le headless. Deux constats : le noyau Debian générique ne tient pas
dans 14 Mio, et ataboot doit allouer en ST-RAM sur le 68040 (`prgflags` = 0). Détail :
`linux/README.md`.

- **SSH dans l'Atari** :
  - `run_linux.py MACHINE --net` démarre depuis un disque IDE (Falcon) ou SCSI (TT), avec
    l'EtherNEC et le NAT de NeoST.
  - Dropbear écoute sur 127.0.0.1:2222.
  - `run_linux.py ssh 'COMMANDE'` exécute une commande en root dans l'Atari.
  - `all --net --check` vérifie le SSH sur les trois machines.
  - Le noyau gagne `CONFIG_ATARI_ETHERNEC`.
- **ataboot corrigé pour le cache** : `cpusha bc` avant de couper les caches sur 68040 et
  68060 (correctif amont mikrosk/m68kboot `c6408a2e`), posé à taille égale dans le binaire
  Debian par `linux/src/ataboot/patch_ataboot.py`.
- **Deux défauts du 68040 de Moira, trouvés par Linux** :
  1. une écriture fautive relançait l'instruction après la réécriture faite par le noyau
     (relogement appliqué deux fois par `ld.so`, SIGSEGV) ;
  2. un accès non aligné à cheval sur deux pages lisait la seconde partie dans la mauvaise
     page physique (le 68030 compris).

  Correctifs et preuves dans `extern/moira/NEOST_VENDOR.md`. Le banc
  `tools/run_falcon040.py` exige désormais PC = instruction pour une lecture fautive et PC =
  instruction suivante pour une écriture fautive.

Détail des deux défauts du 68040, texte d'origine retiré de `linux/README.md` puis de
`docs/FALCON_BRINGUP.md` § « Falcon à 68040 générique » (liste des écarts gardés) :

- Linux a révélé deux défauts du 68040 de Moira, corrigés le 2026-12-09
  (`extern/moira/NEOST_VENDOR.md`) :
  1. Une écriture fautive relançait l'instruction après que le noyau avait déjà fait la
     réécriture. `ld.so` relogeait ainsi deux fois un pointeur (`add.l d1,4(a0)` sur une
     page copiée à la première écriture), d'où un SIGSEGV dans tout programme dynamique.
     [B] M68040 UM § 8.4.6 ; [D] Hatari `gencpu.c:2531-2540`.
  2. Un accès non aligné à cheval sur deux pages lisait la seconde partie dans la page
     physique voisine. `ld.so` lisait ainsi un bourrage `e_ident` faux (`tst.l 13(a2)`
     entre deux pages de pile). Le 68030 de Moira partageait ce défaut.
  Méthode : la même exécution de `ld.so`, tracée sur le 030 puis sur le 040 avec
  `norandmaps`, comparée ligne à ligne jusqu'à la première divergence.
- **PC empilé d'une faute d'écriture : corrigé le 2026-12-09.** Moira empilait l'instruction
  fautive et la relançait après `RTE`. Avec un gestionnaire conforme, qui complète WB3, une
  instruction lecture-modification-écriture était donc appliquée deux fois. Linux/m68k l'a
  montré : `ld.so` relogeait un pointeur deux fois (`add.l d1,4(a0)` sur une page copiée à
  la première écriture), d'où un SIGSEGV dans tout programme dynamique (`linux/README.md`).
  L'écriture fautive est désormais tenue en attente et l'instruction se termine.
  [B] M68040UM p. 8-24 (« Next Instruction ») et § 8.4.6.7 ; [D] Hatari `gencpu.c:2531-2540`.
- **Accès non aligné à cheval sur deux pages : corrigé le 2026-12-09.** La seconde partie
  était lue dans la page physique voisine ; elle est maintenant traduite, avec le bit MA du
  SSW si elle fait défaut (§ 8.4.6.2). Les cycles sont des cycles octet [F].

## 2026-12-08 — Fenêtre Keyboard : dix touches de fonction, vraie disposition du ST

- **Défaut** : la fenêtre *Devices → Keyboard* posait ses zones cliquables sur une image
  (`pic/Black_Keyboard_AtariST.jpeg`) qui n’était pas un clavier de ST. Elle ne montrait
  que **huit** touches de fonction, libellées F1-F6, F9, F10 : F7 (`$41`) et F8 (`$42`)
  étaient inatteignables, et la septième touche, à la place de F7, envoyait F9. Help et
  Undo y étaient à gauche des chiffres, Esc dans le bloc curseur ; « \ » (`$2B`) et la
  touche ISO (`$60`) manquaient ; la légende « Control » envoyait Shift gauche, « Space »
  à droite de la barre un second espace, « Num Lock / × ÷ » les touches `( ) / *`.
- **Correction** : le clavier est dessiné depuis une table (`src/gui/StKeyboardLayout`),
  dans la disposition du 520/1040 ST : dix touches de fonction, Esc avant les chiffres,
  Help et Undo au-dessus du bloc curseur, Control à gauche de A, Caps Lock à droite de la
  barre d’espace, pavé à parenthèses. Les 95 touches de la matrice y sont, une fois
  chacune. Légendes américaines ; le TOS chargé décide du caractère tapé.
- **Sources** : [C] EmuTOS `bios/ikbd.c` et `bios/keyb_us.h` @ `65582fa6` ; [D] Hatari
  `src/sdl/keymap.c` @ `36a8acf0` ; [C] ordre de balayage de la ROM du HD6301
  (`src/io/Ikbd.cpp`). [E] La géométrie reprend celle du clavier virtuel libretro.
- **Vérifié correct, inchangé** : clavier hôte (`src/gui/StKeys.cpp`, F1-F10 =
  `$3B`-`$44`), pages clavier de la borne et d’Android (F1-F8 seulement, par choix),
  `--keys` du headless (`!@#$%` = F1-F5), cœur libretro (liaisons et clavier virtuel).
- **Test** : `tests/stkeyboard_layout_logic.cpp` (`neost-selftest`) confronte la table à
  la matrice de l’IKBD, à la table américaine d’EmuTOS et à l’ordre F1 … F10.
- La photo et `src/gui/StbImage.cpp`, qui ne servait qu’à la décoder, sont retirés ; les
  paquets ne copient plus `pic/`.

## 2026-12-08 — Sept modèles d’imprimantes Epson

L’imprimante se choisit maintenant parmi sept modèles 9 aiguilles : FX-80, RX-80, JX-80,
LX-800, EX-800, LX-810 et ActionPrinter 2000 (`--printer-model`, liste *Model* de la
fenêtre *Printer*, clé `printer_model=`). Chaque modèle n’accepte que les commandes de sa
colonne du tableau des commandes d’Epson ([B] « ESC/P Reference Manual », p. T-22 à T-37),
relevée par `tools/escp_model_table.py` et non recopiée à la main. Conséquence visible :
l’FX-80 de 1983 ignore `ESC !`, `ESC $` et `ESC \`, qu’elle acceptait à tort la veille ;
un pilote qui les emploie veut une EX-800.

Nouveau : ruban de couleur de la JX-80 et de l’EX-800 (`ESC r`, feuilles PNG en couleur),
qualité courrier (`ESC x`, rendu [F]), taquets `ESC D`, marge du bas `ESC N`, espacement
`ESC SP`, sauts `ESC e/f` de la RX-80. Le manuel se contredit en trois endroits, corrigés
et notés [F]. Aucune ROM d’imprimante n’est utilisée : NeoST interprète le flux ESC/P.
Au passage, le build Windows de la fenêtre de l’imprimante est réparé
(`GL_CLAMP_TO_EDGE` absent de l’en-tête GL de MinGW).

Juges : 135 contrôles dans `neost-selftest`, et `tools/run_printer.py` imprime une page en
couleur sur une JX-80 à travers le BIOS d’EmuTOS.

## 2026-12-08 — Imprimante Epson FX-80

- NeoST a une imprimante : une Epson FX-80 sur le port parallèle. Les octets
  imprimés sont interprétés en ESC/P 9 aiguilles et chaque feuille devient une
  image PNG. Fenêtre *Printer* du menu Devices (branchement, compteurs, aperçu
  de la feuille, bouton d’éjection), option `--printer-fx80` ; en headless,
  `--printer-pages DIR`.
- Texte en 10 et 12 cpi, condensé, large, gras, italique, souligné, exposant
  et indice ; images de 60 à 240 points par pouce. Les caractères sont une
  matrice 5 × 7 générique, pas la police de la ROM de l’imprimante.
- Le port parallèle signale une imprimante prête dès qu’elle est branchée.
  Avant, EmuTOS attendait sans fin et rien ne sortait, y compris vers la
  capture brute `--printer`.

## 2026-12-08 — Harnais de fuzz des périphériques, version de l’APK Android

- `neost-fuzz-devices` (palier `fast`) rejoue sous graine fixe les deux harnais
  de la chasse : feuilles `.cue` et commandes du lecteur de CD, accès à l’USB
  du NetUSBee.
- L’APK Android annonçait la version 0.6 depuis quatre releases. Elle suit
  maintenant celle du projet, et `tools/check_release.py` le vérifie.
- `tools/fetch_etalons.py` borne ce qu’il télécharge, comme `fetch_disk.py`.
- Option `--no-config` du GUI : réglages d’usine, `neost.cfg` ni lu ni écrit.
  Les bancs du GUI l’utilisent ; le test de démarrage montait le dossier
  GEMDOS personnel de la machine.

## 2026-12-08 — Moira amont `6fe85982`, format d’état v89

- Le cœur suit le master de Dirk W. Hoffmann : ATC du 68040 à 16 ensembles de
  4 voies, traduction d’un succès d’ATC en ligne, et timing de CHK du 68010.
  Le 68000 et le 68030 ne changent pas.
- Le format d’état passe à **v89** : les ATC du 68040 portent deux compteurs
  de remplacement à la place du bit d’historique de chaque entrée. Un état
  v88 se reprend avec le binaire qui l’a créé.

## 2026-12-08 — Onglets conservés à travers le plein écran

- Au retour du plein écran, chaque groupe d’onglets retrouve la fenêtre qui
  était devant. La carte de chaleur rangée en onglet avec l’écran du ST
  passait devant lui, ou était ressortie de son groupe. Banc :
  `tools/run_fullscreen_tabs.py`.

## 2026-12-08 — Chasse à seize agents : puces du Falcon et du TT, libretro, interface, livraison

- DSP56001 : un `WAIT` placé sous un `REP`, interruption déjà armée, gelait
  l’émulateur. Trois mots de programme DSP suffisaient.
- SCC du TT : avec l’horloge TCCLK la plus lente, la sauvegarde d’état était
  refusée et la durée d’un caractère débordait 64 bits.
- IDE du Falcon : un état pris à la montée de DRQ d’un `WRITE MULTIPLE` se
  recharge. Un état forgé à longueur impaire n’écrit plus hors du tampon.
- États forgés : l’horloge interne du SSI du DSP et celle du Crossbar sont
  bornées au chargement.
- Disquettes STX : au-delà du 256e champ ID d’une piste, le secteur n’est plus
  confondu avec un autre.
- NAT : un datagramme UDP sortant d’un port publié sur 127.0.0.1 n’est plus
  perdu.
- Cœur libretro : la reprise d’un état d’avant un redémarrage automatique ne
  plante plus quand le contenu ne se recharge pas.
- Interface : l’éditeur de NVRAM suit la NVRAM vivante et n’écrit que les
  octets modifiés. Une image de disque dur ne se monte plus sur deux unités,
  ni sur l’ID SCSI du lecteur de CD. L’explorateur de bitmaps borne sa
  largeur à 4096 pixels.
- Livraison : le contrôle du plancher macOS du paquet acceptait tout plancher
  supérieur à 11.0, soit l’inverse de son but. Un numéro de version sauté
  doit être nommé au CHANGELOG. Seul le job de publication peut écrire dans
  le dépôt. GLFW et SDL2 sont vérifiés par commit. Les unités systemd de la
  borne suivent `NEOST_PREFIX`.

## 2026-12-08 — Lanceurs et rapatriement des documents sous le bash de macOS

- `./run.sh` et `./setup.sh` s’arrêtaient sous le bash 3.2 de macOS en locale
  UTF-8 : « $TARGET… » y est lu comme une variable au nom prolongé par le
  premier octet de « … », non définie. `./run.sh` sans argument échouait aussi
  sur son tableau d’arguments vide, comme `packaging/android/build_apk.sh`
  sans `JAVA_HOME`.
- Les deux lanceurs compilent avec autant de tâches que de cœurs. « -j » sans
  valeur lançait toutes les compilations à la fois.
- `tools/setup_silicon_refs.sh` télécharge chaque document dans un fichier
  temporaire, vérifié avant de prendre son nom. Un transfert coupé ne bloque
  plus les relances, et un site tombé n’empêche plus les documents suivants.

## 2026-12-08 — Scripts shell de mesure, de restauration et d’installation

- `tools/spec512_flicker_check.sh` ne rend plus « 0 flicker » quand la mesure
  n’a pas eu lieu (ROM ou disque absent, émulateur en échec, aucune capture)
  et sort en code 1 quand il en voit. Le comptage passe par
  `tools/ppm_flicker.py` : ImageMagick 7 rend « 21845 (21845) », que le script
  lisait comme une absence de flicker.
- `tools/beamsync_diff.sh` écrit ses traces dans un dossier neuf. Un échec de
  NeoST ou de Hatari ne laisse plus afficher les traces de la course
  précédente. Les chemins absolus sont acceptés.
- `tools/private_assets.sh unpack` refuse une archive dont un membre sort des
  chemins privés attendus, ou qui contient des liens. Elle était extraite
  telle quelle à la racine du dépôt.
- `tools/setup_hatari.sh` met de côté (`git stash`) l’arbre instrumenté quand
  l’épingle a changé : le checkout échouait à chaque relance.
  `tools/setup_devkits.sh` reprend un clone resté sans commit.

## 2026-12-08 — Aides réseau et lecteur d’AppImage face à des entrées forgées

- `tools/net_localdns.py` et `tools/net_gateway80.py` écoutent toujours sur
  toutes les interfaces (contrainte de macOS pour un port inférieur à 1024),
  mais ne servent plus que la boucle locale, d’où arrive le NAT. Le résolveur
  ne répond plus à un paquet qui est déjà une réponse, et refuse les
  questions tronquées ou compressées. La passerelle borne l’en-tête à 64 Ko,
  sert 64 connexions à la fois et refuse un `Host` qui désigne la machine
  elle-même. Les deux acceptent un port en argument.
- `tools/appimage_ls.py` borne chaque bloc de métadonnées décompressé à
  8 Kio et signale une table des répertoires hors du fichier.

## 2026-12-08 — Téléchargement de disquettes face à un serveur hostile

- `tools/fetch_disk.py` ne remplace plus un fichier du dossier visé : une
  image homonyme reçoit un suffixe, et deux homonymes d’une même archive sont
  gardés tous les deux. La réponse est bornée à 64 Mo et chaque image à 8 Mo,
  taille réelle comprise. Une page d’erreur n’est plus enregistrée comme
  disquette. Seuls les liens http et https sont suivis.
- `tools/fetch_etalons.py` ne renomme que le fichier qui vient d’être
  téléchargé. Il prenait la première image du dossier, donc parfois un autre
  étalon.

## 2026-12-08 — Entrées hostiles : feuilles .cue, archives, modem et anneau MIDI

- Une feuille `.cue` est refusée quand l’index 1 d’une piste tombe après sa
  fin, même avec un `POSTGAP`. Les numéros de piste, d’index, de session et
  les positions `mm:ss:ff` n’acceptent que des chiffres. Un fichier de plus de
  2^32 secteurs ne donne plus un disque de quelques blocs.
- Une archive de disquettes de plus de 1 Go, ou qui n’est pas un fichier, est
  refusée avant d’être lue en mémoire.
- Modem Hayes : numéroter pendant qu’un appel entrant sonne rejette
  l’appelant. `RING` n’arrive plus dans le flux de l’appel sortant et `ATS0`
  ne ferme plus l’appel établi. Au plus quatre numérotations abandonnées
  restent en vol. L’écoute des appels entrants ne peut plus attendre dans
  `accept`.
- Anneau MIDI : un datagramme UDP vide n’arrête plus la collecte de la trame.
  Fermer l’anneau jette les octets reçus qui attendaient encore.
- Le palier `fast` refusait de démarrer : sept étapes ajoutées le jour même
  manquaient au registre `tools/fast_guards.json`. Elles y sont inscrites.
- Banc libretro : le cas `playlist_short_buffers` compare le chemin rendu par
  le cœur en tant que chemin. Sous Windows, les séparateurs différaient de
  ceux du banc et le job `libretro-windows` échouait.

## 2026-12-08 — WAV et transport MIDI hôtes

- Les sons de lecteur respectent les longueurs RIFF et refusent les blocs
  tronqués et les trames PCM incomplètes. Le rééchantillonnage conserve les
  sons plus courts qu’un échantillon de sortie.
- Le MTC garde le premier Start après un reset ou un retour arrière. Un
  changement de cadence repart de la position courante.
- Un appareil MIDI renommé conserve sa connexion si son identifiant et sa
  référence sont stables. Un doublon d’identifiant ne prend pas un autre
  appareil du même nom. Un SysEx trop long est rejeté en entier, avec reprise
  du décodage au message suivant.

## 2026-12-08 — Plein écran web et lecture des fichiers hôtes

- Le canevas WebAssembly suit la résolution émulée en plein écran et conserve
  le ratio de l’image, y compris dans le repli immersif.
- Les symboles de débogage acceptent le BOM UTF-8 et les commentaires en ligne.
  Le désassemblage affiche le premier alias déclaré pour chaque adresse.
- Les scripts joystick acceptent le BOM UTF-8 et les espaces dans les groupes.
  Un script invalide ne laisse plus de préfixe jouable.
- Une disquette gzip peut prendre le nom de l’archive si son nom interne a
  une extension obsolète. Le cache ne présente plus les dossiers à la place
  des disquettes. Les index d’empreintes TSV acceptent les fins de ligne CRLF.

## 2026-12-08 — Catalogues de disquettes et métadonnées

- CompDisks reconnaît la signature UTF-8. Il refuse un reste après l’objet
  JSON, les échappements invalides, les paires UTF-16 incomplètes ou
  incohérentes et les champs sans valeur. Un rechargement d’index local
  qui échoue préserve les titres déjà chargés.
- Le démarrage automatique se fonde sur un catalogue FAT12 suffisamment
  complet pour établir le choix. Une lecture manquante dans la racine
  invalide le catalogue. Si le choix dépend des sous-dossiers, un secteur
  manquant, une chaîne cyclique ou un cluster défectueux écartent le
  lancement automatique.

## 2026-12-08 — Cas limites de la souris, de l’audio et du retour arrière

- La souris conserve sa fraction de déplacement après une mesure non finie et
  borne les grands deltas. Un relâchement reste transmis si la géométrie
  disparaît entre l’appui et le relâchement. Une projection CRT non finie est
  écartée avant la conversion en coordonnées Atari.
- L’amorçage audio tient compte de la taille du premier bloc, dans la limite de
  l’anneau. Les sons du lecteur reconnaissent les échantillons de déplacement ou
  de démarrage installés seuls. Le bruit du moteur monte et descend en 10 ms
  à la fréquence audio négociée.
- Le retour arrière passe à la capture précédente même avec une capture par
  trame. Il signale la fin de l’historique et vide celui-ci dès qu’un média
  incompatible est présent à une frontière de trame.

## 2026-12-08 — Configurations et profils de session

- Un profil mémorise les cibles SCSI et les lecteurs CD absents, ainsi que
  la sortie ligne par défaut. Les anciens profils MIDI remplacent leurs
  listes au rappel, comme les profils du format courant.
- Le lecteur de configuration reconnaît le BOM UTF-8. Les nombres mal
  formés reprennent leurs valeurs par défaut. Une date RTC incomplète ou
  hors plage est refusée sans modifier la date déjà lue.
- Le rejeu headless distingue une disquette omise d'un lecteur déclaré
  vide. Les débranchements de lecteurs CD et de cibles SCSI d'un profil
  remplacent aussi les choix précédents.

## 2026-12-08 — Verdicts des outils de mesure

- Les outils de capture refusent les PPM à plusieurs images et les PNG
  incomplets ou dont le CRC est invalide. En mode `full`, deux captures de
  mêmes dimensions se comparent pixel par pixel à leur résolution native.
- La comparaison MIDI refuse les journaux dont les cycles reculent ou dont
  l'horloge est nulle. Elle respecte la fin du statut courant après un message
  système, refuse les pistes SMF tronquées et signale les pistes indépendantes
  du format 2. La pédale est comparée pendant la tenue des dernières notes.
- Une capture audio avec un CPU arrêté échoue. Une enveloppe constante ou
  une durée commune insuffisante donne un verdict non concluant, sans score
  de corrélation artificiel.

## 2026-12-08 — Recettes et captures headless

- Une commande accepte plusieurs `--reset-at` et plusieurs `--dump-at`.
  Chaque export mémoire garde sa trame et son fichier. Un export manqué
  fait échouer la commande, même si les autres ont abouti.
- Les options de début de capture et de banc d'état exigent leur mode associé.
  Les listes de scancodes et de vues refusent les entrées vides, comme les
  scripts souris vides. `--desk-mode` accepte les préfixes hexadécimaux usuels.
- Une trace envoyée sur stdout ne se mélange plus aux vues, aux empreintes,
  aux sondes ou au classement des accès. Sur TT, les captures de Serial 2
  et de Modem 2 séparent les deux canaux du SCC.

## 2026-12-08 — Cas limites du frontend libretro

- Disc Control écarte les entrées sans image et les CD quand aucun lecteur CD
  n'est installé. Le tiroir édité avance à l’image suivante et l’autre tiroir
  perd sa sélection si elle désignait l’image supprimée. Les requêtes de chemin
  et de libellé signalent un tampon trop court.
- Un nom de disquette relatif trouve les images voisines dans le dossier
  courant. Le raccourci de changement peut insérer l'unique disquette de la
  liste depuis un tiroir vide.
- Une requête de géométrie et de cadence conserve la cadence annoncée après un
  changement de fréquence en jeu. Les boutons de souris tenus sont
  rééchantillonnés après une réinitialisation de l'IKBD.
- Le lecteur de codes de triche accepte les espaces autour de `?`, `:` et `=`.

## 2026-12-07 — Médias, sorties et états libretro

- Une option monte la disquette suivante de la série dans le lecteur B libre
  lorsque le joueur insère une disquette dans A.
- Compteurs de performance facultatifs dans l'aide et dans l'image, avec
  mesures distinctes des appels affichés et masqués.
- L'aide du cœur libretro ouvre une page Disc Control à la manette, avec
  les tiroirs A/B, les libellés M3U, les CD et la reprise de la sélection.
- Les témoins A et B peuvent s'afficher dans l'image pour distinguer moteur,
  lectures, écritures et état des tiroirs.
- Les modes d'affichage TV PAL et NTSC se choisissent indépendamment de la
  cadence émulée. La largeur CRT se corrige à chaud de 80 à 120 % dans les
  modes moniteur et TV, avec le cadrage adaptatif.
- L'entrée et la sortie MIDI de RetroArch se règlent indépendamment. Le bouclage
  interne relie le MIDI OUT et le MIDI IN de l'Atari et isole les prises du frontend.
- Le lecteur A peut être débranché via les options libretro ou une liste M3U.
  Si seul B reste branché, la disquette sélectionnée au chargement va dans B
  et Disc Control peut le piloter.
- Le cœur libretro expose les quatre états de réveil GLUE/MMU du ST et du
  Mega ST. Une liste M3U peut fixer la phase. En mode aléatoire, le chargement
  d'un état reprend la phase enregistrée.
- Une liste M3U peut déclarer le modèle Atari, la ST-RAM et la TT-RAM de la
  partie. Le menu Système propose aussi 8 Mio de TT-RAM.
- La croix et les deux sticks des quatre manettes se règlent séparément, depuis
  les options ou les profils par jeu. Ils peuvent piloter le joystick, la souris,
  les flèches, les positions WASD et le pavé numérique.
- Les sensibilités de la souris physique et des manettes se règlent séparément.
  Le stick souris dispose de sa propre zone morte et d'une réponse radiale
  optionnelle. Les boutons de précision et de vitesse agissent sur leur manette.
- Le cœur double les pixels en basse et moyenne résolution ST sur demande.
  Le cadrage propose deux hauteurs fixes et une marge de bordure qui s'ouvre
  davantage lors des effets d'overscan.
- Les redémarrages à chaud et à froid sont assignables aux deux manettes. Le
  cœur peut redémarrer à froid après un arrêt fatal du processeur, une fois ou
  à chaque arrêt. Le délai se conserve dans les états.
- Le cœur libretro sélectionne un lecteur simple ou double face pour chaque
  lecteur. La protection en écriture peut viser un lecteur ou suivre une
  disquette déclarée dans une liste M3U.
- Une cartouche installée ou déclarée dans une liste M3U peut accompagner les
  images disque. Le cœur expose le MC68881 du Mega STE et trois tailles de
  ST-RAM supplémentaires déjà prises en charge par le bus.
- Le clavier virtuel peut afficher les légendes d'une autre ROM TOS intégrée
  ou installée, avec les scancodes physiques de l'Atari.
- Le cœur libretro ajoute deux filtres de sortie audio, le cadrage en pixels
  carrés ou en 4:3 fixe, et les temporisations du clavier virtuel configurables.
- Une disquette FAT12 de sauvegarde de 720 Kio par jeu peut être créée depuis
  les options et insérée dans Disc Control. L'image est conservée entre sessions.
- Le clavier et la souris hôte peuvent être désactivés séparément. Le débit
  audio de sortie propose sept valeurs entre 11,025 et 96 kHz.
- Le WD1772 recalcule le CRC sur les octets faibles lus en IPF et CTR. `READ TRACK`
  restitue les variations des cellules faibles explicites de l'IPF. Les courtes
  zones faibles CT Raw sont reconnues dans les champs de données au CRC erroné.
- Le WD1772 rejoue jusqu'à cinq tours CTR par piste, avec leurs transitions,
  leur cadence et leurs variations de CRC. La reprise conserve le tour de la
  commande en cours. Un calque d'écriture sectoriel suit les ID correspondants.
- Le décodeur natif CT Raw ouvre les disquettes `.ctr`, y compris dans les
  archives, et rejoue le premier tour avec sa densité. La reprise d'état et
  la lecture par DMA sont testées. Un succès local a été déclenché par rcheevos.
- EmuTOS est embarqué pour les six profils. La ROM externe conserve la priorité
  en sélection automatique lorsqu'elle convient à la machine.
- Disc Control peut piloter le lecteur B à chaud et les états gardent ses deux
  positions. Le clavier virtuel à frappe unique est assignable à un bouton.
- Un bouton assignable bascule la cible de Disc Control entre A et B. Deux
  emplacements de stockage permanent acceptent les images et un dossier GEMDOS
  dans `system/neost/harddisks/`, avec protection configurable des écritures.
- Le build libretro produit un paquet Android ARM64 pour RetroArch 64 bits.
  L'émulateur Android 16 a chargé le module et rejoué un état avec un frontend de test.
- Les listes M3U/M3U8 acceptent les directives de démarrage de hatariB. NeoST ouvre
  les ZST, les marqueurs GEMDOS et les extensions historiques des disques et cartouches.
  Le reset à chaud et le firmware partagé `system/tos.img` sont accessibles.
- Le calcul de la borne d'état compte les octets sans les copier ni calculer les CRC.
  Le frontend reçoit l'annonce de compatibilité des succès avec la carte mémoire.
- Les archives ZIP et 7z acceptent les disques durs et les CD avec leurs pistes. Les listes
  M3U conservent les libellés des CD. Disc Control éjecte le support sur SCSI et ATAPI.
- Audio In du Falcon est sélectionnable à chaud. Le cœur accepte les rappels audio par
  échantillon et les frontends vidéo RGB565 ou 0RGB1555.
- Les écritures de disque dur restent propres à chaque cible. Un état s'écrit dans le
  tampon du frontend avec le même format.

**Banc libretro : détecteur de bureau** — résumé du défaut du banc, retiré de `docs/LIBRETRO.md` ; les
tableaux complets sont dans [LIBRETRO_MESURES_2026-12.md](LIBRETRO_MESURES_2026-12.md).

Les lignes hatariB au bureau sont historiques. Le détecteur incluait la barre
d'état et s'arrêtait sur un fond de démarrage uni. Le chargement direct de
`CHUCHU.TOS` depuis C: est propre à NeoST dans ce banc. Le relevé hatariB
a enregistré des temps malgré l'expiration de l'attente de l'écran du jeu.

Avec la barre d'état activée, l'ancien détecteur indique 280 appels et la
première fenêtre de 200 trames mesure 0,630 ms. La capture montre le fond
uni du démarrage avec la barre d'état. Plus tard, le bureau visible donne
environ 1,04 ms. Le détecteur ignore désormais le huitième inférieur de
l'image dans le test de couleur et dans la comparaison de stabilité.

## 2026-12-06 — Moira amont `b0c0c0f7`

- Les PR #59 et #60 intègrent les corrections NeoST sur les accès RMC et le RTE
  du 68030. Le RTE termine désormais l'instruction reprise dans le même pas.
  Le format d'état v88 est conservé.

## 2026-12-06 — Touches partagées entre entrées libretro

- Une manette, le clavier physique et le clavier virtuel peuvent tenir la même
  touche Atari. La touche reste active jusqu'au dernier relâchement, y compris au
  changement de mode clavier et après une reprise d'état avec une source encore active.

## 2026-12-06 — Sauvegarde de la configuration et des profils

- `neost.cfg` et les profils utilisent le remplacement atomique de NeoST. Chaque
  écriture a son propre temporaire et conserve les liens symboliques et les droits du fichier.
  Une configuration existante qui ne peut être écrite provoque un message d'erreur.
- La sonde de démarrage réserve son propre temporaire. Un chargement de profil
  applique les réglages une fois le fichier lu en entier.

## 2026-12-06 — Changement de CD sur TT et Falcon

- Une image CD refusée au branchement conserve le disque dur ou le lecteur en place.
- Une éjection ou un remplacement pendant un transfert signale CHECK CONDITION à
  l'invité. Le 5380 termine la phase de données et l'ATAPI annule son bloc différé.
  Un état ATAPI peut aussi être pris entre le dernier bloc impair et le statut.

## 2026-12-06 — RAM rapide du Falcon à 68040 et gros fichiers GEMDOS

- **Falcon à 68040** : effacement de la RAM rapide au démarrage à froid, retrait de la
  RAM rapide en quittant le profil et remise en route avec le processeur et la fréquence
  configurés si un chargement d'état et son retour arrière échouent.
- **GEMDOS hôte** : `Fread` ne confond plus 4 Gio restants avec une fin de fichier.
  `Fseek` rend `ERANGE` avant tout déplacement qui dépasserait la position maximale
  représentable par un résultat signé sur 32 bits.

## 2026-12-05 — TT030 et Falcon030 hors du bureau : état au 2026-12-05

Histoire datée retirée de `TODO.md` (texte d'origine).

- la cadence sur un téléphone, un Pi et sous Windows : le 68030 coûte 4 à 9 fois un ST au headless (`run_perfbench.py --budget` : TT EmuTOS ×1,1 du temps réel, Falcon ×1,5 à ×1,8 sur un Mac chargé ; profil et points chauds restants dans [PERFORMANCE.md § 7](../PERFORMANCE.md#7-le-68030-du-tt-et-du-falcon-2026-12-04)) ; la page web tient à peu près le temps réel dans Chrome sur ce Mac. Jamais lancés sur un appareil Android réel, un Pi ou Windows ;
- le disque dur (SCSI 0 du TT, IDE maître du Falcon), le CD-ROM (SCSI ID 6) et la TT-RAM ont leur page DRIVES et leur réglage ROM sur Android, leurs contrôles sur la page web (2026-12-04 ; TT-RAM jusqu'à 1 024 Mio sur Android comme le GUI depuis le 2026-12-05, 256 Mio sur la page web tant qu'un état sauvegardé n'y a pas été mesuré au-delà, grammaire `parseTtRamMiB`) : l'APK n'a pas été reconstruit ni lancé avec ce code (vérifié par `-fsyntax-only` du NDK et le selftest ; le 2026-12-05, pas de JDK 17 sur ce Mac et son téléchargement refusé) ; la page web passe le scénario `drives` de `check_web_jspi.mjs` (MEMFS libéré des disques remplacés, refusés ou éjectés depuis le 2026-12-05), sans pilote réel ni image de disque dur formatée ;

## 2026-12-05 — Falcon030 à 68040 générique, expérimental

`--falcon-cpu 68040|68lc040` (et `falcon_cpu=` de `neost.cfg`) pose un 68040 nu à la place du
68030, comme `--cpulevel 4` d'Hatari. **Ni Afterburner040 ni CT60** : aucun registre, aucune ROM,
aucun minutage de carte réelle ([guide](../FALCON_BRINGUP.md#falcon-à-68040-générique)).

- **Processeur et bus** : 68040 ou 68LC040 de Moira, horloge fixe de 16 MHz (32 sur demande) ;
  DSACK 32 bits partout ([B] M68040UM/AD Rév. 1 § 7.2 p. 7-3), la « carte » découpe vers le bus
  de 16 bits du Falcon, durées [F]. Prédicats de modèle (`cpu32`, `is040`) au lieu des tests du
  68030 dans l'adaptateur.
- **Mémoire** : espace de 32 bits (`Bus::wide32`), RAM rapide en `$01000000` (`--tt-ram`),
  carte mère aussi en `$FFxxxxxx`, erreur de bus ailleurs ([D] Hatari, [B] guide CT60).
- **Exceptions, MMU, FPU** : trame d'access error `$7` reprise par relance, fautes de page
  reprises, FSIN au vecteur 11. Aucun patch de Moira. Caches absents, écrits en [F].
- **État v88** : processeur, fréquence, taille de la RAM
  rapide, MMU 040 et FPU. Un état du Falcon à 68030 garde ses octets de configuration.
- **Mesures** : EmuTOS 512k atteint le bureau, `_CPU` = 40, jarre à cookies identique à celle
  d'Hatari ; TOS 4.04 s'arrête sur son premier `PMOVE` (non patché). `--arch-hash-every`
  identiques à la base `d8c74e9e` sur le Falcon et le TT (TOS et EmuTOS) et sur ST, STE et
  Mega STE. Juge : `tools/run_falcon040.py` (palier complet).

## 2026-12-05 — SSI du DSP56001 (suite) ; le son DMA du STE s'arrête sur RESET

- **Voies gauche et droite de Lockup et Hmmm** : pas de bascule en cours de morceau. Les deux
  démos sont muettes jusqu'à 44,02 s (Lockup) et 40,24 s (Hmmm) : c'est le départ de leur
  musique. Leur programme DSP pose TIE et TE alors que TDE vaut 1 depuis le reset, sans écrire
  TX d'avance (17 démos du corpus sur 28 font de même). Demande en niveau ([B] UM 1990
  § 11.3.2.2.14 p. 11-81, § 11.3.7.3.1 p. 11-122) : le premier mot part au premier créneau de
  la trame, la voie gauche ([B] Toolkit Sound.1 « L R L R », Hardware.29 : la synchro marque
  le premier mot). L'ancien modèle le décalait d'un créneau. Hatari ([D] @ 36a8acf0, son de
  Hmmm enregistré) s'accorde avec le nouveau : bilan G/D 1591/847 contre 1591/806 ; Lockup y
  est muet. L'échange entre ancien et nouveau binaire reste constant sur toute la musique
  (corrélation croisée 0,996 à 1,000 par fenêtres de 10 s) : aucun mot perdu ni doublé.
  Selftest `testSsiStereoOrder` (crossbar_logic).
- **Son DMA du STE et instruction RESET** : la lecture s'arrête. Le schéma STe C300780-001 f. 1
  met la broche RESET du 68000 sur XRESET, que le GST MCU reçoit (f. 4) ; la netlist ST-4081,
  relue en image (f. 9, 7, 1), fait de PORB une copie de la broche. SNDON, le contrôle, le
  début, les deux étages de la fin et le compteur tombent (f. 13, 14, 17). NeoST gardait PLAY,
  REPEAT et la fin latchée depuis le 2026-11-12, sans titre à l'appui. Mega STE inchangé, [F]
  (schéma rév. 2 : broche RESET du 68000 non suivie jusqu'à XRESET). Étalon `dmasnd_poll` OK.
  Retirés de `docs/HATARI_DIVERGENCES.md` § 5 — l'entrée du 2026-11-12, redite de « Son DMA coupé par
  l'instruction RESET (STE) », et la phrase d'histoire de cette dernière (texte d'origine) :
  - **RESET sur STE et son DMA** · voulu [B] · basse · 2026-11-12 — NeoST suit la netlist ST-4081
    (f. 13, 14, 17) : début, fin, compteur et contrôle à 0, lecture arrêtée (`DmaSound::resbReset`).
    Hatari (customreset) ne touche pas au son DMA.
  - Phrase d'histoire : « Jusqu'au 2026-12-05, NeoST gardait PLAY, REPEAT et la fin latchée (lecture de PORB
    comme mise sous tension). »
- **[F] du SSI relus au manuel** ([B] UM 1990, ch. 11.3, figures comprises) : RE est pris au
  début du mot (§ 11.3.2.2.13 p. 11-80 : effacé pendant la réception, le mot finit et passe
  dans RX ; le Crossbar signale chaque début de mot en flux continu) ; à la demande, un
  créneau sans donnée n'émet rien (§ 11.3.7.4.1 p. 11-127/128, fig. 11-81 (a) : transmission
  « data driven », sous-alimentation impossible ; NeoST réémettait TX) ; après un créneau TSR,
  la sous-alimentation réémet TX (§ 11.3.2.3.5 « still present in the TX », § 11.3.2.3.13) :
  [F] et sonde retirés. Restent [F], sondés : RE en handshake (horloge gatée, début non daté),
  à la demande sous la synchro de la matrice (hors manuel), accès intercalé dans la séquence
  d'effacement (`dsp.ssi_clear_sequence_interrupted`, nouvelle), RE posé en cours de mot : le
  mot passe, comme avant (`dsp.ssi_re_set_mid_word`) ; le prendre au début aussi bloquait
  Chaos A.D. sur l'écran « intel » à la trame 6000 (bascules isolées : seule celle-ci
  rétablit l'empreinte). Format d'état **v86**.
- **SSI : reset individuel et horloge interne** ([B] UM § 11.3.5 p. 11-88, tableaux 11-8 et
  11-9, § 11.3.2.2.5-6) : sans broche du SSI dans PCC (bits 3-8), le SSI ne transfère rien ;
  avec SCKD = 1 et la matrice débranchée (`dsptristate`, [B] Toolkit Hardware.28), le DSP
  cadence lui-même ses mots (fosc / (4 × (7 PSR + 1) × (PM + 1)) par bit, WL bits, DC + 1
  mots, synchro interne par SCD2). Aucun titre du corpus ne pose SCKD ; tous déclarent leurs
  broches avant d'émettre (corpus rejoué, sonde temporaire). Format d'état **v87**.

## 2026-12-05 — DSP56001 : erreurs du SSI d'après le manuel, rustine d'Hatari retirée

NeoST avait recopié, commentaire compris, une rustine d'Hatari dans le SSI du DSP
(`dsp_core.c:767` @ 36a8acf0 : « hack: DATA_E is replaced by DATA for now, else there's no
sound ») : le vecteur avec exception n'était jamais pris, ROE et TUE jamais posés, RX écrasé.
Historique Hatari : émission en 2009 (8a0d2212, « Willie's adventure works again »),
réception en 2009 (a345e248), commentaire en 2021 (c4fb6dff). Willie's Adventure n'est pas
dans les médias.

- **Modèle** ([B] DSP56000/DSP56001 User's Manual 1990, SHA-256 036102ba…, § 11.3.2.3.5-8
  p. 11-82/83, § 11.3.2.2.12-15 p. 11-80/81, § 11.3.6 p. 11-92/93, § 11.3.7.4 p. 11-127,
  § 8.2.5 p. 8-19/8-20) : débordement ROE (le mot est perdu, RX garde le mot non lu),
  sous-alimentation TUE (mot précédent réémis ; jamais à la demande), vecteurs P:$000E et
  P:$0012, effacement par SSISR puis RX ou TX/TSR, demandes d'interruption en niveau, TE = 0
  et RE = 0 sans transfert (Hatari pose TDE à chaque créneau, et RDF avec RX = 0).
- **La physique derrière la rustine** : la demande en niveau. Sans elle, le premier créneau
  après TE trouve TDE à 1 (reset) : sous-alimentation, vecteur P:$0012, plus de son. Avec
  elle, TIE posé interrompt tout de suite et TX est plein avant le créneau 0. Contre-épreuve
  (binaire de sonde : TUE modélisé, demande levée au créneau seulement, comme Hatari) : 20 des
  28 démos Falcon du corpus prennent le vecteur P:$0012, Obnoxious, Enrage, Whirl et Chaos A.D.
  finissent sur un écran uni, Beams, Plasma50 et Bound4 changent d'image.
- **Logiciel réel** : aucune démo du corpus ne pose TUE ; ROE une fois en scrutation (Beams,
  In2ition, Joy, SV2019, sans effet). Hmmm et Lockup écrivent leur premier mot au créneau 0 :
  voies gauche et droite permutées par rapport à avant (Lockup : corrélation 1,0000 entre la
  voie droite d'avant et la gauche d'après ; Hmmm 0,98-0,99 ; RMS par voie inchangé, aucune
  saturation) ; Sono identique à l'échantillon. Hmmm, trame 4200 : l'étoile tourne avec un
  temps de décalage, empreinte relevée à nouveau.
- **Bancs** : `testSsiErrors` (dsp56001_logic, 17 vérifications en échec sur l'ancien code) ;
  deux cas du Crossbar corrigés (boucle d'attente en $5D au lieu de $5B, glissade dans la RAM
  externe ; routine de réception plus longue qu'un mot qui lisait RX à la fin).
- **Son DMA du STE, « Brace »** : début, fin et compteur remis à 0 au reset à chaud, repris
  d'Hatari sans grade, sont sourcés : schéma STe C300780-001 f. 1 et 4 (bouton → 555 →
  XRESET → broche RESET du GST MCU), netlist ST-4081 f. 9, 7, 1 (PORB ne dérive que de RESB et
  ITESTB). Cette lecture contredit `DmaSound::resbReset` pour l'instruction RESET : TODO § 3.4.
- Le format d'état passe à **v85** (drapeaux des séquences d'effacement, créneau TSR en cours).

Texte d'origine de l'entrée [DSP14] de `docs/HATARI_DIVERGENCES.md` § 17 (réduite sur place à la règle,
à sa source [B] et à la ligne d'Hatari) :

- **[DSP14] Erreurs et demandes du SSI** · [B] UM § 11.3.2.3.5-8 p. 11-82/83, § 11.3.2.2.12-15
  p. 11-80/81, § 11.3.6 p. 11-92/93, § 8.2.5 p. 8-19/8-20 — haute · 2026-12-05. ROE (mot perdu,
  RX gardé) et TUE (mot précédent réémis) posés, vecteurs avec exception P:$000E/P:$0012,
  effacement par SSISR puis RX ou TX/TSR, demandes en NIVEAU (TIE/RIE avec TDE/RDF déjà posé),
  TE = 0 ou RE = 0 sans transfert (`Dsp56001.cpp`, `ssiIrq`, `dsp_core_ssi_Receive_SC0/SCK`).
  Hatari `dsp_core.c:767-771` et `861-865` @ 36a8acf0 lève toujours le vecteur sans exception
  (« hack: DATA_E is replaced by DATA for now, else there's no sound », commit c4fb6dff ;
  émission depuis 8a0d2212, 2009, « Willie's adventure works again » ; réception depuis
  a345e248), ne pose ni ROE ni TUE, écrase RX, ne lève la demande d'émission qu'au créneau.
  NeoST recopiait cette rustine avec son commentaire jusqu'au 2026-12-05. La physique qu'elle
  imitait : sans demande en niveau, le premier créneau après TE trouve TDE à 1 (reset), donc
  une sous-alimentation, le vecteur P:$0012 et plus de son (contre-épreuve : 20 des 28 démos
  Falcon du corpus le prennent, quatre finissent sur un écran uni). Avec la demande en niveau, aucune
  démo du corpus ne pose TUE ; Hmmm et Lockup émettent leur premier mot au créneau 0 (voie
  gauche). Hatari donne le même sens sur Hmmm (son enregistré, 2026-12-05), mais par hasard de
  phase : il ne réarme pas l'attente de trame au front de TE (`dsp_core.c:909-910` @ 36a8acf0)
  et lève sa demande au créneau qui suit l'écriture de CRB, quel qu'il soit
  ([guide](../FALCON_BRINGUP.md#dsp56001-dans-la-machine)).

## 2026-12-05 — Closure (Sync) : logos nets sur STE, Mega STE et STF en état de réveil 2

Sur STE, Mega STE et STF en WS2, le petit logo SYNC sortait dédoublé et le grand logo
X-DISTING en lanières ; Hatari les affiche nets par deux rustines à opcode.

- **La ligne** : sur ces machines la démo trace son logo par `hi@0 · 50 Hz@8 · lo@16 · 60 Hz@376`
  (WS2 : décalée de 4), la ligne plein écran sans stabilisateur que décrit son auteur (Troed,
  STNICCC 2015, diapo 18). La haute tenue 16 cycles stabilise le Shifter ; NeoST la recopiait
  comme un retrait gauche simple, un mot de source de trop.
- **Correction** : reconnue par sa seule fenêtre de cycles (`HI_STAB`, sans test du PC). STF :
  recopie du stab moyen, comme Hatari. STE et Mega STE : source −4 octets, décalage −7, valeurs du
  banc au pixel fx68k + GSTMCU + Shifter corrigé d'une avance de 2 à 4 cycles, mesurée sur la ligne
  plein écran classique. `NEOST_HISTAB=0` pour l'A/B.
- **Étalons** : `closure_ws2` (hatari, 0 px contre Hatari ws2) et `closure_ste` (snapshot :
  Hatari décale l'image d'un pixel, [F]). 45 étalons de garde inchangés sous chaque hypothèse.
- **[F] au TODO** (« Closure : ligne stabilisée en haute résolution ») : pixel du STE, fenêtre,
  géométrie WS2 (« depending on Shifter state » selon l'auteur), défaut rapporté sur un vrai
  1040 STe. → `docs/CLOSURE_CHANTIER.md` § Cycle 8

## 2026-12-05 — La doc du pilotage externe s'appelle « mode serveur »

`docs/OPENDST.md` devient [`docs/SERVER.md`](../SERVER.md) : c'est le mode `--server` du
headless qui sert aux clients extérieurs (serveur MCP, harnais de test), et le document
s'ouvre sur lui. Les clients d'exemple `tools/opendst*.py` deviennent `tools/drive.py`,
`drive_memdiff.py`, `drive_explore.py` et `drive_oracle.py` ; OpenDST n'est plus cité que
comme leur origine historique. Liens et commentaires mis à jour ; aucun changement de
comportement ni de protocole.

## 2026-12-05 — TT030 : le schéma C301762-001 relu tranche deux câblages

Feuilles du schéma TT030/32 C301762-001 (cartouche du 7 mai 1990, SHA-256 e9c28f0e…)
relues sur image, à partir du relevé du jour.

- **SCC, voie B** : /RTxCB = TCCLK (sortie du Timer C du MFP-TT), /TRxCB = BCLK 2,4576 MHz
  ([B] f. 9 et 6), au lieu de l'inverse lu au manuel matériel § III.3. TOS 3.06 ne départage
  pas (Rsconf ne règle que le BRG sur PCLK, [C] $E02CFE, $E031E4) ; le pilote Linux/m68k
  `atari_SCC.c` ([C], linux-2.2.26) ne rend ses débits qu'avec le câblage du schéma. Le BRG
  suit la période du Timer C (`brgSourceDiv`, état v84) ; un Timer C arrêté coupe l'horloge.
- **Haut-parleur interne** : PA6 du PSG à **1** le coupe. IOA6 → XSPKON ([B] f. 3), XSPKON
  sur les deux entrées de U306B (74LS02, inverseur) → base de Q802, pied de l'étage
  push-pull ([B] f. 8) ; [C] TOS 3.06 pose PA6 = 0 à la remise à zéro ($E000BA) et ne le
  relève jamais. Le manuel matériel p. 25 (« 0 disables ») est écarté, comme au Falcon.
- **Consignés [F], comportement inchangé** (code et TODO) : double entrée des IRQ du SCC et
  des MFP dans le SCU (SIR5/SIR6 et BIR5/BIR6 par XIRQ5/XIRQ6, f. 6) ; filtre MF4-100 du son
  DMA cadencé par FCLK (f. 8) ; GPIP3 du MFP-ST = CLKDIR du PAL U702 (f. 3, 7) ; octroi du bus
  aux DMAC rééchantillonné par les reprises ECO 1322 (CLK16) et 1323 (CLK2, U309-8), dessin
  CA400961 rév. K.
- **Citations** : la « rév. G » du schéma, citée 22 fois, n'a pas de support (la case REV
  porte un seul caractère, lu « 1 ») ; partout « C301762-001, cartouche du 7 mai 1990,
  SHA-256 e9c28f0e… ». Montées en [B] ou corrigées après relecture des feuilles : CLK8 sort
  du MCU (br. 87), pas de TTVIDEO ; connecteur JB01B (pas J801B) ; XCIIN de l'interface VME
  par U611A/U701B, pas par un PAL ; polarité du SINT (inverseurs U907B/C, [C] TOS 3.06
  $E005A6) ; même BCLK et même phase pour les deux MFP (déjà le cas du modèle) ; TBI = ODE ;
  68882 sur CLK32 par W101 et DIP 7 du lecteur 2 Mo (dessin CA400961 rév. K) ; quartz du
  RTC sur X1 et reprise « RTC FIX » ; IRQ des ACIA sur IO4 seule ; CLK16F br. 16 (lecture
  incertaine) ; CLK16G de la carte TT-RAM. `setup_silicon_refs.sh` épingle le jeu à deux
  pages ajoutées ([E] pour ces pages), le dessin CA400961 rév. K et les reprises.
- Bancs verts sur le binaire final : selftest (1 580 ; les nouveaux contrôles échouent sur
  l'ancien code : 13), `run_tt_boot.py` uk, de, medium, low, high, hd et emutos, SCSI, série
  (Serial 1, Serial 2, Modem 2), LAN, sondes TT, Falcon 4.04, son du Falcon,
  `run_bus030_bench.py` (Entracte 16 792), palier full (hatari 47, rtl 7, snapshot 15 ;
  USB4TOS et diagnostic Mega STE sautés, médias absents). Non rejoués : `run_os_judges.py`
  (médias absents), Hatari, `run_libretro.py`.

## 2026-12-05 — Chasse aux défauts de la passe Falcon/MFP : corrections

Vingt et un constats d'une relecture contradictoire de `main..r7-obnox`, chacun revérifié.

- **Étalons** : `run_etalons.py --oracle` et `--oracle-check` écartent un étalon à changement
  de disquette (`disk_at`), que `hatari_oracle.sh` ne sait pas rejouer, en le disant ;
  `--oracle` compare alors NeoST à la référence commise sans l'écraser. `--disk-ro` dès
  qu'une image est montée ; l'image manquante est nommée (aussi dans `cpu_swap_gate.py`).
- **MFP** : la fin de comptage d'un décompte engagé à l'arrêt est datée du front du décompte
  (`timerDueSub_`), plus de l'écriture ; sondes `NEOST_F` sur la recharge à 01 et sur la
  retombée de TAI/TBI, dont le décompte engagé reste perdu ([F], MC68901 § 5.1.2).
- **U44** : le relevé JEDEC de la puce (`U44.JED`) décodé donne HACK = /XMFPINT · /XIACK ·
  /XIEO_MFP ; l'ordre MFP puis DSP est confirmé, le [F] de polarité tombe. Relevé JEDEC de
  puce = [C] ; listings reconstruits par R. Czuba = [D] (REFERENCE_LADDER).
- **FDC du Falcon** : reste de la conversion FCCLK → bus porté d'un événement à l'autre
  (6 250 octets = un tour, état v83) ; délais hors transfert en HD : [F], au TODO.
- **Quartz « auto »** d'un Falcon NTSC : 32,215905 MHz (U65), et non celui du STF.
- **PSG du Falcon** sur CLK2 = 2,000 MHz : grille de 250 000 Hz (sortie et ADC), écart voulu
  avec Hatari (FS11).
- Docs et citations : GPIP3 à la reprise, ponts U46/U47 ([F] de numérotation et de
  polarité), `scc.c:58` et `scc.c:60,1004-1006`, TODO de ST Connexion ;
  `Dsp56001::hreqSignalled` retiré.
- Bancs verts sur le binaire final : selftest (1 579), boot TOS 4.04 et 4.02, DSP, son, vidéo
  complète (42/42), états `--quick`, IDE, SCSI, CD-ROM, TT uk, série du TT,
  `run_bus030_bench.py` (Entracte 16 792), corpus de démos (aucune empreinte déplacée,
  Obnoxious comprise), palier full (hatari 47, rtl 7, snapshot 15 ; USB4TOS et diagnostic
  Mega STE sautés, médias absents). Non rejoués : `run_libretro.py`, Hatari, parcours de
  la collection privée.

## 2026-12-05 — Falcon : le schéma rév. L corrige GPIP3, l'IACK de niveau 6 et trois horloges

Feuilles du schéma C303007-001 rév. L (Service Guide C303062-001, p. PDF 155-168) relues sur
image, à partir du relevé du jour ; le tableau du SDMA (§ 2.1.6, p. PDF 30) lu sur l'image, son
OCR ayant perdu la ligne de CLK2.

- **GPIP3 ne suit plus la HREQ du DSP** : I3 du MFP = DSPINT, broche 22 du connecteur DSP J9,
  rappelée par R148 (f. 3, 9) ; la HREQ ne va qu'à XMFPINT (f. 14). [C] TOS 4.02/4.04 servent
  la HREQ par IVR ($3FC) et n'arment jamais GPIP3. Rien sur le port DSP : GPIP3 = 1, comme
  Hatari.
- **Niveau 6 : le MFP passe avant le DSP** : IEI du MC68901 à la masse (R146), IEO vers le GAL
  U44 qui produit HACK (f. 3, 13, 14) ; [B] MC68901 § 2.1.4.3-2.1.4.4. Hatari sert le DSP
  d'abord : écart voulu. [C] Le relevé JEDEC de U44 (`U44.JED`, décodé avec la table du GAL20V8)
  donne HACK = /XMFPINT · /XIACK · /XIEO_MFP et confirme l'ordre ; le listing de R. Czuba
  (`U44.LCR`, [D]) omettait la négation de IEOMFP. Les listings U62/U63/U68 passent de [C] à [D].
- **L'AJAX tourne à 8,000 MHz** (FCCLK du SDMA sur l'oscillateur U37, f. 7, 8, 14), et non au
  quartz vidéo du bus (8,021 MHz en PAL) : cycles du FDC convertis.
- **PCLK du SCC à 8,000 MHz** (CLK8 du SDMA, f. 10) ; Mega STE et TT inchangés. État v82.
- **PSG** : CLK2 = 32 MHz / 16 = 2,000 MHz est désormais [B] ; NeoST garde la grille du bus
  (+4,6 cents), ouvert au TODO. **`$FF8006`** : ponts U46 (et non « DIP U56 »), sens des bits
  0-3 selon le § 2.1.9 écrit, valeur de Hatari gardée [F].
- Grades montés sans changement de comportement : RTxC, TRxCB et TRxCA du SCC, `$FF9200`,
  masque 24 bits, STERM, U37 et U41, registres de l'IDE, IOA4/6/7 du PSG.
- Selftests : `dsp56001_logic` (GPIP3, ordre du niveau 6), `fdc_timing_logic`, `selftest_scc`
  et `selftest_logic` (PCLK) ; chacun échoue sur le code d'avant.
- Bancs verts sur le binaire final : boot TOS 4.04 et 4.02, DSP, son, vidéo `--quick`, états
  `--quick`, IDE, SCSI, CD-ROM, TT uk, série du TT, `run_bus030_bench.py` (Entracte 16 792,
  fenêtre 16 641-16 896), palier fast. Corpus de démos : seule `hmmm` trame 4200 a bougé,
  attribuée par bissection à l'AJAX à 8,000 MHz ; images d'avant et d'après comparées (même
  scène, objet à un autre angle), empreinte relevée à nouveau.

États antérieurs retirés des entrées [FS2], [FS5] et [FS10] de `docs/HATARI_DIVERGENCES.md` § 17
(socle du Falcon) :

- [FS2] GPIP3 : jusqu'au 2026-12-05, NeoST faisait suivre la HREQ à GPIP3 ; depuis, GPIP3 est constant à 1, même valeur que Hatari (`mfp.c:2000-2013` @ `36a8acf0`).
- [FS5] Horloge de l'AJAX : jusqu'au 2026-12-05, NeoST suivait le bus ; depuis, 8,000 MHz (oscillateur U37 / 4), 0,27 % d'écart avec Hatari sur les délais et le débit.
- [FS10] PCLK du SCC : depuis le 2026-12-05, 8,000 MHz (CLK8 du SDMA) ; débits du BRG sur PCLK plus bas de 0,27 % (PAL) qu'avant.

## 2026-12-05 — MFP : décompte engagé à l'arrêt ; ST Connexion débloqué, Obnoxious réduite

- **Punish Your Machine, écran ST Connexion** (F8 du menu HELP) : noir définitif, il s'affiche
  et égale Hatari au pixel. Sa routine de sauvegarde du MFP (`$4F50`) pulse Timer A (TACR=1 puis
  0 à 12 cycles) jusqu'à lire 01 ; chez NeoST l'arrêt annulait toujours le décompte. Correction
  `Mfp::storeStoppedCounter` (`tickLatched`) : un arrêt tombé entre le basculement du prescaler
  (div-ième front) et le décompte (front suivant) n'annule pas ce décompte, à 01 il recharge et
  produit la fin de comptage. [D] RTL MiSTery `atarist/mfp_timer.v:119,145-177,202 @ a00deb5` ;
  [B] MC68901 janv. 1984 § 5.1.1 pour la recharge ; [C] contrat de la routine ; [F] MiSTery laisse
  00 à 01. Les dates d'un timer qui court ne changent pas. Plage essayée : avance du premier
  décompte 0 → noir, 1, 2, div − 1 → l'écran ; la correction vaut la borne basse.
- **La règle d'arrêt d'Hatari reste refusée**, et le titre qu'il cite pour elle la contredit :
  avec un départ qui décompte, elle bloque ST Connexion (`docs/HATARI_DIVERGENCES.md`).
- **Obnoxious** : balayage sans lanceur (48 délais, 8 graines) : 15 gels sur 56 avant, 6 après
  (10,7 %). Hatari @ `36a8acf0` passe le cas fatal par sa règle refusée ; le 984 du DSP est une
  constante du programme DSP ; le lanceur du banc reste.
- **Accès au MFP du Falcon, chiffrés et non appliqués** : [B] schéma rév. A f. 2-3, [B] Service
  Guide C303062-001 § 2.1.5.4 et 2.1.8.2, [D] listings des GAL U63/U68 (R. Czuba 1997) : DSACK1
  = DTACK · AS retardé de deux fronts, sans registre ; cycle d'E/S de 4 horloges au moins
  (confirme le modèle) ; un accès MFP vaudrait ~5 à 12 horloges et non 12. Trois documents
  ajoutés à `tools/setup_silicon_refs.sh`.
- Étalon `punish_your_machine_stcnx` (`ref_kind` hatari) ; `run_etalons.py` apprend `disk_at`
  (changement de disquette daté). Selftest `mfp-pulse` : boucle de ST Connexion en puce nue.

## 2026-12-05 — Obnoxious tranchée, remise fiea du 68030, Audio In au banc, TT-RAM partout

- **Obnoxious (Inter) : une course de la démo, prouvée et chiffrée.** Elle écrit TDDR pendant
  que le Timer D de TOS compte encore (/4, TDDR = 2), puis l'arrête : si le compteur ne passe
  pas par 01 entre les deux écritures (21 cycles chez NeoST, période de 26,11), il reste à 1
  ou 2, l'interruption tombe en pleine initialisation du mixeur et celui-ci boucle sur une
  taille de bloc nulle ([B] MC68901 § 5.2.1-5.2.2 ; trace datée et désassemblage). Le quartz
  du MFP est libre face à l'oscillateur de 32,084988 MHz du 68030 et du VIDEL ([B] schéma
  Falcon rév. A, f. 1 et 3) : la phase change à chaque lancement. Balayage du départ sur 48
  trames : 9 lancements figés (18,8 %, 19,6 % attendus ; 10, soit 20,8 %, sur le binaire
  final, rejoué en relecture). L'explication précédente (dérive
  Timer D/VBL, 8 %) était fausse. Le banc lance la démo par un lanceur à 10 VBL, phase saine ;
  empreintes 3 600, 4 800, 6 000 (`docs/CASE_STUDIES.md`).
- **Remise du cache de données selon le tableau fiea** ([B] MC68030 UM § 11.6.2) : derrière
  un immédiat ou le second mot de l'instruction (ADDI…CMPI, BTST… `#,<ea>`, MULS.L, DIVS.L,
  CMP2), `#,(d16,An)`, `#.L,(An)` et `#.L,-(An)` ont une queue nulle et ne sont plus remis
  (patch Moira `fieaImm`). `(An)+` garde sa remise : tête 0, queue 1 au tableau fea (la
  relecture précédente avait pris la tête pour la queue). Entracte : 16 792 tours, inchangé.
- **Trame $B du 68030** : les images des étages sont lues par `mmu.peek`, sans entrée d'ATC,
  bit U ni cycle de bus (selftest « 68030 sous PMMU », cas 10).
- **Crossbar** : une lecture DMA qui démarre sur la liaison décalée (handshake vers le DSP à
  32 MHz) recommence comme la première ([C] Lockup, [B] Toolkit Hardware.29 ; [F] au-delà de
  la première lecture). Musique de Lockup identique à l'octet.
- **Audio In** : `cd_audio=audioin` relu et réécrit par `neost.cfg` et `--from-cfg`, entrée
  « Falcon Audio In (with the PSG) » dans la liste *CD audio* du GUI (vue au GUI réel) ;
  `run_cdrom.py` la juge (piste en phase : sinus quand l'ADC écoute le PSG, silence sur le micro).
- **TT-RAM jusqu'à 1 024 Mio sur Android, 256 Mio sur le web**, grammaire `parseTtRamMiB` de
  `neost.cfg` (`tt_fast_ram=`, `?ttram=`) ; `check_web_jspi.mjs` (drives, machines) tout vert.
  La page s'arrête à 256 Mio ([F]) : le tas wasm plafonne à 2 Gio et un état sauvegardé recopie
  toute la carte.
- **Juge NetBSD du TT** : invites relevées à l'écran, marges portées à 300 trames au moins
  (1 000 après la lecture du ramdisk) ; il tape toujours à dates fixes.
- **Banc des démos** : une capture à plus de 98 % d'une même couleur ne juge rien et fait
  échouer le titre ; R U Exp 3000 et 4200, Electric Night 6000, Papa 5400, Warum 3000 et
  Chaos A.D. 4200 remplacées. Empreintes relevées après comparaison des captures avant/après
  (mêmes scènes à d'autres instants, effet de la remise fiea) : Django 2400/3600, Electric
  3000, Yepyha 3000/4800, Enrage 6000, Lockup 3600/5400, Warum 6000, 124 Beers 4800, Stocasto
  3000/4800, Elegant Machinery 4800 ; in2ition 4800 (déjà différente à `c7b97226`) relevée
  après examen (bokeh entre deux titres). Machines 68000 : empreintes d'état identiques.

## 2026-12-05 — 68030 : opérandes, trames de faute, désassembleur, banc des cycles

- **Chaque opérande du 68030 compte pour lui-même.** Deux opérandes consécutifs en mémoire
  (CMPM `(An)+,(An)+`, MOVEM) passaient pour la suite d'un seul : 2 horloges de trop par
  opérande après le premier. Moira numérote ses transferts d'opérande (`operandSeq`, patch) et
  `bus030Cycle` ne prolonge un cycle que dans le même ([B] MC68030 UM § 7.2.3, § 11.6). La
  remise du cache de données ne vaut plus pour le format complet de l'extension, indirections
  comprises (queue 0, tableau § 11.6.1).
- **Trames de faute du 68030.** Un défaut sur les premiers mots de la cible de JSR, BSR, RTD
  ou d'un gestionnaire d'exception est pris après l'instruction ou l'exception (PC = cible,
  SR chargé, adresse de retour ou trame de l'exception sur la pile), comme pour RTE, RTS, JMP
  et Bcc. Une interruption dont le gestionnaire fautait reprenait avant sans lui. La trame $B
  porte toujours l'adresse de l'étage B (PC + 4 pour un défaut de donnée, 0 avant), FC + RC
  pour un mot fautif en PC + 2 ([B] UM § 8.2 p. 8-27 ; [C] NetBSD `Lbe4`, Linux
  `bus_error030`). Selftest « 68030 sous PMMU », cas 4 à 9.
- **Désassembleur et traces.** Le débogueur et `--trace` désassemblent l'adresse logique à
  travers la PMMU (sans effet de bord) ; `--regs030` ajoute USP, ISP, MSP, VBR, CACR, SFC,
  DFC, TC et MMUSR en fin de ligne, sans toucher au préfixe comparé à MAME.
- **Banc versionné** `tools/run_bus030_bench.py` : les boucles de `FALCON_BRINGUP.md` et
  `TT_BRINGUP.md` se rejouent, avec la boucle de calibrage d'Entracte forgée mot pour mot :
  16 792 tours sous TOS 4.04, 16 774 sous EmuTOS 512, dans la fenêtre du fer (16 641-16 896).
  `neost-headless` écrit la durée de la trame (« frame length »).
- **Attente des puces 68000 sur TT et Falcon** : le Service Guide (bus 68000 du COMBO, DTACK
  par U63) et le Field Service Manual (le MCU attend le DTACK du MFP) montrent que l'attente
  propre s'ajoute au cycle d'E/S ; sa durée reste [F] (commentaire seulement).
- **NetBSD et la disquette.** Cause instruite : le pilote relance READ SECTOR 1,29 ms après
  l'IRQ au Falcon (0,54 ms au TT), l'ID suivant arrive 0,9 ms après la fin des données au
  format de TOS ([C] EmuTOS `flopfmt`, Hatari idem) : un tour par secteur au Falcon, un secteur
  sur douze au TT. Le juge NetBSD du TT, en échec depuis 4e7be68e (touches tapées avant les
  invites), est recalé.
- Empreintes du corpus de démos relevées après comparaison des captures : mêmes scènes à
  d'autres instants, sauf Obnoxious, qui se fige désormais (course de la démo entre son
  Timer D et l'initialisation de son mixeur ; TODO). Machines 68000 : empreintes d'état
  identiques (ST, STE, Mega STE).

## 2026-12-05 — Falcon : registres verticaux du VIDEL, musique de Lockup, Audio In

- **Musique de Lockup (Mystic Bytes).** Le programme DSP de la démo, désassemblé, décode un
  flux IMA ADPCM reçu du DMA en handshake à 32 MHz. Son premier mot lu est la durée du morceau
  en ticks, `$582F` = `(w0 << 2) | (w1 >> 14)` du fichier ; NeoST livrait d'abord le mot 0
  brut, et chaque bloc commençait un mot trop tôt. Le décalage de deux bits vaut désormais
  pour tout mot de la liaison et le premier mot ne fait que remplir le registre ([C] code et
  données de la démo). 45-60 s : 11,4 % d'échantillons saturés et une composante continue de
  -4 100 à -5 000 avant (binaire `5bdd4d2d`), 0,0 % et ~0 après. `dsp_lockstep` (55 740 instructions contre Hatari) :
  aucun écart de registre, l'ALU du DSP n'y était pour rien.
- **VIDEL : registres verticaux comparés au compteur à chaque ligne** (VDB/VDE : ligne
  affichée, Timer B et compteur ; VBB/VBE : ligne effacée ; VFT : fin de trame) et HBE, HBB
  et LWD latchés à chaque ligne ([D] Falcon_MiSTer `03d7ec28` ; la spécification VIDEL A5 nomme les compteurs DE/Blank
  sans dater la prise d'effet).
  `paintBorders` ne repeint plus une trame sans bordure dont les lignes sont celles de la
  trame. Selftest `testVerticalLive`, cas « vscan » de `run_falcon_video.py`.
- **DSP56001** : un créneau du SSI désactivé par TSR arrive à la matrice à zéro ([B] UM
  § 11.3.2.3.13, STD tiré à la masse sur le schéma rév. A) ; les accès à Y:$FFC0-$FFFF
  paient les états d'attente des E/S externes (wio du BCR, [B] UM § 3.2.2).
- **Entrée « Audio In »** du Falcon, mêlée au PSG avant le codec ([B] Service Guide
  § 2.2.2.1), sur option : `--falcon-audio-in WAV`, `--cd-audio audioin`. Le schéma rév. A
  ne lui donne aucune broche (la broche 9 de la prise vidéo y est la sortie AUDIO) : le son
  du CD reste par défaut sur `line`.
- Corpus de démos : 36 empreintes inchangées ; Enrage 6000 (86 pixels de l'animation),
  Whirlpool 6000 (même transition, palette à une autre phase) et Lockup 5400 (même scène,
  cubes à un autre instant) relevées de nouveau après comparaison aux captures d'avant.
- État v81.

Banc `run_falcon_video.py`, comparaisons au binaire d'avant retirées de `docs/FALCON_BRINGUP.md`
§ « VIDEL » (2026-12-04 et 2026-12-05) :

- cas « HHT and VMD written mid-frame », le 2026-12-04 : rangée 41 sous EmuTOS 512 Kio et TOS 4.04, barres de 4 ; le binaire d’avant donne 51 et des barres de 8. Depuis le 2026-12-05, la ligne VMD, deux fois plus courte, s’efface de son HBB à sa fin : du noir dans la seconde moitié.
- cas « VDE, VBB, HBE and LWD written mid-frame », le 2026-12-05 sous EmuTOS 512 Kio et TOS 4.04 : 11 rangées de bordure, 7 rangées noires ; le binaire d’avant : aucune.
- mode `$00A2` RGB, ST basse : 44 + 320 + 56 (28 + 320 + 72 avant le terme du bit 8 de VCO).

## 2026-12-05 — Frontends du TT et du Falcon essayés pour de vrai

- **Vrai GUI, piloté par `--heat-at`** (configuration isolée) : fenêtre *Chips* du TT (SCC,
  SCSI, second MFP, SCU, NVRAM) et du Falcon (IDE, VIDEL, DSP56001 : pause, *Step DSP*,
  point d'arrêt posé d'un clic puis retiré, reprise) ; NVRAM du Falcon écrite sous TOS 4.04 :
  langue France → bureau en français au reset, mode `$001A` → démarrage en 640 × 480. Page
  Hard disks d'un TT dont une cartouche forgée verrouille le tiroir (PREVENT) : `.cue` refusée,
  éjection forcée, `.cue` insérée, liste *CD audio*. Page Memory : TT-RAM de 32 Mio sous TOS
  3.06 (« TT RAM 32768 KB », `ramtop` = `$03000000` dans la vue mémoire, qui lit aussi la
  TT-RAM à `$01000000`, comme l'explorateur de bitmaps).
- **TT-RAM jusqu'à 1 024 Mio partout** : `tt_ram=` de `neost.cfg` et `neost_tt_ram` de
  libretro acceptent, comme `--tt-ram`, tout multiple de 4 Mio jusqu'à 1 024 (une grammaire,
  `parseTtRamMiB`) ; la page Memory propose 512 et 1 024 Mio et garde un bouton pour une autre
  taille lue dans `neost.cfg`. La barre d'état du TT dit « 2 MB + 32 MB TT ».
- **TT-RAM de tiers vérifiée dans le vrai GUI (2026-12-05)** : clic *32 MB* puis *Apply and restart* sous TOS 3.06 UK, test mémoire « TT RAM 32768 KB », `ramtop` = `$03000000` dans la vue mémoire, barre d’état « 2 MB + 32 MB TT ».
- **Page web** : les fichiers d'un CD remplacé, refusé ou éjecté, et d'un disque dur
  remplacé, quittent le système de fichiers de la page (ils y restaient jusqu'à sa fermeture).
  `check_web_jspi.mjs` complet vert, six contrôles de plus, dont quatre sur le
  système de fichiers (en échec sur la page d'avant).
- **Shaders GLSL de libretro sans `#version`.** Dans RetroArch 1.22.2 (pilote gl, macOS), le
  contexte GL 2.1 refusait `#version 130` et RetroArch retombait sur son shader de base.
  `check_glsl.py` compile aussi en GLSL 1.10 et 1.50. Contrepartie : sous GLES 3, RetroArch
  ne pose plus `300 es` et les passes compilent en ES 1.00 (LIBRETRO.md). Le Falcon y a démarré sur une liste
  `.m3u` (`.ide` + `.cue`) ; la fenêtre gl s'est figée avant le bureau complet.
- **Non fait** : APK Android (pas de JDK 17 sur ce Mac, téléchargement refusé) ; émulateur
  Android ; capture du bureau Falcon avec le shader GLSL corrigé.

## 2026-12-04 — Cycles de bus du 68030 sur le Falcon et le TT

- **Chaque cycle physique du 68030 paie sa durée.** Moira comptait un cycle de deux
  horloges par opérande, la table du MC68030 UM § 11.6 pour un port de 32 bits. Sur le
  Falcon (bus de 16 bits, sans STERM), la ST-RAM fait quatre horloges par cycle ([B] Service
  Guide § 2.1.4) : un mot long écrit coûte huit horloges au lieu de deux. ROM et E/S à quatre
  ([F]). Sur le TT, la ST-RAM attend son créneau de 250 ns ([B] manuels TT) ; TT-RAM, ROM et
  E/S à quatre horloges ([F]). Les machines 68000 ne sont pas touchées.
- **Deux écarts de la table de Moira au 68030 corrigés** dans le cœur vendorisé : BRA en
  6 horloges au lieu de 10, et une horloge de moins au calcul d'adresse d'un opérande servi
  par le cache de données ([B] UM § 11.6.15 et § 11.4). La boucle de calibrage d'Entracte
  (EXA) passe de 13 314 à 16 792 tours par trame, dans la fenêtre de 16 641 à 16 896 qu'exige
  la démo ; elle continue au lieu de rendre la main.
- **Port hôte du DSP.** Trois horloges par octet perdent encore des mots au cas 5 de
  `run_falcon_dsp.py` malgré la ST-RAM à quatre : l'attente [F] reste au port.
- Banc de boucles forgées, avant et après, contre Hatari a03cd7c3 en `--cpu-exact` :
  `docs/FALCON_BRINGUP.md` § Cycles de bus du 68030, `docs/TT_BRINGUP.md` § idem. Selftest
  `testBus030Cycles`. TOS 4.04 démarre plus lentement (Entracte arrêtée à la trame 1 554 au
  lieu de 1 511) ; le cas 1 de `run_falcon_dsp.py` tourne 2 000 trames. Empreintes du corpus
  de démos relevées à nouveau : les scènes sont les mêmes, à d'autres instants.

## 2026-12-04 — Systèmes et pilotes réels sur le TT et le Falcon

- **HDDRIVER 13.02 démo, FreeMiNT 1.19 et NetBSD 11.1/atari comme juges** (médias
  téléchargés, licences et SHA-256 dans `docs/TEST_SOFTWARE.md` ; banc hors paliers
  `tools/run_os_judges.py --media DIR`, 77 sans média). HDDRIVER monte C: depuis le SCSI du
  TT et le SCSI ou l'IDE du Falcon. FreeMiNT, protection mémoire active, va jusqu'à XaAES ;
  un script bash relit des binaires, écrit un fichier, et un bloc libéré lu par un PRG
  forgé donne « MEMORY VIOLATION » avec l'adresse et le PC exacts. NetBSD (noyau ATARITT)
  s'autoconfigure, charge le ramdisk de sysinst depuis A:, lance `init`, l'installeur et un
  shell, dont un `dd` sur `sd0` est relu à l'hôte. Le noyau FALCON va jusqu'au root device.
- **68030 : défaut de prefetch sur la cible d'un saut pris après l'instruction, adresse de
  l'étage B.** NetBSD paniquait au premier `init` : la trame $B portait 0 en SP + $24 et, pour
  un défaut sur la cible d'un RTE, le SR et le PC d'avant le RTE. [B] MC68030 UM § 8.2
  p. 8-27 pour l'étage B ; [C] gestionnaire de NetBSD pour le SR et le PC (JSR, BSR et RTD
  pas encore couverts). Patch Moira
  consigné dans `NEOST_VENDOR.md` et `CPU_SWAP_GATE.md` ; selftest `tt_mmu030`, cas 3.
- **`make_hd_image.py` : 512 entrées de racine, pas 8 192.** `-r` de mformat compte des
  secteurs ; HDDRIVER sous TOS 3.06 ne lisait plus rien d'une telle partition (Hatari idem).
  Le donneur d'amorçage peut être une image hybride MBR + Atari (démo de HDDRIVER 13).

## 2026-12-04 — Démos Falcon et TT, troisième passe : Dynamite, TT-Highres, Knockout, Bound 4

- **`--desk-mode HEX` (Falcon, TOS 4).** Pose le mot vidéo de la NVRAM et la ligne `#E` de
  l'INF virtuel de `--auto` ; le bureau de TOS 4.04 suit cette ligne ([C] exécuté : NVRAM
  `$0022` seule → bureau en ST basse ; INF `#E … 00 22` → bureau `$0022`). Un `NEWDESK.INF`
  à la racine du dossier GEMDOS du programme lancé sert aussi de base à l'INF virtuel quand
  `C:` n'est pas le lecteur de démarrage. Cycedelic Knockout (Mugwumps), qui refuse le bureau
  compatible ST, tourne jusqu'au bout de ses écrans (cas `tos4-desk-mode`, `tos4-user-inf`).
- **Dynamite (Unit 17) sur TT : fidèle.** La démo choisit elle-même la TT moyenne
  640 × 480 et recopie chaque image 320 × 200 en mosaïque 2 × 2 dont un masque choisit les
  quadrants ; les barres du bas sont son égaliseur, dessiné par une palette TT réécrite à
  chaque ligne, que Hatari ne peut pas montrer (rendu du TT d'un bloc à la VBL).
- **TT-Highres (tSCc) : alignement fidèle.** Une palette par ligne, écrite 2 à 9 cycles après
  la fin du DE ; le rendu hors ligne des écrans et des palettes vidés n'est cohérent qu'avec
  la palette k sur la ligne k. Les stries viennent des données (16 couleurs par ligne et par
  trame, deux trames alternées à 30 Hz).
- **Bound 4 (Crac)** : la sphère de verre rebondit 15 000 trames durant, comme sur la capture
  de pouet ; Hatari se fige sans elle.
- **TT-RAM de 32 à 256 Mio dans le GUI** (page Memory) et le cœur libretro (`neost_tt_ram`).
- **Banc `run_falcon_demos.py`** : seize titres de plus (Knockout, Bound 4, SV 2k19, Stocasto,
  Plasma50, Terrorise Your Soul, Time Out, Chaos A.D., TT-Noise…) ; toutes les empreintes
  dépendent de la cadence du 68030.

## 2026-12-04 — VIDEL ligne à ligne, carte mère du Falcon et du TT

- **VIDEL : timings horizontaux pris au début de chaque ligne.** HHT, HDB, l'horloge (VCO
  bit 2) et la largeur de pixel (VMD bits 3-2) écrits en cours de trame valent dès la ligne
  suivante ([D] Falcon_MiSTer `03d7ec28`) : longueur de ligne, HBL, Timer B, rendu,
  compteur vidéo, VFC et HHC suivent la grille ; une ligne d'autre cadence est posée au temps
  dans l'image. Registres verticaux, VMD bits 0-1, HBB, HBE et HSS restent pris à la trame ([F]) ; HDE ne
  change pas une ligne (DE de LWD pixels, comme Falcon_MiSTer). Cas forgé
  de `run_falcon_video.py` (HHT doublé mesuré par le Timer A, VMD à deux horloges par pixel) ;
  état v79.
- **VIDEL : retard HDB → DE du VTG Cook Book d'Atari** ([B] rév. A2, 12-12-91) : 2 pixels de
  moins que Hatari en plans Falcon ; avec lui, les tables de TOS 4.04 font tomber la fin du
  DE (HDE + d3) exactement après LWD pixels. Bordure gauche RGB 320 × 200 : 38 au lieu de 40.
  Banque de couleurs aussi en deux couleurs et polarité mono par le bit 0 ([B] spécification
  du VIDEL rév. A5).
- **Falcon : GPIP2 = IRQ de l'ACIA MIDI** (schéma rév. A feuille 2 relu à 400 dpi), **blitter
  à 16 MHz** selon le bit 2 de `$FF8007` (diagnostics Sparrow d'Atari, TOS 4.0x ; cinq cycles
  de 16 MHz par accès, Release Notes de 1992). GPIP7 reste SNDINT sous TOS 2.07 (schéma).
- **TT : retard XSINT → TAI.** Le 74LS164 U309 se lit à 300 dpi (A = B = CLR) : la montée
  de TAI arrive au 8ᵉ front de CLK2, la descente aussitôt (`DmaSound`, source `TT_TAI`).
- **TT-RAM de cartes tierces** : `--tt-ram` de 4 à 1024 Mio par pas de 4 ([D] Hatari).

## 2026-12-04 — TT et Falcon : outils d'observation et débit du 68030

- **Vues des puces et du 68030** (`core/DebugReport`), sans effet de bord, le même texte dans
  la fenêtre *Chips* du GUI et `neost-headless --inspect-at N VUES` : registres de contrôle du
  68030, PMMU (traduction d'une adresse logique, `--translate`), FPU, DSP56001, VIDEL,
  Crossbar, IDE, MFP et second MFP du TT, SCU, SCC, 5380 et DMAC, NVRAM décodée. L'empreinte
  d'état est la même avec et sans vues (cas de `check_headless_options.py`).
- **DSP56001 au débogueur** : désassemblage de P:, mémoires X/Y/P, pas à pas, points d'arrêt
  (clic dans le GUI, `--dsp-break` au headless ; hors état, testés seulement s'il en existe).
  Un arrêt fige le DSP avant l'instruction ; le 68030 s'arrête là où le DSP a été rattrapé
  (port hôte, tranche du DSP ou VBL), donc jusqu'à une trame plus tard.
- **Éditeur de la NVRAM** (TT, Falcon) : langue, clavier, format de date, délai, mode vidéo
  de démarrage du Falcon, ID SCSI ; somme de contrôle refaite à l'écriture.
- **Adresses 32 bits** au TT dans le débogueur et l'explorateur de bitmaps ; fenêtre CPU 68030
  (piles, VBR, CACR/CAAR, PMMU, FPU) ; le rapport de `--break` montre ces registres.
- **Débit du 68030** : `Bus::busFaultN` prend sur 68030 le raccourci de la RAM et de la ROM,
  `renderTtLine` sans relecture de ses membres. TT −5,1 %, Falcon −3,5 %, EPlay −3,8 %
  d'instructions de l'hôte, empreintes d'état, captures et son identiques
  (`docs/PERFORMANCE.md` § 7). `run_perfbench.py --budget` mesure aussi le TT et le Falcon.

## 2026-12-04 — Audio CD, et lecteurs de CD et disques durs dans tous les frontends

- **Feuilles `.cue` et audio CD.** Le lecteur de CD-ROM du TT et du Falcon lit les feuilles
  CDRWIN (`io/CdImage` : pistes audio et données, MODE1/2048, MODE1/2352, MODE2, index,
  pré-gap, sessions, MCN, ISRC). Il joue les pistes audio : PLAY AUDIO(10)/(12)/MSF, PLAY
  AUDIO TRACK INDEX en SCSI, PAUSE/RESUME, STOP. READ SUB-CHANNEL rend le statut audio, la
  position et l'index. READ TOC sert plusieurs pistes et sessions, READ CD les tranches du
  secteur brut ; la page `0Eh` règle les voies et le volume ([B] SCSI-2 § 14, SFF-8020i,
  MMC). Format d'état v79.
- **Où va le son.** Par défaut, la sortie ligne du lecteur est mêlée côté hôte ; c'est le
  seul chemin du TT, qui n'a pas d'entrée audio. Sur le Falcon, `--cd-audio mic` la branche
  sur la prise micro, par l'ADC du codec ([B] Toolkit Falcon030 Hardware.33). Clé
  `cd_audio=`, liste *CD audio* du GUI, option `neost_cd_audio` de libretro.
- **Banc.** `tools/run_cdrom.py` forge un disque mixte avec une piste sinusoïdale. Il le joue
  depuis le 68030 et juge le sous-canal (11h, 13h, 15h) et le dump son : sortie ligne,
  prise micro, silence. Il juge aussi la reprise d'état en pleine lecture.
- **libretro.** Contenus `.cue`. Les disques compacts d'une liste vont dans Disc Control, après
  les disquettes : le tiroir se referme sur un autre disque, et un état pris avec un autre
  disque de la liste se reprend. Option `neost_cd_drive` : lecteur ATAPI sur l'IDE du Falcon.
- **Android et web.** Page DRIVES de l'APK : disque dur (SCSI 0 du TT, IDE maître du Falcon)
  et disque compact (SCSI ID 6). La TT-RAM se règle dans la page ROM (`machine.cfg`). La
  page web offre *Hard disk image…*, *CD image…* (`.iso`, ou `.cue` avec ses fichiers) et
  une liste TT-RAM (`?ttram=`).

## 2026-12-04 — Démos Falcon et TT : Lockup, Delta, Elegant Machinery ; NVRAM selon TOS 4.04

- **Handshake DMA → DSP tenu.** Tant que le DSP tient PC4 haut, la lecture DMA lui passe un
  mot à chaque créneau ([B] Toolkit Hardware.29, horloge gatée) ; le Crossbar n'en livrait
  qu'un par écriture de PC4, comme Hatari. Lockup (Mystic Bytes) mixe sa musique sous la
  minuterie du SCI et en attendait un second : DSP bloqué, 68030 sur TXDE, écran noir après
  « launching » depuis la modélisation du SCI (premier commit mauvais du bisect : `b5e51de0`).
- **Octets pairs `$FF8902-$FF8912` du Falcon à `$00`.** Lockup lit le compteur du DMA par un
  mot long en `$FF8908` ; avec `$FF` (Hatari), son compte de lecture devenait `$FF000400`.
  Elle tourne sur un Falcon de 4 Mio : l'octet y est nul (falconfpga aussi).
- **Fread de longueur « négative » sous TOS 4.** TOS 4.04, exécuté sur une disquette, lit
  la longueur non signée jusqu'à la fin du fichier ; le disque GEMDOS hôte rendait 0 octet,
  et Delta (Lineout), qui charge ses modules par `Fread(h, -1, …)`, rentrait au bureau.
- **NVRAM du Falcon et INF virtuel alignés sur TOS 4.04.** Désassemblé puis exécuté : après
  un reset de la NVRAM ou devant une somme fausse, TOS 4.04 démarre en `$0082` (ST basse,
  60 Hz en RGB), et son bureau sans `NEWDESK.INF` s'ouvre en ST basse quel que soit le mode de
  la NVRAM. La NVRAM de mise sous tension porte `$0082` (au lieu de `$010A`|PAL en RGB,
  `$001A` en VGA) et l'INF virtuel ne suit plus la NVRAM (Are You Experienced? tourne de
  nouveau). Délai de démarrage (32 s dans la table de reset), format de date et SCSI : ceux
  d'une NVRAM configurée.
- **TT-RAM de 32 à 256 Mio** (cartes de tiers, notice Storm & Thunder) : Elegant Machinery
  (Evolution) charge une piste de 24,5 Mio et ne tournait pas avec les 16 Mio d'Atari.
- **Corpus élargi** de huit titres choisis pour leurs écrans et leurs cycles ; Entracte (EXA)
  mesure la vitesse du 68030 : NeoST 24,1 horloges par tour de sa boucle, le fer 19,0-19,3,
  Hatari 12,0 (TODO « Cycles de bus du 68030 sur le Falcon »).

## 2026-12-04 — Démos de la scène sur le Falcon et le TT

- **Corpus de démos et banc `tools/run_falcon_demos.py`.** Trente et une productions
  freeware (pouet.net ; URL, groupe, année, configuration et SHA-256 dans
  `docs/TEST_SOFTWARE.md`), lancées par le disque GEMDOS hôte et `--auto` sous TOS 4.04
  (Falcon, RGB) et TOS 3.06 (TT), comparées à Hatari a03cd7c3 lancé de même : 21 titres
  sur 29 sans défaut visible, dont cinq balayages que Hatari rend faux. Verdicts titre par
  titre : `docs/CASE_STUDIES.md` § *Démos Falcon et TT*. Le banc rejoue les titres quand
  `--corpus` désigne le dossier extrait (empreintes de captures, échelon `snapshot`) et se
  saute sinon ; son cas forgé `tos4-relative-open` ne dépend d'aucun média.
- **Lecteur courant du disque GEMDOS hôte sous TOS 4.** TOS 4.02 et 4.04 ne tiennent pas
  l'octet `p_curdrv` de la basepage (0 alors que `Dgetdrv` rend 2, relevé par un programme
  sonde ; TOS 1.04, 1.62, 2.06 et EmuTOS y ont 2) : une ouverture relative partait vers A:
  (EPTHNF), et EKO System, Are You Experienced?, Electric Night, in2ition, Lockup, Yepyha
  revenaient au bureau. Sous TOS ≥ 4 (hors EmuTOS), le dernier `Dsetdrv` fait foi, comme
  chez Hatari.
- **VIDEL : largeur présentée portée à 2 048 pixels.** « 1600 x 600 » (Archangel) affiche
  1 600 pixels en 4 plans (LWD = `$190`, VMD = `$A`) ; la limite de 1 024 en coupait la
  droite. Borne d'état du cœur libretro : 2 048 × 1 024.

## 2026-12-04 — Falcon030 : le port hôte du DSP au rythme du 68030

- **Port hôte de 8 bits, quatre horloges par octet.** Le 68030 écrivait au port hôte
  (`$FFA200-$FFA207`) au rythme de sa table d'instructions, comme sur un port de 32 bits sans
  attente : une rafale sans poignée de main allait plus vite que la boucle de lecture du DSP.
  [B] Schéma rév. A feuilles 11 et 13 (HD0-7 sur D24-D31), Service Guide § 2.1.8.5 (U44 :
  DSACK0), MC68030 UM § 7.2.1 et § 7.2.8 : chaque octet est un cycle asynchrone d'au moins
  trois horloges, STERM n'est pas câblée. [F] Une attente de plus par octet, la plus petite
  que tolèrent Warum et Autowaschen Verboten (calcul au UM : 11 horloges sans attente pour
  leur `move.w (a2)+,(a3)`, contre 13 exigées par leur boucle DSP de 26 Tc). Crochet de
  l'adaptateur (`Cpu68k.cpp`, `dsack` et `dspHostCycles`), Moira inchangé.
- **DSP rattrapé à la fin du cycle de chaque octet**, et non plus au début de l'instruction :
  TXL d'un `move.l` arrive 14 horloges après le début de l'instruction, TXH 6.
- **Juges de la scène** : Warum, Autowaschen Verboten (Lazer), Hmmm (Escape), Papa Was A
  Bladerunner et EKO System (EKO), Sonolumineszenz 1.2 (Avena) passent leur chargement DSP
  et tournent (`CASE_STUDIES.md` ; Autowaschen demande aussi le lecteur courant GEMDOS de
  TOS 4, branche ttf-demos) ; ROM de bootstrap : 34 mots perdus sur 512 avant, aucun
  après. Mesures contre le profileur de Hatari a03cd7c3 dans `FALCON_BRINGUP.md`.
- Gardes : `testFalconHostBusCycles` (selftest) et cas 5 de `run_falcon_dsp.py` (rafales
  vers la ROM de bootstrap puis vers une boucle de 26 Tc ; tourne aussi sous l'EmuTOS 512 Kio).
  Format d'état inchangé (v78).

## 2026-12-04 — Falcon030 : SCI et BCR du DSP, PSG dans l'ADC, appels DSP restants

- **SCI du DSP56001** (`Dsp56001Sci.cpp`, [B] DSP56000 UM § 11.2) : registres, minuterie
  périodique, émission et réception, resets ; masques d'interruption lus dans SCR et non
  plus dans PBC (défaut repris d'Hatari). Sur le Falcon les broches ne sortent pas ([B]
  Toolkit Hardware.26) : RXD au repos, SCLK sans horloge ([F]). Le saut des boucles
  d'attente et WAIT s'arrêtent aux échéances du SCI.
- **BCR** : états d'attente des accès externes (UM § 9.2.2, tableau A-14) ; les chargeurs
  de TOS 4.04 le mettent à 0.
- **ADC vers la matrice** : le PSG (sonde datée `PsgAdcTap`, second générateur YM2149) ou le
  micro, voie par voie, avec gain et saturation (`$FF893C`). `--falcon-mic WAV` injecte un
  enregistrement au micro, `--falcon-ext-clock` une horloge sur EXCLK. Sous TOS 4.04, un
  carré du PSG de 1 958,3 Hz est enregistré par `devconnect` à 1 956,7 Hz
  (`run_falcon_sound.py`, cas 4).
- **Mode réseau du SSI** : jusqu'à huit créneaux par trame, TDE à chaque créneau ;
  enregistrement de quatre pistes stéréo depuis le DSP.
- **Appels DSP de TOS 4.04** : `Dsp_GetWordSize`, `Dsp_GetProgAbility`, `Dsp_Hf0`-`Dsp_Hf3`,
  `Dsp_HStat`, `Dsp_TriggerHC`, `Dsp_BlkWords`, `Dsp_BlkBytes`, `Dsp_DoBlock` et
  `Dsp_MultBlocks` vérifiés (`run_falcon_dsp.py`, cas 4).
- **`--auto` sur Falcon** : l'INF virtuel de TOS 4 prend le mode de démarrage de la NVRAM ;
  EPlay 1.69 démarre sans disquette d'INF.
- **Juges de la scène** : Hmmm (Escape) et Warum (Lazer) bloquent sur des rafales
  d'écritures au port hôte plus rapides que le DSP (mots écrasés dans TX, signalés par
  `NEOST_DSP_TRACE`) ; le coût d'un accès du 68030 au port hôte reste à sourcer (TODO).
- Format d'état v78 (SCI, sonde du PSG).

## 2026-12-04 — Cache du TT après un DMA SCSI, CD-ROM dans le GUI et libretro

- **Rafale de remplissage des caches réservée à la TT-RAM.** Sous TOS 3.06, MetaDOS 2.60
  (`CDARGEN.BOS`) et `FALCON.BOS` lisaient sur le CD-ROM SCSI un mot long du secteur
  précédent. TOS pose CACR `$3919` ; le chemin SCSI du pilote ne vide pas le cache après un
  DMA (seul son chemin ACSI le fait), mais la ligne périmée venait d'une rafale que Moira
  lançait depuis toute mémoire de 32 bits. [B] Schéma C301762-001 f. 1 et 11 : CBACK ne
  vient que de la carte TT FAST RAM ; [B] MC68030 UM § 6.1.3 : sans CBACK, une seule entrée ;
  [D] Hatari `memory.c @ a03cd7c3` d'accord. Nouveau délégué `cback` de Moira (défaut =
  comportement amont), surchargé pour le TT ; consigné dans `NEOST_VENDOR.md` et
  `CPU_SWAP_GATE.md`. Les deux pilotes lisent le témoin exact sous TOS 3.06, avec ou sans
  TT-RAM. Garde `testTtCback` ; cas dans `CASE_STUDIES.md`. Le pilote reste non cohérent
  ([F] sur le fer, tranché par un vrai TT).
- **Lecteurs de CD-ROM dans le GUI, `neost.cfg` et libretro.** Page Hard disks : case
  *ATAPI CD-ROM drive* par unité IDE du Falcon, liste *SCSI CD-ROM drive* (ID 0 à 6) sur le
  TT et le Falcon, insertion à chaud (ISO de `hd/` ou chemin), éjection, forcée quand
  l'Atari a verrouillé le tiroir. Clés `ide_cd=`, `ide2_cd=`, `scsi_cd=ID:ISO`, relues par
  `--from-cfg`. Cœur libretro : contenu `.iso` (seul ou dans une `.m3u`) sur le SCSI ID 6,
  Falcon030 en machine automatique sauf disque `.scsi` (TT) ; extension déclarée dans
  `neost_libretro.info`.

## 2026-12-04 — TT030 et Falcon030 sur Android, le web, la borne et tous les paquets

Décision de l'auteur : les deux profils (toujours « experimental ») sont proposés partout,
avec l'EmuTOS 512 Ko (`etos512us.img`, `etos512fr.img`, GPL) embarqué.

- **Android.** La page ROM a huit entrées : l'EmuTOS 512 Ko y figure pour le TT030 et pour
  le Falcon030 (`AndroidRoms.hpp` ; `rom.cfg` nomme le fichier et la machine, l'ancien format
  se relit). Sous la liste, six rangées règlent la RAM, le moniteur et la sortie écoutée des
  deux profils (`machine.cfg`) ; RAM et moniteur redémarrent à froid la machine en marche, la
  sortie change à chaud. Le changement de ROM pose la RAM du profil (1 Mo sur la famille ST,
  qu'un passage par le TT laissait à 4 Mo), le quartz de `resolveQuartz` et le moniteur.
  L'aspect suit la règle du web et de la borne : la moyenne résolution du ST sortait deux fois
  trop large, et un 320 × 480 l'aurait été deux fois trop peu. Les listes du menu défilent au
  doigt (elles ne défilaient qu'à la barre ; ajouté après la séance d'émulateur, compilé mais
  pas rejoué). `stage_assets.sh` embarque les six EmuTOS ;
  `NEOST_GRADLE_JOBS` borne les compilations natives de Gradle (poste de 8 Go). Joué sur
  l'émulateur Android arm64 API 36, APK debug : Falcon VGA, Falcon RGB (840 × 491) et TT mono
  (1280 × 960) jusqu'au bureau, choix repris à la relance, retour au ST en 1 Mo. L'APK debug
  (-O0) y amorce le Falcon en 40 s à 2 min selon la charge du Mac ; jamais lancé sur un appareil.
  Compléments retirés de `packaging/android/README.md` (texte d'origine) :

  **Recette jouée le 2026-12-04** (APK debug construit sur ce poste, `NEOST_GRADLE_JOBS=3`,
  JDK 17) : au premier lancement, les six EmuTOS se déballent et l'ancien `rom.cfg`
  (`etos192us.img` seul) redémarre le ST. Page ROM → « EmuTOS 512K US - Falcon030 » : bureau VGA
  640 × 480 en 4:3 ; réglage FALCON030 MONITOR → RGB : redémarrage à froid, bureau 840 × 491 avec
  ses bordures, `machine.cfg` écrit ; TT030 MONITOR → mono (le Falcon continue), puis « EmuTOS
  512K US - TT030 » : bureau 1280 × 960 ; relance de l'application : `rom.cfg` = `etos512us.img tt`,
  le TT repart en mono ; retour au ST : 1 Mo. L'APK debug est compilé en -O0 : le Falcon y met
  de 40 s à 2 min pour atteindre son bureau, selon la charge du Mac — aucune mesure de cadence
  n'en sort. Le défilement au doigt des listes du menu a été ajouté APRÈS cette séance : il est
  compilé (NDK, aperçu de bureau), pas rejoué sur l'émulateur.

  Avant le 2026-12-04, l'aspect était celui du tampon brut, et la moyenne résolution du ST
  (640 × 200) sortait deux fois trop large.

  Les listes (ludothèque, ROM, dongles) défilent au doigt depuis le 2026-12-04 : ImGui ne
  fait défiler qu'à la molette ou par sa barre, et les réglages du TT et du Falcon, sous les huit
  ROM, n'étaient atteignables qu'en visant la barre.

  Page DRIVES : la TT-RAM va de 4 à 1 024 Mio depuis le 2026-12-05 (au-delà de 16, cartes de tiers,
  comme le GUI et `neost.cfg`).

- **Web.** `?machine=tt|falcon` démarre sur l'EmuTOS 512 Ko préchargé ; la page ne propose que
  les tailles de RAM du modèle (défaut 4 Mo), `?monitor=vga|rgb|tv` pose le moniteur du Falcon,
  le bouton *Screen* le mono (TT 1280 × 960, Falcon 640 × 400 vus dans Chrome for Testing).
  Scénario `machines` de `check_web_jspi.mjs` : bureau en 15 s (TT), 12 s (Falcon) et 12 s
  (Falcon 14 Mo en RGB). Bundle de ~16 Mo.
- **Borne et Pi.** Rien à changer au menu manette, qui ne choisit pas la machine : la recette
  (`machine=` de `neost.cfg`, `etos512*.img`) est dans `docs/KIOSK.md` et le README du Pi.
- **Paquets et CI.** `tools/smoke_package.sh` amorce le TT et le Falcon sur l'EmuTOS 512 Ko du
  paquet (phase 2b) ; le job `pixel` lance `run_tt_boot.py emutos` et les deux bureaux. Le
  `.info` libretro déclare `etos512us.img` (`firmware2`), son README décrit le Falcon030.

## 2026-12-04 — GUI, configuration et paquets du TT et du Falcon

- **Bisect à travers `tt-falcon`.** `tools/bisect_build.sh`, pour `git bisect run`,
  construit la révision courante et rend 125 si elle ne compile pas, puis lance le test
  donné (dossier dans `NEOST_BUILD` ; un plantage du test compte « mauvais »). Les commits
  `ea0dadfb`, `4b286799`, `6a485e22` et `d2ab3a60` ne compilent pas seuls : `DEV.md` § Bisect
  le note. Essayé dans un worktree jetable : `ea0dadfb` rend 125 (`TtScsi.cpp:144`),
  `c9cc7154` construit et rend 0 ; codes de sortie du test vérifiés (1, 139 → 1, 125 → 1).
- **EmuTOS 512 Kio dans les paquets.** `packaging/stage_free_data.sh` (macOS, AppImage,
  Windows, Raspberry Pi) et `packaging/libretro/package_libretro.sh` embarquent
  `etos512us.img` et `etos512fr.img` : un paquet avait les profils TT030 et Falcon030 sans
  TOS libre pour eux. Le choix automatique de la page Machine prend l'EmuTOS 512 pour ces
  machines (vérifié dans le vrai GUI : ST sous `etos192fr`, clic TT030 → « ROM switched to
  etos512fr.img », Apply → « TT030 … etos512fr.img ») ; un `neost.cfg` sans `rom=` qui demande
  un TT ou un Falcon démarre sur `etos512us.img` au lieu du 192 Ko. Paquets construits à
  blanc : six EmuTOS dans les deux. Android et web : non faits, ces frontends ne proposent
  pas les deux machines (TODO « EmuTOS 512 Kio sur Android et le web »).
- **L'explorateur de bitmaps suit l'écran du VIDEL.** Sur Falcon, « Follow screen » lisait
  le Shifter ST ; il était désactivé, la lecture restait manuelle et en gris. Il suit désormais
  la base du VIDEL, sa profondeur (1, 2, 4, 8 plans, ou 16 bits RGB565 décodés sans palette),
  le pas d'une ligne (LWD + LOF) et la palette (STE en mode compatible jusqu'à 4 plans,
  Falcon sinon, banque de SPSHIFT en 4 plans), par des accesseurs en lecture
  (`videlBitmapLayout`, `videlBitmapPalette`, `Videl::falconPaletteByte`) ; le modèle du
  VIDEL n'est pas touché. Vérifié dans le vrai GUI sous EmuTOS 512 Kio : bureau VGA
  640 × 480 en 4 plans à ses couleurs ; le programme de `run_falcon_video.py` en
  320 × 480 true colour à `$300000` et en 256 couleurs, l'image du ST reproduite. Contrôles
  dans `neost-selftest` (pas, 16 bits, palette Falcon).
- **Page Hard disks du TT : le SCSI avant l'ACSI.** À la taille de fenêtre par défaut, le
  champ de chemin SCSI tombait sous la barre de défilement horizontale de la page. Le SCSI,
  port de disque dur du TT, passe désormais en tête (après le GEMDOS), l'ACSI ensuite ; le
  Falcon garde IDE puis SCSI. Vérifié dans le vrai GUI d'un TT, sans défilement : clic dans
  le champ, chemin tapé, Entrée → « [disk] target 0 », barre d'état « SCSI: tt.scsi ».
- **Port du modem et appels entrants dans le GUI.** Page Network : liste *Modem port*
  (USART du MFP, Serial 1 du TT, Modem 2 sur le canal B du SCC du Mega STE, du TT et du
  Falcon ; seuls les ports de la machine sont proposés) et champ *Answer calls*
  (`[0.0.0.0:]port`, vide = sans écoute) ; le port réellement écouté s'affiche. Clés
  `modem_port=` et `modem_listen=`, relues par `--from-cfg` ; un port absent de la machine
  branche l'USART du MFP avec un avertissement, au lieu du refus de `--modem-port`. Le modem
  se rebranche à chaud quand le port ou l'écoute change. Vérifié dans le vrai GUI d'un TT :
  passage de RS-232 à Serial 1, écoute ouverte (« answers calls on 127.0.0.1:49224 »),
  connexion TCP acceptée (`nc`) ; relecture des deux clés au démarrage ;
  `check_headless_options.py` (TT Serial 1 + écoute, ST avec `modem_port=modem2` retombé sur
  le MFP) ; aller-retour des clés et grammaire de l'écoute dans `neost-selftest`.
- **Ordre des octets IDE imposé depuis le GUI, `neost.cfg` et le cœur libretro.** Page
  Hard disks du Falcon : une liste *Byte order* (Auto, Disk (ATA), 68030) sous chaque unité ;
  clés `ide_order=` et `ide2_order=`, relues par `--from-cfg` ; un changement redémarre
  l'unité montée. Option libretro `neost_ide_order` (redémarrage), posée au montage ;
  l'annonce du montage ajoute « (68030 byte order) » quand l'image est lue dans cet ordre.
  Vérifié : clic dans le vrai GUI (journal « [disk] IDE master byte order: ata »), lecture de
  `ide_order=cpu` au démarrage (« (forced) ») ; `check_headless_options.py` (auto, cpu, ata
  rejoués par `--from-cfg`) ; `run_libretro.py` cas `falcon_ide_order` (EmuTOS monte C: dans
  les deux ordres, l'annonce change). Aller-retour des clés dans `neost-selftest`.
- **Sortie écoutée dans le GUI, et trois retouches du Falcon vues en test réel.** La page
  Sound propose, sur Falcon et sur TT seulement, la prise écoutée : casque, moniteur ou
  haut-parleur interne pour le Falcon ; sortie ligne ou haut-parleur pour le TT. Les clés
  `falcon_output=` et `tt_output=` de `neost.cfg` sont relues par `--from-cfg`, et le
  réglage s'applique à chaud (`Machine::setFalconOutput`, `setTtSpeaker`). La barre d'état
  du Falcon disait « 60 Hz NTSC » sur un écran VGA : elle donne désormais la cadence de
  trame du VIDEL et le moniteur (« 60 Hz VGA »), et ouvre la page Screen. La fenêtre du
  CPU s'intitule « CPU 68030 » sur TT et Falcon ; son identifiant ImGui reste celui de
  « CPU 68000 », l'ancrage et `imgui.ini` ne bougent pas. La page Memory du Falcon a son
  aide propre (1, 4 ou 14 Mio, pas de TT-RAM). Vérifié dans le vrai GUI, piloté par
  `--heat-at` : clic sur *Internal speaker* (journal « [audio] sound heard: Falcon030
  speaker »), lecture de `tt_output=speaker` au démarrage d'un TT, captures de la barre
  d'état, de l'onglet et de la page Memory. Aller-retour des clés dans `neost-selftest`,
  rejeu par `tools/check_headless_options.py`.

## 2026-12-04 — TT030 et Falcon030 : restes des lots

- **Falcon et TT dans un vrai RetroArch.** RetroArch 1.22.2 (macOS, Vulkan), configuration
  isolée par `tools/retroarch_try.sh` : le Falcon démarre EmuTOS 512 Kio sur une liste
  `.m3u` de deux images `.ide` (maître dans l'ordre du disque, esclave au format du 68030)
  et montre C: et D: au bureau ; le TT fait de même avec deux `.scsi`. Les options de
  l'essai s'appliquent (`global_core_options`) : machine, TOS, sortie écoutée ; le fichier
  d'options de l'utilisateur ne bouge pas. Défaut trouvé : le préréglage automatique
  prenait toute image de plus de 300 lignes pour le SM124 et rendait en gris le bureau VGA
  du Falcon et les modes couleur du TT. La passe « verre » garde désormais la couleur d'un
  point coloré ; une image sans chroma (ST haute résolution) sort comme avant, et
  `NEOST_MONITOR` = 2 force toujours le blanc du SM124.
- **VIDEL : bordures au pixel daté, mono, banque, synchro externe.** Les bordures haute et
  basse étaient peintes à la fin de la trame avec la couleur 0 du moment. Toute écriture qui
  change la couleur de bordure (palette, `$FF8260`, SPSHIFT) est désormais datée au faisceau,
  et chaque pixel de bordure, latérales comprises, prend la couleur de son instant : une
  écriture dans la bordure haute s'y voit là où elle tombe. Le cas « raster » de
  `run_falcon_video.py` juge les bordures (haute rouge, basse verte). La bordure prend
  l'entrée 0 de la palette, pas celle de la banque ([D] Falcon_MiSTer `03d7ec28`). Moniteur
  mono en true color : bit 5 de chaque pixel ([B] Toolkit Hardware.12). `$FF820A` bit 0 et
  SPSHIFT bits 5-6 (synchro externe, [C] EmuTOS `vsetsync`) : relus ; horloge externe sans
  genlock = image noire ([B] Hardware.14). Terme du bit 8 de VCO dans la bordure gauche
  ([D] Falcon_MiSTer, [E]) : ST basse sur RGB 44 + 320 + 56. Timings et VMD restent
  verrouillés à la trame (modèle décidé, [F]). True color sur VGA avec VMD bits 3-2 = 00 ou
  bit 3 : pixel de 2 ou 1 horloge ([D] Falcon_MiSTer, « 124 Beers Later ») au lieu de la
  ligne à 15,7 kHz de Hatari. Format d'état v75.
- **États du Falcon : image affichée, tampon ST.** Une reprise en pleine trame rend l'image
  affichée au moment de la sauvegarde (celle de la trame précédente), qui voyage dans l'état
  quand elle diffère de celle du VIDEL ; `--save-state-test` compare aussi l'écran juste
  après la reprise. Le tampon ARGB du Shifter ST (460 Kio), inutile sur Falcon, sort de
  l'état du Falcon ; ceux des autres machines ne changent pas.
- **DS1287 du Falcon : copie interne et copie utilisateur.** [B] DS12887 rév. 022798 p. 7 :
  sous SET, la copie lue est figée mais « the time countdown chain continues to update the
  internal copy ». NeoST figeait le calendrier : relâcher SET sans rien écrire perdait les
  secondes passées sous SET. Désormais l'heure n'en perd aucune ; une heure écrite sous SET
  passe dans le décompte au retour de SET, sans toucher à la phase du diviseur (écritures
  hors SET de même). p. 8 : après DV = 010, la première mise à jour tombe à 500 ms, non plus
  à une seconde. Prise en compte octet par octet et instant du transfert : [F].
  Contrôles dans `tests/falcon_nvram_logic.cpp` ; format d'état v75.
- **Lecteur de CD-ROM, ATAPI et SCSI.** Le TODO demandait l'ATAPI au port IDE du Falcon
  (§ 10, « Stockage Falcon »). Un même lecteur MMC (`io/CdRom`) se branche en ATAPI sur
  l'IDE (`--ide-cd ID=ISO`) ou comme cible SCSI de type 5 sur le 5380 du TT et du Falcon
  (`--scsi-cd ID=ISO`) ; image ISO en lecture seule. Sources rapatriées et épinglées :
  ATA/ATAPI-4 r18, SFF-8020i 2.6, MMC 10A, chapitres de SCSI-2 10L [B]. Hatari @ a03cd7c3
  n'a pas de READ TOC et ne pose pas ABRT : écarts consignés. `tools/run_cdrom.py` fait
  parcourir une ISO forgée à une cartouche 68030, sur l'ATAPI maître et esclave, le SCSI du
  TT et celui du Falcon, et rejoue un état pris en pleine commande. Pilotes réels freeware :
  MetaDOS 2.3 et `FALCON.BOS` de P. Hilbring lisent le fichier témoin sous TOS 4.04 et
  EmuTOS (Falcon) ; MetaDOS 2.60 et `CDARGEN.BOS` d'Atari le lisent sous EmuTOS (TT). Sous
  TOS 3.06, les deux pilotes lisent un mot long périmé du cache de données après le DMA
  (item ouvert). Format d'état 75.
- **IDE du Falcon : resets d'après ATA-1.** Deux [F] tranchés par la norme. Le reset
  logiciel efface la traduction d'INITIALIZE (§ 8.1 b) et le mode MULTIPLE, sauf après SET
  FEATURES 66h (§ 9.23). Un maître sans esclave reste occupé 450 ms après RESET-, le temps
  d'attendre son DASP- (§ 6.3.4). `$FF860F` bit 3 : l'état du DMA, d'après la source du TOS
  d'Atari (`bios/sparrow/flop.s`). DISKCHNG et MDET restent [F].

- **EPlay 1.69 juge le DSP : deux défauts de synchronisation du SSI corrigés.** Le
  lecteur libre d'AERA décode le MP3 sur le DSP et rééchantillonne le WAV en recevant le
  DMA par le SSI. Sur le WAV, NeoST inversait les voies pendant 12,7 ms toutes les 0,2 à
  1 s : l'émission du SSI se chargeait à la fin de son mot, en même temps que la longue
  interruption de réception, et le mot suivant était manqué. Elle se charge désormais au
  début du créneau ([B] DSP56000 UM § 11.3.2.3.7, fig. 11-86), le mot étant livré à la
  fin. Sur le MP3, une inversion restait : un accès du 68030 au port hôte menait le DSP
  au-delà d'un créneau du Crossbar non servi ; `Machine::syncDsp` mène d'abord le
  Crossbar. Après correction, tons exacts et sans inversion, égaux à l'oracle Hatari.
  Cas sans média au selftest (`testSsiTightSlot`, `testDspLink`, `testFalconSsiOrder`),
  chacun en échec sur l'ancien code. Format d'état v75.
- **Flux du DSP à sens unique et oracle sonore du SSI.** `run_falcon_dsp.py` éprouve
  `Dsp_InStream` (32 blocs de 4 mots) et `Dsp_OutStream` (40 blocs de 3 mots), chacun
  seul, sous TOS 4.04 ; TOS coupe TREQ et RREQ en fin de flux. `run_falcon_sound.py`
  joue la rampe du SSI aussi en mode réseau. Contre l'oracle Hatari a03cd7c3, même
  disquette : période 1999,27 échantillons à 48 kHz des deux côtés (49 170 Hz), même
  pente, crête pleine, voies opposées. Hatari se tait en mode normal (attente de trame
  jamais levée, défaut connu) et joue le DMA STE à 50 066 Hz au lieu de 49 170 Hz.
- **DSP du Falcon par le XBIOS de TOS 4.04.** `run_falcon_dsp.py` lance un second
  programme AUTO qui passe par les appels d'un vrai programme : `Dsp_Available`,
  `Dsp_Reserve`, `Dsp_LoadProg` et `Dsp_LodToBinary` sur des fichiers `.LOD` ASCII, puis
  `Dsp_ExecProg`. Suivent `Dsp_SetVectors` (1000 mots reçus du DSP à plein débit, 500
  envoyés), `Dsp_IOStream` (64 blocs) et `Dsp_BlkHandShake` ; chaque valeur est jugée
  contre le calcul. `run_falcon_sound.py` relie le DSP au DAC par `devconnect` et
  `dsptristate`. La rampe émise par le SSI sort en voies opposées à 49 170 Hz. Les traces
  de TOS 4.04 tranchent deux pièges ([C]). Un programme doit faire `Mshrink` avant le
  chargeur, qui fait un `Malloc`. Le gestionnaire hôte ne coupe pas l'interruption
  d'émission quand l'émetteur rend 0, et l'hôte reste alors affamé.
- **Montage d'un disque dur depuis le GUI réel, TT et Falcon.** Piloté par le harnais
  (`--heat-at`, configuration isolée par `XDG_CONFIG_HOME`, EmuTOS 512 Kio) : onglet
  Configuration, page Hard disks, chemin tapé dans le champ, bouton Mount. Sur TT, l'image
  va au SCSI 0 ; après le redémarrage, le bureau montre DISK C et la barre d'état
  « SCSI: … ». Sur Falcon, l'image (ordre du disque) va à l'IDE maître ; même résultat, barre
  « IDE: … ». Constat d'usage : à la taille par défaut de la fenêtre, le champ SCSI du TT est
  sous la barre de défilement horizontale de la page ; il faut faire défiler la page pour
  l'atteindre. Le cœur dans un vrai RetroArch : non fait. Deux lancements de
  l'installation de l'utilisateur ont été arrêtés (le premier a planté dans RetroArch,
  `rpng_iterate_image`, avant toute trame) : elle sort du périmètre de test.
  Pilote réel (HDDRIVER, AHDI) : non essayé, ces pilotes ne sont pas libres et aucun média
  privé n'a été fourni.
- **Ordre des octets d'une image IDE, imposé ; partitions IDE comptées.** `--ide-order
  ID=auto|ata|cpu` impose l'ordre d'une unité du Falcon (équivalent de `--ide-swap` chez
  Hatari), au montage suivant ou aussitôt. Le GEMDOS hôte ne comptait pas les partitions
  IDE et pouvait donner à un dossier hôte la lettre d'une partition du disque : elles
  comptent désormais, table lue dans l'ordre du 68030, image retournée comprise ([D] Hatari
  `gemdos.c:758` @ a03cd7c3). `run_falcon_ide.py` : TOS 4.04 n'exécute plus un secteur
  racine imposé à contresens, une partition comptée pour EmuTOS ; contrôles dans
  `tests/falcon_ide_logic.cpp`. EmuTOS 512k monte C: dans les deux ordres (câble croisé
  reconnu) : il ne juge pas l'option.
- **Haut-parleur interne du TT.** Le mélange de l'hôte ne rendait que la sortie ligne.
  `--tt-output speaker` (headless) et l'option *TT030 sound heard* (libretro) font entendre
  le haut-parleur interne : mono, coupé quand le bit 6 du port A du PSG vaut 0 ([B] manuel
  matériel p. 25 ; Field Service Manual § 2.3.2 : PSG et DMA mêlés par le LMC1992 vers les
  prises RCA et le haut-parleur). Moyenne des deux voies et port A lu en fin de trame : [F].
  `Machine::setTtSpeaker`, hors état ; contrôle dans `tests/tt_audio_level_logic.cpp`.
  Le headless ne déréférence plus le Crossbar d'une fenêtre audio qui n'en a pas.
- **Disques durs multiples et IDE dans le cœur libretro.** Les images de disque dur d'une
  liste `.m3u` vont, dans l'ordre, aux cibles 0 à 6 du 5380 (TT, Falcon), 0 à 7 de l'ACSI
  ailleurs, et `.ide` au port IDE du Falcon (maître puis esclave) ; le reste de la liste
  forme la liste des disquettes. Chaque disque a sa copie privée, son calque d'écriture et sa
  base dans l'état. Une liste plutôt qu'un sous-système libretro : elle se charge et se partage
  comme un contenu ordinaire. `.scsi` demande le TT, `.ide` le Falcon en machine automatique.
  Option *Falcon030 sound heard* (casque, moniteur, haut-parleur interne), hors état, comme
  `--falcon-output`. Cas `scsi_targets` (C: et D: vus par EmuTOS sur TT, deux copies, état
  repris) et `falcon_ide` (maître dans l'ordre du disque, esclave au format du 68030, secteur
  écrit par le calque puis rendu à la copie à la fermeture) de `tools/run_libretro.py`.
- **Balayage du VIDEL.** Une écriture de palette pendant le Display Enable agit au pixel
  en cours, et non plus sur toute la ligne rendue à la fin du DE. Le VIDEL date chaque
  écriture et la rejoue au rendu. Le mode de la ligne (profondeur, palette ST ou Falcon,
  banque, LWD, défilement fin) est latché au début du DE. Chaque ligne avance selon son
  propre mode, LOF étant pris à la fin de la ligne. [B] spécification Falcon 1992 § 4.1.1,
  [D] Falcon_MiSTer `03d7ec28` ; Hatari rend l'image d'un bloc à la VBL. Nouveau cas de
  `run_falcon_video.py` : un programme AUTO se cale sur le compteur vidéo. Il change la
  couleur 0 au milieu d'une ligne et passe de 4 à 8 plans entre deux lignes. L'image est
  exacte hors de la ligne coupée ; la coupure tombe 14 pixels (EmuTOS 512 Kio) et 24 pixels
  (TOS 4.04) après le pixel du compteur. Format d'état v74 (journal de la ligne en cours).
- **Modem Hayes sur Modem 2.** Le modem parle désormais à un port (`ModemPort`) : l'USART
  d'un MFP ou un canal du SCC. `--modem-port modem2` le branche sur le canal B du SCC du
  Mega STE, du TT et du Falcon. La porteuse pose l'entrée /DCD du canal, que le SCC forçait
  présente (`Scc::setDcdInput`, RR0 D3, [B] Zilog UM010902-0609 p. 176-177) ; DTR se relève
  dans WR5 D7 à chaque trame ; le flux entrant ne lit jamais plus que la file de 256 octets
  du canal n'en prend. L'appel entrant existe : `--modem-listen PORT` (127.0.0.1 par défaut)
  fait sonner le modem (`RING`, RI sur GPIP3 du MFP2 du TT), `ATA` ou `ATS0=n` décrochent.
  Le modem fait retomber DCD dès son branchement, plus au premier `poll()`. Bancs :
  `tools/run_tt_serial.py` (TOS absent, le 68030 compose, reçoit, raccroche par DTR puis
  répond à l'appel du serveur) et `neost-modem-test` (cas 8 à 10). Le GUI et `neost.cfg`
  gardent le port du MFP.
- **Retour arrière refusé avec un disque SCSI monté sur TT.** Le Falcon le refusait déjà avec
  l'IDE et le 5380, comme l'ACSI ; le TT, dont le 5380 est le même objet, le laissait faire
  alors que l'état ne revient pas sur les secteurs écrits dans l'image (`Rewind::blocker`,
  contrôle dans `tests/tt_scsi_dmac_logic.cpp`).
- **Pas-à-pas en STOP.** `Machine::stepInstruction` avançait bien le temps, mais d'un seul
  tour d'attente de Moira par pas quand le 68030 dormait en STOP : sous EmuTOS 512 Kio
  (Falcon sans disque, trames 650 à 720), ~119 000 pas par trame pour 2 500 instructions
  réellement exécutées ; ~17 000 après correction (un pas par instruction ou par événement). Les « 20 millions de pas en 2 s sans activité » de `--state-test-when
  scsi` couvraient ainsi ~200 trames, sans disque SCSI à lire de toute façon. Un pas en STOP
  sans IRQ livrable va désormais jusqu'au prochain événement, par le même saut que
  `runFrame` (`Cpu68k::sleeping`) ; les empreintes d'état après 1 000 à 15 000 pas puis
  `runFrame` sont celles de l'exécution continue. Le headless dit le temps émulé couvert par
  `--state-test-steps` et par un `--state-test-when` sans succès.
- **Trames du bureau d'EmuTOS 512 Kio sur Falcon, chiffrées.** Sans disque, fond vert à la
  trame 1062 et icônes à 1270 ; avec une disquette, 621 et 650. Les relevés antérieurs (838,
  1067, 1275-1300) mesuraient tantôt le fond vert, tantôt les icônes : pas de régression. Le
  reste est fait d'attentes du pilote disquette sur un lecteur vide (3 s chacune, sans
  impulsion d'index : [B] WD177X p. 1-7), du balayage SCSI (16 × 250 ms) et de l'écran
  d'accueil. Hatari a03cd7c3 arrive ~3 s plus tard : son octet IDE pair rend `$FF`, et
  EmuTOS attend 3 s une interface « câble croisé » qui semble occupée ; la valeur réelle est
  [F] (`docs/FALCON_BRINGUP.md` § EmuTOS 512 Kio).
  Explication d'anciennes mesures, retirée de `docs/FALCON_BRINGUP.md` (texte d'origine) :
  Les mesures publiées plus tôt ne se contredisent pas. 838 (avant le lot E) et 1067 (après)
  datent le fond vert ; l'écart de 229 trames est le balayage SCSI devenu fidèle : aucune
  cible ne rend BSY, et EmuTOS abandonne chaque sélection après 250 ms. Avant, les
  registres du 5380 tombaient sur l'ACSI. [F] Le balayage échouait sans doute dès
  l'arbitrage (bit AIP jamais vu), en 10 ms par cible ; hypothèse tirée de
  `scsi_arbitrate()` d'EmuTOS, non tracée. Les trames 1275-1300 relevées au lot A datent les
  icônes, pas le fond vert. Le VIDEL n'y est pour rien (`NEOST_VIDEL_CADENCE=0` donne les
  mêmes trames).
- **Handshake SSI avec un DSP paresseux.** Le Crossbar lisait les drapeaux de demande du DSP
  (PC4 en lecture DMA → DSP, synchro de trame en enregistrement) avant de le synchroniser :
  une demande faite depuis le dernier échange n'était vue qu'au prochain accès hôte ou à la
  VBL, soit ~1 mot par trame vidéo. Le DSP est désormais synchronisé avant la lecture ;
  `tests/crossbar_logic.cpp` le vérifie sans aucun appel manuel au DSP (120 mots en 10 000
  unités contre 0 avant).
- **État IDE forgé.** La reprise d'un état Falcon contrôle aussi le tampon de chaque unité
  (au moins un secteur, au plus 16, et exactement le bloc attendu quand une écriture est
  en attente) et l'échéance de son action (au plus le délai de reset) : un tampon vidé
  faisait lire 512 octets hors du tas au premier événement, une échéance lointaine figeait
  l'IDE (`tests/falcon_ide_logic.cpp`, WRITE BUFFER en attente).
- **État Crossbar forgé.** La fraction unités/période de chaque domaine actif ne se relit
  plus sans contrôle : elle doit valoir celle que `reconfigure()` calcule (un `den` de 2^60
  gelait `runTo`, un `num` de 2^62 débordait). Le repère d'un domaine reste à moins de deux
  périodes du maître avant la date courante (la fenêtre de ±2^32 unités laissait des
  centaines de millions de créneaux au premier `runTo`) ; quartz du bus et horloge externe
  bornés à 100 MHz (`tests/crossbar_logic.cpp`).
- **Tout mode VIDEL valide se sauve.** `Videl::timing` accepte des lignes jusqu'à 4 096
  cycles et des trames jusqu'à ~7,8 kHz ; la sauvegarde refusait un DE fini après 1 024
  cycles (`Machine`) et la reprise une fréquence de plus de 1 000 Hz (`Shifter`) : retour
  arrière et anticipation morts tant que le mode tenait. Bornes alignées (4 096 cycles,
  20 kHz) ; à la reprise, la cadence verrouillée du VIDEL borne aussi son doublement, ses
  unités et ses fréquences (un `dbl` nul ou un `unitCycles` forgé rendait la lecture de HHC
  indéfinie). Test : deux modes extrêmes sauvés puis repris (`tests/selftest_logic.cpp`).
- **Le Crossbar suit le quartz.** Son unité de temps n'était fixée qu'à la construction :
  `Machine::setClocks` (headless `--quartz`, GUI) et `reconfigure` la recalent désormais,
  sans quoi ses cadences restaient fausses de 0,4 % après un passage PAL ↔ NTSC et l'état
  différait de celui d'une session neuve au même quartz.
- **Banc `dsp_lockstep` : un écart de lecture hôte échoue le banc.** Il n'incrémentait qu'un
  compteur local : le code de sortie restait 0. Relancé : 300 graines (2,3 millions
  d'instructions) puis 3 000 graines (22,8 millions), 0 écart, code 0. Le limiteur 48 bits
  et l'inversion de retenue, que le banc ne compare qu'à eux-mêmes, ont au selftest les
  valeurs chiffrées du manuel (UM tableau 4-1 en négatif, tableau 5-5 de la FFT de 1 024
  points).
- **Saut des boucles du DSP et pile système.** Une écriture de SSL ou de SP ne comptait
  pas comme un effet alors que la pile n'est pas dans la clé de comparaison : une boucle
  dont le compteur vivait dans la pile passait pour une attente, et le saut avançait le
  temps sans l'incrémenter (10 tours contre 12 500 au pas à pas, `tests/dsp56001_logic.cpp`).
- **IDE : diagnostic, SEEK, IDENTIFY.** EXECUTE DRIVE DIAGNOSTIC écrit avec DRV = 1 laisse
  le maître choisi (ATA-1 § 9.7 et § 8.1 : Drive/Head = 00h) : son INTRQ et son Status ne
  sont plus masqués. SEEK ne contrôle que l'adresse visée (§ 9.21), plus le Sector Count
  résiduel : un SEEK vers les 255 derniers secteurs ne rend plus IDNF. Les mots 60-61
  d'IDENTIFY plafonnent à $0FFFFFFF (LBA sur 28 bits, § 7.2.8) ; ce dernier point n'est pas
  testé, faute d'image de plus de 128 Gio (le montage lit l'image entière).
- **États hostiles du DSP et du DS1287.** À la reprise : sources d'interruption du DSP
  limitées aux bits 0-18 et 31 (un bit hors domaine servait de décalage indéfini), horloge
  du DSP au plus 2^20 cycles en avance (un compteur forgé le figeait), repère de seconde du
  DS1287 borné (débordement signé dans le changement d'heure). Trois états forgés refusés
  (`tests/dsp56001_logic.cpp`).
- **Port hôte du DSP hors service pendant le reset.** [B] UM § 8.3 et § 10.1 : RESET tenu,
  le port B repasse en E/S générales (PBC à 0). Une écriture du 68030 ($FFA200-$FFA207)
  pendant le reset est ignorée ; elle survivait auparavant, ou non, selon qu'une écriture du
  port A du PSG rejouait le reset, et un TXL écrit en reset posait un mot fantôme pour la ROM
  de bootstrap. La lecture rend toujours les valeurs de reset (bus non piloté sur le
  Falcon : [F]).
- **CIIN du Falcon : constat de relecture infirmé.** La relecture proposait d'interdire le
  cache sur `$00F00000-$00FFFFFF` comme sur le TT. [B] Schéma rév. A feuille 11 : la broche
  CIIN du 68030 est tirée au VCC par R200, rien ne la pilote. NeoST garde donc le défaut
  (aucun inhibit matériel) ; le commentaire de `Cpu68k::ciin` cite la feuille.
- **ACSI inchangé par la branche.** MODE SENSE avait pris les pages du bus SCSI (03h, 04h
  en cylindres de 4 096 blocs, 3Fh de 68 octets) sans garde : l'ACSI des ST, STE, Mega STE
  et TT retrouve sa réponse d'avant (pas de page 03h, cylindres de 128 blocs, 3Fh de 44
  octets) ; aucune source primaire ne décrit le MODE SENSE d'un disque ACSI. La comparaison
  de VERIFY ne se déclenche plus que sur le bus SCSI. Test du contenu de la page 04h sur les
  deux bus (`tests/acsi_transfer_logic.cpp`).
- **Reconfiguration Falcon → autre machine.** L'échéance `Scheduler::DSP` d'une tranche en
  vol est annulée comme celle du Crossbar ; elle tirait une fois après la bascule
  (`tests/dsp56001_logic.cpp`).
- **VIDEL sans couche lisible.** Une largeur de ligne nulle (LWD = 0) sous une cadence
  valide vidait l'image du VIDEL, et l'interface retombait sur l'image ST du Shifter, jamais
  rendue sur Falcon. L'écran est désormais noir, en 640 × 480 ([F] couleur de bordure non
  relevée) ; la reprise d'un état rend la même image (`tests/selftest_logic.cpp`).
- **Seconde du DS1287.** Elle valait la trame verrouillée × la fréquence arrondie, soit
  8 032 500 unités en VGA au lieu de 8 021 247 : horloge 0,14 % lente. Le DS1287 compte sur
  son propre quartz ; sa seconde vaut désormais les unités du bus par seconde. Les profils
  ST, STE, Mega STE et TT ne changent pas.
- **Haut-parleur interne du Falcon audible.** XSPKON (IOA6 du PSG) coupait la sortie
  « haut-parleur » du Crossbar, mais le mélange de l'hôte rendait toujours le casque : la
  coupure n'était jamais entendue. La sortie écoutée se choisit désormais
  (`Machine::setFalconOutput`, headless `--falcon-output headphone|monitor|speaker`, casque
  par défaut) ; test sur le chemin de production (`neost::mixEmulatedFrame`).
- **Headless : l'anneau du DAC du Falcon vidé sans `--sound-dump`.** Personne ne lisait
  ses paires : l'anneau plein (16 384 paires) voyageait dans chaque état. Le scénario
  `sound-dma` de `run_falcon_state.py` passe de 5 555 492 à 5 358 884 octets (−196 608),
  empreintes continue/reprise toujours identiques. Le PSG et le son DMA du ST gardent leur
  chemin. Mesure de banc, pas de test dédié.
- **Borne d'état libretro du Falcon.** `retro_serialize_size` réserve aussi l'anneau du DAC
  plein (196 608 octets), vide quand l'audio est lu à chaque trame mais pas en avance rapide
  sans son ; la borne ne grandit plus en cours de session. Cas `falcon_state` de
  `run_libretro.py` : 10 528 564 octets (10 331 956 avant), 87/87. Le calque IDE n'a pas à
  être réservé : le cœur libretro ne monte pas l'IDE.
- **Dossiers temporaires des tests TT et Falcon.** `falcon_scsi`, `falcon_ide`,
  `tt_scsi_target` et `tt_scsi_dmac` prennent un nom propre au processus : deux arbres de
  travail lancés ensemble ne suppriment plus le dossier de l'autre. Les noms fixes plus
  anciens (selftest ST) ne sont pas touchés.
- **Tests qui ne pouvaient pas échouer.** IDE : « IDENTIFY mot 54 après INITIALIZE »
  comparait 1 à 1 ; il lit maintenant les mots 54-56 de la traduction courante (30
  cylindres, 4 têtes, 17 secteurs). SCSI du Falcon : `$FF860F` n'est plus jugé qu'au bit 3,
  le seul contrat ([C] EmuTOS, TOS 4), les autres bits étant un choix [F]. VIDEL : le
  contrôle « bordures + zone = fenêtre », qui recopiait la formule de `layout()`, est retiré
  (les bordures chiffrées à la main restent dans `testGeometry`).
- **`run_falcon_sound.py` juge la cadence.** La rampe de 1 000 échantillons tourne en
  boucle ; la période de ses replis dans le dump à 48 kHz donne la cadence du DMA :
  49 170,2 Hz mesurés pour 49 169,9 attendus (25,175 MHz / 512), tolérance 0,2 %.
- **Avis de licence.** Le paragraphe « WITHOUT ANY WARRANTY » des avis d'ARAnyM est
  recopié dans `Dsp56001.cpp`, `Dsp56001Ops.cpp`, `Dsp56001Disasm.cpp`, `Dsp56001Core.hpp`
  et `THIRD-PARTY.txt` (GPLv2 § 1) ; `Dsp56001.hpp` et `Videl.cpp` ont leur ligne de
  copyright et de provenance ; `THIRD-PARTY.txt` compte le VIDEL parmi les parties de
  Hatari redistribuées.
- **`run_falcon_video.py` juge bordures et fréquence.** En plus de la zone active : la
  fréquence de trame (VGA 60 Hz ; RGB et TV 50, 59 ou 60 Hz) et, pour dix modes, les
  bordures horizontales relevées au lot A (échelon snapshot, pas une mesure). 36/36 en
  complet sur EmuTOS 512 Kio et TOS 4.04.
- **Images IDE au format du 68030.** Reconnues au montage à leur table de partitions AHDI
  (identifiant lisible tel quel en `$1C7` ; [D] Hatari `HDC_PartitionCount` @ a03cd7c3 teste
  la condition inverse, son ordre natif étant l'inverse de celui de NeoST) ; leurs mots sont
  échangés à la lecture comme à l'écriture. Test : lecture
  et écriture d'un secteur d'une telle image (`tests/falcon_ide_logic.cpp`).
- **NVRAM d'usine du Falcon selon le moniteur et la région.** Les préférences par défaut
  portaient toujours le mode VGA sans bit PAL : sur RGB, TOS 4.04 démarrait en NTSC. Tant
  que la RAM du DS1287 garde une image d'usine, chaque reset y pose `$001A` (VGA, mono) ou
  `$010A` avec le bit PAL de `os_conf` (RGB, TV ; [C] EmuTOS `FALCON_DEFAULT_BOOT`). TOS
  4.04 sur RGB : 50 Hz (841 × 566) ; EmuTOS US : 60 Hz ; EmuTOS FR sur TV : 50 Hz. Les
  bordures PAL ont leur table dans `run_falcon_video.py` (droite plus large de 1 à 2
  pixels) ; test dans `tests/falcon_nvram_logic.cpp`.
- **Démarrage silencieux de TOS 4.04 : fidèle.** Sur 600 trames sans disque, TOS 4.04
  n'écrit au PSG que le registre 14 (port A, sélection de lecteur : `$E045A2-$E045BE`, 51
  fois) et son initialisation par `movep.l` (`$E025E2-$E0263C`) ; au Crossbar, `$FF8938`
  et l'horloge `$FF8960`, jamais `$FF8901` (aucune lecture DMA). Le dump son est nul à
  l'échantillon près. Pas de son de démarrage à rendre ([C] trace de la ROM ; l'oracle
  Hatari n'a pas été écouté).

## 2026-12-04 — Falcon030 : sauvegardes d'état ; GUI et cœur libretro

- **L'état du Falcon se sauvegarde.** Le refus « Falcon save states are not supported yet »
  disparaît du cœur et du headless. Après l'en-tête commun viennent le moniteur, le
  coprocesseur et l'identité des disques IDE et SCSI, refusés proprement s'ils diffèrent ;
  puis les sections `falcon-dsp`, `falcon-bus` ($FF8007, DS1287, VIDEL avec sa trame
  verrouillée et son image), `crossbar`, `falcon-ide`, `falcon-scsi`. Le Scheduler porte
  toutes ses sources sur ce profil : une échéance DSP, XBAR, IDE ou SCSI_F en vol n'est plus
  perdue. Les formats ST, STE, Mega STE et TT ne bougent pas (version d'état inchangée).
- **Ce qui se re-dérive.** Les lignes GPIP3 (HREQ), GPIP5 (IDE, SCSI) et GPIP7 (SNDINT) sont
  reprises au dernier niveau signalé par leur puce, sans front : un front de la session
  d'avant la reprise aurait levé un canal que l'exécution continue n'a jamais vu. Le repère
  d'horloge du DSP est borné, l'image du VIDEL aussi.
- **Juges.** `tools/run_falcon_state.py` (palier complet, `--quick`) : sept scénarios (TOS 4.04
  sans disque, DSP occupé, son DMA, IDE et SCSI sous EmuTOS 512 Kio, modes VIDEL entrelacé et
  16 bits) ; les empreintes après une reprise sont celles de l'exécution continue, et des
  reprises au pas d'instruction près tombent dans une commande IDE, un DMA SCSI, un DMA son
  et le DSP en exécution (`--state-test-steps`, `--state-test-when` du headless).
  `neost-fuzz-state` mute aussi un état Falcon, en visant ses sections. États autonomes :
  calques IDE ; retour arrière refusé avec un disque IDE ou SCSI monté, comme l'ACSI.
  Taille : 6,3 Mo avec 4 Mio, 16,8 Mo avec 14 Mio.
- **Interfaces.** GUI : coprocesseur et modèle, moniteur VGA/RGB/TV/mono, IDE maître et
  esclave, SCSI, pas d'ACSI ; clés `falcon_monitor=`, `fpu_model=`, `ide=`, `ide2=`, relues
  par `--from-cfg` (qui monte aussi `scsi=` sur Falcon). Cœur libretro : machine Falcon030,
  options de moniteur et de coprocesseur, NVRAM en SAVE_RAM, disque dur sur le 5380, borne
  d'état qui réserve l'image du VIDEL la plus grande (cas `falcon_state` de
  `run_libretro.py`).

Taille d'un état du Falcon avant le format v75, retirée de `docs/FALCON_BRINGUP.md` § « Sauvegardes
d’état » (texte d'origine) :

Mesures (TOS 4.04, 4 Mio, VGA, avant le format v75) : 6 317 348 octets, dont 4,19 Mo de
ST-RAM, 1,23 Mo d’image du VIDEL, 138 Kio de DSP et 460 Kio de tampon du Shifter ST, retiré
au format v75. Avec 14 Mio, il pesait 16 803 108 octets. Dans le cœur libretro, la borne d’un
état Falcon de 4 Mio était d’environ 10,3 Mo (réserve de l’image du VIDEL comprise) ; la
largeur portée à 2 048 pixels (2026-12-04, démo « 1600 x 600 ») y ajoute 4 Mio (calcul,
non remesuré).

## 2026-12-04 — Falcon030 : le VIDEL

- **Une puce à part entière.** `core/Videl.cpp` prend toute la plage `$FF8200-$FF82FF` et la
  palette `$FF9800` sur Falcon. `updateFalconFrame` et les latches du Bus disparaissent. Compteur
  vidéo lisible et inscriptible, `$FF8260` qui recharge LWD et VMD, défilement fin, SPSHIFT,
  registres de timing, HHC et VFC suivant le faisceau.
- **Cadence tirée des registres.** Une demi-ligne dure HHT + 2 unités et un champ VFT + 1
  demi-lignes ([B] spécification Falcon d'Atari, 26 août 1992). L'horloge vaut 25,175 MHz ou le
  quartz du bus. HBL, Timer B et VBL suivent les lignes du VIDEL : VGA 255 cycles et 525 lignes,
  RGB PAL 512 × 313 comme le ST, mono 224 × 501. Une ligne NeoST est une ligne source ; les
  trames de 262,5 ou 312,5 lignes alternent les arrondis. Hatari garde les géométries du ST.
- **Image.** 1 à 8 plans, 16 bits et overlay, palettes ST et Falcon, lignes doublées,
  entrelacé, moniteurs VGA, RGB, TV et mono. Bordures d'après HBE/HBB/HDB : le diviseur de 16
  du mode ST ([C] tables de TOS 4.04) et la conversion des unités en pixels corrigent Hatari.
  Le bureau de TOS 4 sur VGA passe de 320 × 200 à 336 × 200 (8 pixels de chaque côté) ; les
  pixels de sa zone active ne changent pas (`run_falcon_boot.py`).
- **Juges.** Selftest par table sur les modes de TOS 4.04 (`tests/videl_logic.cpp`) ; banc
  `tools/run_falcon_video.py` au palier `full` : modes posés par `Setscreen`, image comparée à
  la vérité terrain sous EmuTOS 512 Kio et TOS 4.04, et à Hatari avec `--hatari`.

## 2026-12-04 — Falcon030 : SCSI 5380 par le DMA ST ; TT : MC68881 au choix

- **Cœur NCR 5380 partagé.** La puce, le bus et les cibles quittent `TtScsi` pour
  `io/Ncr5380`. Le TT n'y ajoute que son DMAC et son IRQ, dans le même format d'état.
  Deux citations fausses du Design Manual sont corrigées : la sélection est au § 7, et le
  délai de sélection revient au pilote (SCSI-2 § 5.7.17, 250 ms).
- **SCSI du Falcon.** Le 53C80 répond au DMA ST en mode HDC, sur le registre que donnent les
  bits 2-0 de `$FF8606` (schéma rév. A feuille 7). Son DRQ est servi par l'adresse et le
  compteur du DMA disquette :
  - le compteur passe sur 14 bits ;
  - les octets passent à l'échéance `Scheduler::SCSI_F`, au plafond de 2 Mo/s ;
  - l'IRQ de phase rejoint GPIP5 en ET avec le FDC et l'IDE ;
  - EOP reste inactif, donc pas d'IRQ de fin de compte, à la différence de Hatari ;
  - l'adresse de fin prend 16 octets de plus quand le compte coupe DATA IN ;
  - XRESET remet la puce à zéro.

  `--scsi` est accepté sur Falcon et `--acsi` y est refusé. TOS 4.04 exécute le secteur
  racine de la cible 0 et EmuTOS 512k monte C: (`run_falcon_scsi.py`, ajouté au palier complet
  avec `run_falcon_ide.py`). Section d'état `falcon-scsi` prête.
- **`$FF860E/F` relisible sur Falcon, bit 3 à 0.** TOS 4 et EmuTOS bouclent sur ce bit avant
  un DMA SCSI ou une écriture disquette. La lecture rendait `$FF` : les deux chemins se
  seraient bloqués.
- **Diagnostic corrigé.** La phase blanche d'EmuTOS 512k sans disque vient du pilote
  disquette (READ SECTOR sur un lecteur vide, 3 s par essai), pas du SCSI. Le balayage SCSI,
  désormais fidèle, ajoute environ seize sélections de 250 ms : le bureau apparaît à la trame
  1067 au lieu de 838 (60 Hz, 4 Mio).
- **Entrées GPIP1 et GPIP2 du Falcon** détachées de DCD et CTS : ACK de l'imprimante et
  « MIDI » selon le Service Guide, IO1 relié à PRTACK sur le schéma. Repos haut, [F].
- **RAM externe du DSP.** Les 32 K mots et les miroirs X/Y sont maintenant sourcés par la
  DevDoc (Hardware.25) et le Service Guide. Le schéma rév. A porte des MCM6264 de 8 K sur une
  empreinte de 32 K : c'est un peuplement de prototype.
- **TT et Falcon : `--fpu 68881`.** Le manuel du TT livre une MC68881, remplaçable par une
  MC68882, qui reste le défaut. Moira distingue les deux par leur cadre FSAVE.

## 2026-12-04 — Falcon030 : port IDE et horloge DS1287

- **Port IDE.** Deux unités ATA, maître et esclave, répondent sur `$F00000-$F0003F`
  (`--ide`, `--ide2`). Le protocole est écrit d'après le brouillon ATA-1 X3T10/791D rév. 4c,
  et l'esclave absent suit la méthode 1 d'ATA-2 et ATA-3. Le câblage est lu sur le schéma
  rév. A (feuilles 2 et 4) : registres 8 bits aux adresses impaires, données en cycles
  16 bits droits, INTRQ en ET avec le FDC sur GPIP5, RESET- tenu par IOA7 du PSG. Le port ne
  fait plus d'erreur de bus, disque monté ou non. TOS 4.04 amorce le secteur racine du
  maître, et ne l'amorce pas dans l'ordre du CPU. EmuTOS 512k monte C: et lance son dossier
  AUTO (`tools/run_falcon_ide.py`). Écarts avec Hatari, la norme primant : Drive/Head relu
  00h après reset, DRQ montré par une lecture avortée, mode MULTIPLE désactivé au reset,
  commandes postérieures à l'ATA-1 refusées.
- **Horloge DS1287.** Le registre C rend PF, AF, UF et IRQF par scrutation, les alarmes
  prennent le code « indifférent » et DSE suit la règle Dallas (premier dimanche d'avril).
  Le schéma montre IRQ, SQW et CKO sans fil et RESET sur le circuit de mise sous tension :
  le bouton reset ne touche plus la puce. La table périodique et le test d'alarme sont
  partagés avec le MC146818A du TT, dont le format d'état ne change pas.

## 2026-12-04 — Falcon030 : socle, disquette HD, COMBEL, DSP56001 et Crossbar dans la machine

- **Socle.** La table MMIO du Bus porte un masque de profils, si bien que des lignes Falcon
  recouvrent celles du STE sans que leur ordre compte. COMBEL, VIDEL, NVRAM, palette, DSP et
  Crossbar y passent. Le Scheduler gagne les sources `DSP`, `XBAR`, `IDE` et `SCSI_F`, et le
  format d'état du TT ne change pas. Le port IDE `$F00000-$F0003F` devient routable.
- **Interruptions du Falcon.** Niveaux 6 (MFP et DSP), 5 (SCC), 4 et 2 ([B] Service Guide
  § 2.1.5.2) ; à l'IACK de niveau 6, le DSP présente IVR avant le MFP. GPIP3 reçoit HREQ et
  non plus le blitter, GPIP7 SNDINT et non plus le moniteur, GPIP5 le FDC, l'IDE et le SCSI
  ([B] § 2.3.3.2 et schéma rév. A). Le SCC est branché.
- **Disquette.** Lecture octet de `$FF8604-07` sans bus error ([A] relevés `fal_n_b`,
  `fal_c_b`). Densité HD contrôlée par `$FF860E`, horloge FCCLK du COMBO.
  `run_falcon_boot.py 404 --hd` lit un programme AUTO sur une disquette de 1,44 Mio.
- **COMBEL.** 8 MHz au reset ([B] DevDoc Hardware.10), bit de démarrage à chaud gardé au
  reset à chaud. `$FF8006` donne le moniteur mono, RGB, VGA ou TV (`--monitor`).
  `--fpu` pose une MC68882 (TOS 4.04 : `_FPU = $00020000`). `$FF8961` est en écriture
  seule et les bits 2-7 de `$FF820A` sont à 0.
- **DSP56001 dans la machine.** Port hôte, reset par IOA4 du PSG ([B] schéma rév. A
  feuille 2), oscillateur propre de 32 MHz (feuille 13), HREQ sur le niveau 6 et GPIP3.
  Le DSP est rattrapé à chaque accès, à la VBL, et par tranches quand ICR autorise HREQ.
  Les boucles d'attente sont sautées sans changer l'état. Au démarrage, TOS 4.04 charge
  son noyau DSP. `run_falcon_dsp.py` vérifie `Dsp_ExecBoot` et `Dsp_BlkUnpacked`.
  Coût mesuré : nul au bureau ; +30 % pour un DSP occupé en continu.
- **Crossbar câblé.** Le Crossbar décode `$FF8900-$FF8943`. Il reçoit l'échéance
  `Scheduler::XBAR`, sort SNDINT sur GPIP7 et SOUNDINT sur TAI, et commande le
  haut-parleur par IOA6 ; le SSI le relie au DSP. Le son sort par `Crossbar::render` dans
  les six frontends, et `run_falcon_sound.py` retrouve une rampe 16 bits dans `--sound-dump`.
- **Horloges.** Le schéma rév. A donne un quartz de 32,084988 MHz en PAL (32,215905 MHz en
  NTSC) pour le COMBEL et le VIDEL. Un oscillateur séparé de 32,000 MHz alimente le DSP. Le
  profil garde donc le quartz de la région.
- **EmuTOS 512 Kio.** Son écran blanc des trames ~300 à ~750 vient de l'attente
  `wait_dma_complete` du SCSI Falcon, absent ; le bureau apparaît ensuite.

## 2026-12-04 — TT030 : horloge, son, cache, SCSI et ports d'après le schéma

- **Horloge du TT.** Un seul oscillateur de 32,215905 MHz (U203, schéma C301762-001
  feuille 2), quelle que soit la région du TOS : `auto`, la GUI, le headless et libretro
  donnent ce quartz au TT, qui ignore l'option. La ligne VGA tombe à 31,46 kHz (fiche
  PTC1426), la trame à 59,81 Hz, et l'ECL à 71,624 Hz (manuel du TTM195). Les bureaux de
  `run_tt_boot.py` gardent leurs empreintes. Un état TT pris avant ce changement est
  refusé (quartz de l'en-tête).
- **Son DMA du TT.** Le shifter son U800 ne reçoit que CLK16F et CLK2 (schéma f. 2 et 8) :
  un échantillon à 50 kHz dure 160 cycles, soit 50 337 Hz, et non les 50 066 Hz du STE que
  recopie le manuel matériel p. 26. Diviseurs [D] Hatari `dmaSnd.c @ a03cd7c3`.
- **CIIN du 68030.** Les E/S de `$00F00000-$00FFFFFF` (cartouche comprise), le VME et les mêmes
  zones de l'image ST ne passent plus par le cache de données ([B] manuel § V p. 21-22), par le
  crochet `ciin` de Moira, TT seul. Le cache servait la valeur périmée d'un registre relu.
- **DMAC SCSI.** La lecture de `$FF8715` efface b et z et relâche GPIP5 ; erreur de bus et fin
  de compte coupent le DMA ([B] manuel § II.6.1 et § V p. 25). `run_tt_scsi.py` fait échouer
  un READ(6) sur `$C00000`, puis le reprend.
- **Ring Indicator du TT.** GPIP3 du second MFP porte RI du port Modem 2, actif bas ([B] manuel
  p. 30, schéma f. 6) ; la note « bit 6 » du § III.3 est une coquille.
- **Grades du TT.** Adresses du DMA SCSI, largeur des ports d'E/S, horloges et adresses du SCC,
  TAI du MFP2 à la masse, période ligne VGA : passés en [B] après relecture du manuel (OCR) et du
  schéma. Contradiction interne du manuel sur les GPR du SCU notée dans `Scu.hpp`.
- **Cible SCSI-2.** START STOP UNIT rend GOOD sur le bus SCSI ; VERIFY(10) compare les données ;
  MODE SENSE sert les pages 03h et 3Fh (68 octets) ; READ(12) est refusé comme opcode invalide ;
  un message étendu (SDTR) est rejeté par MESSAGE REJECT ([B] brouillon SCSI-2 X3T9.2/375D
  rév. 10L). La page 4 compte des cylindres de 4 096 blocs, comme la page 3 ([D] Hatari
  `a03cd7c3`), sur ACSI aussi.
- **Sept cibles SCSI.** `--scsi N:image`, clés `scsi1` à `scsi6`, « More SCSI targets » dans
  l'interface ; l'ID 7 du TT est refusé. TOS 3.06 amorce un disque placé en cible 3.
- **Ports série du TT.** `--serial1-dump`, `--scc-a-dump` (prise Serial 2 seulement, selon PA7) et
  `--modem-port serial1` ; banc `tools/run_tt_serial.py`.
- **Frontends du TT.** NVRAM sur pile en `RETRO_MEMORY_SAVE_RAM` dans libretro ; lecteur DD ou
  HD dans l'interface, `neost.cfg` (`tt_floppy`) et libretro.
- **68030 sous PMMU.** Selftests d'une lecture utilisateur de `$0` complétée par le gestionnaire
  (DF effacé, RTE) et d'une sonde VME par page traduite suivie de PTESTR (cas des commits Hatari
  ceb05b1d et 19c24878). Retard XSINT → TAI : l'horloge CLK2 de U309 est lue sur le schéma f. 3,
  le reste ne l'est pas, modèle inchangé.

## 2026-12-03 — Chasse aux bugs en cinq zones ; Moira `5011f37f` ; format d'état v73

Cinq audits (libretro, CPU et états, stockage, puces, interfaces), 52 constats ; chaque
correctif a son test ou sa raison de ne pas en avoir. Porte CPU contre le binaire d'avant,
horloge IKBD et champ v73 mis à part : 433 scénarios sur 434 ; l'écart (suite Q du
diagnostic Mega STE) vient de TxIP.

- **Moira amont** `57a7035f` → `5011f37f` (PR #58) : un cycle RMC du 68030 est une écriture
  pour le MMU. Régression de cette PR corrigée ici (PR amont #59) : les lectures
  d'instruction de CAS, CAS2 et TAS étaient traduites comme des écritures ; sur Falcon, le bit M
  de la page de ROM ($7F8) était posé à tort. RAM du Falcon identique à celle d'avant (TOS 4.02
  et 4.04).
- **Reprises d'état.** Une reprise refusée pendant une instruction garée (blit HOG) laisse la
  session intacte. La copie de secours se relit sans contrôle ; si elle ne peut pas être
  rendue, la machine est remise à zéro et le dit. `saveState` refuse, avec le motif, un état
  que le chargement refuserait. Le corps d'un état ne change plus la taille de RAM, la base
  ni la version du TOS, le FDC rapide, la présence EtherNEC/NetUSBee.
- **Format v73** : champ ID d'une piste `.st` réécrite (un READ SECTOR repris au mauvais
  instant finissait en RNF) ; calque ACSI absolu du cœur libretro.
- **68030** : l'instruction reprise après un cycle complété par le gestionnaire finit avant
  l'interruption en attente et avant la trace d'un RTE tracé (patch Moira, PR amont #60). **68881** (Mega STE) : FMOVE
  vers la mémoire laisse les codes condition. **STE** : une bus error au milieu d'un accès
  mot ne laisse plus la largeur d'accès à 2 (ombre impaire du PSG muette). Un reset efface la
  VBL et la HBL retenues. Plusieurs machines vivantes lisent leur propre instance.
- **Stockage.** Compagnon `.wd1772` : les écritures d'un autre dump du même nom ne sont plus
  perdues, un compagnon illisible est copié en `.wd1772.bak`. Réécritures `.msa` et `.wd1772`
  (`util/HostFile`) : lien suivi, droits gardés, lecture seule refusée. Une image dont la
  taille a changé refuse l'état. GEMDOS hôte : états sauvés puis refusés (Fsfirst raté,
  fichier passé en lecture seule), séparateur final et jokers jugés comme la ROM [C].
  Zip : total des disquettes borné à 256 Mo.
- **Puces.** Instruction RESET : coupe un blit ([B] netlist 4051/ST-4082). MFP : un timer qui
  quitte le délai garde son compteur ([B] MC68901 § 5.1.1, 5.2.1). SCC : TxIP sur le vidage du
  tampon, TxIE validé ([B] UM0109 p. 49-50) ; état TT refusé quand le canal B tourne sur
  /RTxC. YM du TT : niveau et filtres du STE ([B] manuel TT § III.9 ; rapport YM/DMA [F]).
  Horloge de l'IKBD sur le quartz en service (elle avançait de 3 min 50 s par jour). Dates
  du son DMA bornées à la relecture.
- **Cœur libretro.** Disques durs (état autonome v4) : un état désigne le disque entier, la base
  qu'il suppose et le calque de la session ; le reprendre remet aussi le disque dur comme il
  était alors. La base est un bloc nommé par son empreinte : 0,95 ms par sauvegarde et 0,18 ms
  par reprise à 20 Mio installés, rien de plus que sans rien d'installé sous anticipation. Repli de TOS entre deux ROM de même version sous
  anticipation et netplay. Touches coincées (rappel clavier, clavier virtuel). Écritures
  jetées puis gardées : disquettes A et B recopiées entières. Archives : extraction
  interrompue, `.zip` donné comme disquette, noms en « # » ou « | ». Triches oubliées au
  déchargement.
- **Interfaces et réseau.** Modem Hayes : une liste blanche illisible le coupe, au lieu de
  lever toute limite. MIDI hôte : un appareil occupé se re-tente sans fermer les autres ;
  statut rappelé en entrée ; le MTC s'arrête avec l'horloge du ST ; la panique ne perd plus de
  messages. EtherNEC ou NetUSBee refusé : plus de reset. Borne, Retina, Web : entrées tenues
  et bandeaux. macOS : une configuration neuve ne va plus dans `NeoST.app/Contents`.
- **Harnais.** Options sans effet du headless refusées ; un binaire ou une ROM libre absents
  rendent 2 ; `check_frame_grid` exige une trame relevée par trame jouée.
- **GEMDOS hôte, état v73** : l'état porte l'empreinte du contenu de chaque fichier ouvert
  (`io/GemdosContent`). Réécrit à taille égale, un fichier garde sa date, et l'état d'une autre
  session s'y reprenait : il est refusé, le fichier nommé, la session intacte. La reprise dans la
  même session (anticipation, états successifs) passe comme avant. Une lecture entière à la
  première sauvegarde, puis environ 3 µs par fichier ouvert. Pas de date de changement sous Windows.
- **Session perdue** (reprise refusée et copie de secours inapplicable) : la machine repart
  comme neuve, dans sa configuration, médias et pile du TT gardés ; un simple hardReset gardait
  l'horloge de l'état à moitié lu. L'interface, le retour arrière et le cœur libretro le disent.
- **Vu sur du réel** : CoreMIDI à points virtuels (un synthé relancé en moins d'une seconde
  restait muet), session graphique Retina (au démarrage, l'avis d'une liste blanche illisible
  était effacé par celui du MT-32), page web sous Chromium.
- **Cœur libretro dans RetroArch 1.22.2** (macOS, arm64) : le retour arrière n'enregistrait rien, la
  taille d'un état grandissait pendant le démarrage ; elle est fixe (`state_size_fixed`). Plus
  d'erreur « Failed to set initial disc index » (`disk_control_initial`). Anticipation, états,
  triches, disquettes et options vus. Reste : `neost-rf` en GLSL 1.30 ne compile pas avec le
  pilote `gl` de macOS (GLSL 1.20). SCSI du TT éprouvé dans l'état autonome ; noms accentués sous
  Windows (compilé, non exécuté).
- Non vérifié : appareil MIDI physique, manette réelle, Windows exécuté, Android.

**Cœur libretro, lots du 2026-12-02 et du 2026-12-03** — récit retiré de `docs/LIBRETRO.md`, qui ne garde
que la règle en vigueur, le symbole et le cas du banc (texte d'origine) :

Lots du 2026-12-02 et du 2026-12-03 (banc `tools/run_libretro.py` : 86 cas) :

- **Robustesse** (2026-12-03) : `tools/run_libretro.py --asan` passe les 84 premiers cas sous
  ASan+UBSan sans erreur (les fichiers C du SDK LZMA sont bâtis sans le contrôle
  d'alignement : accès non alignés voulus par l'amont). `tools/libretro_fuzz.py` (graine
  fixe, dix étages : charges et décharges répétées, options changées à chaud, états
  tronqués ou corrompus, triches malformées, profils abîmés, clavier ouvert pendant un
  chargement ou une reprise) ne trouve aucun plantage sur trois graines.
- **Anticipation et netplay sur la collection** (`tools/libretro_sync_campaign.py`, médias
  privés, local) : 98 images sur 98 (60 ST, 23 STX, démos ; aucune IPF), chargement et
  démarrage accélérés actifs, chacune jouée simplement, sous anticipation simulée de deux
  trames avec retours arrière, et par un invité qui rejoint à la trame 700 depuis un autre
  processus. Clavier virtuel ouvert à la jonction : 23 STX sur 23. Ce que la campagne a
  fait corriger :
  - l'INF virtuel du démarrage automatique GEMDOS était hors de l'état : une trame
    d'anticipation le consommait et la trame rejouée ne lançait plus le programme (Bombjack
    sous TOS 1.04). Il est dans la section GEMDOS de l'état (**format v72**, cas
    `autorun_runahead`) ;
  - un état se charge désormais pendant qu'une instruction est garée par un blit HOG
    (l'instruction est abandonnée une fois l'état validé EN ENTIER, la garde `inSlice_` du
    blitter baissée par l'abandon ; refusé, il la laisse garée et intacte) ;
  - **le module joue `runFrame` sans coroutine**, comme Android, le web et les builds ASan :
    chaque `retro_run` finit sur une frontière d'instruction et `retro_serialize` n'est plus
    jamais refusé pour une instruction garée. Émulation identique ; un blit de plusieurs
    trames tient un seul `retro_run` plus longtemps. Choix à confirmer par l'auteur (TODO) ;
  - un redémarrage automatique (STE, 4 Mo) survenu dans une trame d'anticipation : l'état
    d'avant le redémarrage, refusé par la nouvelle machine, reconstruit l'ancienne et s'y
    charge (Stardust, New Zealand Story ; cas `restart_runahead`). La ROM se compare par son
    empreinte : le repli de TOS passe d'EmuTOS FR à EmuTOS US, de même version (cas
    `tos_fallback_runahead`). Les compteurs du `Bus`
    qui décident de ces redémarrages se comptent depuis un repère pris à chaque reprise ;
  - un invité du netplay qui rejoint après le redémarrage de l'hôte reconstruit la machine
    de l'hôte (ce qui diffère doit être en automatique : machine, TOS ou RAM ; cas
    `netplay_join_after_restart`, `netplay_join_after_tos_fallback`). Depuis le 2027-01-01, un joueur seul aussi : il
    relance un jeu passé en STE et recharge aussitôt son état, ou RetroArch le fait à l'ouverture ; l'état était refusé
    (cas `state_after_auto_restart`). Si l'état est refusé quand même, la partie en cours revient —
    après contrôle du CRC de l'état, de la taille de RAM et de la ROM, sans quoi rien n'est
    touché ;
  - `Machine::desktopMousePosition` ne garde plus de cache : fonction pure de la RAM (cas
    `state_line_a_lookup`) ;
  - les octets bruts d'un catalogue non FAT n'entrent plus dans le journal du frontend.
- **RetroArch 1.22.2 (macOS arm64, Vulkan), piloté sans main le 2026-12-03** (config et dossiers
  jetables, commandes par l'entrée standard, EmuTOS) : chargement, image, son CoreAudio,
  options, sauvegarde et reprise, état automatique à la fermeture et à l'ouverture avec un
  disque dur, Disc Control, fichier de triches, anticipation à une et à deux instances, trames
  préemptives, préréglage `neost-rf` en slang (glcore, Vulkan). Deux défauts du module corrigés :
  - le **retour arrière** n'enregistrait rien : RetroArch prend la taille d'un état au
    chargement et ignore les suivants si `retro_serialize_size` grandit, ce qu'elle faisait
    au fil du démarrage. Elle est maintenant fixe (cas `state_size_fixed`) ;
  - `set_initial_image`, offert et refusant, faisait afficher « Failed to set initial disc
    index » au démarrage d'un contenu sans disquette (cas `disk_control_initial`).
- **Campagne de compatibilité du 2026-12-03** : même score avant et après les lots (53
  jeux, 13 autres, 8 bureaux, 7 noirs sur 81 sous TOS Atari). Chaque écran hors jeu a été
  relu : trainers en attente d'une touche, disquettes de données, Epic qui demande son
  disque 2 ; Great Giana Sisters, Shadow Warrior et Stardust (disque 1) donnent la même
  image que Hatari. Aucun défaut de compatibilité confirmé.

## 2026-12-03 — Cœur libretro : clavier virtuel, manettes, triches, options, shaders

Branche `libretro-best`, six lots ; banc `tools/run_libretro.py` à 68 cas.

- **Clavier virtuel et aide** (`src/libretro/Osk.cpp`) : clavier du ST dessiné dans une
  copie de la trame, légendes lues dans la ROM du TOS, navigation à la manette, au toucher
  et à la souris, écran d'aide avec pause. Son état d'entrée voyage dans l'état sérialisé
  (bloc `LROSK1`) : anticipation, retour arrière et netplay tapent les mêmes touches.
- **Manettes** (`src/libretro/InputMap.cpp`) : chaque bouton des joueurs 1 et 2 se lie à
  un tir, un tir automatique, une touche du ST, un bouton de souris ou une action ;
  échange des ports à chaud ; périphériques par port (souris, Jagpad, palettes, adaptateur
  parallèle quatre joueurs — ces trois derniers sans programme témoin) ; profils par jeu
  (`data/libretro/input_profiles.txt`). État d'entrée dans le bloc `LRINPT1`.
- **Triches** (`retro_cheat_set`) : écritures octet, mot, long et conditionnelles, avant
  chaque trame émulée, hors de l'état.
- **Options du joueur** : aspect télévision (1,47 à 50 Hz, 1,23 à 60 Hz) ou moniteur,
  volumes du YM2149 et du son DMA, séparation stéréo, norme vidéo imposée, démarrage
  accéléré, lecteur B, protection en écriture (`Fdc::setForceWriteProtect`), écritures
  jetées, témoins des lecteurs, messages en français.
- **États deux fois plus rapides** : CRC-32 d'ARMv8 en trois flux (`src/util/Crc32.cpp`),
  `saveStateWithMedia` sans tampon intermédiaire ; 0,26 ms par sauvegarde au bureau contre
  0,52. Valeurs et format inchangés. Banc `tools/libretro_bench.py`, build PGO+LTO
  `tools/build_libretro_pgo.sh` (non branché sur les paquets).
- **Shaders** : GLSL généré depuis le slang pour le pilote « gl » (`tools/slang_to_glsl.py`,
  `tools/check_glsl.py`, `tools/render_shaders.py`) ; préréglage `neost-rf`, composite PAL
  (Rec. ITU-R BT.470-6). Le masque du verre est décalé de 0,2 cellule : le centre de
  l'écran tombait sur une de ses marches.
- **Robustesse et déterminisme** : banc sous ASan+UBSan (`--asan`), fuzz de l'API
  (`tools/libretro_fuzz.py`), anticipation et netplay sur 98 images de la collection
  (`tools/libretro_sync_campaign.py`). Corrigés : INF du démarrage automatique GEMDOS mis
  dans l'état (**format v72** ; les états v71 sont refusés), reprise d'état pendant une instruction garée par un blit
  HOG (garde `inSlice_` du blitter remise à zéro), redémarrages automatiques sous
  anticipation, jonction netplay après un redémarrage de l'hôte, état hôte du pointeur et
  des touches sérialisé (bloc `LRHOST1`), `desktopMousePosition` sans cache. Le module
  joue `runFrame` sans coroutine.
- **Sources** (2026-12-03) : la matrice du Jagpad et le câblage de l'adaptateur parallèle
  passent du grade F à une mesure tierce sur vrai STE (JOYTEST) ; les rangées du pad
  sélectionnées ensemble se lisent en parallèle (FAQ des ports étendus, 1996), écart voulu
  avec Hatari ; le quartz couleur séparé et la boucle à phase asservie du modulateur sont
  sourcés par le manuel de service 520ST/1040ST et par le schéma Atari C070231 (quartz PAL
  de 32,084988 et 4,433618 MHz, 283 périodes de sous-porteuse par ligne). Les paquets macOS sortent du build
  PGO+LTO (`release.yml`, job `libretro`).
- **Mesure face à hatariB 1.1** (même Mac, réglages par défaut de hatariB) : reprise d'état
  0,26 ms contre 5,85, trame affichée avec une trame d'anticipation 2,56 ms contre 7,99 au
  bureau ; hatariB émule en revanche une trame nue plus vite (0,76 ms contre 1,00 au
  bureau, 1,11 contre 2,01 sous un programme). Tableau → `docs/LIBRETRO.md`.
- Non vérifié : un vrai RetroArch, un pilote GLES, Android. Détail et limites →
  `docs/LIBRETRO.md` ; restes → `TODO.md` § 7.

## 2026-11-30 — Moira amont : `67e7a468` → `57a7035f`

- Quatorze commits de l'amont intégrés par fusion à trois voies : interface
  d'états de Moira (`serialize`, `checksum`, `copyState`, `clearState`),
  sérialiseurs des caches, du FPU et de la PMMU, délégués `acceptsTasWrite`,
  `handleIllegal`, `handleTrap`, `ciin` et `didChangePC` (option
  `MOIRA_NOTIFY_PC`), décodage PMMU du 68EC030.
- Les deux corrections 68030 de NeoST sont désormais dans l'amont : adresse de
  faute logique (PR #55) et trame de bus error autoportante avec le bit RM
  (PR #56). Elles ne sont plus des patches locaux.
- Six fichiers en conflit : texte amont pour les deux PR ; le reset gardé, le
  verrou TAS et le délégué GEMDOS de NeoST gardent leur forme, avec les appels
  amont ajoutés. Les nouveaux délégués ne sont pas surchargés : comportement
  inchangé.
- Format d'état inchangé (v71). `Cpu68k::coreChecksum()` expose le checksum de
  l'amont : un test vérifie qu'un état rechargé le reproduit, sur ST et sur TT au
  milieu d'un gestionnaire de bus error.
- Empreintes `--arch-hash-every` identiques avant/après (ST, STE, Mega STE, TT),
  état complet identique sur TT et ST, sondes Falcon identiques ;
  `tools/run_moira_runner.sh` passe à la nouvelle épingle sans adaptation, tests
  des deux PR compris. Détail → `extern/moira/NEOST_VENDOR.md`.

## 2026-11-30 — MC68030 : fautes de donnée imbriquées et CAS/TAS

- Une bus error de donnée survenue dans le gestionnaire d'une autre ne fait plus
  perdre la complétion de la première : le RTE du gestionnaire externe rejouait
  le cycle, qui refautait (17 fautes au lieu d'une, sans fin). Comme le 68030 et
  UAE, le RTE relit désormais tout dans la trame (SSW, adresse de faute, tampon
  d'entrée) : les fautes s'imbriquent et une trame recopiée ailleurs se complète.
  Moira ne retient plus que la complétion en attente. Une première version, qui
  gardait une pile de trames, est remplacée par cette conception plus simple,
  proposée à l'amont.
- CAS, CAS2 et TAS fautifs posent le bit RM ; si le gestionnaire efface DF, le
  RTE reprend après l'instruction, comme le décrit le manuel du 68030. Le CAS égal
  et le TAS bouclaient sans fin.
- Format d'état v71 ; les états v70 sont refusés. Contre main, empreintes
  `machine` et `cpu` identiques sur ST, STE, Mega STE et TT, sondes du Falcon
  identiques ; seul le bloc `dataCycle` change de taille. Le mot interne de la
  trame s'écrit en deux mots : une écriture longue changeait l'historique du bus
  de données sérialisé. Détail → `extern/moira/NEOST_VENDOR.md`.

## 2026-11-30 — libretro : reprise d'état sous Windows

- Le job `libretro-windows` échouait depuis `929c7675` sur `state_audio_phase` et
  `disk_control_state`. Cause : le dossier des sauvegardes arrive du frontend en
  `D:/…/saves`, le cœur y ajoutait `\neost\disks\…`, et `resolveForeignDisk` rendait
  à la reprise la forme normale `D:\…`. Le FDC compare les chemins chaîne contre
  chaîne : chaque chargement d'état remontait la disquette, et la liste du frontend
  gagnait une entrée, d'où un autre index dans l'état suivant. Le journal de CI montre
  le remontage ; reproduit sous macOS avec un dossier `…/saves/.`.
- `neostSaveDir()` rend désormais la forme normale. Le banc nomme ce qui diffère
  entre deux états (NSTM, tiroir, fraction d'échantillon) et gagne
  `state_save_dir_form`, qui garde la régression sur tous les hôtes (42/42).

## 2026-11-30 — Cartouche STE relogée : un seul décodage du port

- Bit « gamecart » posé (`$FF9000`), une lecture de l'hôte à `$FA0000-$FBFFFF`
  (débogueur, `--dump`, sondes) rendait encore l'octet de cartouche, et consultait
  NE2000, ISP1160 et clés avec leurs effets de bord, là où le CPU et le blitter
  prennent une bus error. Elle rend maintenant `$FF` sans dispatch. Relu sur le
  schéma ST4081S, page 2 : IROM3 et IROM4 sont gardés par GCB, aucune sélection ni
  DTACK à `$FA0000` ; ROM n'est vrai qu'en lecture, l'écriture faute partout.
- `Bus::cartPortSelect` est désormais le seul décodage du port pour `read8Slow`,
  `peek8`, `peekMapped8`, `busFault` et la carte de chaleur. Les extensions du
  port (NE2000, ISP1160, clés) suivent la fenêtre relogée en `$D80000-$DFFFFF` et y
  reçoivent l'adresse `$FAxxxx`/`$FBxxxx` que voit la cartouche.
- Tests : `[mmu]` (deux états du bit, ST, périphérique espion du port) et la carte
  de chaleur. Empreintes `--arch-hash-every 10` sur 600 trames identiques (EmuTOS
  192/256 Ko, TOS 2.06 Mega STE, TOS 1.62 STE).

## 2026-11-30 — Chasse : carte de chaleur, watchpoints et harnais

- Le plein écran et la borne ne restent plus noirs après une ouverture de la
  carte avec la lueur : son rappel de dessin empilait les matrices GL à chaque
  trame. Le blit plein écran pose lui-même les matrices qu'il suppose.
- Le bouton central capture de nouveau la souris dans les marges de l'écran ST
  (bandes et ligne d'aide), jamais au-dessus de la carte. Une flèche tenue pour
  le ST ne déplace plus la carte quand le pointeur y entre.
- Débogueur : « show code at » lit un symbole chargé avant l'hexadécimal, et
  l'hexadécimal strictement (`start` n'est plus $0) ; la molette de la vue
  mémoire garde les petits deltas du trackpad ; la taille d'une plage ne
  déborde plus ; l'instruction en attente est validée à chaque arrêt.
- Watchpoints : adresses normalisées comme le bus les décode (TT et Falcon :
  $FFFF8240 = $00FF8240 ; image ST du TT), plage qui reboucle refusée, lecture
  MOVES en espace programme vue en lecture. Les accès du blitter et des DMA ne
  les déclenchent pas (documenté).
- Enregistreur : longueur Exec prise sur l'opcode exécuté (code réécrit derrière
  la prélecture), lectures d'observation de l'hôte hors carte, carte effacée au
  reset et à tout chargement d'état, mot désaligné du 68030 compté, mot lu en
  trop par MOVEM d16(PC) noté en lecture. Vue : recomposition cumulée sans accès
  manqué, horizon et transformation bornés contre les valeurs aberrantes,
  registre « gamecart » du STE nommé, repère vidéo borné à la RAM.
- Export : `.png` ou `.ppm` (« .png » ajouté), autre extension refusée,
  écrasement confirmé. `--heatmap-mode/-fade` exigent `--heatmap` ; `--heatmap`
  est refusé avec les bancs d'état.
- Harnais `--heat-at` : arguments invalides en échec, répétitions bornées,
  clavier physique, manettes, configuration et `imgui.ini` coupés pendant le run ;
  nouvelles gardes (piles GL, plein écran non noir, marges, touche tenue) dans
  `tools/run_heatmap_gestures.py`.

Carte de chaleur : pièges rencontrés pendant la mise au point (2026-11-30) — récit retiré de `DEV.md`
§ « Carte de chaleur des accès mémoire », qui n'en garde que les invariants au présent (texte
d'origine) :

**Pièges rencontrés.** Le bouton central accrochait la souris au ST même au-dessus d'une
fenêtre du débogueur, donc à chaque panoramique de la carte : il ne bascule plus la
capture qu'au-dessus de la fenêtre de l'écran ST — marges et ligne d'aide comprises
(`App::stWindowHovered`), pas seulement l'image — ou hors des fenêtres. La lueur se
fermait par `DrawCallback_ResetRenderState`, qui dans le moteur OpenGL2 d'ImGui rappelle
`SetupRenderState` et EMPILE projection et vue à chaque trame : piles pleines
(GL_STACK_OVERFLOW), plein écran et borne noirs pour la session. Elle se ferme par un
rappel qui ne rétablit que le mélange, et `GlScreen::blitTexFullscreen` pose lui-même les
matrices identité qu'il suppose (copie, sans les piles) ; le harnais vérifie les piles
(`gl`) et le plein écran (`lit`). Carte détachée de son nœud
« bas » (seule fenêtre ouverte du nœud) : ImGui fusionne le nœud vide, et le débogueur
qui y était promis s'ouvrait EN GRAND en onglet par-dessus l'écran ST (« Show in
disassembly ») ; `keepOffStScreen` (DockLayout.cpp) recrée le nœud sous l'écran.
L'écran ST caché en onglet gardait le rectangle de son onglet comme rectangle d'image
(`stRectValid`). Le moteur GLFW d'ImGui relit
les modificateurs sur le clavier physique à chaque bouton ou touche : un harnais qui
appelle ses rappels perd Maj et Ctrl. Le dernier PC d'une cellule touchée avant
l'allocation de la couche détail est inconnu (pas `$000000`). La copie figée et la carte
vivante partagent leur époque : la liste des plus sollicitées se remet à zéro au gel et
au dégel. Ce qui reste ouvert : `TODO.md`, items « Carte de chaleur ».

Harnais des gestes de la carte de chaleur : `tools/run_heatmap_gestures.py` joue 118 vérifications (hors palier : vraie fenêtre, plein écran un instant, temps réel ~45 s) — trois runs de suite verts le 2026-11-30, même suite d'ancrages.

Neutralité de la carte (`neost-headless --arch-hash-every 10` sur 600 trames, mêmes 60 empreintes avec et sans `--heatmap`, EmuTOS 192 Ko (ST) et 256 Ko (STE), TOS 1.04 (ST), TOS 2.06 (Mega STE), TOS 3.06 (TT), mêmes sondes RAM sur Falcon (TOS 4.04)) : rejoué le 2026-11-30 après la chasse.

## 2026-11-30 — Moira amont : `c6fbb4ea` → `67e7a468`

- Sept commits de l'amont intégrés par fusion à trois voies : adresse de faute
  logique du 68040, cycle de donnée fautif complété par le gestionnaire sur
  68030 (`completesDataCycle`), fusion depuis vAmiga.
- Un conflit, dans le MOVEM long : le 68000 garde la lecture excédentaire après
  les transferts. Détail → `extern/moira/NEOST_VENDOR.md`.
- Empreintes de l'état complet (`--state-hash-every`) identiques avant/après sur
  ST, STE, Mega STE et TT, sondes RAM identiques sur Falcon.
- Chasse sur la mise à jour : le cycle de donnée fautif du 68030 entre dans les
  sauvegardes (format v70 ; un état pris entre la faute et le RTE se rechargeait
  avec une bus error de plus, les états v69 sont refusés) ; la trame de faute de
  donnée du 68030 porte l'adresse logique de l'accès (sous PMMU, la complétion par
  le gestionnaire n'avait jamais lieu) ; `tools/run_moira_runner.sh` suit la
  nouvelle épingle. La faute de donnée imbriquée reste une limite de l'amont
  (`TODO.md` § 9).

## 2026-11-29 — Carte de chaleur des accès mémoire

- Une fenêtre « Memory Heatmap » du débogueur montre, mot par mot, ce que le
  CPU lit, écrit et exécute et ce que touchent le blitter, les DMA disque et
  son et les transferts de l’hôte, sur la ST-RAM, la TT-RAM, la ROM, la
  cartouche et les registres d’E/S. Elle se zoome jusqu’aux valeurs, nomme les
  régions et les variables système du TOS, marque la mémoire écran et peut se
  figer. L’enregistreur n’est branché que tant que la fenêtre est affichée et
  ne change pas la trajectoire de la machine.
- Un inspecteur donne l’âge, le compte et l’instruction du dernier lecteur et
  du dernier écrivain d’une cellule, ainsi que les cellules les plus
  sollicitées. Une minicarte, une sélection de plage, un historique des sauts
  et un export PPM complètent la fenêtre.
- La vue mémoire affiche toute adresse lisible sans effet de bord, ROM,
  cartouche et TT-RAM comprises. Le désassembleur montre une adresse choisie
  et revient au PC à la demande. La carte ouvre l’une ou l’autre sur une
  cellule.
- Les raccourcis de la carte ne prennent une touche que lorsque le pointeur la
  survole ; le reste du clavier va au ST, sans clic pour le lui rendre. Le
  bouton central ne capture plus la souris au-dessus d’une fenêtre du
  débogueur.
- `neost-headless --heatmap` et `--heatmap-top` écrivent la carte et le
  classement. Le harnais `--heat-at` du GUI injecte souris et clavier par les
  chemins réels ; `tools/run_heatmap_gestures.py` en joue les gestes.
- Le débogueur surveille une plage de taille quelconque, en lecture, en
  écriture ou les deux, pour le coût d’un seul octet. La carte pose ces
  surveillances sur une cellule ou une plage, la liste du débogueur les montre
  et les retire, et `neost-headless --watch LO-HI:r|w|rw` les accepte.
- L’export de la carte s’écrit en PNG, sans dépendance nouvelle ; `--heatmap`
  choisit PNG ou PPM selon l’extension.
- Les étiquettes de l’axe ne se chevauchent plus et ne sont plus coupées au bord
  de la carte, ni les noms de région. La minicarte se lit d’un coup d’œil.
- Les raccourcis + et − de la carte suivent la disposition du clavier : ils
  marchent en AZERTY. Échap ferme les menus de la fenêtre. Le défilement
  horizontal déplace la vue.
- Le débogueur ouvert depuis la carte ne recouvre plus l’écran ST quand la carte
  a quitté son emplacement d’ancrage ; il se place dessous.
- Le harnais clique chaque bouton à sa place, joue trackpad, AZERTY, ancrage et
  redimensionnement, et ignore la vraie souris et le vrai clavier pendant un run.

## 2026-11-29 — Changement de ROM, écritures disque et pilotage headless

- Lors d’un changement de ROM, le cœur vérifie la compatibilité avec le
  modèle demandé. Un ST peut passer au Falcon avec TOS 4.04, puis au TT avec
  TOS 3.06. Une ROM refusée conserve le profil, la RAM et la ROM en cours.
- Si l’hôte refuse l’écriture des secteurs modifiés, un remplacement ou un
  démontage ACSI ou TT-SCSI garde le disque monté et permet de réessayer.
  Éjecter une carte UltraSatan laisse l’autre carte en place.
- En headless, la fin d’un script joystick rétablit le dernier état demandé
  et préserve l’autre port. Les scripts souris qui se chevauchent respectent
  la priorité du dernier argument. Le serveur et la ligne de commande
  acheminent les événements clavier et souris par le même chemin.
- Le synthétiseur General MIDI conserve le volume, le panoramique et la
  sensibilité du pitch bend à la réception de CC121. Il recentre la molette
  et réinitialise l’expression et la pédale de maintien.
- Le débogueur conserve les adresses de symboles 32 bits sur TT et les
  constantes absolues des exécutables TOS. Il reconnaît les offsets DATA
  et BSS relatifs à leur section quand la table permet de les distinguer.
  Pour les tables ambiguës, il conserve la convention relative à TEXT.
- Le modem Hayes rejette les lignes trop longues avant d’en exécuter le
  début. Il accepte les espaces entre commandes et signale `ERROR` pour
  `ATE2` en conservant le réglage d’écho.
- Le comparateur de traces reconnaît les adresses logiques du 68030 avec
  MMU et l’ancienne syntaxe Hatari. Les mesures de périodes commencent au
  PC demandé et s’interrompent lorsqu’un horodatage manque.
- Les commandes tactiles Web relâchent leurs touches à la fermeture d’un
  panneau ou à la perte de focus. Quand le clavier et le joystick tiennent
  tous deux Espace, la touche reste enfoncée jusqu’au dernier relâchement.
- Sur libretro, la souris relative reste utilisable avant le bureau GEM.
  Désactiver le toucher relâche le bouton virtuel, et un clic physique tenu
  survit à un geste tactile. Les nouveaux états restaurent aussi la fraction
  d’échantillon audio en cours. Les anciens états restent lisibles.
- La borne affiche une seule ligne par disquette quand les dossiers de
  recherche se recouvrent et sélectionne le bon fichier parmi deux homonymes.
  Sur son clavier virtuel, L1 et R1 ne déplacent plus la sélection. Le stick
  respecte la zone morte configurée.
- Les entrées et sorties MIDI sont reconnectées quand la liste des
  périphériques change à nombre égal. Deux claviers de même nom gardent
  leur identité, y compris lorsqu’un seul a pu être ouvert.

## 2026-11-29 — Disquettes homonymes, listes M3U et capture Centronics

- Le bureau, la borne et le headless distinguent deux archives de même nom et
  de même taille par leur contenu. Les disquettes modifiées dans l’ancien
  cache restent accessibles en ouvrant leur fichier directement.
- Sur le Web, deux disquettes déposées sous le même nom peuvent être montées
  en A et B, modifiées et restaurées séparément. Un dépôt refusé conserve
  aussi la ROM courante. Dans le cœur, un échange refusé conserve le réglage
  qui protège le fichier hôte des écritures et l’état de retour arrière.
- Libretro lit les listes M3U avec une marque UTF-8 et les chemins relatifs
  Windows. Le tiroir doit être ouvert pour retirer ou remplacer une entrée.
  Les dossiers de métadonnées macOS imbriqués sont écartés des listes ZIP.
- Le catalogue FAT12 trouve le dossier `AUTO` au-delà des seize premiers
  dossiers. Libretro lance un programme en sous-dossier seulement si le
  catalogue permet de vérifier qu’il est le seul. Le catalogue de compilations retrouve
  aussi une disquette renommée d’après son équipe, comme « Pompey Pirates Disk 12 ».
- Une capture Centronics tronquée fait échouer la commande headless, y
  compris en mode serveur. Si le fichier de remplacement ne peut pas être
  ouvert, l’imprimante continue d’écrire dans la capture en cours.
- Sur le bureau, une touche tenue à la fois au clavier physique et sur le
  clavier à l’écran reste enfoncée jusqu’au dernier relâchement, y compris
  si l’on ferme la fenêtre du clavier.
- Le banc netplay exige au moins une trame de comparaison après le
  transfert d’état et vérifie la longueur des deux relevés. Le banc de
  déterminisme détecte les empreintes absentes et aligne la reprise sur
  leur cadence, y compris quand la mi-parcours tombe entre deux relevés.
- Le banc MIDI garde l’ordre des changements de tempo au même tick et
  vérifie les durées même pour une seule note. Un préfixe enregistré trop
  court pour avoir observé le relâchement d’une note reste accepté.

## 2026-11-29 — Reprise MIDI, clavier libretro et outils de contrôle

- Après un arrêt entre deux doubles-croches, le MIDI Time Code reprend à la
  position annoncée. Une pause silencieuse ne change plus le tempo utilisé
  pour convertir un Song Position Pointer en temps.
- Dans libretro, basculer du clavier local au clavier netplay en maintenant
  Maj la relâche dans l’Atari. Sur Android et dans libretro, deux touches
  physiques associées au même Ctrl ou Alt le maintiennent jusqu’au dernier
  relâchement. Sur Android, la même règle couvre le clavier tactile.
- Les noms de profils du bureau gardent leurs caractères accentués entiers
  à la limite de 64 octets. Les commandes de capture `--shot` et
  `--shot-window` indiquent le chemin en échec et rendent un code d’erreur
  si l’écriture échoue.
- Sur le Web, refuser une ROM importée sous le nom d’une ROM déjà chargée
  laisse l’original accessible depuis le menu.
- Au premier montage et à la réouverture du cache, les métadonnées macOS
  d’une archive sont exclues de la liste des disquettes.
- Le serveur headless rejette les arguments en trop sur les commandes
  `hello`, `observe`, `slots`, `exit` et `quit`. Une faute sur la commande
  de sortie conserve la session et ses sauvegardes.
- Le comparateur d’images tient compte de l’intensité maximale du PPM.
  Le banc sonore signale un échec si Hatari s’arrête en erreur ou si le WAV
  ne contient aucune fenêtre de 40 ms à mesurer.
- Dans le banc libretro, une faute dans le nom du test demandé donne le code
  de sortie 2. Un cas qui dépasse son délai est marqué en échec et son
  processus est arrêté avant le cas suivant.

## 2026-11-29 — Sauvegardes, GEMDOS et interfaces

- Si la disquette B manque, une restauration refusée conserve la disquette A,
  son fichier hôte et l’historique de retour arrière. Dans libretro, une reprise
  rétablit aussi le tiroir et la sélection du menu disque. Tout indice hors
  liste permet de vider le lecteur.
- Le lecteur GEMDOS signale les échecs d’écriture au programme invité. Renommer
  un dossier conserve les chemins relatifs des processus qui travaillent dans
  ses sous-dossiers, comme sur disquette sous TOS 1.04.
- Le tir au joystick clavier préserve Alt gauche. La commande de panique du
  synthé General MIDI et le contrôleur MIDI 121 relâchent la pédale de sustain.
  Le bouton Web de montage en B signale le refus si la disquette est déjà en A.
- La page de géométrie SCSI annonce sa longueur complète. Le calendrier du
  Falcon avance après le passage depuis un Mega STE dont le Ricoh était arrêté.
- Les sondes headless préservent les champs de trame, d’écran et de RAM.
  Le banc A/B GEMDOS signale un processus en échec ou un relevé interrompu.
  Son programme de test termine par `Pterm0` pour rendre la main à EmuTOS.

## 2026-11-29 — Qualification du TT030 après la 0.7.0

- Le port LAN headless suit PA7 du PSG. Deux TT invités échangent RTS, CTS et un paquet de données LLAP. Le SCC prend en compte la recherche d’adresse sur quatre bits.
- Sur une trame SDLC interrompue, le SCC conserve les octets déjà assemblés, enregistre leur nombre et distingue la fin d’abort de la resynchronisation sur le drapeau suivant.
- Les cartouches de diagnostic permettent de relever les alias de ST-RAM, la vidéo couleur et ECL, l’activité simultanée des DMA SCSI/SCC et les acquittements des trois sources d’interruption. Les essais sur émulateur sont consignés dans le [guide TT](../TT_BRINGUP.md). Les relevés sur carte restent ouverts.

## 2026-11-29 — Corrections issues de la chasse aux bugs

- Libretro distingue les disquettes, archives et disques durs homonymes par
  l’empreinte de l’image d’origine. Une ancienne copie privée modifiée reste
  accessible en l’ouvrant directement.
- Le lecteur GEMDOS hôte respecte `Fdup` après redirection de la sortie
  standard. Les descripteurs partagent la position du fichier et survivent à
  la fermeture de l’original ainsi qu’à la reprise d’état.
- Le headless extrait les disquettes d’archives comme le GUI. Sur le Web,
  un ZIP contenant un seul fichier à la racine s’importe sur C:.
- Le synthé General MIDI accepte une première note sur chacun des seize
  canaux. Maintenir Ctrl+Alt+R répète le retour arrière.
- Passer du TT au Mega STE conserve l’heure du calendrier. Sur un LBA valide,
  une commande SCSI WRITE(10) de zéro bloc réussit sans phase de données.
- Le sélecteur de ROM distingue deux chemins homonymes et lit la fréquence
  couleur par défaut dans l’en-tête TOS. Le suivi d’écran de l’explorateur
  bitmap respecte la géométrie du ST monochrome et les six modes vidéo du TT.

## 2026-11-28 — Bureau, périphériques et reprise du TT030

- Le moniteur ECL affiche GEM en 1280 × 960. Le palier complet conserve
  les menus des ROM britannique et allemande sur six configurations de démarrage.
- Le contrôleur NCR5380 identifie une cible et transfère des secteurs.
  TOS 3.06 UK exécute le secteur AHDI sans disquette. Le second MFP reçoit
  les interruptions du contrôleur et du DMA. Le RTC
  conserve ses 50 octets de mémoire sur pile dans `neost.cfg`.
- Le DMA du SCC échange des données avec le canal A. Deux SCC échangent des
  trames SDLC avec contrôle CRC, y compris entre deux instances headless sur
  la boucle locale. Le pilote GEMDOS hôte charge des PRG en TT-RAM.
- EmuTOS 1.4 exécute un programme du dossier AUTO et affiche GEM en TT-medium.
  Sur la variante AJAX, TOS 3.06 lit le secteur 16 d’une disquette HD.
- Une reprise de GEM dans un nouveau processus restitue la même mémoire,
  les mêmes pixels et la même trace d’interruptions. La taille de TT-RAM
  se configure dans le GUI, le headless et libretro. [Guide du TT030](../TT_BRINGUP.md)

## 2026-11-28 — Clôture du profil Falcon expérimental et priorité au TT030

- Le Falcon accepte 14 Mio de ST-RAM. TOS 4.04 identifie la mémoire, charge
  un programme depuis une disquette FAT12 et atteint GEM. Le palier complet
  vérifie aussi le menu Desk à la souris avec les configurations 1 et 4 Mio.
- L’interface graphique conserve les 50 octets de NVRAM du Falcon dans
  `neost.cfg`. Le headless les recharge avec `--from-cfg`. [Recettes et limites](../FALCON_BRINGUP.md)
- La [feuille de route TT030](../../TODO.md) passe en tête du travail. Les premiers
  lots couvrent les tests de démarrage UK/DE et le moniteur monochrome 1280 × 960.

## 2026-11-28 — Premier amorçage Falcon030

- Le GUI et le headless proposent le Falcon030 avec 1 ou 4 Mio de ST-RAM.
  TOS 4.02 et 4.04 démarrent sans disque et ouvrent le menu Desk à la souris.
  L’horloge Dallas débloque l’initialisation du pilote vidéo. Le VIDEL affiche
  le logo en 640 × 480, puis le bureau GEM en 320 × 200.
- Les lectures MMIO des deux modes de bus sont vérifiées contre quatre
  balayages sur un Falcon réel. Le VIDEL conserve les registres programmés
  par la ROM et sa palette RGB666. [Relevés et périmètre](../FALCON_BRINGUP.md)

## 2026-11-28 — Bureau TT030 en basse résolution 256 couleurs

- [B] Le mode 7 du Shifter TT décode huit plans en 320 × 480 et indexe
  directement les 256 couleurs. Le test vérifie chaque indice, le pas de
  ligne, le dernier pixel et la transition avec TT-medium.
- [C/D] TOS 3.06 UK affiche le bureau GEM configuré par disquette. Sa
  capture concorde avec Hatari `36a8acf0` après doublement horizontal
  des pixels NeoST. [Configuration et mesures](../TT_BRINGUP.md)

## 2026-11-28 — Porte CPU, conservation de la référence après un échec

- `cpu_swap_gate.py --record` remplace la référence en une opération après validation.
  Une erreur du headless ou une campagne sans empreinte préserve le fichier précédent.
  Les médias absents restent consignés quand au moins un scénario réussit.
- `--check` signale aussi les erreurs d'enregistrement des anciennes références pour les
  scénarios sélectionnés. Avec `rtl_low_pal` en erreur et `mste/bus/byte_off` réussi,
  l'ancienne porte annonçait un accord sur la seule sonde Mega STE.

## 2026-11-28 — Obsession STE : localiser la divergence après le tir

- [D] Comparaison au même numéro de trame avec Hatari `36a8acf0`. Avec le
  relâchement nominal, les trames 9233 à 9235 sont identiques. À 9236, l'écart
  se limite à un voyant en haut de la table (0,02 %). À 9290, NeoST affiche
  0 point et Hatari 5 000. Avancer ou retarder d'une trame le seul
  relâchement dans Hatari fait diverger les images dès le départ du tir.
- `make_ref_traces.py --only obsession_ste_launch` reprend les entrées du
  parcours et aligne les deux traces à l'entrée de la VBL (`$35DC0`).
  Les registres diffèrent déjà à l'entrée. Le flux concorde sur 1 015
  instructions, puis Hatari entre dans le gestionnaire HBL un NOP
  plus tôt dans la séquence observée (IRQ de niveau 2, vecteur `$1A`
  dans la trace NeoST). Le lien avec la trajectoire reste ouvert.

## 2026-11-27 — Obsession STE : première bille jouée

- Le parcours `obsession_ste_first_ball` rejoue la démo v1.1 sur STE, TOS 1.62 UK,
  1 Mio, depuis le bureau GEM jusqu'à la bille suivante. Espace lance la partie,
  les deux touches Maj lèvent les batteurs, puis Flèche bas arme le lance-bille.
  Les empreintes RGB gardent les scènes observées dans NeoST. Le scénario entre
  dans la porte d'échange du 68000.
- [D] Hatari `36a8acf0` atteint les sept scènes, dont cinq identiques au pixel.
  L'écart atteint 0,35 % au bonus. La trajectoire diverge après le tir et le
  score à la bille 2 vaut 125 880 dans NeoST et 15 430 dans Hatari. La cause
  de l'écart reste ouverte.

## 2026-11-27 — Fuzz du chargement des états (A44) ; le web ne recrée plus hors de ses dossiers

- **`neost-fuzz-state`**, au palier `fast` (150 itérations par étage, ~2 s) et dans les builds de
  la CI. ROM factice, sans dépendance. État nu sur ST, STE et Mega STE, octets mutés hors RAM et
  CRC recalculé : un état accepté doit tourner puis rendre un état que la machine relit, la
  référence doit toujours se relire. État avec média sous un résolveur et un filtre bornés à un
  dossier `disks/` : chemin du lecteur remplacé (victime hors du dossier, `..`, nom nu, fichier
  absent) ou bloc des lecteurs muté ; contrat : aucun fichier hors de `disks/` modifié ni créé.
  Témoin : sans résolveur, le même état forgé réécrit bien la victime. 0 violation à 400
  itérations. Inscrit à `tools/fast_guards.json` (son prototype a trouvé les deux défauts d'états
  forgés de la chasse).
- **Web : un état ne recrée plus une disquette hors de `/disks` et `/uploads`**
  (`Fdc::setMediaRecreateFilter`, `recreateMediaIfAllowed`). Avant, un état forgé pouvait créer un
  fichier n'importe où dans le FS virtuel (sans en écraser) ; hors des dossiers, c'est désormais le
  résolveur qui cherche la disquette du même nom, ou refuse.

## 2026-11-27 — Restes de la chasse : TAI au RESET, états forgés, web, fuzz des archives

- **TAI du MFP gardée par le /RESET** (`Mfp::resetChip`) : c'est une broche ([B] MC68901 § 5.1.3),
  sur STE la ligne XSINT du son DMA, qui joue à travers RESB. La remettre à 0 perdait le front
  suivant d'un Timer A en comptage (IPRA `$20` sans RESET, `$00` avec). Hatari l'efface : écart voulu.
- **États forgés** : une échéance négative autre que −1 n'est plus admise par le `Scheduler`
  (`scanNextDue` la lisait « rien d'armé » : assert en debug, dates fausses en release) ; le
  contrôle de géométrie du `Shifter` somme en 64 bits (débordement signé sous UBSan).
- **Web : résolveur des disquettes d'un état**, borné à `/disks` et `/uploads`. Un état forgé ne
  fait plus réécrire une ROM de `/userroms` ni un fichier du disque GEMDOS (`/hd`).
- `parseChannelMask` borne ses nombres (une ligne `1-2147483647` bouclait jusqu'à `INT_MAX`),
  `Blitter::reset(cold)` remet la recharge du X count, `presentAudio` (libretro) ne boucle plus si le
  frontend n'accepte rien.
- **`neost-fuzz-disk` fuzze aussi les archives** : zip (stocké et deflate), gzip et un 7z LZMA2
  embarqué, mutés ; contrats : rien au-delà de 256 Mo, un « oui » rend la taille annoncée, un nom
  passé par `safeMemberPath` ne remonte jamais. 5 000 archives par passe, 0 violation.

## 2026-11-27 — Trois passes adversariales de chasse aux défauts : cinq corrigés

Trois relectures indépendantes (entrées non fiables ; logique des puces ; frontends, états
et réseau), chaque candidat réfuté avant d'être retenu, puis revérifié dans le code.
- **Un état autonome forgé réécrivait un fichier quelconque de l'hôte** (`Fdc::restoreMedia`).
  Son chemin de disquette n'était confié au résolveur du frontend que s'il n'existait pas ;
  existant, le fichier se montait en `.st` brute et recevait l'image de l'état, avec le
  drapeau de recopie lu dans l'état lui-même. Reproduit par `retro_unserialize` (netplay,
  état partagé) : 22 octets d'un fichier témoin devenus 737 280. Désormais tout chemin d'un
  état étranger passe par le résolveur (refus s'il ne rend rien) ; celui du cœur libretro ne
  reprend tel quel qu'un chemin de `saves/neost`. Un état étranger ne peut plus lever la
  protection en écriture d'une disquette déjà montée. Le web n'a pas de résolveur : son FS
  virtuel borne le risque.
- **libretro : la taille d'un état grandissait sans le dire.** `loadContent` remettait la borne
  de `retro_serialize_size` à zéro à chaque redémarrage automatique (mémoire, machine, TOS) :
  2 921 897 → 3 985 098 octets après un passage à 2 Mo, et le tampon déjà alloué par le
  frontend (anticipation, retour arrière, netplay) refusé ensuite. La borne ne se remet plus
  à zéro qu'au chargement d'un contenu, et le cœur déclare
  `RETRO_SERIALIZATION_QUIRK_CORE_VARIABLE_SIZE`.
- **IKBD, souris relative avec Y inversé (`$0F`) : signe faux à la saturation.** Δy était borné
  à −128 puis multiplié par −1 : +128, réécrit `$80`. Un mouvement rapide de −200 sortait
  `$80 $48` (−56) au lieu de `$7F $49` (+200). La ROM 6301 applique le sens au décodage, avant
  la saturation ([C] `$F41F-$F42D`, `$F4C4-$F4FE`) ; Hatari (`36a8acf0`) a le défaut.
- **Zip et gzip décompressés sans plafond** (`Archive.cpp`) : 611 Ko donnaient 600 Mo en mémoire
  puis dans le cache. Décompression dans un tampon de la taille annoncée, plafonnée comme le 7z
  (256 Mo).
- **Lecture hors de l'image ROM** (`GemdosHd::romGemdosClock`) : la boucle s'arrêtait à `i+1 < n`
  et lisait `rom[i+5]` (ASan, ROM terminée par `30 39`).
- Restés ouverts, au TODO : TAI du MFP au RESET (§ 3.2), et les défauts mineurs de la
  « Chasse du 2026-11-27 » (§ 8).

## 2026-11-27 — MICROWIRE : écriture pendant l'envoi ignorée, tranché par Atari

- **Écrire la donnée ou le masque pendant un envoi MICROWIRE est ignoré** : « Subsequent writes
  to the data and mask registers are blocked until sending is complete » (STE Developer Information
  Addendum, Atari, 1989). NeoST le faisait déjà, comme Hatari ; MiSTery arrête l'envoi. L'item du
  TODO et le cas Systematic Error (`docs/CASE_STUDIES.md`) sont clos : la commande `$048C` y
  passe, aigus à +12 dB.
- **Donnée relue pendant l'envoi : vers 0, pas en rotation.** La note dit que les registres
  « (or either one) return to their original state » ; une rotation de la donnée, essayée,
  bloque l'init LMC des TOS 1.62 et 2.06 et d'EmuTOS, qui attendent que `$FF8922` relise 0
  (TOS 1.62 `$E002FC-$E00306`). Le TOS tourne sur le fer : seul le masque revient, la donnée
  sort vers 0, comme chez Hatari et MiSTery. Commentaire [B]+[C] dans `DmaSound.cpp`.

## 2026-11-27 — Mixage du LMC1992 selon Atari ; écarts de son du blitter : un décalage

- **Commande « Set Mix » du LMC1992** d'après le STE Developer Information Addendum (Atari, 1989,
  § « Volume and Tone Control ») : `00` = YM à −12 dB, `01` = YM mixé, `10` = YM coupé, `11` réservé.
  Le LMC suit le DAC : la commande vaut aussi DMA à l'arrêt. NeoST rendait `00`, `10` et `11` en
  « DMA seul » pendant une trame et laissait le YM intact au repos. Hatari (`36a8acf0`) coupe bien
  le YM au repos, mais rend `00` en « DMA seul » ; la note prime. TOS 1.62, 2.06 et EmuTOS programment
  `01` au boot (vérifié) : rien ne change pour un programme qui ne touche pas au mixage. Défaut à froid
  `01` pour la même raison. Table de vérité `dmasound-mono` étendue aux trois codes, DMA au repos.
- **Écarts de son de la fenêtre de reprise du blitter** : Arkanoid II, le plus gros, est le même son
  décalé de 1,2 ms (corrélation 0,987). Les trois inconnues sonores examinées décalent le son de
  1 à 8 ms sans le changer.

## 2026-11-27 — Sensibilité des inconnues suivantes ; FIFO du son DMA tranchée par Atari

- **FIFO du son DMA du STE : quatre mots**, d'après le STE Developer Information Addendum d'Atari
  (25 mai 1989, § « Additional Considerations », ajouté à `setup_silicon_refs.sh`). NeoST et Hatari
  avaient déjà 8 octets ; le RTL MiSTery en a 7 mots, choix d'auteur. L'inconnue passe de [F] à
  [B] et sort du TODO. Avec 7 mots, le son de trois titres se décale (Lethal Xcess : ~1 ms).
- **Le banc de sensibilité compare aussi le son** (`--sound-dump`). Sept inconnues rejouées sur
  leurs runs, avec un témoin (binaire alternatif sans alternative active) toujours à zéro :
  phase TX de l'ACIA libre (son de 9 runs sur 31, décalé de quelques ms : A_416 7,6 ms),
  fenêtre de reprise du blitter supprimée (son de 7 runs sur 24), moteur ON après un `$D0` au
  repos (image d'Epic, 273 pixels sur une capture), OVRN acquitté par RDR seul, Lost Data après un
  Read Track, octet pair du MFP : état interne modifié, rien de visible ni d'audible. Les deux écarts
  de son examinés sont des décalages (corrélation 0,93 à 0,99 une fois recalés), pas un autre son ;
  ceux du blitter restent à examiner.

## 2026-11-27 — Inconnues [F] : ce que les titres traversent, puis ce dont ils dépendent

- **72 chemins [F] instrumentés** (`NEOST_F("id")`, `src/util/Unknowns.hpp`, rapport
  `neost-headless --unknowns`) et **classés par nombre de titres** (`tools/rank_unknowns.py`) :
  collection en ST, STE et Mega STE, plus les 881 disquettes LGD en ST, 979 disques, 1 175 runs. Un run
  de base sur `disks/diskA.st` retranche ce que le TOS traverse seul.
- **Compter la sensibilité, pas le passage.** Trois sites comptaient un contexte, pas l'inconnue :
  la phase du LOAD vidéo se déclenchait sur toute trame qui touche la palette (885 titres, dont
  les lignes qui clignotent pendant un dépack), alors que sa date ne sert que hors RAM ; posé là
  où la décaler de ±4 cycles change le mot lu, il tombe à 5 titres. La date de perte d'un octet
  en overrun ACIA (37 titres) ne compte que si RDR a été vidé dans le dernier demi-bit : aucun
  titre. Nouveau site pour la règle des 16 µs après un `$Dx` ([B] WD177X-00 p. 1-16, non
  modélisée) : aucun titre ne s'y expose.
- **Banc de sensibilité** (`tools/sensitivity_unknown.py`) : rejoue les runs d'un site avec un
  binaire où le choix [F] est remplacé, compare l'état (`--arch-hash-every`) et l'image. Bus
  ouvert d'une banque RAM vide (35 titres, 57 runs) : avec `$FF` (MAME) ou `$00`, l'état change
  pour 11 runs, l'image pour 2 titres seulement — The Union Demo (l'animation de l'intro se
  décale, puis tout se rejoint à la partie suivante) et E605 sur ST (114 pixels). La valeur du
  bus ouvert reste [F], mais presque rien n'en dépend.

## 2026-11-26 — GPIP5 : disquette et disque dur ACSI câblés ensemble

- **Source primaire retrouvée** : Atari, « Atari Computer System Interface (ACSI) », notes
  d'application du 27 septembre 1985 (bitsavers, ajoutées à `setup_silicon_refs.sh`). Leurs
  chronogrammes montrent la cible ACSI qui relâche IRQ au front de /CS suivant : octet de
  commande ou lecture du statut.
- **GPIP5 porte deux sorties câblées**, l'INTRQ du WD1772 et l'IRQ de la cible ACSI : une IRQ
  ACSI ne remplace plus les sources disquette, la lecture du statut FDC n'efface plus l'IRQ
  ACSI, et la lecture du statut ACSI la relâche. Hatari sépare les deux lignes depuis
  `b83e3cc7` mais ne relâche l'IRQ ACSI qu'à la commande suivante : NeoST suit la note.
  Tests `fdc_acsi_logic` (une IRQ disquette forcée tient la ligne après le statut ACSI, une
  IRQ ACSI survit au statut FDC) ; UltraSatan et NetUSBee bootent comme avant.

## 2026-11-26 — what.if.game (SYNC, 2022) : étalon et démo de la page web

- **what.if.game**, préversion de SYNC (code Troed) à la Silly Venture 2022 SE : un moteur de jeu à
  défilement horizontal par pas de 4 pixels, obtenu en écrivant la résolution 3 au Shifter, dont le
  multiplexeur d'horloge ne sort alors plus rien (relevé d'ijor, que la démo cite). À sa sortie, elle
  ne tournait dans aucun émulateur. NeoST la joue de bout en bout, identique à Hatari au pixel de la
  trame 2600 à 9000 (17 points), et aussi sous EmuTOS. Nouvel étalon `whatifgame` (ST 4 Mo, TOS 1.04,
  oracle Hatari), et nouvelle démo de la page web (EmuTOS 192 Ko FR, ST 4 Mo).
- **Banc au pixel, forme `res3`** (`run_stcpu_raster.py --kind res3`) : contre le RTL dérivé des
  schémas d'ijor, 15 dates sur 64 identiques avec un arrêt de 16 cycles, 5 et 7 avec 8 et 12. Le
  modèle garde la phase d'arrêt d'une trame à l'autre, NeoST la remet à 0 comme Hatari. what.if.game
  stabilise avant chaque arrêt et ne départage pas. Le vrai modèle passe par la logique de recharge
  du Shifter (TODO).

## 2026-11-26 — Portages des derniers commits d'Hatari

- **`.DIM` « secteurs utilisés seulement » de FastCopy** : reconstruit d'après la seconde FAT
  (secteurs système, puis seuls les clusters utilisés), monté en lecture seule. Ces images
  ne se montaient pas. Une telle image mal formée n'est plus montée brute et inscriptible.
  Hatari `36a8acf0` refuse au passage toute `.dim` (signature `$42 $43` au lieu de `$42 $42`,
  commit `42f3b642`) : non suivi.
- **`Dsetdrv` : octet bas seulement**, comme TOS 1 à 3 (Riemann II, d'après Hatari). Le
  repli sur le dernier `Dsetdrv`, au boot, ne restait plus sur l'ancien lecteur.
- Vérifiés sans changement : MFP (DDR à 0 au reset), blitter sur GPIP3, horloge IKBD à l'arrêt
  quand le mois vaut 0 et blocs IPF « raw » : NeoST les traitait déjà. Non porté : GPIP5
  partagée FDC/ACSI (TODO), et `_bootdev` forcé au disque hôte (NeoST garde celui du TOS).
## 2026-11-26 — Oracle Hatari épinglé sur `36a8acf0`

- **Épingle déplacée de `f0736b24` (2026-08-18) à `36a8acf0` (2026-11-24, v2.6.1-devel,
  194 commits amont)** : `tools/setup_hatari.sh`, `tools/hatari_oracle.sh` et les oracles
  FPU. Rien n'a bougé côté mesures : les 45 étalons `hatari` sont reproduits à l'identique
  par l'oracle régénéré (`run_etalons.py --oracle-check`). Les traces de timing et du bus
  Mega STE sont identiques ; leurs références n'ont changé que par l'empreinte des sources.
  Le décimal FPU (161 348 cas) et FMOVECR (2 048) ne montrent aucun écart.
- **Patch oracle** régénéré sur la nouvelle épingle : les événements souris de la fifo
  (`leftdown`, `mousemove`…) sont désormais dans l'amont, leurs hunks sortent du patch.
  Hatari se construit maintenant avec SDL3.
- Les citations `@ f0736b24` du code restent vraies à leur révision et ne sont pas réécrites.

## 2026-11-26 — Campagne CD LGD : entrées des menus, aucun défaut propre à NeoST

- **Entrées 1 à 5 des menus** (Automation, Pompey Pirates, Medway Boys : touche à la trame
  2500, captures 4000 et 6500 contre Hatari, ST, TOS 1.04 UK, 1 Mo) : 4 115 lancements, dont
  3 926 sans écart (moins de 5 % de pixels aux deux captures). Tous les écarts persistants
  tombent dans des classes tranchées
  (`docs/CASE_STUDIES.md`) : animations et scrollers décalés, PRG `AUTO` tronqués, bureaux
  gelés ou vides (menu quitté en superviseur, pile sur les tampons de GEMDOS : loterie
  d'interruptions, Hatari y tombe aussi), MED_023 qui plante chez les deux, et A_195, une
  interruption parasite du MFP que NeoST prend selon la fiche MC68901 (course d'un cycle,
  aucune des 8 autres graines ne la reproduit). Quatorze disques arrêtent le CPU sous Hatari
  (double faute) : NeoST s'arrête aussi sur douze ; les deux autres (A_412, A_481) sont une
  loterie d'interruptions où Hatari passe aussi avec une autre graine.
- **FoF (58 disques)** : leurs menus attendent ESPACE puis F1 à F5 (`--key 2500:57 --key
  3500:<58+k>`, captures 5000 et 7500) : 58 sur 58 identiques pour chaque touche, 42 menus
  réagissent. Les 16 plus anciens (001 à 012, 018B, 028, 036B) se pilotent à la souris :
  ESPACE, puis le pointeur depuis le coin haut gauche, 7 pas de 6 px à droite, 4 + 3(k−1) vers
  le bas, clic. 12 réagissent, identiques à Hatari ; FOF_009A, 009B, 011 et 036B ne réagissent
  à rien. Un écart sur FOF_003 venait d'un clic au bord du bouton (pointeur décalé d'un pixel
  entre les émulateurs) : 0,0 % en visant le centre.
- **A_107 et FOF_020**, abîmés d'un bit dans les zips de l'ISO finale, sont pris dans l'ISO
  bêta de 1998 (`CD [LGD_CD1][BETA]`), saine pour ces deux-là : boot et entrées identiques à
  Hatari. La campagne est close ; disques et résultats restent hors dépôt
  (`~/Downloads/atarist-lgd-cd/`).

## 2026-11-26 — Campagne CD LGD : boot des 881 disquettes, deux corrections

- **Boot de `CD [LGDCD]`** (Automation, Pompey Pirates, Medway Boys, FoF ; ST, TOS 1.04 UK,
  1 Mo, `compare_titles.py` aux trames 1000 et 2500) : 865 disquettes identiques à Hatari,
  9 écarts d'animation (scrollers, barres du dépacker). Six menus Automation montrent 11 bombes
  puis le bureau : leur programme `AUTO` est tronqué d'un octet dans la table de relocation, et
  le boot dépend de la date des interruptions pendant Pexec (4 sur 8 dans les deux émulateurs).
  Disques défectueux, pas NeoST. Récit : `docs/CASE_STUDIES.md`.
- **Plein écran : ligne démarrée avant la dernière écriture de la précédente.** Le rattrapage
  live de la Glue initialisait la ligne N+1 (`startHBL`) sur une requête Timer B, avant le passage
  en haute résolution en fin de ligne N ; « gauche +2 » restait sous le retrait gauche et le
  compteur vidéo avançait de 232 octets. Il refait désormais l'initialisation après l'écriture
  tardive, comme `Video_StartHBL` d'Hatari à la vraie HBL. Menu Pompey Pirates n° 1 v2 :
  12,7 % → 0,0 %. Seul étalon touché : le snapshot `loste_newyear_ste`, refait. Sa ligne 9
  démarrait en 508 cycles entre deux bascules de la ligne 8 au lieu des 512 qu'y trouve la HBL ;
  la démo lit le compteur vidéo et prend une autre texture. Hatari diffère des deux images.
  Diagnostic : `NEOST_GLUE_DIAG` imprime `[GLUR]` à chaque réinitialisation.
- **Oracle Hatari : touches 1 à 8 et Échap.** `hatari-event keydown 2` tape le CARACTÈRE « 2 »
  (scancode 3) : Hatari ne lit un scancode que sur deux caractères ou plus. `compare_titles.py`
  et `hatari_oracle.sh` l'envoient en hexadécimal (`0x02`). La divergence notée sur l'étalon
  `loste_sowatt_st` en venait : 0,0 % avec la bonne touche.

## 2026-11-26 — GUI et borne : disquettes en archive

- **`.zip`, `.7z` et `.st.gz` montés comme des disquettes** dans le GUI de bureau et la
  borne : déposés sur la fenêtre (1re image en A, 2e en B, comme deux fichiers), passés en
  argument (`neost jeu.7z`), laissés par un profil (`disk=`, `diskb=`), choisis dans la
  ludothèque ou le menu de la borne. Cas d'origine : Bruce Lee zippé (2026-11-13), et
  `VECRALLY-V.1.7z` posé dans `disks/`.
- **Extraites une fois, jamais réécrites** (`util/ArchiveDisks`) : les images seules, sous
  `<dossier de neost.cfg>/archives/<nom>-<taille>/`. Le lecteur réécrit son image quand le ST
  écrit : monter l'archive elle-même aurait perdu les sauvegardes ou réécrit l'archive. La
  taille dans le nom sépare deux `Disk1.zip` de deux jeux. Écriture par un `.part` renommé :
  une extraction coupée ne laisse pas d'image tronquée.
- **Ludothèque** : une archive pas encore ouverte s'affiche telle quelle ; ensuite, ses
  disquettes (`Jeu.zip > DISK2.ST`), chacune montable dans A ou B. Rien n'est ouvert pendant
  le parcours : le dossier se déduit du nom et de la taille. Un `.gz` n'est listé que s'il
  emballe une image (`.st.gz`), pas un `.tar.gz`.
- `neost-selftest` : `testArchiveDisks` (tri, sous-dossiers, zip-slip écarté, écriture du
  jeu gardée à la réouverture, gzip nommé ou non, recensement de la borne) et l'argument
  positionnel `.ZIP` ; 1060 contrôles. Essai réel : `neost etos192fr.img VECRALLY-V.1.7z`
  monte l'image, identique octet pour octet à celle que sort `bsdtar`.

## 2026-11-26 — Libretro : mémoire automatique, MIDI, campagne soldée

- **Mémoire automatique** (option Mémoire, *Automatique* par défaut) : un programme qui
  écrit au-delà de la RAM depuis la RAM puis plante redémarre une fois avec 2 ou 4 Mo. Le
  `Bus` retient ces écritures perdues (`voidWrites`, le TOS écarté) ; le plantage se lit dans
  `proc_lives` (`$380` = `$12345678`, [C] TOS 1.04 et EmuTOS) ou un 68000 arrêté. New
  Zealand Story (D-Bug) redémarre seul en 4 Mo et va en jeu ; campagne : aucun autre titre
  touché, **54** écrans de jeu (53). Cas `ram_auto`, `ram_probe_kept`.
- **MIDI** : le module prend l'interface MIDI de RetroArch. MIDI OUT, octets datés au cycle
  de l'ACIA (319,6 µs entre deux octets à 31 250 bauds), envoyés pour une trame entendue
  seulement ; MIDI IN sur option, à la cadence du câble. Le frontend de test gagne
  l'interface ; cas `midi_out`, `midi_hidden`, `midi_in`.
- **Epic et Golden Axe** : pas des défauts. Identiques à Hatari (0,0 % de la trame 1000 à
  4000) ; dans le module, ils demandent le disque 2 (`docs/CASE_STUDIES.md`).
- Banc : 35 cas.

**Mémoire automatique et disques durs** — récit retiré de `docs/LIBRETRO.md`, qui ne garde que la règle
en vigueur, le symbole et le cas du banc (texte d'origine, retouches ultérieures comprises) :

- **La mémoire automatique** (2026-11-26, option Mémoire sur *Automatique*, défaut) : 1 Mo (4 Mo sur TT, et sur
  Falcon depuis le 2026-12-31, cas `ram_auto_by_machine` ; [B] Service Guide C303062-001 § 1.0-1.1 : 1, 4 ou 14 Mo),
  et un programme qui écrit au-delà de la RAM depuis une instruction en RAM
  (`Bus::voidWrites`, écritures du TOS écartées) PUIS plante redémarre une fois avec 2 Mo
  (écriture sous `$200000`) ou 4 Mo. Le plantage se lit dans la zone de diagnostic du TOS,
  `proc_lives` (`$380`) = `$12345678` posé par le gestionnaire des bombes ([C] TOS 1.04 et
  EmuTOS, relevé sur New Zealand Story), ou un 68000 arrêté. Un programme qui sonde et vit
  avec la réponse ne plante pas et reste tel quel (cas `ram_auto`, `ram_probe_kept`).
  Depuis le 2027-01-01, un programme dont l'en-tête (texte, données, BSS) ne tient pas dans cette mémoire reçoit 4 Mo
  dès le départ (`ramForProgram`, cas `ram_program_header`).
  Campagne : seul New Zealand Story change (redémarré en 4 Mo, en jeu), 54 écrans de jeu.
- **Les disques durs** `.hd`/`.vhd` en ACSI 0 (copie privée) : EmuTOS monte la partition
  et lance `C:\AUTO`. Depuis le 2026-11-26, leurs écritures vont à un **calque** en mémoire
  (`Acsi::setWriteOverlay`) que l'état autonome porte : un retour arrière ou une trame
  d'anticipation les défait, un invité du netplay les reçoit, et la copie privée ne les
  reçoit qu'à la destruction de la Machine (fin du contenu, redémarrage sur une autre
  machine). Depuis le 2026-12-03 (**format v73**, état autonome v4) l'état désigne le disque
  **entier** : le calque de la session, et la *base* qu'il suppose, c'est-à-dire ce qui
  distinguait la copie privée de l'original au montage (`Acsi::setOverlayOrigin`, sessions
  précédentes comprises). **Reprendre un vieil état remet donc aussi le disque dur comme il
  était alors** : ce qui y a été installé ou sauvé depuis disparaît du disque, et de la copie
  privée à la fermeture, comme pour une disquette. Dans une autre session ou chez un autre
  joueur, l'état rend le même disque. Avant, le calque seul se posait sur la copie du jour :
  la RAM d'hier sur les secteurs d'aujourd'hui, et la fermeture gardait le mélange (cas
  `hard_disk_old_state`). Coût : la base est un bloc immuable nommé par son empreinte, à la
  fin de l'état, copié droit dans le tampon du frontend, et qu'une reprise sur la même base
  ne lit pas. Sous anticipation à une instance (`GET_SAVESTATE_CONTEXT`), l'état n'en donne
  que le nom ; un tel état est refusé là où la base n'est plus connue (cas
  `hard_disk_runahead`). Mesuré le 2026-12-03 (M1, `-O3`, 20 Mio installés, état de 28 Mo) :
  sauvegarde 0,98 ms et reprise 0,18 ms (anticipation 0,17 et 0,18), contre 0,21 et 0,18 ms
  sans rien d'installé. Une image ouverte sans son original (la copie privée elle-même) ne
  reprend que les états pris sur ce même contenu (cas `hard_disk_standalone`).
  L'empreinte d'en-tête hache alors le nom de l'image, pas son chemin : chaque
  joueur monte sa copie. `retro_serialize_size` réserve 4 Mo au calque (au-delà, l'état ne
  tient plus et le module le dit).
  Cas `hard_disk_state` (il échoue sur le module d'avant).

## 2026-11-26 — Libretro : le disque dur dans l'état

- **Calque d'écriture ACSI** (`Acsi::setWriteOverlay`, activé par le seul cœur libretro) :
  les secteurs écrits restent en mémoire par-dessus l'image et entrent dans l'état autonome
  (**v3** ; v1 et v2 se relisent). Un retour arrière ou une trame d'anticipation défait une
  écriture sur C:, un invité du netplay la reçoit, et la copie privée n'est réécrite qu'à la
  destruction de la Machine (fin du contenu, redémarrage). Avant, l'image était écrite au
  fil de l'eau et deux joueurs divergeaient dès qu'un programme écrivait.
- L'empreinte d'en-tête hache le **nom** de l'image sous calque : un joueur et sa propre
  copie, dans un autre dossier, n'est plus refusé.
- `retro_serialize_size` réserve 4 Mo au calque ; avec un disque dur, sauvegarde 0,42 ms et
  reprise 0,38 ms (0,51 et 0,50 ms avec une disquette).
- Cas `hard_disk_state` : un programme écrit un secteur par `Rwabs` et le relit ; copie
  intacte pendant la session, écriture défaite par un état antérieur, portée chez un second
  joueur et rendue à sa copie à la fermeture. Il échoue sur le module d'avant.
- Campagne (81 images, TOS Atari) après le passage du blitter au STE : inchangée, sauf
  systematic_error, même scène saisie pendant un fondu (le programme démarre une trame de
  redémarrage plus tôt).

## 2026-11-26 — Libretro : archives .7z, module macOS universel, paquets par hôte

- **`.7z`** : `util/Archive` lit les archives 7z par le décodeur C du SDK LZMA (7-Zip 24.09,
  domaine public, vendorisé dans `extern/lzma` sans modification, `NEOST_VENDOR.md`).
  `archive::Reader` met zip et 7z derrière une même interface ; le cœur libretro ouvre un
  `.7z` comme un `.zip` (liste, disquettes, programme sur C:). Vector Rally (STE, 2026,
  livré en `.7z` : `VECRALLY.ST` et `VRALLY.PRG`) démarre de son archive et se joue.
  Selftest (LZMA2 et PPMd, bloc solide, dossiers, flux abîmé), cas `sevenzip_disk`.
- **Module macOS universel** (arm64 + x86_64, macOS 11) : il charge aussi dans le cask
  `retroarch` de Homebrew, x86_64. Banc complet passé sur les deux tranches (x86_64 sous
  Rosetta). Une liste d'exports (`src/libretro/exports.apple`, pendant de `link.T`) retire
  les 19 typeinfo de libc++ que la tranche x86_64 exportait en plus des 25 `retro_*`.
- **Le `.info` porte la version** du build (`display_version`, pris à `NEOST_VERSION_STR`).
- **Paquets par hôte** : `packaging/libretro/package_libretro.sh` range module, `.info`,
  shaders, EmuTOS et bruits du lecteur comme les dossiers de RetroArch ; le `.dylib` est
  re-scellé ad hoc après `strip`. `release.yml` bâtit, vérifie (exports, DLL importées),
  joue et empaquette Linux x86_64 et arm64 (glibc 2.35), macOS universel et Windows x86_64
  (MinGW UCRT, runtime statique). Artefacts du run seulement : `publish` les écarte, leur
  publication attend l'auteur. Le `.dll`, bâti ici en compilation croisée, n'importe que
  KERNEL32 et l'UCRT ; il n'a pas encore tourné sur Windows.
- **Machine automatique : le blitter mène au STE a priori** (décision de l'auteur). Vector
  Rally redémarrait en Mega ST, où sa palette perdait le quatrième bit (238 au lieu de 255) ;
  il redémarre en STE. Le Mega ST reste le repli sans TOS pour STE dans le dossier système.
  Cas `blitter_ste` et `blitter_megast_fallback`.
- Pas de sortie publique du cœur libretro pour l'instant (décision de l'auteur).

## 2026-11-25 — Libretro : repli de TOS, disquettes sœurs strictes

- **Repli de TOS** : une première disquette qui devait démarrer seule (boot exécutable ou
  `\AUTO`), sans autre programme, laissant la machine au bureau GEM (tableau Line-A, stable
  une seconde, après 10 s), redémarre avec un autre TOS de la même machine, deux fois au
  plus, en TOS « Automatic ». Vroom (Lankhor, relocation tronquée, bureau sous TOS 1.04 chez
  NeoST comme chez Hatari) roule sous TOS 1.02 ou EmuTOS. Cas `tos_fallback` (un `\AUTO` qui
  rend la main : EmuTOS FR → EmuTOS US, sans boucle).
- **Disquettes sœurs** : seulement si le jeton qui diffère est un indice de disquette. Vroom
  et son crack, ou deux compilations Fuzion, ne forment plus de fausse liste. Cas
  `sibling_disks`.
- **Confrontation à Hatari** : Great Giana Sisters (`--auto A:\GIANA.PRG`, TOS 1.04) finit au
  même bureau chez les deux, 0,0 % aux trames 1000 à 3000 (`docs/CASE_STUDIES.md`).
- Campagne : **54** écrans de jeu sous TOS Atari (52 avant), 48 sous EmuTOS ; une passe sous
  TOS 1.02 (`--tos tos102`) en donne 43, le démarrage automatique exigeant TOS 1.04.

**Machine automatique, chargement accéléré et campagne de compatibilité** — récit retiré de
`docs/LIBRETRO.md`, qui ne garde que la règle en vigueur, le symbole et le cas du banc (texte d'origine,
retouches ultérieures comprises) :

- **La machine automatique.** Un programme qui lit un registre absent du modèle (son DMA
  du STE sur un ST…) sans gestionnaire de bus error à lui redémarre sur la machine qui le
  porte (`mmioNeedsBetterMachine`, déjà utilisé par le bandeau du GUI), deux fois au plus.
  Le blitter mène au **STE a priori** (décision de l'auteur, 2026-11-26 : Vector Rally
  tournait en Mega ST avec une palette de 3 bits), au Mega ST seulement si aucun TOS du
  dossier système ne fait tourner un STE (cas `blitter_ste`, `blitter_megast_fallback`). La faute vient du `Bus` (`lastMissingIoFault`, étage
  « registre absent » de `busFaultNSlow`, ni la protection superviseur ni une écriture
  interdite), avec le PC de l'instruction et le vecteur 2 **en vigueur à cet instant**.
  Deux signatures : le 68000 arrêté (TOS Atari ; sa dernière faute est l'erreur d'adresse
  sur la pile, d'où le registre retenu par le `Bus`), ou une faute prise en RAM avec un
  vecteur en ROM (EmuTOS ne s'arrête pas). Les sondes du TOS (PC en ROM) et celles d'un
  programme qui pose son gestionnaire le temps de sonder passent. ⚠ La première version
  lisait le vecteur en FIN de trame : Wings of Death, qui rend le vecteur au TOS dans la
  même trame, redémarrait à tort en Mega ST (corpus du 2026-11-25 ; cas `probe_restored`).
  Le mot « STE » isolé dans le nom démarre aussi en STE (Faster).
- **Le chargement accéléré** : par défaut, jusqu'à huit trames émulées par trame de l'hôte tant
  qu'une commande du contrôleur est en cours sur une disquette (`Fdc::floppyCommandActive`)
  et qu'aucune entrée n'est tenue ; le nombre dépend de l'état émulé et des entrées, donc
  se rejoue. *ChuChu Rocket* (330 Ko) atteint son titre en 1 020 trames de l'hôte au lieu
  de 2 190. ⚠ La première version (même jour) suivait le **moteur** : lecteur vide, le
  WD1772 ne voit aucune impulsion d'index et ne coupe jamais le moteur, si bien qu'un
  programme sur C: tournait huit fois trop vite et que le TOS répétait chaque touche.
  Gardé par le cas `fast_floppy_idle`. Depuis le 2027-01-01, seules les attentes **muettes** sont raccourcies
  (`machineSounds`) : une démo qui charge derrière sa musique la jouait huit fois trop vite, son animation avec. Un son
  du YM, du DMA ou du crossbar rend la vitesse exacte, jusqu'à une seconde de silence ; ce compte voyage dans l'état
  (bloc `LRHOST1`, octet jusque-là nul). Cas `fast_floppy_music`.

**Campagne de compatibilité** (`tools/libretro_corpus.py`, médias privés, local) : 81
images de `disks/st` et `disks/stx`, 3 000 trames chacune avec Espace et un tir, écran final
classé et planche contact. Le 2026-11-25 : **54 écrans de jeu sous TOS Atari** (TOS 1.04 UK
choisi seul), **48 sous EmuTOS** ; les écrans « autre » sont souvent des jeux (menu de
Pirates, titre de Bolo, trainers). Avant les correctifs du jour : 49 et 45. Un vrai TOS
gagne Flood, James Pond II, Lemmings, Nitro, Pang et Stunt Car Racer ; Vroom (original)
passe par le repli de TOS. Great Giana Sisters finit au bureau partout, comme chez Hatari.
Une passe sous TOS 1.02 (`--tos tos102`) fait pire (43) : le démarrage automatique depuis
le bureau exige TOS 1.04 ou EmuTOS, chez NeoST comme chez Hatari.

## 2026-11-25 — Libretro : campagne de compatibilité, autorun et machine automatique revus

- **`tools/libretro_corpus.py`** : 81 images privées (`disks/st`, `disks/stx`) passées dans
  le module, sous EmuTOS puis avec un TOS Atari, écran final classé (jeu, bureau, noir,
  autre) et planche contact. Avant correctifs : 49 écrans de jeu sous TOS Atari, 45 sous
  EmuTOS ; après : **52 et 48**.
- **Autorun** : un boot exécutable ou un `\AUTO` n'empêchent plus le choix — le démarrage
  automatique part du bureau, qu'un boot qui lance le jeu n'atteint jamais ; les boots de
  cracker qui rendent la main bloquaient Pirates, Stormlords, Simulcra, Killing Game Show,
  Bolo. Et l'unique programme d'un unique dossier (`RICK_DAN.GER\RICKLOAD.TOS`).
  `FloppyCatalog` lit désormais les dossiers de la racine.
- **Machine automatique** : la faute vient du `Bus` (registre absent, avec le PC et le
  vecteur 2 **à l'instant de la faute**) au lieu de la dernière faute du CPU. Corrige deux
  défauts : Stardust sous TOS 1.04 (le double défaut écrasait la faute du son DMA : écran
  noir sans redémarrage) et Wings of Death (sonde du blitter avec un gestionnaire rendu au
  TOS dans la même trame : redémarrage à tort en Mega ST). Deux redémarrages au plus
  (Mega ST puis STE : systematic_error). Le mot « STE » isolé dans le nom démarre en STE
  (Faster).
- Banc : cas `probe_restored`, `ste_name` (24 cas) ; selftest du catalogue revu.

## 2026-11-25 — Libretro : premier essai dans un vrai RetroArch

- **macOS, RetroArch 1.22.2 Metal (M1)** : le module charge en natif et lance Bubble Ghost
  (STX) seul ; options en français ; 320 × 200 à 1,6 et 50,05 Hz annoncés d'emblée, sans
  autre annonce ; préréglage `presets/NeoST/NeoST.slangp` trouvé seul, 5 passes slang
  compilées sous Vulkan (MoltenVK) et sous Metal ; captures F8 en jeu avec lignes de
  balayage et courbure.
- `tools/retroarch_try.sh` : ne force plus `glcore` (absent des versions macOS), pilote
  au choix par `RA_VIDEO_DRIVER`, refus clair d'un RetroArch d'une autre architecture
  (le cask `retroarch` est x86_64 et OpenGL seul : prendre `retroarch-metal`), bruits du
  lecteur fournis, résumé du journal sans MoltenVK, options du cœur isolées
  (`core_options_path`, réglables par `RA_CORE_OPTIONS`), historique coupé.
  `--max-frames-ss` ne capture rien sous macOS : F8 en jeu.
- Pilote **Metal** de RetroArch : tout est très ralenti, que l'accélération du chargement
  soit active ou coupée, sauf bouton du touchpad tenu ; avec **Vulkan**, Bubble Ghost charge
  seul. Défaut de RetroArch sous macOS, pas du cœur (au frontend de test, le titre vient en
  380 trames). La notice conseille Vulkan.

## 2026-11-25 — Écritures des disquettes protégées dans l'état

- **État autonome v2** : une STX/IPF y porte son overlay d'écriture (format `.wd1772`,
  `StxImage::overlayBytes`). À la reprise, `Fdc::restoreMedia` compare l'overlay de l'état
  à celui du lecteur ; différent, l'image revient à l'origine (`StxImage::resetOverlay`, qui
  reparse les octets gardés et rétablit les durées de tour d'une IPF) puis l'overlay de
  l'état est rejoué, et le fichier compagnon réécrit ou effacé. Égaux — chaque trame
  d'anticipation —, rien ne bouge. Un état v1 se relit, son overlay inconnu laissé tel quel.
  Les copies du retour arrière portent aussi l'overlay ; sa barrière `stxWrites` reste
  (TODO § 7, « Retour arrière : franchir les écritures STX »).
- Test `stxOverlayStateCases` : WRITE SECTOR réel sur une STX minimale, copie d'avant et
  d'après, aller-retour par le format d'état ; reprendre l'avant relit `$A5`, l'état d'après
  relit `$5A`, le `.wd1772` suit. Contrôle sur Lethal Xcess (STX) dans le cœur libretro :
  200 trames rejouées à l'identique depuis un état pris en plein chargement.

## 2026-11-25 — Libretro : bruits du lecteur, carte mémoire

- **Bruits du lecteur** dans le flux de la trame : `audio/DriveSoundMix` (cœur, WAV PCM
  8/16 bits lus et rééchantillonnés sans bibliothèque). Le ronron suit l'état du moteur
  (rampe de 10 ms), les pas et les déplacements de tête sont des événements du FDC joués
  pour les seules trames entendues. Lecteur vide : silence. Options « Drive sounds » et
  volume (75 % par défaut) ; échantillons dans `system/neost/drivesound`. Cas `drive_sound`.
- **Carte mémoire** : `SET_MEMORY_MAPS` (ST-RAM grand-boutiste à l'adresse 0), republiée
  après un redémarrage sur une autre machine ; vérifié dans le cas `needs_ste`.

## 2026-11-25 — Libretro : disques durs, toucher, un invité rejoint l'hôte

- **Netplay entre deux machines** : un état nomme ses disquettes par leur chemin absolu,
  celui des copies privées de l'hôte, absent chez l'invité. `Fdc::setMediaPathResolver`
  (cœur) : un chemin absent est demandé au frontend, qui rend le sien ; le module cherche
  la copie privée, la disquette d'archive ou celle de la liste de même nom. Nouveau banc
  `tools/libretro_netplay.py` (CI) : hôte et invité en deux processus aux dossiers
  distincts, ceux de l'hôte effacés, invité écarté de 37 trames puis rejoignant à la trame
  500 — image et RAM identiques pendant 400 trames.
- **Disques durs** `.hd`/`.vhd` en contenu : ACSI 0, copie privée dans
  `saves/neost/harddisks/`. Cas `hard_disk` : image fabriquée par le banc (secteur racine
  Atari, partition GEM FAT12), EmuTOS lance `C:\AUTO\RED.PRG`.
- **Toucher** : option « Touch moves the GEM pointer » (active sur Android),
  `RETRO_DEVICE_POINTER` → `Machine::desktopMouseMove` avec une file d'actions. Cas
  `touch_pointer` : un double tap ouvre la fenêtre du lecteur A.
- Banc : constructeur FAT12 à sous-dossiers (`fat12_volume`), 21 cas.

## 2026-11-25 — Libretro : archives, options en français, netplay au clavier

- **Correctif du chargement accéléré** (poussé le même jour) : il suivait le **moteur** du
  lecteur. Lecteur vide, le WD1772 ne voit aucune impulsion d'index et ne coupe jamais le
  moteur : un programme sur C: tournait huit fois trop vite, et une touche tenue quatre
  trames de l'hôte en durait trente-deux, que le TOS répétait (dix échos au lieu d'un).
  L'accélération suit désormais une **commande en cours sur une disquette**
  (`Fdc::floppyCommandActive`) et se coupe dès qu'une entrée est tenue. *ChuChu Rocket*
  (330 Ko sur disquette) : titre en 1 020 trames de l'hôte au lieu de 2 190. Cas
  `fast_floppy_idle` au banc.
- **Archives** : `util/Archive` (cœur, sans bibliothèque) liste et extrait un `.zip`
  (stocké, deflate) et décompresse un `.gz`, CRC vérifiés, chemins à risque refusés
  (zip-slip) ; deflate de stb_image compilé en statique. Le cœur libretro les décompresse
  une fois dans `saves/neost/archives/<nom>/` sans jamais réécrire un fichier extrait :
  liste `.m3u` de l'archive, sinon ses disquettes en liste, sinon son programme sur C:
  (`CHUCHU_L.ZIP`), sinon son dossier en C:. `block_extract = true`.
- **Options en français** par `SET_CORE_OPTIONS_V2_INTL` quand RetroArch est en français ;
  l'anglais reste la référence.
- **Netplay** : port 3 « Keyboard (for netplay) » (clavier relu à chaque trame, rappels
  ignorés, touches relâchées au changement de mode), port 4 « Mouse (for netplay) ».
- Banc : 19 cas (`fast_floppy` mesure un vrai chargement, `fast_floppy_idle`,
  `netplay_keyboard`, `options_french`, `zip_program`, `zip_disks`, `gzip`) ; tests
  `testArchives` dans `neost-selftest`.

## 2026-11-25 — Libretro : le cœur `neost_libretro`

Le cinquième frontend, selon `docs/LIBRETRO.md` : un module qui n'exporte que les 25
`retro_*` (`-DNEOST_PIC=ON -DNEOST_BUILD_LIBRETRO=ON`, script de version sous ELF), avec son
`.info` (`savestate_features = "deterministic"`), un guide (`packaging/libretro/README.md`)
et des shaders slang.

- **Image** : trame rognée sur `stContentRegion` sans copie, `SET_GEOMETRY` après trois
  trames identiques, maximum 640 × 400, aspect du bureau (1,6 en basse, moyenne et mono),
  hystérésis comptée sur les seules trames montrées. Option *Framing* : adaptatif, zone
  active, cadre entier. La cadence annoncée est celle que le TOS établira (en-tête 50/60 Hz) :
  la Glue démarre à 60 Hz, et l'annoncer réinitialisait deux fois le pilote au boot ; une
  grâce de 120 trames retient les changements de cadence.
- **Système** : TOS choisi par `TosChoice` dans `system/neost/` (Atari PAL d'abord, puis
  EmuTOS), quartz de la ROM (`resolveQuartz auto` : 59,958 Hz pour un ST américain), RAM,
  moniteur, horloge hôte ou figée.
- **Machine automatique** : un programme qui lit un périphérique absent sans gestionnaire
  de bus error à lui redémarre sur la machine qui le porte (68000 arrêté sous TOS Atari, ou
  faute prise en RAM avec le vecteur 2 dans la ROM sous EmuTOS). Stardust démarre en STE.
- **Disquettes** : copie privée dans `saves/neost/disks/` (l'original n'est jamais écrit),
  interface de changement étendue, `.m3u` à libellés, disquettes sœurs reconnues par
  `MediaScan::areSiblingImages` (Rainbow Islands A → B par R3), témoin du lecteur,
  **chargement accéléré** (jusqu'à 8 trames émulées par trame hôte moteur allumé : 63 au
  lieu de 370 pour la première lecture de `PDATS295.msa`), **autorun** des disquettes non
  amorçables à un seul programme (Bubble Ghost). Programmes `.prg/.tos/.app` sur C:,
  cartouches `.stc`.
- **Entrées** : RetroPad → joystick (A = haut pour sauter, réglable), touches sur Y/X/Start/
  Select/L/R, souris au stick droit et L2/R2, clavier positionnel `RETROK` → scancode ST,
  descripteurs.
- **Cœur** : `Fdc::motorOn()` (bit S7 du registre d'état) et `Fdc::readLogicalSector()`
  (lecture hors émulation, STX/IPF compris) ; **`io/FloppyCatalog`** (secteur de boot
  exécutable, catalogue FAT12, dossier `\AUTO`, choix du programme), testé dans
  `neost-selftest` sur une image synthétique.
- **Shaders** (`packaging/libretro/shaders/`) : les cinq passes slang de POM2 (câble, halo,
  verre, présentation) portées au ST — horloge des points déduite de l'image (8, 16,
  32 MHz), moniteur choisi par la hauteur (SC1224 sous 300 lignes, SM124 au-delà), masque
  en triades. Préréglages `neost-auto`, `-sc1224`, `-sm124`, `-peritel` et préréglage de cœur
  `presets/NeoST/NeoST.slangp`. Réglages ajustés à l'œil marqués `[F]`.
- **Bancs** : `tools/run_libretro.py` (13 cas, frontend ctypes `tools/libretro_frontend.py`,
  médias libres) et `tools/check_slang.py` (SPIR-V par glslangValidator, préréglages) ;
  job CI « Cœur libretro ». Jamais lancé dans un vrai RetroArch à ce jour.

## 2026-11-25 — Web : bundle local allégé, Blue Period retirée

- **Build web local** (`NEOST_WEB_FREE_ONLY=OFF`) : il embarquait `roms/` et `disks/` en
  entier, soit 194 Mo d'`index.data` téléchargés et gardés en mémoire à chaque chargement,
  dont 16 seulement atteignables (les menus ne lisent que la racine des dossiers). Il
  embarque désormais la liste libre, plus les fichiers à la racine de `roms/` et `disks/`
  aux extensions des menus : **21 Mo**. Les démos du menu « Demos », qui manquaient au
  build local, y sont désormais (le scénario `demos` du banc y passe).
- **Blue Period** (STE 2 Mo) sort des démos de la page, à la demande du mainteneur : sept
  démos restent. L'étalon `blue_period` du harnais est inchangé.

## 2026-11-24 — Web : disques durs dans la page, lien de cours, états avec disquettes

Pour le cours d'assembleur 68000 de l'issue #45 (outils sur C:, travail des étudiants
sur D:, postes où rien ne s'installe) : ce qui demandait une page intégratrice se fait
désormais dans la page publique.

- **Bloc « Hard disk (GEMDOS) »** (`web/shell.html`) : un dossier de l'hôte copié en C: ou
  D: (`input webkitdirectory`, dossier racine retiré), D: vide, programme au boot,
  **export `.zip`** de C:/D: écrit par la page (méthode stockée, CRC-32, noms UTF-8) et
  **rechargement** d'une archive (stockée ou deflate par `DecompressionStream` ; dossiers
  lettre → lecteurs, sinon C: ; déchets macOS écartés ; « .. » neutralisé). Garde de
  départ et de rechargement étendue aux lecteurs.
- **Lien de cours** : `?hd=<archive>&boot=<programme>&mono=1` — l'archive servie à côté
  de la page remplit les lecteurs et le programme démarre, sans une ligne de code.
- **Signal « prêt »** pour une page intégratrice : promesse `window.neostReady` et
  événement `neost-ready` (la page occupe `neostOnReady`, qu'il ne faut pas remplacer).
  README réécrit en conséquence.
- **États avec disquettes** : *Save state* écrit un état autonome
  (`Machine::saveStateWithMedia`) ; la reprise recrée une disquette déposée disparue
  avec la page (`Fdc::recreateMediaFile`, option `recreateMissing`, jamais par-dessus un
  fichier présent, chemin absolu sans « .. »), dans son conteneur (`.msa` encodée, `.dim`
  avec en-tête). `stateWithMediaHeaderOk` valide aussi le CRC des lecteurs : un état
  corrompu est refusé avant de toucher à la machine. Un `.state` nu reste accepté.
- Build : le shell devient dépendance de lien de `neost-web` (`LINK_DEPENDS`) — modifié
  seul, il ne régénérait pas `wasm/index.html`.
- Banc web : scénarios `hdui` (contrôles du bloc, export relu octet par octet, archive
  deflate d'un dossier de cours, lien de cours) et `statedisk` (disquette déposée revenue
  d'un état après rechargement, `.state` nu accepté) ; `saves` et `gemdos` verts.
  `neost-selftest` : recréation refusée par défaut, acceptée sur demande, conteneurs
  `.msa` et `.dim`.

## 2026-11-24 — Frontière libretro : ce qu'un cinquième frontend exige du cœur

Préparation d'un cœur libretro, sans une ligne de libretro (carte : `docs/LIBRETRO.md`).
Aucun changement d'émulation : paliers `fast` et `full` verts (les oracles FPU, qui
compilent `Fpu.cpp` hors CMake, lient désormais `util/Log.cpp`), états `.state` des
binaires précédents relus.

- **États rapides.** Le CRC-32 octet par octet pesait ~80 % d'un `saveState` comme d'un
  `loadState` (profil `sample` sur une boucle de 1 500 sauvegardes). `util/Crc32` passe par
  l'instruction CRC32 d'ARMv8 quand le compilateur l'annonce, sinon par un découpage par
  8 octets ; valeurs identiques, gardées par `neost-selftest` (trois chemins, toutes
  longueurs et alignements, valeur de contrôle `$CBF43926`). Tampon de secours de `loadState`
  réutilisé, réserve du tampon de sauvegarde. Mac arm64, état de 1,87 Mo : sauvegarde
  6,3 → 0,41 ms, reprise 7,6 → 0,52 ms (le chemin portable : 1,4 ms par CRC). Une trame
  coûte ~1 ms : l'exécution anticipée de libretro, qui fait les deux à chaque trame, devient
  tenable.
- **États autonomes** (`Machine::saveStateWithMedia` / `loadStateWithMedia`). Le `.state` ne
  porte pas les disquettes, et `Fdc::writeBack` recopie chaque écriture dans le fichier hôte :
  une trame jouée par anticipation qui écrivait sur la disquette n'était pas défaite par la
  reprise. Le conteneur `NSTM` colle l'état intact et les deux lecteurs (`Fdc::writeMedia` /
  `readMediaCopy`, pistes réécrites comprises) ; la reprise valide l'en-tête, remonte les
  disquettes comme le retour arrière, puis charge l'état (en-tête validé une fois). Une copie
  relue porte une génération étrangère (`Fdc::kForeignGen`), et la remontée passe par un
  `memcmp` quand rien n'a changé. Remplissage final toléré : l'état GEMDOS grandit au boot
  (+322 octets entre 200 et 400 trames sous EmuTOS), libretro veut une taille fixe.
- **Recettes partagées.** `Machine::switchTos` (charger, puis profil exigé par le TOS depuis
  la machine demandée) remplace le changement de ROM d'Android et le repli du web, qui
  chargeait EmuTOS 192 Ko sans rejouer la garde. `armAudioClocks` (sans lui la machine est
  muette ; contrat de drainage écrit) remplace quatre copies, `freezeHostClocks` la date
  figée du headless, `setJoysticks` (IKBD + ports manette STE) trois copies.
- **État de processus.** Les verrous du cadrage adaptatif étaient des statiques de fonction,
  hérités par un nouveau jeu dans le même processus : `FramingLatch`, tenu par l'appelant (le
  GUI en garde un pour bureau et borne, comme avant). Test : une `Machine` reconstruite
  repart du même état qu'une première.
- **Journaux.** 224 `fprintf(stderr, …)` du cœur (et la trace IKBD) passent par `neost::log::err` : identique
  sur stderr tant qu'aucun puits n'est posé, détournable par `setSink` (libretro :
  `retro_log_printf`).
- **Géométrie et cadence.** `pacing::AvTracker` n'annonce une taille ou une cadence qu'après
  trois trames identiques, et distingue la taille (`SET_GEOMETRY`) de la cadence
  (`SET_SYSTEM_AV_INFO`).
- **Bibliothèque partagée.** Option `NEOST_PIC` : cœur PIC à visibilité cachée ;
  `neost-shared-probe` (une `.so` qui construit une `Machine`, joue une trame, sérialise et
  reprend un état autonome) n'exporte qu'un symbole. Job CI « Réseau hôte désactivé ».
- Bits joystick sans GLFW (`io/StJoyBits.hpp`). Tests : `tests/libretro_frontier_logic.cpp`.

## 2026-11-24 — CI Windows : migration vers UCRT64

- MSYS2 a retiré GLFW du dépôt MINGW64. Le paquet Windows x64 se construit
  désormais dans UCRT64 avec GLFW statique. Le contrôle des imports admet
  `ucrtbase.dll`, fournie par Windows 10 et 11.

## 2026-11-23 — Web : dossiers GEMDOS et démarrage automatique

- Deux exports WebAssembly pour les pages intégratrices (`neost_set_gemdos` et
  `neost_set_autostart`, issue #45). Le montage d'un dossier de `Module.FS` et
  son démontage passent par un démarrage à froid, après la fin d'une instruction
  suspendue par JSPI. Le TOS initialise la cartouche GEMDOS existante et son
  bureau lance le programme configuré via l'INF virtuel.
- Le banc couvre le repli sans JSPI, la protection en écriture et le retrait
  d'un dossier pendant un montage différé. Le ZIP web est téléchargeable
  directement depuis GitHub Pages.

## 2026-11-18 — Icône : le logo de la page web

- L'icône des paquets (`.app`/`.dmg`, AppImage, APK Android) reprend le logo de l'en-tête de la
  page web, les cinq barres inclinées (variante « C3 »), sur une dalle sombre façon écran :
  halo, scanlines, liseré. Elle remplace le « ST » en pixels verts.
- `packaging/make_icon.py` la génère sans police (résultat identique sur toute machine) :
  `neost.png` en 512×512, plafond de linuxdeploy et du 256@2x de l'`.icns`, et les cinq
  `mipmap-*/ic_launcher.png` d'Android.
- La page web gagne un favicon SVG, le même dessin.

## 2026-11-18 — Haute résolution sur moniteur couleur : trame noire

- Transbeauce 2 passe en résolution 2 pendant ses chargements (~4,5 s). NeoST montrait alors
  l'image mono 640×400 en noir et blanc, sur un moniteur couleur qui ne lit pas la broche mono et
  ne se cale pas sur des synchros à 35,7 kHz. Une trame démarrée en haute résolution avec un
  moniteur couleur est désormais présentée noire (`Shifter::finishFrame`).
- Rien d'autre ne change : le GLUE produit les synchros mono quel que soit le moniteur ([B] ST-4081
  f. 10), donc cadence 71 Hz, compteur vidéo et lignes rendues restent ceux du mode mono, et la
  géométrie du cadre est inchangée. Moniteur mono : intact (bureau EmuTOS vérifié).
- [F] restant : ce que portent les broches RGB en mode mono et ce que montre un vrai SC1224 qui
  décroche. Hatari rend ces lignes en basse résolution (repli qu'il juge incertain) : écart
  ouvert, `HATARI_DIVERGENCES.md` § 2.

## 2026-11-18 — Web : huit démos, chacune dans sa configuration

- La page en ligne propose une boîte **Demos** : un choix recharge la page avec la machine,
  la RAM et le TOS de la démo (`?machine=&mem=&demo=`), ROM et disquette passées en argv
  (`Module.arguments` → `main` de `main_web.cpp`) : la machine est construite et boote
  directement dessus, sans changement de ROM à chaud.
- **EmuTOS FR (50 Hz) pour toutes** : ces démos sont écrites pour le PAL, et l'EmuTOS US par
  défaut de la page tourne à 60 Hz. Cela vaut aussi pour les trois démos déjà embarquées
  (Cuddly Demos, No Cooper, Closure), qu'on ne pouvait lancer que sur l'EmuTOS US.
- **Cinq démos de plus**, chacune jouée sous EmuTOS dans sa configuration avant d'entrer :
  The Overscan Demos, Suretrip 49 %, Ika I Compofylla, shforstv (ST 1 Mo), Blue Period
  (STE 2 Mo). **Écartées** : Infinite Live of the Blitter (retour au bureau sous EmuTOS),
  The LoSTE Screens (bloqué sur LOADING), Punish Your Machine (menu atteint, parties non
  vérifiées). Paquets bureau inchangés : on y pose son propre TOS.
- Bundle web : 7,6 Mo de données. Noms sans espaces, copies faites au configure
  (`NEOST_WEB_CATALOG_DEMOS`), `THIRD-PARTY.txt` complété.
- Banc : scénario `demos` de `tools/check_web_jspi.mjs` sur le bundle de production
  (`NEOST_WEB_FREE_ONLY`) — pour chaque démo, ROM, disquette, machine et RAM relues au
  journal du cœur, écran autre que le bureau d'EmuTOS ; bouton *Run demo*.

## 2026-11-18 — Plein écran : le retrait gauche standard sortait 4 px à gauche

- **Défaut** : sur une ligne au retrait gauche standard (`glue::LEFT_OFF`, shift −4), le rendu
  appliquait le décalage d'Hatari par-dessus un repère qui le compte déjà, la faute qu'A40 avait
  corrigée pour le retrait MED de Closure. Toute image plein écran sortait 4 px trop à gauche.
  `Shifter.cpp` : `shEff = 0` et 4 colonnes de queue à l'index 0 (algèbre d'A40, [D] Hatari
  `video.c` @ f0736b24).
- **Exhibiteur** : Transbeauce 2 (menu principal, testé à la demande de l'auteur), image entière
  à 4 px de l'oracle et exacte une fois décalée : 60,79 % → 0,0 %. Même cause pour deux écarts
  restés sans explication : The Overscan Demos (15–17 % → 0,0 %) et Suretrip 49 % (33,45 % →
  0,0 %), plus shforstv (0,0 %).
- **Étalons** : les 42 `hatari` restent verts. `overscan_demos`, `suretrip49_tunnel` et `shforstv`
  passent de snapshot à oracle Hatari (trame retenue à l'égalité exacte, `oracle_scan` 90) ; les
  snapshots `loste_sowatt_st`, `loste_newyear_ste`, `ika_compofylla` et `shforstv_ste` sont
  reposés (décalage de 4 px, rien d'autre). Échelle : 45 `hatari`, 15 `snapshot`.
- Reste `[F]` : le repère suppose le même retard pipeline après DE sur lignes normales et
  left-off. Les cas 13/9/5/1 (scroll 4 px) gardent leurs valeurs, faute d'exhibiteur.
- Transbeauce 2, autres constats : intro et écran des boules identiques à Hatari, aucun plantage
  sur 12 000 trames ; pendant le chargement, la démo passe en haute résolution sur moniteur
  couleur et NeoST montre l'image mono là où Hatari reste presque noir (traité plus haut).

## 2026-11-18 — Web : commandes tactiles et plein écran sur iPhone

Deuxième lot repris de la copie `ajfarrell75/atarist1`, réécrit sur la grammaire de l'APK
Android (`handleTouch`) plutôt que sur la leur.

- **Souris tactile** (active d'office sur téléphone et tablette) : l'écran sert de pavé,
  glisser = mouvement relatif à l'échelle de l'APK (900 unités par largeur), reste
  fractionnaire gardé, chaque doigt diffé contre sa propre position ; tap = clic gauche,
  tap à deux doigts = clic droit, boutons L et R tenus pour glisser dans GEM. Le clic d'un
  tap est tenu 4 trames par le cœur (`neost_touch_tap`) : l'IKBD ne lit l'état des boutons
  qu'à la VBL.
- **Joystick tactile** : un pavé 8 directions où le doigt glisse sans se lever (zone morte
  centrale), FEU et ESPACE, sur le port de la boîte Joystick, OR-é avec les manettes. Un
  appui bref est vu au moins une trame.
- **Clavier ST à l'écran** : scancodes de l'IKBD (F1-F10, pas de F11/F12 qu'aucun ST n'a),
  Shift/Ctrl/Alt collants, libellés des lettres selon le pays du TOS (AZERTY sous TOS FR,
  QWERTZ sous TOS DE/CZ, touche ISO hors US). Par `Machine::keyEvent`.
- **Plein écran sans l'API** (Safari sur iPhone) : repli « immersif » en CSS ; barre
  flottante (clavier, joystick, sortie) dans le plein écran, réel ou immersif.
- **Sélecteurs de fichier** sur appareil tactile seulement (*Boot floppy…*, *Insert
  floppy…*, *Open state / TOS…*) : on n'y dépose pas de fichier.
- Banc : scénario `touch` de `tools/check_web_jspi.mjs` (événements tactiles CDP, Chrome) :
  échelle du glissé, taps, curseur GEM amené sur la barre de menus d'EmuTOS jusqu'à
  dérouler « Desk », 8 secteurs du pavé, port, Shift collant, libellés FR, repli immersif.

## 2026-11-18 — Web : save-states, TOS déposé, capture d'écran

Trois fonctions de la copie `ajfarrell75/atarist1` (septembre 2026, frontend web), réécrites
sur la page actuelle : leur diff partait de la 0.6.1 et ne s'appliquait plus.

- **Save-states** : bouton *Save state* (fichier `neost-<machine>-<date>.state`) ; déposer le
  fichier sur l'écran restaure. L'en-tête est validé avant de toucher à la session (machine,
  RAM, ROM exacte, CRC) et le refus dit pourquoi. Pendant un blit HOG garé (JSPI), la
  sauvegarde est refusée avec le motif du cœur, la restauration attend le déroulement de
  l'instruction, comme un changement de ROM. Les disquettes ne sont pas dans l'état, comme
  sur le bureau.
- **TOS déposé** : une image `.img/.rom/.tos/.bin` déposée sur l'écran est chargée par le même
  chemin que le menu ROM, rejoint le menu et ne quitte pas la page. `Bus::loadTos` accepte
  n'importe quelle image (ROM de diagnostic) : 1 000 octets nuls passaient, basculaient le STE
  en ST et le laissaient mort. Le dépôt exige donc l'en-tête TOS (`$60`, vérifié sur TOS 1.00
  à 4.04 et EmuTOS). Changer de machine ou de RAM prévient que la ROM déposée sera perdue.
- **Capture** : bouton *Screenshot*, PNG de la vue affichée (recadrage du zoom adaptatif
  compris), pixels doublés comme à l'écran. Pendant un blit garé, elle attend la trame close
  suivante.
- Défaut trouvé en route, dans ce lot : un tampon de 64 Ko sur la pile wasm (64 Ko par
  défaut sous Emscripten) écrasait des globales, et le changement de ROM suivant mourait
  dans `std::ifstream` (« null function »). Lecture dans le tas.
- Banc : scénario `saves` de `tools/check_web_jspi.mjs`, vert sous Chrome 157 et Firefox 160
  (aller-retour d'état à l'octet, refus CRC / autre ROM / ROM invalide, cas du blit garé) ;
  suite complète verte sous Chrome.

## 2026-11-16 — Fuzz côté invité : registres d'E/S, NAT et modem

- Fuzz des registres d'E/S sous ASan + UBSan : du code 68000 aléatoire, lancé à chaque
  VBL après un boot EmuTOS, martèle MMU, vidéo, FDC/DMA, PSG, son DMA, blitter,
  SCC/SCU/FPU, MFP, ACIA, RTC et le port cartouche. 5 000 itérations sur ST, Mega ST,
  STE et Mega STE, avec NetUSBee (clavier et disque USB), ACSI et UltraSatan : aucune
  violation, et chaque état sauvé ensuite se recharge. Harnais hors dépôt.
- NAT, fuzz des trames de l'invité (hôte factice, 17,6 M trames, 94 % des lignes) :
  aucune violation mémoire. Un défaut de logique : un paquet émis depuis la passerelle
  (10.0.2.2) en faisait l'adresse de l'invité, et le NAT ne répondait plus à l'ARP de
  la passerelle. `BuiltinNat::onIpv4` ignore désormais les sources réservées
  (`extern/nat/README.md`, cas 3 de `builtin_nat_test.cpp`).
- Modem : `ATDhôte:4294967319` composait le port 23 (`std::atoi` sans contrôle de
  débordement). Le port n'accepte plus que 1 à 5 chiffres, de 1 à 65535 ; sinon `ERROR`.
  Test dans `tests/hayes_modem_logic.cpp`.

## 2026-11-16 — Save-states forgés : débordements signés dans la validation

- Fuzz des save-states sous ASan + UBSan : 24 000 fichiers mutés champ par champ
  (RAM exclue, CRC recalculé), rechargés puis émulés 20 trames. Cinq fichiers
  fautifs, trois défauts, tous des débordements d'entier signé (comportement
  indéfini) ; aucun accès mémoire hors bornes.
- `ar.check` n'interrompt pas l'évaluation : un champ déjà rejeté servait encore
  à calculer les bornes suivantes. `Machine::serializeState` (`2 * lpf_`,
  `8 * lpf_ * cpl_`, `frameEnd_ - now`, horloge CPU) et `Scheduler::serialize`
  (`now_ ± 2³²`) calculent désormais sur des copies bornées ; chaque champ garde
  son propre contrôle.
- MFP : un bit IPR posé sans date d'arrivée (`pendingTime_ = kNever`) faisait
  déborder `irqTime_ + kIrqDelayToCpu` en cours d'émulation. `raiseAt` pose
  toujours les deux ; le chargement refuse maintenant le cas forgé et borne
  `irqTime_`. Test `tests/mfp_state_forgery_logic.cpp`, qui échoue sans le correctif.
- Sans effet sur un état valide : format inchangé (v68), paliers `fast` et `full` verts.
  Passés aussi sous sanitizers sans erreur : 22 étalons (démos, auto-tests, boots
  TOS), `neost-selftest` et 80 000 itérations du fuzzer de disquettes.

## 2026-11-15 — shforstv STE : réveil STOP/HBL

- Une HBL préarmée doit être présentée au CPU arrêté lors de son dispatch,
  comme une HBL qui n’a pas été préarmée. Le chemin omettait ce commit et
  ajoutait parfois 12 cycles au réveil : retrait gauche raté, puis écran noir.
- Régression interne : deux STOP, 512 lectures vidéo, huit positions d’un
  événement sans effet avant HBL. Deux positions changeaient 84 lectures ;
  les huit sont maintenant invariantes. Aucun changement du cœur Moira vendorisé.
- Banc CPU + GSTMCU épinglé : résultats conservés à 50 et 60 Hz. Nouveau
  snapshot `shforstv_ste` ; catalogue porté à 67 étalons machine.

## 2026-11-15 — shforstv : flash de reprise STF

- Compteur vidéo maintenu en rechargement pendant VSYNC : une écriture de base
  après le début du restart appartient encore à la trame suivante. shforstv
  écrit à la ligne 310, cycle 82 ; l’ancienne base figée au cycle 56 produisait
  une image corrompue après Espace. Correctif général, sans détection du titre.
- Six vérifications MMIO ST/STE : écriture pendant VSYNC, base retenue à sa fin,
  absence de reload après VSYNC. Sonde GSTMCU reproductible `probe_video_load.py --reload`.
- Les corruptions STE de shforstv restent distinctes et ouvertes ; les essais
  désactivant les longueurs de ligne ou déplaçant HBL ne sont pas intégrés.

## 2026-11-15 — busdisplay Ika et scrolling shforstv

- Corrigé le départ d’une ligne vidéo préparée par Timer B puis invalidée par
  une annulation de bordure sur la ligne précédente : 204 octets lus au lieu du
  défaut 160, sans décaler tous les plans suivants. Test de régression GLUE ajouté.
- Diagnostic complémentaire : PYM après deux Espace identique à Hatari à VBL9000
  (ST/TOS1.04 UK, rendu 1 et 2 Mo identique). Infinite Live : motifs suspects aussi
  présents dans Hatari. Ces accords ne remplacent pas une capture matérielle.
- Busdisplay Ika : historique horodaté des mots CPU, relu mot par mot par la vidéo
  lorsque la RAM est absente. Motifs tournants et texte retrouvés, phase DE+6
  issue du RTL GSTMCU ; exactitude sur silicium ST encore à confirmer.
- Tests de chronologie, rebouclage, RAM présente, sérialisation et remise à zéro.
  Format d’état v68 : les anciennes sauvegardes v67 sont refusées explicitement.
- Étalons : Ika remplace son ancien snapshot incorrect ; shforstv couvre désormais
  le défilement activé par Espace.

## 2026-11-15 — compare_titles.py : --patch-tos on avec un disque GEMDOS virtuel

Récit retiré de `docs/TEST_SOFTWARE.md` (texte d'origine).

Le harnais `compare_titles.py` active désormais `--patch-tos on` avec un disque
GEMDOS virtuel : sous EmuTOS, `off` empêchait de choisir C: comme lecteur de boot.
Le boot rapide reste désactivé et les disquettes natives conservent `off`. A/B
Blue Period contre Hatari `f0736b24`, `Fopen A:\EMUDESK.INF` sans démarrage contre
`Fopen C:\EMUDESK.INF` puis `Pexec C:\BLUE_PRD.PRG`. Cela corrige le protocole
de comparaison ; aucune modification de l'émulation matérielle n'en découle.

## Huit démos ajoutées aux étalons et à Floppies (2026-11-15)

- Neuf scénarios : Blue Period et Infinite Live adossés à deux captures Hatari exactes, sept snapshots explicites pour les six autres productions (LoSTE en ST et STE). Ika conserve un défaut connu, les parties non couvertes sont nommées au catalogue et au TODO.
- Neuf disquettes visibles dans `etalons/demos/`, dont deux pour Punish Your Machine. Conteneurs AUTO pour les exécutables fournis, sans patch binaire; TOS privés aux chemins usuels, non versionnés.
- Comparaison GEMDOS : initialisation Hatari du lecteur virtuel activée, boot rapide conservé désactivé. Le runner des étalons accepte les scancodes datés et refuse un CPU halted même lorsque le headless retourne zéro.

- Test modem : le temps de garde de +++ est vérifié aux trames 49 et 50, indépendamment de la vitesse hôte. L’ancien délai mural de deux secondes ne laissait passer que 38 polls ici, faux échec reproduit.

## 0.7.0 — nouveau cœur 68000, TT030 expérimental et Falcon030 en alpha (2026-11-29)

NeoST utilise le Moira officiel de Dirk W. Hoffmann
6.0b1 (`c6fbb4ea`) avec les adaptations de bus et d'interruptions de NeoST.
Les modèles ST, Mega ST, STE et Mega STE exécutent le 68000. La nouvelle
représentation de la file de prélecture et des registres porte le format
d'état à **v69**. Pour reprendre un état de la 0.6.5 (v67) ou des builds
intermédiaires (v68), utiliser le binaire qui l'a créé.

- Le profil TT030 expérimental démarre TOS 3.06 UK et DE jusqu’au bureau GEM. Il gère
  la TT-RAM, les écrans couleur et ECL 1280 × 960, et l’amorçage SCSI.
  Le profil Falcon en alpha atteint GEM sous TOS 4.02 et 4.04. Le DSP,
  l’audio Crossbar et les transferts disque dur restent à réaliser sur Falcon.
- Dans le navigateur, les dossiers hôtes deviennent des lecteurs GEMDOS,
  les états se téléchargent et un lien peut lancer un programme depuis
  un ZIP de cours. Le bureau et la borne ouvrent les disquettes en archive.
- Les corrections couvrent notamment les écritures GEMDOS via `Fdup`, le
  montage des archives en headless, les premiers messages de note MIDI
  sur les seize canaux et le suivi vidéo dans l’explorateur bitmap.

Le 28 novembre 2026, sur le pin d’import initial `bf98107f`, 37 des 48
variantes du banc RTL fx68k concordaient cycle à cycle (34 avant le portage). Les trois gains concernent des doubles fautes. La
variante de bus error présente les mêmes valeurs sur ses 611 accès ; un cycle
de TAS la sépare encore du RTL. [Mesures et incertitudes](../FX68K_BENCH.md).

Le protocole et les résultats de la migration figurent dans
[le bilan du port](../MIGRATION_MOIRA_070.md).
[Notes de version en anglais](../release-notes/0.7.0.md)

