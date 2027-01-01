#!/usr/bin/env node
// =============================================================================
//  check_web_jspi.mjs — le blit HOG long garé par JSPI, mesuré dans Chrome ou Firefox
//
//  Sur le web, un blit HOG de plusieurs secondes gare l'instruction qui l'a lancé
//  (core/EmuFiber.cpp, dorsal JSPI) : la page livre chaque trame close pendant le
//  blit et relance la pile quand la suivante est due (src/web/main_web.cpp,
//  neost_jspi_start_loop). Ce banc construit une disquette dont le secteur de boot
//  lance un blit HOG de 4 096 × N mots, la monte dans la page (wasm/index.html,
//  servie en local) et pilote le navigateur sans écran. Il instrumente la page
//  par un script injecté AVANT son chargement — aucun crochet dans le code livré :
//    - chaque trame livrée pendant le blit : Module._neost_web_parked_frame enveloppé ;
//    - les tours de requestAnimationFrame : une boucle témoin, et sur demande un rAF
//      remplacé par un minuteur à N Hz (rAF bridé, comme un écran lent) ;
//    - le budget de rattrapage (Module.neostParkBudget) forçable à 0, pour comparer ;
//    - une exception levée dans la livraison d'une trame garée (la N-ième).
//
//  Scénarios (code 1 si un contrôle échoue) :
//    nominal  : STE 60 Hz (EmuTOS US) et 50 Hz (EmuTOS FR) sur le rAF du navigateur —
//               trames livrées ≈ durée × fréquence, aucun tour rAF bloqué ;
//    rattrapage : moniteur mono (71 Hz) sur le rAF ; rAF bridé à 30 et 10 Hz — avec le
//               budget, la cadence suit le temps émulé (plafond 4 trames par tour,
//               FramePacer::kMaxCatchUp) ; sans, elle tombe à celle du rAF ;
//    ordres   : reset, changement de ROM et de moniteur en plein blit (différés jusqu'au
//               déroulement de l'instruction garée), puis second blit mené à terme ;
//    saves    : save-state, capture et ROM déposée par le chemin de la page (boutons,
//               DragEvent) ; aller-retour d'état à l'octet ; refus (CRC, autre ROM,
//               ROM invalide) ; en plein blit, sauvegarde refusée, capture différée à
//               la trame close suivante, restauration au déroulement de l'instruction ;
//    firstload : premier chargement à froid (serveur gzip, cache coupé) en ST, STE et
//               Falcon : octets compressés demandés avant « prêt » ≤ 2,5 Mo, bureau
//               atteint ; --slow4g ajoute la mesure en « Slow 4G » de Chrome (CDP) ;
//    ondemand : fichiers de la page à la demande (0.7.8) : menus complets avant tout
//               téléchargement, deux demandes = une requête, progression sous l'écran,
//               échec réseau puis Retry (machine intacte), fichier tronqué, page d'erreur
//               ou altéré refusé, banque MIDI au premier octet MIDI (entendue ensuite, son
//               jamais gelé), chaque modèle de la liste démarre sur sa ROM ; demande remplacée
//               pendant son téléchargement (disquette, ROM) sans effet, Retry réussi sans
//               « Retrying… » restant, copie périmée du cache HTTP redemandée, file:// expliqué ;
//               bruits du lecteur : Steem SSE par défaut, MAME téléchargé seulement une fois
//               choisi, choix gardé à la visite suivante (0.7.9) ;
//    closure  : isoler le démarrage de Closure et le bouton de lancement.
//    demos    : chaque démo embarquée dans sa configuration (ROM, disquette, machine,
//               RAM au journal du cœur ; écran autre que le bureau EmuTOS), bouton Run demo ;
//    machines : TT030 et Falcon030 (?machine=tt|falcon, ?mem=, ?monitor=) jusqu'au
//               bureau d'EmuTOS 512 Ko ; ROM, RAM et machine au journal du cœur ;
//    profiles : menu des modèles (core/MachinePresets.hpp) — liste tirée du cœur,
//    falcontrace (sur demande) : Lockup natif/web, avec et sans pauses de l'hôte ;
//               compare les traces VIDEL, DMA audio et DSP avant la sortie hôte.
//               ?profile=falcon040 développé et démarré, choix du 520 ST dans la liste ;
//    drives   : TT-RAM (?ttram=), image de disque dur (SCSI 0 du TT, IDE maître du
//               Falcon), CD (.cue avec ses fichiers, puis .iso à chaud, éjection) par
//               les sélecteurs de la page ;
//    gemdos   : démarrage EmuTOS, programme lancé depuis C: par l'INF, fichier écrit
//               sur D: et relu dans le FS de la page, démontage, puis montage en
//               plein blit garé quand JSPI est disponible. Sans JSPI, montage
//               protégé en écriture puis déprotégé avec le même programme ;
//    hdui     : bloc « Hard disk (GEMDOS) » de la page : D: vide, dossier copié en C:
//               (sous-dossiers, dossier racine retiré), programme au boot depuis C:,
//               fichier écrit sur D:, export .zip relu ici (noms, CRC, contenu), refus
//               d'un chemin de boot invalide, retrait ; archive deflate chargée
//               (déchets macOS écartés, « .. » contenu), archive en échec à mi-copie
//               sans effet sur les lecteurs ; lien de cours
//               ?mono=1&hd=…&boot=… et signal neostReady / neost-ready ;
//    disklink : lien vers une disquette (?disk=, ?rom=) : image servie montée dans A: sous
//               l'EmuTOS demandé, ROM étrangère à la page ignorée, téléchargement en échec
//               (message, Retry), fichier qui n'est pas une disquette laissé de côté ;
//    hdkeep   : C:/D: gardés dans IndexedDB : fichier écrit par le ST rendu à la visite
//               suivante avec le programme du boot, fichier récrit en place (date
//               gardée) aussi, deux onglets (le second ne garde rien), lien de cours qui
//               remplirait un lecteur gardé (OK garde, Annuler remplace), case décochée
//               puis recochée pendant une écriture, case décochée = base effacée ;
//    fdkeep   : disquettes déposées gardées dans IndexedDB : copie de diskA.st déposée, écrite
//               par le ST (A:\RESULT.TXT), remise dans A: après rechargement avec son écriture ;
//               stockage plein (simulé) signalé ; « Forget this floppy » ; case décochée ;
//    wsboot (sur demande) : Workstation Ocean, temps jusqu'au bureau à 100 % puis accéléré,
//               bandeau, arrêt propre jusqu'à l'extinction, Start again, touche = rythme réel ;
//    ikbdrom  : vrai processeur du clavier : aucune ROM servie, mauvais fichier refusé, ROM
//               locale (NEOST_IKBD_ROM, roms/ikbd.rom ou extern/mistery) acceptée,
//               souris par le HD6301, gardée puis oubliée ;
//    statedisk : état autonome — une disquette déposée revient d'un .state après un
//               rechargement de la page, avec son contenu ; un .state nu reste accepté ;
//    touch    : souris, joystick et clavier tactiles par de vrais événements tactiles
//               (CDP, Chrome seul) ; curseur GEM amené sur la barre de menus ;
//               repli plein écran « immersif » sans l'API (Safari sur iPhone) ; un seul
//               mode à la fois ; disposition du téléphone (360×740, 412×915 et leurs
//               paysages, page normale, plein écran et repli immersif, rotation en cours) :
//               rien sur l'image affichée, commandes dans la fenêtre, sans recouvrement,
//               44 px ; paysage court, encoche (safe-area) et texte agrandi ;
//               direction + FIRE + 2 ensemble et relâchements. Sous Firefox, la
//               disposition seule (pointeur grossier déclaré dans le profil) ;
//    fullscreen : plein écran natif, bouton et Alt+Entrée, changement de résolution du TT,
//               Échap avec et sans capture de la souris, repli si le navigateur refuse.
////    ?fiber=0 : pas de JSPI, le blit d'un seul tenant (un tour rAF de plusieurs secondes) ;
//    exception : la page le dit et reste vivante, la machine s'arrête, et le bouton
//               Reset la relance (parked_ remis).
//
//  Navigateurs (--browser) : chrome (défaut, CDP) ou firefox (WebDriver BiDi, que
//  Firefox sert lui-même avec --remote-debugging-port : ni geckodriver ni Playwright).
//  Safari n'est pas pilotable sans que l'utilisateur coche « Allow remote automation »
//  (safaridriver le refuse sinon) : hors de ce banc.
//  Les contrôles de CADENCE (fréquence des trames livrées, tour rAF le plus long) sont
//  SAUTÉS, pas échoués, quand le navigateur tourne sous la fréquence de la machine
//  AVANT le blit (témoin « before the blit … rAF turns/s ») : hôte surchargé ou rendu
//  logiciel, rien qui dise quoi que ce soit de JSPI. Le parcage lui-même reste vérifié.
//
//  Prérequis (hors paliers de run_all : un navigateur et le build Emscripten requis) :
//    emcmake cmake -B build-web -DCMAKE_BUILD_TYPE=Release -DNEOST_WEB_FREE_ONLY=ON
//    cmake --build build-web -j --target neost-web        # → wasm/index.html
//    node tools/check_web_jspi.mjs [--browser chrome|firefox] [--only nom,nom]
//                                  [--ycount N] [--verbose] [--shots DOSSIER]
//  --shots : captures PNG de la scène touch (page et plein écran, chaque mode).
//  Variables : CHROME, FIREFOX (binaires), NEOST_WASM_DIR (défaut wasm/). Node ≥ 22, ou
//  Node 20 (le script se relance lui-même avec --experimental-websocket).
//
//  (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).
// =============================================================================
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import os from 'node:os';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import zlib from 'node:zlib';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function argValue(name, def) {
  const i = process.argv.indexOf(name);
  return i >= 0 && i + 1 < process.argv.length ? process.argv[i + 1] : def;
}

// -----------------------------------------------------------------------------
//  Disquette 720 Ko dont le secteur de boot (exécuté en superviseur par le TOS)
//  lance un blit HOG de xcount × ycount mots, puis compte en $600 — même programme
//  que tools/check_hog_park.py, adresses fixes (incréments nuls : rien n'est écrit
//  hors d'un mot, quelle que soit la taille de la RAM).
// -----------------------------------------------------------------------------
function hogDisk(xcount, ycount) {
  const code = [];
  const w = (...ws) => code.push(...ws);
  w(0x601C);                                        // bra.s $1E (saute le BPB)
  while (code.length < 0x1E / 2) w(0);
  w(0x41F9, 0x00FF, 0x8A00);                        // lea $FF8A00,a0
  const mvw = (v, off) => w(0x317C, v & 0xFFFF, off);
  const mvl = (v, off) => w(0x217C, (v >>> 16) & 0xFFFF, v & 0xFFFF, off);
  const mvb = (v, off) => w(0x117C, v & 0xFF, off);
  mvw(0, 0x20); mvw(0, 0x22); mvl(0x080000, 0x24);  // source : incréments nuls
  mvw(0xFFFF, 0x28); mvw(0xFFFF, 0x2A); mvw(0xFFFF, 0x2C);
  mvw(0, 0x2E); mvw(0, 0x30); mvl(0x0C0000, 0x32);  // destination : un seul mot
  mvw(xcount, 0x36); mvw(ycount, 0x38);
  mvb(2, 0x3A); mvb(3, 0x3B); mvb(0, 0x3D);         // HOP source, LOP D = S
  w(0x4E71); mvb(0xC0, 0x3C); w(0x4E71);            // BUSY|HOG
  w(0x52B8, 0x0600, 0x60FA);                        // addq.l #1,$600.w ; bra.s
  const img = new Uint8Array(1440 * 512);
  const dv = new DataView(img.buffer);
  code.forEach((x, i) => dv.setUint16(2 * i, x, false));
  dv.setUint16(0x0B, 512, true); img[0x0D] = 2; dv.setUint16(0x0E, 1, true);
  img[0x10] = 2; dv.setUint16(0x11, 112, true); dv.setUint16(0x13, 1440, true);
  img[0x15] = 0xF9; dv.setUint16(0x16, 5, true); dv.setUint16(0x18, 9, true);
  dv.setUint16(0x1A, 2, true);
  let sum = 0;                                      // secteur de boot exécutable : Σ mots = $1234
  for (let i = 0; i < 255; i++) sum = (sum + dv.getUint16(2 * i, false)) & 0xFFFF;
  dv.setUint16(0x1FE, (0x1234 - sum) & 0xFFFF, false);
  return img;
}

// Disquette dont le secteur de boot joue une note MIDI en boucle (ACIA MIDI $FFFC04) :
// Program Change 19 (orgue d'église) + Note On, ~0,6 s, Note Off, ~0,6 s, et ainsi de suite.
// Sert au chargement tardif de la banque GM (scène ondemand).
function midiDisk() {
  const code = [
    0x41F9, 0x00FF, 0xFC04,                 // $1E lea $FFFC04,a0
    0x10BC, 0x0003, 0x10BC, 0x0015,         // $24 reset maître, puis ÷16, 8N1, sans IRQ
    0x43FA, 0x0038, 0x7004,                 // $2C loop: lea on(pc),a1 ; moveq #4,d0
    0x6100, 0x0016, 0x6100, 0x0022,         // $32 bsr send ; bsr delay
    0x43FA, 0x0030, 0x7002,                 // $3A lea off(pc),a1 ; moveq #2,d0
    0x6100, 0x0008, 0x6100, 0x0014,         // $40 bsr send ; bsr delay
    0x60E2,                                 // $48 bra.s loop
    0x0810, 0x0001, 0x67FA,                 // $4A send: btst #1,(a0) ; beq.s send
    0x1159, 0x0002, 0x51C8, 0xFFF4, 0x4E75, // $50 move.b (a1)+,2(a0) ; dbra d0,send ; rts
    0x223C, 0x0004, 0x0000, 0x5381, 0x66FC, 0x4E75,   // $5A delay
    0xC013, 0x903C, 0x6400,                 // $66 on: C0 13 90 3C 64
    0x803C, 0x4000,                         // $6C off: 80 3C 40
  ];
  const img = new Uint8Array(1440 * 512);
  const dv = new DataView(img.buffer);
  dv.setUint16(0, 0x601C, false);
  code.forEach((x, i) => dv.setUint16(0x1E + 2 * i, x, false));
  dv.setUint16(0x0B, 512, true); img[0x0D] = 2; dv.setUint16(0x0E, 1, true);
  img[0x10] = 2; dv.setUint16(0x11, 112, true); dv.setUint16(0x13, 1440, true);
  img[0x15] = 0xF9; dv.setUint16(0x16, 5, true); dv.setUint16(0x18, 9, true);
  dv.setUint16(0x1A, 2, true);
  let sum = 0;
  for (let i = 0; i < 255; i++) sum = (sum + dv.getUint16(2 * i, false)) & 0xFFFF;
  dv.setUint16(0x1FE, (0x1234 - sum) & 0xFFFF, false);
  return img;
}

// Programme TOS absolu : démarre en ST Low, puis passe en TT Medium
// après 240 VBL. Le mot vidéo change pendant que le navigateur reste en plein écran.
function resolutionProgram() {
  const code = [
    0x42a7, 0x3f3c, 0x20, 0x4e41, 0x5c8f,               // GEMDOS Super(0)
    0x33fc, 0x0000, 0x00ff, 0x8262,                       // ST Low
    0x2038, 0x0462, 0x0680, 0, 240,                       // D0 = frclock + 240
    0xb0b8, 0x0462, 0x62fa,                               // attendre la trame cible
    0x33fc, 0x0400, 0x00ff, 0x8262, 0x60fe,               // TT Medium, boucle
  ];
  const prg = Buffer.alloc(28 + 2 * code.length);
  prg.writeUInt16BE(0x601a, 0);
  prg.writeUInt32BE(2 * code.length, 2);
  prg.writeUInt16BE(1, 26);
  code.forEach((word, i) => prg.writeUInt16BE(word, 28 + 2 * i));
  return Array.from(prg);
}

// Exécutable TOS absolu : Fcreate/Fwrite/Fclose sur D:\RESULT.TXT (ou une autre lettre,
// même longueur de chemin), puis Pterm0. Les deux déplacements PC-relatifs visent les
// données placées après le code.
function gemdosWriter(drive = 'D') {
  const code = [
    0x4267, 0x487a, 50, 0x3f3c, 0x003c, 0x4e41, 0x508f,  // Fcreate
    0x4a80, 0x6b20, 0x3e00,                              // si erreur, Pterm0
    0x487a, 46, 0x4878, 5, 0x3f07, 0x3f3c, 0x0040, 0x4e41, 0x4fef, 12,  // Fwrite
    0x3f07, 0x3f3c, 0x003e, 0x4e41, 0x588f,               // Fclose
    0x4267, 0x4e41,                                       // Pterm0
  ];
  const data = Buffer.from(drive + ':\\RESULT.TXT\0OK!\r\n', 'ascii');
  const prg = Buffer.alloc(28 + 2 * code.length + data.length + 1);
  prg.writeUInt16BE(0x601a, 0);
  prg.writeUInt32BE(prg.length - 28, 2);             // taille du TEXT, paire
  prg.writeUInt16BE(1, 26);                        // programme sans relocations
  code.forEach((word, i) => prg.writeUInt16BE(word, 28 + 2 * i));
  data.copy(prg, 28 + 2 * code.length);
  return Array.from(prg);
}

// Programme qui RÉÉCRIT en place D:\DATA.TXT (Fopen en lecture-écriture, Fwrite de
// « NEW!\r\n », Fclose) : le TOS garde alors la date de l'entrée (cf. GemdosHd::gemWrite),
// la date du fichier dans le FS de la page ne bouge pas.
function gemdosUpdater() {
  const code = [
    0x3f3c, 0x0002, 0x487a, 50, 0x3f3c, 0x003d, 0x4e41, 0x508f,  // Fopen(mode 2)
    0x4a80, 0x6b20, 0x3e00,                                      // si erreur, Pterm0
    0x487a, 44, 0x4878, 6, 0x3f07, 0x3f3c, 0x0040, 0x4e41, 0x4fef, 12,  // Fwrite
    0x3f07, 0x3f3c, 0x003e, 0x4e41, 0x588f,                      // Fclose
    0x4267, 0x4e41,                                              // Pterm0
  ];
  const data = Buffer.from('D:\\DATA.TXT\0NEW!\r\n', 'ascii');
  const prg = Buffer.alloc(28 + 2 * code.length + data.length);
  prg.writeUInt16BE(0x601a, 0);
  prg.writeUInt32BE(prg.length - 28, 2);
  prg.writeUInt16BE(1, 26);
  code.forEach((word, i) => prg.writeUInt16BE(word, 28 + 2 * i));
  data.copy(prg, 28 + 2 * code.length);
  return Array.from(prg);
}

// Archive .zip « deflate » comme en produit un archiveur courant : entrées [nom, Buffer |
// null (dossier)], méthode 8 pour les fichiers. Pour lire ce que la page n'écrit pas
// elle-même (elle n'écrit que la méthode « stockée »).
function deflateZip(entries) {
  const crc32 = (b) => { let c = 0xFFFFFFFF;
    for (const x of b) { c ^= x; for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (0xEDB88320 & -(c & 1)); }
    return (c ^ 0xFFFFFFFF) >>> 0; };
  const locals = [], central = [];
  let off = 0;
  for (const [name, data] of entries) {
    const n = Buffer.from(name, 'utf8'), raw = data || Buffer.alloc(0);
    const comp = data ? zlib.deflateRawSync(raw) : raw, method = data ? 8 : 0;
    const h = Buffer.alloc(30);
    h.writeUInt32LE(0x04034b50, 0); h.writeUInt16LE(20, 4); h.writeUInt16LE(0x0800, 6);
    h.writeUInt16LE(method, 8); h.writeUInt32LE(crc32(raw), 14); h.writeUInt32LE(comp.length, 18);
    h.writeUInt32LE(raw.length, 22); h.writeUInt16LE(n.length, 26);
    locals.push(h, n, comp);
    const c = Buffer.alloc(46);
    c.writeUInt32LE(0x02014b50, 0); c.writeUInt16LE(20, 4); c.writeUInt16LE(20, 6);
    c.writeUInt16LE(0x0800, 8); c.writeUInt16LE(method, 10); c.writeUInt32LE(crc32(raw), 16);
    c.writeUInt32LE(comp.length, 20); c.writeUInt32LE(raw.length, 24); c.writeUInt16LE(n.length, 28);
    c.writeUInt32LE(off, 42);
    central.push(c, n);
    off += 30 + n.length + comp.length;
  }
  const cd = Buffer.concat(central), end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0); end.writeUInt16LE(entries.length, 8); end.writeUInt16LE(entries.length, 10);
  end.writeUInt32LE(cd.length, 12); end.writeUInt32LE(off, 16);
  return Buffer.concat([...locals, cd, end]);
}

// -----------------------------------------------------------------------------
//  Instrumentation injectée avant le chargement de la page (cfg : rafHz, noBudget,
//  throwAt). Tout ce qui est mesuré vit dans window.__jt.
// -----------------------------------------------------------------------------
function probeSource(cfg) {
  return `(() => {
  const cfg = ${JSON.stringify(cfg)};
  const T = window.__jt = { parked: [], ticks: [], perTurn: [], cur: 0, thrown: 0 };
  // Lecteurs C:/D: gardés dans IndexedDB : coupés, sauf pour le scénario hdkeep, pour
  // qu'un scénario ne démarre pas avec les lecteurs laissés par le précédent.
  if (cfg.hdKeep !== 'leave') {
    try { localStorage.setItem('neost.hdKeep', cfg.hdKeep ? '1' : '0'); } catch (e) {}
  }
  // Disquettes gardées : même règle (scénario fdkeep seulement).
  if (cfg.fdKeep !== 'leave') {
    try { localStorage.setItem('neost.fdKeep', cfg.fdKeep ? '1' : '0'); } catch (e) {}
  }
  // Clés de localStorage posées (valeur) ou retirées (null) avant le chargement.
  for (const [k, v] of Object.entries(cfg.storage || {})) {
    try { if (v === null) localStorage.removeItem(k); else localStorage.setItem(k, v); } catch (e) {}
  }
  if ('confirmAnswer' in cfg) window.confirm = () => cfg.confirmAnswer;
  if (cfg.falconTrace) {
    T.falconLines = [];
    T.falconCount = 0;
    const log = console.log;
    console.log = function (line, ...rest) {
      if (typeof line === 'string' && /^falcon-(trace|event) /.test(line)) {
        if (line.startsWith('falcon-trace ')) T.falconCount++;
        T.falconLines.push(line);
      } else log.call(console, line, ...rest);
    };
    window.addEventListener('neost-ready', () => {
      Module._neost_set_falcon_trace(cfg.falconTrace, cfg.detailFrame || 0);
      // Les profils de test autorisent la lecture automatique en sourdine.
      // Ouvrir à la même trame sans livrer de touche au Falcon.
      unlockAudio();
    }, { once: true });
  }
  if (cfg.hostPauseMs) {
    T.hostPauses = 0;
    setInterval(() => {
      const end = performance.now() + cfg.hostPauseMs;
      while (performance.now() < end) { /* On retient le fil hôte, pas l'horloge Atari. */ }
      T.hostPauses++;
    }, 420);
  }
  if (cfg.rafHz) {
    // rAF bridé : les rappels sont servis par lots, à cfg.rafHz, comme un écran lent.
    let q = [];
    window.requestAnimationFrame = (cb) => { q.push(cb); return q.length; };
    setInterval(() => { const b = q; q = []; const t = performance.now();
                        for (const cb of b) cb(t); }, 1000 / cfg.rafHz);
  }
  const tick = () => {                // boucle témoin : un tour rAF = une entrée
    T.ticks.push(performance.now()); T.perTurn.push(T.cur); T.cur = 0;
    requestAnimationFrame(tick);
  };
  requestAnimationFrame(tick);
  const iv = setInterval(() => {
    const M = window.Module;
    if (!M || typeof M._neost_web_parked_frame !== 'function') return;
    clearInterval(iv);
    const f = M._neost_web_parked_frame;
    M._neost_web_parked_frame = function () {
      T.parked.push(performance.now()); T.cur++;
      if (cfg.throwAt && T.parked.length === cfg.throwAt) {
        T.thrown++; throw new Error('injected fault in a parked frame');
      }
      return f.apply(this, arguments);
    };
    if (cfg.noBudget)
      Object.defineProperty(M, 'neostParkBudget', { get: () => 0, set: () => {}, configurable: true });
  }, 5);
})();`;
}

// -----------------------------------------------------------------------------
//  Serveur HTTP statique (application/wasm pour instantiateStreaming) et Chrome.
// -----------------------------------------------------------------------------
const MIME = { '.html': 'text/html', '.js': 'text/javascript', '.wasm': 'application/wasm',
               '.data': 'application/octet-stream', '.json': 'application/json' };
// Journal des requêtes (srv.log : instant, chemin, statut) : budget du premier chargement,
// téléchargements en double. srv.hook(chemin, rsp) peut répondre à la place du fichier
// (panne réseau, fichier altéré) : rend true s'il a répondu. Avec gzip, le serveur compresse
// comme GitHub Pages (Content-Encoding: gzip) et interdit le cache : chaque mesure est à froid.
const gzipCache = new Map();
function gzipOf(p) {
  const st = fs.statSync(p);
  const key = `${p}:${st.mtimeMs}:${st.size}`;
  if (!gzipCache.has(key)) gzipCache.set(key, zlib.gzipSync(fs.readFileSync(p), { level: 9 }));
  return gzipCache.get(key);
}
function serve(dir, { gzip = false } = {}) {
  return new Promise((res) => {
    const srv = http.createServer((req, rsp) => {
      const rel = decodeURIComponent(new URL(req.url, 'http://x').pathname);
      const p = path.join(dir, rel);
      const entry = { t: Date.now(), path: rel, status: 200 };
      srv.log.push(entry);
      const h = srv.hook ? srv.hook(rel, rsp, entry) : false;
      if (h === true) return;
      if (typeof h === 'number') { setTimeout(() => answer(), h); return; }
      answer();
      function answer() {
      if (!p.startsWith(dir) || !fs.existsSync(p) || fs.statSync(p).isDirectory()) {
        entry.status = 404;
        rsp.writeHead(404); rsp.end(); return;
      }
      const headers = { 'Content-Type': MIME[path.extname(p)] || 'application/octet-stream' };
      if (gzip) {
        headers['Cache-Control'] = 'no-store';
        if (/\bgzip\b/.test(req.headers['accept-encoding'] || '')) {
          const z = gzipOf(p);
          headers['Content-Encoding'] = 'gzip';
          headers['Content-Length'] = z.length;
          rsp.writeHead(200, headers); rsp.end(z); return;
        }
      }
      rsp.writeHead(200, headers);
      fs.createReadStream(p).pipe(rsp);
      }
    });
    srv.log = [];
    srv.hook = null;
    srv.listen(0, '127.0.0.1', () => res(srv));
  });
}

function chromePath() {
  if (process.env.CHROME) return process.env.CHROME;
  const c = ['/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
             '/usr/bin/google-chrome', '/usr/bin/chromium', '/usr/bin/chromium-browser'];
  return c.find((p) => fs.existsSync(p));
}

async function launchChrome(bin, profile) {
  const proc = spawn(bin, ['--headless=new', '--remote-debugging-port=0',
    `--user-data-dir=${profile}`, '--autoplay-policy=no-user-gesture-required',
    '--no-first-run', '--no-default-browser-check', '--mute-audio',
    '--use-mock-keychain', '--password-store=basic',   // jamais le trousseau de l'utilisateur
    '--disable-background-timer-throttling', '--disable-renderer-backgrounding',
    // Machine sans carte graphique (CI Linux) : WebGL par SwiftShader. Chrome ne s'y rabat plus
    // de lui-même ; sur l'image ubuntu-26.04 du 2026-12-14, la page s'arrêtait à « window
    // creation failed ». Ailleurs, la carte de l'hôte reste utilisée.
    ...(process.platform === 'linux' ? ['--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] : []),
    'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
  let err = '';
  const port = await new Promise((res, rej) => {
    proc.stderr.on('data', (d) => {
      err += d;
      const m = /DevTools listening on ws:\/\/[^:]+:(\d+)\//.exec(err);
      if (m) res(+m[1]);
    });
    proc.on('exit', () => rej(new Error('Chrome exited:\n' + err)));
  });
  return { proc, port };
}

class Cdp {
  static async open(port) {
    let list = [];
    for (let i = 0; i < 50 && !list.find((t) => t.type === 'page'); i++) {
      try { list = await (await fetch(`http://127.0.0.1:${port}/json`)).json(); } catch {}
      await sleep(100);
    }
    const page = list.find((t) => t.type === 'page');
    const c = new Cdp();
    c.ws = new WebSocket(page.webSocketDebuggerUrl);
    c.id = 0; c.pending = new Map(); c.logs = [];
    c.ws.onmessage = (e) => {
      const m = JSON.parse(e.data);
      if (m.id && c.pending.has(m.id)) { c.pending.get(m.id)(m); c.pending.delete(m.id); }
      else if (m.method === 'Runtime.consoleAPICalled')
        c.logs.push(m.params.args.map((a) => a.value ?? a.description).join(' '));
      else if (m.method === 'Runtime.exceptionThrown')
        c.logs.push('[uncaught] ' + (m.params.exceptionDetails.exception?.description
                                     ?? m.params.exceptionDetails.text));
    };
    await new Promise((r) => { c.ws.onopen = r; });
    await c.send('Runtime.enable');
    await c.send('Page.enable');
    return c;
  }
  send(method, params = {}) {
    return new Promise((r) => { const i = ++this.id; this.pending.set(i, r);
                                this.ws.send(JSON.stringify({ id: i, method, params })); });
  }
  async ev(expr) {
    const r = await this.send('Runtime.evaluate', { expression: expr, returnByValue: true,
                                                    awaitPromise: true });
    if (r.result?.exceptionDetails) throw new Error(`${expr}: ${r.result.exceptionDetails.text}`);
    return r.result?.result?.value;
  }
  // Interface commune aux deux pilotes (Cdp, Bidi) : script injecté avant le
  // chargement, navigation, version, fermeture.
  async addInit(source) {
    return (await this.send('Page.addScriptToEvaluateOnNewDocument', { source })).result.identifier;
  }
  async removeInit(id) { await this.send('Page.removeScriptToEvaluateOnNewDocument', { identifier: id }); }
  async navigate(url) { await this.send('Page.navigate', { url }); }
  async version() { return (await this.send('Browser.getVersion')).result?.product; }
  close() { this.ws.close(); }
}

// -----------------------------------------------------------------------------
//  Firefox : WebDriver BiDi, servi par Firefox lui-même (--remote-debugging-port),
//  sans geckodriver. Même interface que Cdp. Les valeurs reviennent en JSON (la
//  sérialisation BiDi des objets est bornée en profondeur ; __jt est un objet de
//  tableaux).
// -----------------------------------------------------------------------------
function firefoxPath() {
  if (process.env.FIREFOX) return process.env.FIREFOX;
  const c = ['/Applications/Firefox.app/Contents/MacOS/firefox', '/usr/bin/firefox'];
  return c.find((p) => fs.existsSync(p));
}

async function launchFirefox(bin, profile, touchPrefs = false) {
  // Profil jetable : son et lecture automatique permis, aucun écran de premier
  // lancement, minuteurs des onglets d'arrière-plan non bridés (comme Chrome ici).
  fs.writeFileSync(path.join(profile, 'user.js'), [
    ['media.volume_scale', '0.0'], ['media.autoplay.default', 0], ['media.autoplay.blocking_policy', 0],
    ['browser.shell.checkDefaultBrowser', false], ['datareporting.policy.dataSubmissionEnabled', false],
    ['toolkit.telemetry.reportingpolicy.firstRun', false], ['browser.aboutwelcome.enabled', false],
    ['browser.startup.homepage_override.mstone', 'ignore'], ['dom.timeout.enable_budget_timer_throttling', false],
    ['remote.active-protocols', 1], ['dom.max_script_run_time', 0], ['dom.max_chrome_script_run_time', 0],
    // Scène touch : pointeur grossier sans survol, comme un téléphone ((pointer: coarse)).
    ...(touchPrefs ? [['ui.primaryPointerCapabilities', 1], ['ui.allPointerCapabilities', 1],
                      ['dom.w3c_touch_events.enabled', 1]] : []),
  ].map(([k, v]) => `user_pref(${JSON.stringify(k)}, ${JSON.stringify(v)});`).join('\n') + '\n');
  const proc = spawn(bin, ['--headless', '--no-remote', '--profile', profile,
    '--remote-debugging-port', '0', 'about:blank'], { stdio: ['ignore', 'ignore', 'pipe'] });
  let err = '';
  const url = await new Promise((res, rej) => {
    proc.stderr.on('data', (d) => {
      err += d;
      const m = /WebDriver BiDi listening on (ws:\/\/[^\s]+)/.exec(err);
      if (m) res(m[1]);
    });
    proc.on('exit', () => rej(new Error('Firefox exited:\n' + err)));
  });
  return { proc, url };
}

class Bidi {
  static async open(url) {
    const c = new Bidi();
    c.ws = new WebSocket(url.replace(/\/$/, '') + '/session');
    c.id = 0; c.pending = new Map(); c.logs = [];
    c.ws.onmessage = (e) => {
      const m = JSON.parse(e.data);
      if (m.id && c.pending.has(m.id)) { c.pending.get(m.id)(m); c.pending.delete(m.id); }
      else if (m.method === 'log.entryAdded')
        c.logs.push((m.params.type === 'javascript' ? '[uncaught] ' : '') + m.params.text);
    };
    await new Promise((r, j) => { c.ws.onopen = r; c.ws.onerror = j; });
    const s = await c.send('session.new', { capabilities: {} });
    if (s.type === 'error') throw new Error(`session.new: ${s.message}`);
    c.caps = s.result.capabilities;
    c.ctx = (await c.send('browsingContext.getTree', {})).result.contexts[0].context;
    await c.send('session.subscribe', { events: ['log.entryAdded'] });
    return c;
  }
  // Borne de 90 s : une page bloquée (blit d'un seul tenant sous ?fiber=0) retarde la
  // réponse, elle ne doit pas figer le banc.
  send(method, params = {}) {
    return new Promise((r, j) => {
      const i = ++this.id;
      const t = setTimeout(() => { this.pending.delete(i); j(new Error(`${method}: no answer in 90 s`)); }, 90000);
      this.pending.set(i, (m) => { clearTimeout(t); r(m); });
      this.ws.send(JSON.stringify({ id: i, method, params }));
    });
  }
  async ev(expr) {
    const r = await this.send('script.evaluate', {
      expression: `(async () => JSON.stringify(await (${expr})))()`,
      target: { context: this.ctx }, awaitPromise: true, resultOwnership: 'none' });
    if (r.type === 'error') throw new Error(`${expr}: ${r.message}`);
    if (r.result.type === 'exception') throw new Error(`${expr}: ${r.result.exceptionDetails.text}`);
    const v = r.result.result;
    return v.type === 'string' ? JSON.parse(v.value) : undefined;
  }
  async addInit(source) {
    return (await this.send('script.addPreloadScript',
                            { functionDeclaration: `() => { ${source} }` })).result.script;
  }
  async removeInit(id) { await this.send('script.removePreloadScript', { script: id }); }
  async navigate(url) {
    await this.send('browsingContext.navigate', { context: this.ctx, url, wait: 'none' });
  }
  async version() { return `${this.caps.browserName} ${this.caps.browserVersion}`; }
  close() { this.send('session.end').catch(() => {}); this.ws.close(); }
}

// Disposition des commandes tactiles (web/shell.html), relevée dans la page : image
// RÉELLEMENT affichée (object-fit: contain), commandes visibles, recouvrements, fenêtre,
// tailles des cibles, mode unique, logo du plein écran. Rend { fails, img, keys, mode, layout }.
const TOUCH_LAYOUT = `(() => {
  const out = { fails: [] };
  const fail = (m) => out.fails.push(m);
  const vis = (el) => el && el.getClientRects().length > 0 && getComputedStyle(el).visibility !== 'hidden' &&
                      el.getBoundingClientRect().width > 0 && el.getBoundingClientRect().height > 0;
  const R = (el) => { const r = el.getBoundingClientRect(); return { l: r.left, t: r.top, r: r.right, b: r.bottom, w: r.width, h: r.height }; };
  const c = document.getElementById('canvas'), cr = R(c);
  const k = Math.min(cr.w / c.width, cr.h / c.height);
  const iw = c.width * k, ih = c.height * k;
  const img = { l: cr.l + (cr.w - iw) / 2, t: cr.t + (cr.h - ih) / 2, w: iw, h: ih };
  img.r = img.l + iw; img.b = img.t + ih;
  out.img = [Math.round(img.w), Math.round(img.h)];
  const inter = (a, b) => Math.min(a.r, b.r) - Math.max(a.l, b.l) > 0.5 && Math.min(a.b, b.b) - Math.max(a.t, b.t) > 0.5;
  const fs = document.documentElement.classList.contains('fs');
  const name = (el) => el.id || (el.dataset.mode ? 'mode:' + el.dataset.mode : el.className);
  const leaves = [...document.querySelectorAll('#modeSel button, #fsEnter, #fsExit, #fsLogo, #mousePad, #mouseL, #mouseR, #joyPad, #joyFire, #joy2, #joySpace, #kbdOverlay')].filter(vis);
  // Recouvrement : TOUT élément visible de la page (pas une liste de commandes), sauf le
  // canvas et ce qui le contient ; un ajout futur posé sur l'image est donc pris aussi.
  // En plein écran, le reste de la page est SOUS l'écran : vrai plein écran (couche
  // supérieure du navigateur) ou repli immersif (#bezel fixe, z-index 50). Hors de #bezel,
  // seul compte ce qui passerait au-dessus : un ancêtre positionné de z-index > 50.
  const bezel = document.getElementById('bezel');
  const fsTop = !!document.fullscreenElement;
  const above = (el) => {
    if (fsTop) return false;
    for (let e = el; e && e !== document.body; e = e.parentElement) {
      const cs = getComputedStyle(e);
      if (cs.position !== 'static' && +cs.zIndex > 50) return true;
    }
    return false;
  };
  const fsNow = document.documentElement.classList.contains('fs');
  for (const el of document.querySelectorAll('body *')) {
    if (el === c || el.contains(c) || !vis(el)) continue;
    if (fsNow && !bezel.contains(el) && !above(el)) continue;
    if (inter(R(el), img)) fail((el.id || el.tagName.toLowerCase() + '.' + el.className) + ' covers the picture');
  }
  const W = innerWidth, H = innerHeight;
  if (document.documentElement.scrollWidth > W + 1) fail('page wider than the window (' + document.documentElement.scrollWidth + ')');
  for (const el of leaves) {
    const r = R(el);
    if (r.l < -0.5 || r.r > W + 0.5 || (fs && (r.t < -0.5 || r.b > H + 0.5))) fail(name(el) + ' outside the window');
    if (el.id !== 'fsLogo' && el.id !== 'kbdOverlay' && (r.w < 43.5 || r.h < 43.5))
      fail(name(el) + ' smaller than 44 px (' + Math.round(r.w) + 'x' + Math.round(r.h) + ')');
  }
  for (let i = 0; i < leaves.length; i++) for (let j = i + 1; j < leaves.length; j++) {
    const a = leaves[i], b = leaves[j];
    const pair = [a.id, b.id].sort().join();
    if (pair === 'joy2,joyFire') {
      const ra = R(a), rb = R(b);
      const d = Math.hypot((ra.l + ra.r - rb.l - rb.r) / 2, (ra.t + ra.b - rb.t - rb.b) / 2);
      if (d < (ra.w + rb.w) / 2) fail('FIRE and 2 overlap');
    } else if (inter(R(a), R(b))) fail(name(a) + ' overlaps ' + name(b));
  }
  const kb = document.getElementById('kbdOverlay');
  if (vis(kb)) {
    const compact = kb.classList.contains('compact');
    const ks = [...kb.querySelectorAll('button')].filter(vis);
    const minW = Math.min(...ks.map((b) => R(b).w)), minH = Math.min(...ks.map((b) => R(b).h));
    out.keys = [Math.round(minW * 10) / 10, Math.round(minH * 10) / 10, compact];
    // Clavier compact : 28 px de large au moins, sans arrondi (2026-12-17 ; 24 à 27 px avant à 320 et 344 px).
    if (minW < (compact ? 27.99 : 27.5) || minH < (compact ? 43.5 : 27.5)) fail('keys too small ' + out.keys);
    if (ks.some((b) => R(b).r > W + 0.5 || R(b).l < -0.5)) fail('a key is outside the window');
  }
  const open = [...document.querySelectorAll('.panel.open')].map((p) => p.id);
  const pressed = [...document.querySelectorAll('#modeSel button[aria-pressed="true"]')].map((b) => b.dataset.mode);
  out.mode = pressed.join();
  if (open.length !== 1 || pressed.length !== 1 ||
      ({ mouse: 'mousePanel', joy: 'joyOverlay', kbd: 'kbdOverlay' })[pressed[0]] !== open[0]) fail('modes: ' + open + ' / ' + pressed);
  if (fs) {
    const logo = document.getElementById('fsLogo');
    if (!vis(logo)) fail('logo hidden in full screen');
    else if (getComputedStyle(logo).pointerEvents !== 'none') fail('logo catches touches');
    const cls = document.documentElement.classList;
    out.layout = cls.contains('land') ? 'land' : cls.contains('port') ? 'port' : '?';
    if (out.layout !== (W > H ? 'land' : 'port')) fail('layout ' + out.layout + ' in a ' + W + 'x' + H + ' window');
  }
  return out; })()`;

// -----------------------------------------------------------------------------
//  Mesures
// -----------------------------------------------------------------------------
async function loadPage(cdp, base, query, cfg) {
  const ident = await cdp.addInit(probeSource(cfg));
  // Départ voulu (comme un changement de machine dans la page) : après une vraie
  // interaction (événements tactiles CDP), la garde beforeunload de la page ouvrirait une
  // boîte de dialogue invisible, et la navigation resterait bloquée.
  try { await cdp.ev("typeof session !== 'undefined' && (session.leaving = true)"); } catch {}
  cdp.logs.length = 0;
  await cdp.navigate(`${base}/index.html${query}`);
  let ok = false;
  for (let i = 0; i < 300 && !ok; i++) {
    await sleep(100);
    try { ok = await cdp.ev('typeof ready !== "undefined" && ready === true'); } catch {}
  }
  await cdp.removeInit(ident);
  if (!ok) throw new Error('page not ready:\n' + cdp.logs.join('\n'));
  return await cdp.ev('Module.neostJspi === true');
}

async function writeDisk(cdp, img) {
  const b64 = Buffer.from(img).toString('base64');
  await cdp.ev(`(() => { const s = atob('${b64}'); const a = new Uint8Array(s.length);
    for (let i = 0; i < s.length; i++) a[i] = s.charCodeAt(i);
    Module.FS.writeFile('/disks/hogblit.st', a); return 1; })()`);
}
const mount = (cdp, reset) =>
  cdp.ev(`Module.ccall('neost_mount_disk', 'number', ['string', 'number'], ['/disks/hogblit.st', ${reset}])`);
// Depuis la 0.7.8, seules la ROM de boot et la disquette de démarrage sont dans le FS au
// départ : les autres arrivent par le chargeur de la page (neostFiles.ensure).
const ensureFile = (cdp, p) => cdp.ev(`neostFiles.ensure('${p}').then(() => 1)`);
const loadTos = async (cdp, rom) => {
  await ensureFile(cdp, rom);
  return cdp.ev(`Module.ccall('neost_load_tos', 'number', ['string'], ['${rom}'])`);
};
const parkedCount = (cdp) => cdp.ev('__jt.parked.length');

// Attend une série de trames garées (un blit) : début, puis fin (silence de quietMs).
async function waitBlit(cdp, from = 0, { startMs = 30000, quietMs = 1500, maxMs = 60000 } = {}) {
  const t0 = Date.now();
  while ((await parkedCount(cdp)) <= from) {
    if (Date.now() - t0 > startMs) return null;
    await sleep(50);
  }
  let last = -1, lastChange = Date.now();
  while (Date.now() - t0 < maxMs) {
    const n = await parkedCount(cdp);
    if (n !== last) { last = n; lastChange = Date.now(); }
    else if (Date.now() - lastChange > quietMs) break;
    await sleep(50);
  }
  return blitStats(await cdp.ev('__jt'), from);
}

function blitStats(jt, from) {
  const p = jt.parked.slice(from);
  const t0 = p[0], t1 = p[p.length - 1];
  // Tours rAF pendant le blit : écarts entre tours de la boucle témoin, et trames
  // livrées par tour (comptées entre deux tours consécutifs).
  let maxGap = 0, maxPerTurn = 0;
  const hist = {};
  for (let i = 1; i < jt.ticks.length; i++) {
    if (jt.ticks[i] < t0 || jt.ticks[i - 1] > t1) continue;
    maxGap = Math.max(maxGap, jt.ticks[i] - jt.ticks[i - 1]);
  }
  for (let i = 0; i < jt.ticks.length; i++) {
    if (jt.ticks[i] < t0 || jt.ticks[i] > t1 + 200) continue;
    const k = jt.perTurn[i];
    hist[k] = (hist[k] || 0) + 1;
    maxPerTurn = Math.max(maxPerTurn, k);
  }
  const ms = t1 - t0;
  return { frames: p.length, ms, fps: ms > 0 ? (p.length - 1) * 1000 / ms : 0,
           maxGap, maxPerTurn, hist };
}

function fmt(s) {
  if (!s) return 'no parked frame';
  const h = Object.entries(s.hist).map(([k, v]) => `${k}:${v}`).join(' ');
  return `${s.frames} frames in ${(s.ms / 1000).toFixed(2)} s = ${s.fps.toFixed(1)} fps, ` +
         `max rAF gap ${s.maxGap.toFixed(1)} ms, frames/turn max ${s.maxPerTurn} {${h}}`;
}

// Boucle témoin sans JSPI (?fiber=0) : le plus long tour rAF après le montage.
async function maxGapAfter(cdp, t0, ms) {
  await sleep(ms);
  return await cdp.ev(`(() => { const t = __jt.ticks; let m = 0;
    for (let i = 1; i < t.length; i++) if (t[i - 1] >= ${t0}) m = Math.max(m, t[i] - t[i - 1]);
    return m; })()`);
}

function childOutput(cmd, args, env = process.env) {
  return new Promise((resolve, reject) => {
    const proc = spawn(cmd, args, { cwd: ROOT, env, stdio: ['ignore', 'pipe', 'pipe'] });
    let out = '', err = '';
    proc.stdout.setEncoding('utf8').on('data', chunk => { out += chunk; });
    proc.stderr.setEncoding('utf8').on('data', chunk => { err += chunk; });
    proc.on('error', reject);
    proc.on('close', (code, signal) => {
      if (code !== 0) reject(new Error(`${cmd}: exit ${code ?? signal}\n${err.slice(-6000)}`));
      else resolve(out.split('\n'));
    });
  });
}

async function gestureAudio(cdp) {
  // Un vrai appui sur Maj pour tester le déblocage par le clavier.
  if (cdp instanceof Bidi) {
    await cdp.send('input.performActions', { context: cdp.ctx, actions: [
      { type: 'key', id: 'keyboard', actions: [
        { type: 'keyDown', value: '\uE008' }, { type: 'keyUp', value: '\uE008' }] }] });
  } else {
    for (const type of ['rawKeyDown', 'keyUp'])
      await cdp.send('Input.dispatchKeyEvent', { type, key: 'Shift', code: 'ShiftLeft', windowsVirtualKeyCode: 16 });
  }
}

async function lockupTrace(cdp, base, wasmDir, frames, detail) {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'neost-lockup-'));
  const traceOf = (lines) => lines.filter(line => /^falcon-trace /.test(line));
  const reportOf = (lines) => lines.filter(line => /^(?:falcon-trace|falcon-event) /.test(line));
  try {
    const zip = path.join(wasmDir, 'demos/lockup_v13.zip');
    await childOutput('unzip', ['-q', '-o', zip, '-d', tmp]);
    const disk = path.join(tmp, 'diskA.st');
    fs.copyFileSync(path.join(ROOT, 'disks/diskA.st'), disk);
    const env = { ...process.env, NEOST_FALCON_TRACE: `${frames}:${detail}` };
    const desktop = process.argv.includes('--trace-desktop');
    let exe = path.join(ROOT, 'build/neost-headless');
    let args = [
      'roms/etos512us.img', '--machine', 'falcon', '--mem', '14m', '--monitor', 'rgb',
      '--disk', disk, '--disk-ro', '--gemdos', path.join(tmp, 'Demo'), '--auto', 'DEMO.TOS',
      '--frames', String(frames),
    ];
    if (desktop) {
      exe = path.join(tmp, 'app/neost');
      fs.mkdirSync(path.dirname(exe));
      fs.copyFileSync(path.join(ROOT, 'build/neost'), exe);
      fs.chmodSync(exe, 0o755);
      fs.writeFileSync(path.join(tmp, 'neost.cfg'), [
        'machine=falcon', 'mem=14m', 'falcon_monitor=rgb', 'drivesound=0',
        'rom=' + path.join(ROOT, 'roms/etos512us.img'), 'disk=' + disk,
        'gemdos=' + path.join(tmp, 'Demo'), '',
      ].join('\n'));
      args = ['--auto', 'DEMO.TOS', '--run-frames', String(frames), '--arch-hash-every', String(frames)];
    }
    const nativeLines = await childOutput(exe, args, env);
    const reportDir = argValue('--trace-out', '');
    const save = (name, lines) => {
      if (reportDir) {
        fs.mkdirSync(reportDir, { recursive: true });
        fs.writeFileSync(path.join(reportDir, name + '.log'), reportOf(lines).join('\n') + '\n');
      }
    };
    save('native', nativeLines);
    const native = traceOf(nativeLines);
    const active = native.findIndex(row => / dma=[1-9]\d{2,}:/.test(row) && / dsp=[1-9]\d{2,}:/.test(row));
    if (native.length !== frames || active < 0) {
      throw new Error('incomplete native Lockup trace: increase --trace-frames until DMA and DSP are active');
    }
    console.log(`[falcon-trace] ${desktop ? 'bureau' : 'headless'}: DMA et DSP actifs ensemble à partir de la trame ${active + 1}`);
    let same = true;
    for (const [name, host] of [['web', {}], ['web-stressed', { rafHz: 30, hostPauseMs: 95 }]]) {
      await loadPage(cdp, base, '?demo=lockup', { falconTrace: frames, detailFrame: detail, ...host });
      const end = Date.now() + Math.ceil(frames / 15 + 20) * 1000;
      while (await cdp.ev('__jt.falconCount') < frames && Date.now() < end) await sleep(200);
      const lines = await cdp.ev('__jt.falconLines');
      const trace = traceOf(lines);
      save(name, lines);
      const stats = await cdp.ev('({ audio: au.ctx?.state, underruns: au.underruns, stretchedMs: Math.round(1000 * au.stretched / au.ctx.sampleRate), pauses: __jt.hostPauses || 0, maxRafGapMs: __jt.ticks.reduce((m, t, i, a) => i ? Math.max(m, t - a[i - 1]) : m, 0) })');
      console.log(`[falcon-trace] ${name}: ${trace.length}/${frames} trames, hôte ${JSON.stringify(stats)}`);
      if (stats.audio !== 'running' || !Number.isFinite(stats.stretchedMs))
        throw new Error('Lockup: adaptive audio output did not start');
      const pixels = (line) => line?.split(' ')[6];
      const bootPixels = native.slice(0, active).map((line, i) => pixels(line) !== pixels(trace[i]) ? i + 1 : 0).filter(Boolean);
      if (bootPixels.length) {
        console.log(`[falcon-trace] ${name}: pixels du démarrage différents sur ${bootPixels.length} trames (${bootPixels[0]} à ${bootPixels.at(-1)}), comparés à part`);
      }
      const first = native.findIndex((line, i) => {
        if (i >= active) return line !== trace[i];
        const events = (row) => row?.split(' ').slice(0, 6).join(' ');
        return events(line) !== events(trace[i]);
      });
      if (first < 0 && trace.length === frames) continue;
      same = false;
      const i = first < 0 ? frames : first;
      const a = native[i]?.split(' ') || [], b = trace[i]?.split(' ') || [];
      const channels = ['trame', 'durée', 'VIDEL', 'DMA', 'DSP', 'pixels'].filter((_, lane) => a[lane + 1] !== b[lane + 1]);
      console.log(`[falcon-trace] ${name}: premier écart trame ${i + 1} (${channels.join(', ')})\n  natif: ${native[i]}\n  web:   ${trace[i]}`);
      if (detail === i + 1) {
        const aEvents = nativeLines.filter(line => line.startsWith(`falcon-event ${detail} `));
        const bEvents = lines.filter(line => line.startsWith(`falcon-event ${detail} `));
        const event = aEvents.findIndex((line, j) => line !== bEvents[j]);
        const j = event < 0 ? aEvents.length : event;
        console.log(`[falcon-trace] premier événement différent: ${aEvents[j]} / ${bEvents[j]}`);
      }
    }
    return same;
  } finally { fs.rmSync(tmp, { recursive: true, force: true }); }
}

// -----------------------------------------------------------------------------
async function main() {
  const wasmDir = path.resolve(process.env.NEOST_WASM_DIR || path.join(ROOT, 'wasm'));
  const verbose = process.argv.includes('--verbose');
  const only = (argValue('--only', '') || '').split(',').filter(Boolean);
  const ycount = +argValue('--ycount', '1000');
  if (!fs.existsSync(path.join(wasmDir, 'index.html'))) {
    console.error(`SKIP: ${wasmDir}/index.html missing (build the neost-web target)`); return 1;
  }
  const browser = argValue('--browser', 'chrome');
  if (browser !== 'chrome' && browser !== 'firefox') {
    console.error(`unknown --browser ${browser} (chrome | firefox)`); return 1;
  }
  const bin = browser === 'firefox' ? firefoxPath() : chromePath();
  if (!bin) { console.error(`SKIP: ${browser} not found (set ${browser.toUpperCase()})`); return 1; }

  const srv = await serve(wasmDir);
  const base = `http://127.0.0.1:${srv.address().port}`;
  const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'neost-jspi-'));
  let proc, cdp;
  // Profil du navigateur effacé quelle que soit la sortie : échec du lancement, exception
  // hors du try plus bas, process.exit ou signal. Avant, seul le finally l'effaçait, et
  // juste après proc.kill() : le navigateur y écrivait encore (dossier rendu à moitié vide).
  const dropProfile = () => {
    try { if (proc && proc.exitCode === null && proc.signalCode === null) proc.kill('SIGKILL'); } catch {}
    try { fs.rmSync(profile, { recursive: true, force: true, maxRetries: 10, retryDelay: 100 }); } catch {}
  };
  process.on('exit', dropProfile);
  for (const sig of ['SIGINT', 'SIGTERM', 'SIGHUP']) process.once(sig, () => process.exit(130));
  if (browser === 'firefox') {
    // Pointeur grossier seulement quand la scène touch tourne seule : les autres scènes
    // gardent le profil d'un ordinateur.
    const ff = await launchFirefox(bin, profile, only.length === 1 && only[0] === 'touch');
    proc = ff.proc;
    cdp = await Bidi.open(ff.url);
  } else {
    const ch = await launchChrome(bin, profile);
    proc = ch.proc;
    cdp = await Cdp.open(ch.port);
  }
  const ver = await cdp.version();
  console.log(`[web-jspi] ${ver}, blit 4096 x ${ycount} words, page ${base}`);
  const disk = hogDisk(4096, ycount);

  const fails = [];
  const check = (ok, what) => {
    console.log(`[web-jspi]   ${what.padEnd(70)} ${ok ? 'OK' : 'FAIL'}`);
    if (!ok) fails.push(what);
  };
  const near = (fps, hz, tol = 0.04) => Math.abs(fps - hz) <= hz * tol;
  // Contrôles de CADENCE sautés (pas échoués) quand le navigateur n'atteint pas la
  // fréquence de la machine avant même le blit : hôte surchargé, rendu logiciel du
  // navigateur sans écran… JSPI n'y est pour rien et le chiffre ne dirait rien de lui.
  const skipped = [];
  const timed = (s, hz, what) => {
    if (s && s.idleHz >= hz * 0.9) return true;
    const why = s ? `browser at ${s.idleHz.toFixed(0)} rAF turns/s before the blit` : 'no blit';
    console.log(`[web-jspi]   ${what.padEnd(70)} SKIP (${why})`);
    skipped.push(what);
    return false;
  };
  const want = (name) => only.length === 0 || only.includes(name);
  const logsHave = (re) => cdp.logs.some((l) => re.test(l));

  // Une page, un blit : rend les statistiques (null : pas de blit garé).
  async function blit(name, query, cfg, setup) {
    const jspi = await loadPage(cdp, base, query, cfg);
    // Témoin hors blit : tours rAF par seconde, machine en marche (boot EmuTOS). Un
    // navigateur qui n'atteint pas la fréquence de la machine ICI ne l'atteindra pas
    // pendant le blit non plus : c'est alors le rendu ou l'émulation, pas JSPI.
    const t0 = await cdp.ev('__jt.ticks.length');
    await sleep(2000);
    const idleHz = ((await cdp.ev('__jt.ticks.length')) - t0) / 2;
    await writeDisk(cdp, disk);
    await setup();
    const s = await waitBlit(cdp);
    console.log(`[web-jspi] ${name}: ${fmt(s)}${jspi ? '' : ' (no JSPI)'}; ` +
                `before the blit ${idleHz.toFixed(0)} rAF turns/s`);
    if (verbose) console.log(cdp.logs.join('\n'));
    if (s) s.idleHz = idleHz;
    return s;
  }
  const bootHog = async () => { await mount(cdp, 1); };

  // Bureau d'EmuTOS à l'écran : son vert (pur sur le ST, (0, 238, 0) au headless ; plus
  // clair sur TT et Falcon) sur plus de 15 % de l'image, au moins trois couleurs.
  const desktopShown = () => cdp.ev(`new Promise((res) => {
    if (typeof ready === 'undefined' || !ready) { res(false); return; }
    const prev = window.neostOnScreenshot;
    window.neostOnScreenshot = (px, w, h) => {
      window.neostOnScreenshot = prev;
      const cols = new Set(); let green = 0;
      for (let i = 0; i < px.length; i += 4) {
        cols.add((px[i] << 16) | (px[i + 1] << 8) | px[i + 2]);
        if (px[i + 1] > 200 && px[i] < 160 && px[i + 2] < 160) green++;
      }
      res(green / (w * h) > 0.15 && cols.size >= 3);
    };
    Module.ccall('neost_screenshot', null, [], []);
  })`);
  // Premier chargement à froid : octets compressés demandés avant « prêt » (gzip niveau 9,
  // comme les chiffres de docs/archive/CHANGELOG_0.7.md, entrée 0.7.8 du 2026-12-17), temps jusqu'à « prêt » et jusqu'au bureau.
  let coldRuns = 0;
  async function coldLoad(srvG, query, { maxMs = 60000 } = {}) {
    const baseG = `http://127.0.0.1:${srvG.address().port}`;
    try { await cdp.ev("typeof session !== 'undefined' && (session.leaving = true)"); } catch {}
    await cdp.navigate('about:blank');
    await sleep(300);
    srvG.log.length = 0;
    cdp.logs.length = 0;
    const nonce = `cold=${++coldRuns}`;
    const t0 = Date.now();
    await cdp.navigate(`${baseG}/index.html${query}${query ? '&' : '?'}${nonce}`);
    let tReady = 0, tDesk = 0;
    while (Date.now() - t0 < maxMs && !tDesk) {
      await sleep(100);
      let r = false;
      try { r = await cdp.ev(`location.search.includes(${JSON.stringify(nonce)}) && typeof ready !== "undefined" && ready === true`); } catch {}
      if (r && !tReady) tReady = Date.now();
      if (r) { try { if (await desktopShown()) tDesk = Date.now(); } catch {} await sleep(150); }
    }
    const before = srvG.log.filter((e) => tReady && e.t <= tReady && e.status === 200);
    const files = [...new Set(before.map((e) => e.path))];
    const bytes = files.reduce((s, f) => {
      const p = path.join(wasmDir, f);
      return s + (fs.existsSync(p) ? gzipOf(p).length : 0);
    }, 0);
    return { files, bytes, ready: tReady ? (tReady - t0) / 1000 : null,
             desktop: tDesk ? (tDesk - t0) / 1000 : null };
  }

  try {
    if (want('firstload')) {
      // Budget du premier chargement (0.7.8) : module, ROM de la machine et disquette de
      // démarrage seulement, environ 2 Mo compressés ; au-delà de 2,5 Mo, échec. Le reste
      // (démos, banque MIDI, bruits du lecteur, autres ROM) vient à la demande.
      const srvG = await serve(wasmDir, { gzip: true });
      try {
        for (const q of ['', '?machine=ste&mem=1m', '?machine=falcon&mem=4m']) {
          const r = await coldLoad(srvG, q);
          console.log(`[web-jspi] firstload ${q || '(default)'}: ${(r.bytes / 1e6).toFixed(2)} MB gzip ` +
                      `before ready, ready ${r.ready ?? '-'} s, desktop ${r.desktop ?? '-'} s`);
          console.log(`[web-jspi]   requested before ready: ${r.files.join(' ')}`);
          check(r.ready !== null && r.desktop !== null, `first load ${q || '(default)'}: EmuTOS desktop reached`);
          check(r.bytes > 0 && r.bytes <= 2.5e6, `first load ${q || '(default)'}: ≤ 2.5 MB compressed before start`);
        }
        if (browser === 'chrome' && process.argv.includes('--slow4g')) {
          // « Slow 4G » des outils de Chrome : 1,44 Mbit/s descendant, 562,5 ms d'aller-retour.
          await cdp.send('Network.enable');
          await cdp.send('Network.emulateNetworkConditions', { offline: false, latency: 562.5,
            downloadThroughput: 180000, uploadThroughput: 84375 });
          const r = await coldLoad(srvG, '', { maxMs: 240000 });
          await cdp.send('Network.emulateNetworkConditions', { offline: false, latency: 0,
            downloadThroughput: -1, uploadThroughput: -1 });
          await cdp.send('Network.disable');
          console.log(`[web-jspi] firstload slow 4G: ${(r.bytes / 1e6).toFixed(2)} MB gzip, ` +
                      `ready ${r.ready ?? '-'} s, desktop ${r.desktop ?? '-'} s`);
          check(r.desktop !== null, 'first load over slow 4G: EmuTOS desktop reached');
        }
      } finally { srvG.close(); }
    }
    if (only.includes('falcontrace')) {
      const frames = Number(argValue('--trace-frames', '1800'));
      const detail = Number(argValue('--trace-detail', '0'));
      if (!Number.isInteger(frames) || frames < 1 || frames > 100000 ||
          !Number.isInteger(detail) || detail < 0 || detail > frames) throw new Error('invalid trace range');
      check(await lockupTrace(cdp, base, wasmDir, frames, detail), 'Lockup: identical guest traces under host jitter');
    }
    if (want('icons')) {
      await loadPage(cdp, base, '', {});
      check(await cdp.ev(`(async () => {
        const logo = document.querySelector('header img.neost-logo');
        const link = document.querySelector('link[rel="icon"]');
        if (!logo || !link) return false;
        const favicon = new Image();
        favicon.src = link.href;
        await Promise.all([logo.decode(), favicon.decode()]);
        return logo.naturalWidth === 96 && logo.offsetWidth > 0 &&
               logo.offsetWidth === logo.offsetHeight && favicon.naturalWidth === 32;
      })()`), 'NeoST header logo and favicon load at their intended sizes');
      // Le clic est intercepté (pas d'onglet dans le banc) : adresse, nouvel onglet, clavier rendu.
      check(await cdp.ev(`(() => {
        const logo = document.querySelector('header img.neost-logo').getBoundingClientRect();
        const a = document.elementFromPoint(logo.left + logo.width / 2, logo.top + logo.height / 2).closest('a');
        if (!a || a.href !== 'https://github.com/habib256/neost/releases/latest' ||
            a.target !== '_blank' || a.relList.contains('noopener') === false) return false;
        document.addEventListener('click', (e) => e.preventDefault(), { once: true });
        a.focus(); a.click();
        return document.activeElement !== a;
      })()`), 'Header logo opens the latest release in a new tab and gives the keyboard back');
    }
    if (want('stt')) {
      await loadPage(cdp, base, '?machine=falcon&mem=4m', {});
      check(await cdp.ev("!document.getElementById('machineSpeed') && !Module._neost_set_machine_speed"),
            'The Web emulator runs at hardware speed');
      const size = 14 + 6268;
      const raw = Buffer.alloc(20 + size, 0x4e);
      raw.set([0x53,0x54,0x45,0x4d,1,0,0,0,1,0,1,0,1,0,20,0,0,0,0,0], 0);
      raw.writeUInt16LE(size, 18);
      raw.set([0x54,0x52,0x43,0x4b,2,0,0,0,0,0,14,0,0,0], 20);
      raw.writeUInt16LE(6268, 32);
      const submit = (data, name) => cdp.ev(`(() => {
        const dt = new DataTransfer();
        dt.items.add(new File([Uint8Array.from(atob('${data.toString('base64')}'), ch => ch.charCodeAt(0))], '${name}'));
        document.getElementById('bezel').dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true }));
        return true;
      })()`);
      await submit(raw, 'track.stt');
      const until = Date.now() + 5000;
      while (await cdp.ev("driveA !== '/uploads/track.stt'") && Date.now() < until) await sleep(50);
      check(await cdp.ev("driveA === '/uploads/track.stt' && !document.getElementById('btnDownloadA').disabled"),
            'STT: raw Steem disk mounts through the web drop handler');
      await submit(raw.subarray(0, -1), 'broken.stt');
      const refused = Date.now() + 5000;
      while (!(await cdp.ev("document.getElementById('status').textContent.includes('Cannot mount broken.stt')"))
             && Date.now() < refused) await sleep(50);
      check(await cdp.ev("driveA === '/uploads/track.stt' && !Module.FS.analyzePath('/uploads/broken.stt').exists"),
            'STT: truncated image is refused and leaves the mounted disk intact');

      // Une table à un secteur, puis un PRG GEMDOS qui appelle XBIOS Flopwr.
      // Le FDC écrit dans MEMFS, et Download A doit exporter ce même STEM.
      const disk = Buffer.alloc(20 + 22 + 512);
      disk.set([0x53,0x54,0x45,0x4d,1,0,0,0,1,0,1,0,1,0,20,0,0,0,0,0], 0);
      disk.writeUInt16LE(22 + 512, 18);
      disk.set([0x54,0x52,0x43,0x4b,1,0,22,0,0,0,1,0,0,0,1,2], 20);
      let crc = 0xffff;
      for (const byte of [0xa1,0xa1,0xa1,0xfe,0,0,1,2]) {
        crc ^= byte << 8;
        for (let bit = 0; bit < 8; ++bit) crc = ((crc << 1) ^ ((crc & 0x8000) ? 0x1021 : 0)) & 0xffff;
      }
      disk.writeUInt16BE(crc, 36);
      disk.writeUInt16LE(22, 38);
      disk.writeUInt16LE(512, 40);
      const code = [
        0x3f3c, 1, 0x4267, 0x4267, 0x3f3c, 1, 0x4267, // count, side, track, sector, drive
        0x42a7, 0x487a, 16,                            // filler long, PEA payload(PC)
        0x3f3c, 9, 0x4e4e, 0x4fef, 20,               // XBIOS Flopwr, libère la pile
        0x4267, 0x4e41,                                // Pterm0
      ];
      const program = Buffer.alloc(28 + code.length * 2 + 512, 0x9b);
      program.fill(0, 0, 28);
      program.writeUInt16BE(0x601a, 0);
      program.writeUInt32BE(program.length - 28, 2);
      program.writeUInt16BE(1, 26);
      code.forEach((op, i) => program.writeUInt16BE(op, 28 + i * 2));
      await submit(disk, 'writable.stt');
      const mountEnd = Date.now() + 5000;
      while (await cdp.ev("driveA !== '/uploads/writable.stt'") && Date.now() < mountEnd) await sleep(50);
      await cdp.ev(`(() => {
        fsMkdirs(hdPath('C'));
        Module.FS.writeFile(hdPath('C') + '/WRITE.PRG',
          Uint8Array.from(atob('${program.toString('base64')}'), ch => ch.charCodeAt(0)));
        document.getElementById('hdAuto').value = 'C:\\\\WRITE.PRG';
        return hdMount('STT write test');
      })()`);
      const pathStt = '/uploads/writable.stt';
      const persisted = `Module.FS.readFile('${pathStt}').at(-1) === 0x9b`;
      const writeEnd = Date.now() + 25000;
      while (!(await cdp.ev(persisted)) && Date.now() < writeEnd) await sleep(100);
      check(await cdp.ev(persisted), 'STT: the guest writes into the mounted STEM file');
      const downloaded = await cdp.ev(`(async () => {
        const click = HTMLAnchorElement.prototype.click;
        const create = URL.createObjectURL;
        let name, blob;
        HTMLAnchorElement.prototype.click = function () { name = this.download; };
        URL.createObjectURL = function (b) { blob = b; return create.call(URL, b); };
        try { document.getElementById('btnDownloadA').click(); }
        finally { HTMLAnchorElement.prototype.click = click; URL.createObjectURL = create; }
        return name === 'writable.stt' && new Uint8Array(await blob.arrayBuffer()).at(-1) === 0x9b;
      })()`);
      check(downloaded, 'STT: Download A exports the rewritten .stt');
    }
    if (want('nominal')) {
      const s60 = await blit('nominal 60 Hz', '?machine=ste', {}, bootHog);
      check(s60 && s60.frames > 100, 'STE 60 Hz: the blit is parked (frames delivered during it)');
      if (timed(s60, 60, 'STE 60 Hz: cadence (delivered frames, rAF turns)')) {
        check(near(s60.fps, 60), 'STE 60 Hz: delivered frames follow emulated time');
        check(s60.maxGap < 34, 'STE 60 Hz: no rAF turn blocked by the blit (< 34 ms)');
      }
      check(s60 && s60.maxPerTurn <= 4, 'STE 60 Hz: at most 4 frames per rAF turn');
      const s50 = await blit('nominal 50 Hz', '?machine=ste', {}, async () => {
        await mount(cdp, 0); await loadTos(cdp, '/roms/etos256fr.img'); });
      check(s50 && s50.frames > 100, 'STE 50 Hz: the blit is parked (frames delivered during it)');
      if (timed(s50, 50, 'STE 50 Hz: cadence (delivered frames, rAF turns)')) {
        check(near(s50.fps, 50), 'STE 50 Hz (EmuTOS FR): delivered frames follow emulated time');
        check(s50.maxGap < 34, 'STE 50 Hz: no rAF turn blocked by the blit');
      }
    }
    if (want('catchup')) {
      const mono = async () => {
        await mount(cdp, 0); await cdp.ev("Module.ccall('neost_set_mono', null, ['number'], [1])"); };
      const m71 = await blit('mono 71 Hz, budget', '?machine=ste', {}, mono);
      const m71n = await blit('mono 71 Hz, no budget', '?machine=ste', { noBudget: true }, mono);
      if (timed(m71, 60, 'mono 71 Hz on the browser rAF: catch-up keeps 71 Hz'))
        check(near(m71.fps, 71.4), 'mono 71 Hz on the browser rAF: catch-up keeps 71 Hz');
      check(m71n && m71n.fps < 64, 'mono 71 Hz without the budget: capped by the rAF (control)');
      const r30 = await blit('rAF 30 Hz, budget', '?machine=ste', { rafHz: 30 }, bootHog);
      const r30n = await blit('rAF 30 Hz, no budget', '?machine=ste', { rafHz: 30, noBudget: true }, bootHog);
      check(r30 && near(r30.fps, 60), 'rAF 30 Hz: catch-up keeps the machine at 60 Hz');
      check(r30 && r30.maxPerTurn <= 4, 'rAF 30 Hz: at most 4 frames per turn');
      check(r30n && near(r30n.fps, 30, 0.08), 'rAF 30 Hz without the budget: 30 Hz (control)');
      const r10 = await blit('rAF 10 Hz, budget', '?machine=ste', { rafHz: 10 }, bootHog);
      check(r10 && r10.maxPerTurn === 4, 'rAF 10 Hz: catch-up capped at 4 frames per turn (kMaxCatchUp)');
      check(r10 && near(r10.fps, 40, 0.08), 'rAF 10 Hz: 40 Hz, the lag beyond the cap is dropped');
    }
    if (want('orders')) {
      // Reset, ROM, moniteur en plein blit : l'ordre attend le déroulement de
      // l'instruction garée, la machine redémarre et le second blit va à son terme.
      const orders = [
        ['reset', "Module._neost_reset()", 60],
        ['hard reset', "Module._neost_hard_reset()", 60],
        ['ROM change (EmuTOS FR)', "Module.ccall('neost_load_tos', 'number', ['string'], ['/roms/etos256fr.img'])", 50],
        ['mono monitor', "Module.ccall('neost_set_mono', null, ['number'], [1])", 71.4],
      ];
      for (const [what, call, hz] of orders) {
        await loadPage(cdp, base, '?machine=ste', {});
        await ensureFile(cdp, '/roms/etos256fr.img');
        const idle0 = await cdp.ev('__jt.ticks.length');   // témoin, cf. blit()
        await sleep(2000);
        const idleHz = ((await cdp.ev('__jt.ticks.length')) - idle0) / 2;
        await writeDisk(cdp, disk);
        await mount(cdp, 1);
        const t0 = Date.now();
        while ((await parkedCount(cdp)) < 30 && Date.now() - t0 < 30000) await sleep(20);
        // L'ordre et le relevé dans le même appel : sous charge, deux allers-retours
        // CDP laissent passer des trames entre les deux.
        const [n0, tc] = await cdp.ev(`(() => { const n = __jt.parked.length,
          t = performance.now(); ${call}; return [n, t]; })()`);
        // Trames encore livrées dans la seconde qui suit (le TOS met plus de 2 s à
        // relancer le blit) : 0 si l'ordre a déroulé l'instruction garée sur-le-champ.
        await sleep(1000);
        const late = await cdp.ev(`__jt.parked.filter((t) => t > ${tc} && t < ${tc} + 1000).length`);
        const n1 = await parkedCount(cdp);
        const s = await waitBlit(cdp, n1, { quietMs: 1500 });
        console.log(`[web-jspi] ${what} at parked frame ${n0}: ${late} frame(s) after it; ` +
                    `second blit ${fmt(s)}`);
        if (verbose) {
          const p = await cdp.ev('__jt.parked');
          console.log('  parked frames after the order (ms): ' +
                      p.slice(n0 - 2, n0 + 8).map((t) => (t - tc).toFixed(1)).join(' '));
          console.log(cdp.logs.join('\n'));
        }
        check(logsHave(/parked instruction abandoned/), `${what} mid-blit: parked instruction abandoned`);
        check(late === 0, `${what} mid-blit: applied at once (no parked frame after it)`);
        check(s && s.frames > 100, `${what}: machine reboots, second blit parked`);
        if (s) s.idleHz = idleHz;
        if (timed(s, 60, `${what}: second blit at ${hz} Hz`))
          check(near(s.fps, hz), `${what}: second blit at ${hz} Hz`);
      }
    }
    if (want('gemdos')) {
      const prepare = () => cdp.ev(`(() => {
        const fs = Module.FS;
        fs.mkdir('/hd'); fs.mkdir('/hd/C'); fs.mkdir('/hd/D');
        fs.writeFile('/hd/C/WRITE.PRG', new Uint8Array(${JSON.stringify(gemdosWriter())}));
        window.__auto = (p) => Module.ccall('neost_set_autostart', 'number', ['string'], [p]);
        window.__hd = (p, ro = 0) => Module.ccall('neost_set_gemdos', 'number', ['string', 'number'], [p, ro]);
        window.__result = () => fs.analyzePath('/hd/D/RESULT.TXT').exists
          ? fs.readFile('/hd/D/RESULT.TXT', { encoding: 'utf8' }) : null;
        return true;
      })()`);
      const startProgram = String.raw`__auto('C:\\WRITE.PRG')`;
      const waitForResult = async () => {
        const deadline = Date.now() + 15000;
        let result;
        while (!(result = await cdp.ev('__result()')) && Date.now() < deadline) await sleep(50);
        return result;
      };
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      await prepare();
      check(await cdp.ev(String.raw`${startProgram} === 1 &&
        ['DIR\\BAD.PRG', 'C:\\', 'C:\\BAD@.PRG', 'C:\\BAD\n.PRG'].every(p => __auto(p) === 0)`),
            'GEMDOS: invalid autostart paths leave the pending program intact');
      check(await cdp.ev(`__hd('/missing') === 0 && __hd('/hd/C/WRITE.PRG') === 0`),
            'GEMDOS: rejects a missing path and a regular file');
      check(await cdp.ev("__hd('/hd') === 1"), 'GEMDOS: accepts a C:/D: mount and cold boot');
      check(await waitForResult() === 'OK!\r\n', 'GEMDOS: EmuTOS autostarts from C: and the guest writes to D:');
      check(await cdp.ev('__auto(null) === 1 && __hd(null) === 1') &&
            logsHave(/GEMDOS HDD unmounted/), 'GEMDOS: clears autostart and unmounts');
      check(await cdp.ev('__result()') === 'OK!\r\n', 'GEMDOS: unmount preserves the work in Module.FS');
      if (verbose) console.log(cdp.logs.join('\n'));

      if (await loadPage(cdp, base, '?machine=ste', {})) {
        await prepare();
        await writeDisk(cdp, disk);
        await mount(cdp, 1);
        const deadline = Date.now() + 30000;
        const isParked = "typeof Module.neostParkResolve === 'function'";
        while (!(await cdp.ev(isParked)) && Date.now() < deadline) await sleep(20);
        const frame = await cdp.ev(`${isParked} && ${startProgram} === 1 ? __jt.parked.length : 0`);
        while (frame && (await parkedCount(cdp)) <= frame && Date.now() < deadline) await sleep(20);
        check(frame && (await parkedCount(cdp)) > frame && !logsHave(/parked instruction abandoned/),
              'GEMDOS: staging autostart leaves a parked blit running');

        // Simule une page qui retire le dossier après avoir mis le montage en
        // file. Le reset de repli doit ressortir un second blit de la disquette.
        const failedAt = await cdp.ev(`(() => {
          if (!(${isParked})) return 0;
          const count = __jt.parked.length;
          Module.FS.mkdir('/vanishing');
          const accepted = __hd('/vanishing');
          Module.FS.rmdir('/vanishing');
          return accepted === 1 ? count : 0;
        })()`);
        const retryDeadline = Date.now() + 30000;
        const missingFolder = /folder not found or not a folder: \/vanishing/;
        while (failedAt && (!logsHave(missingFolder) || (await parkedCount(cdp)) <= failedAt)
               && Date.now() < retryDeadline) await sleep(50);
        check(failedAt && logsHave(missingFolder) && (await parkedCount(cdp)) > failedAt,
              'GEMDOS: a vanished queued folder leaves the machine able to cold boot');

        // Réinsère la disquette de la page pour que le prochain boot atteigne le GEM.
        check(await cdp.ev(`(${isParked}) &&
          Module.ccall('neost_mount_disk', 'number', ['string', 'number'], ['/disks/diskA.st', 0]) === 1 &&
          __hd('/hd') === 1`), 'GEMDOS: accepts mount while parked');
        check(await waitForResult() === 'OK!\r\n' && logsHave(/parked instruction abandoned/),
              'GEMDOS: mounts and autostarts after unwinding the parked instruction');
        if (verbose) console.log(cdp.logs.join('\n'));
      }

      check(!(await loadPage(cdp, base, '?machine=st&mem=1m&fiber=0', {})),
            'GEMDOS: fallback loop runs without JSPI');
      await prepare();
      check(await cdp.ev(`${startProgram} === 1 && __hd('/hd', 1) === 1`),
            'GEMDOS without JSPI: accepts a read-only C:/D: mount');
      const deadline = Date.now() + 15000;
      const servedInf = /autostart: virtual .* served for C:/;
      while (!logsHave(servedInf) && Date.now() < deadline) await sleep(50);
      const until = (await cdp.ev('__jt.ticks.length')) + 120;
      while ((await cdp.ev('__jt.ticks.length')) < until && Date.now() < deadline) await sleep(50);
      check(logsHave(servedInf) && (await cdp.ev('__jt.ticks.length')) >= until &&
            (await cdp.ev('__result()')) === null,
            'GEMDOS without JSPI: the autostart writer cannot create a file on protected D:');
      check(await cdp.ev("__hd('/hd', 0) === 1") && await waitForResult() === 'OK!\r\n',
            'GEMDOS without JSPI: the same writer creates the file when write protection is lifted');
      if (verbose) console.log(cdp.logs.join('\n'));
    }
    if (want('saves')) {
      // Save-states téléchargeables, ROM locale et capture (web/shell.html) : par le
      // vrai chemin de la page — boutons cliqués, fichiers déposés sur l'écran par un
      // DragEvent —, les rappels du cœur enveloppés pour garder les octets (les
      // originaux sont appelés : le téléchargement part aussi). Puis pendant un blit
      // garé : sauvegarde refusée, capture différée, restauration appliquée au
      // déroulement de l'instruction.
      await loadPage(cdp, base, '?machine=ste', {});
      await sleep(2500);                                 // EmuTOS jusqu'au bureau
      await cdp.ev(`(() => {
        window.__sv = { saved: [], loaded: [], shots: [] };
        const s = window.neostOnStateSaved, l = window.neostOnStateLoaded, c = window.neostOnScreenshot;
        window.neostOnStateSaved = (b) => { __sv.saved.push(b); s(b); };
        window.neostOnStateLoaded = (ok, why) => { __sv.loaded.push([ok, why]); l(ok, why); };
        window.neostOnScreenshot = (px, w, h) => {
          let lit = 0; for (let i = 0; i < px.length; i += 4) if (px[i] | px[i + 1] | px[i + 2]) lit++;
          __sv.shots.push({ w, h, lit, at: performance.now() }); c(px, w, h); };
        window.__drop = (name, bytes) => {
          const dt = new DataTransfer(); dt.items.add(new File([bytes], name));
          document.getElementById('bezel').dispatchEvent(
            new DragEvent('drop', { dataTransfer: dt, bubbles: true, cancelable: true }));
        };
        return 1; })()`);
      const status = () => cdp.ev("document.getElementById('status').textContent");
      const waitFor = async (expr, ms = 5000) => {
        const t0 = Date.now();
        while (!(await cdp.ev(expr)) && Date.now() - t0 < ms) await sleep(25);
        return cdp.ev(expr);
      };

      await cdp.ev("document.getElementById('btnSaveState').click()");
      const size = await cdp.ev('__sv.saved.length ? __sv.saved[0].length : 0');
      const st1 = await status();
      console.log(`[web-jspi] saves: state of ${size} bytes, status "${st1}"`);
      check(size > 1 << 20 && /^State saved: neost-ste-\d{8}-\d{6}\.state/.test(st1),
            'Save state button: state delivered and downloaded');
      // Aller-retour à l'octet, sans trame entre les deux (un seul appel synchrone).
      const same = await cdp.ev(`(() => {
        const a = __sv.saved[0];
        Module.FS.writeFile('/tmp/rt.state', a);
        if (Module.ccall('neost_load_state', 'number', ['string'], ['/tmp/rt.state']) !== 1) return 'refused';
        Module.ccall('neost_save_state', 'number', [], []);
        const b = __sv.saved[__sv.saved.length - 1];
        return a.length === b.length && a.every((v, i) => v === b[i]); })()`);
      check(same === true, 'load then save: byte-identical state (round trip)');
      await sleep(1000);
      await cdp.ev("__drop('slot.state', __sv.saved[0])");
      await waitFor('__sv.loaded.length >= 2');
      const st2 = await status();
      check(/^State restored: slot\.state/.test(st2), `dropped .state restored ("${st2}")`);
      await cdp.ev(`(() => { const b = __sv.saved[0].slice(); b[b.length - 100] ^= 0x55;
        __drop('bad.state', b); return 1; })()`);
      await waitFor(`/refused/.test(document.getElementById('status').textContent)`);
      const st3 = await status();
      check(/^State refused: .*corrupt.*machine untouched/.test(st3), `corrupt .state refused ("${st3}")`);

      await cdp.ev("document.getElementById('btnScreenshot').click()");
      await waitFor('__sv.shots.length >= 1');
      // L'encodage PNG (toBlob) est asynchrone : son statut arrivait parfois après celui
      // de l'étape suivante, et l'écrasait.
      await waitFor(`/^Screenshot saved/.test(document.getElementById('status').textContent)`, 10000);
      const shot = await cdp.ev('__sv.shots[0]');
      console.log(`[web-jspi] saves: screenshot ${JSON.stringify(shot)}`);
      check(shot && shot.w >= 600 && Math.abs(shot.w / shot.h - 1.6) < 0.2 && shot.lit > 1000,
            'Screenshot button: display-sized PNG of the desktop');

      // ROM déposée : chemin /userroms, menu, boot à froid ; puis un état d'une autre ROM.
      await ensureFile(cdp, '/roms/etos256fr.img');
      await ensureFile(cdp, '/roms/etos192us.img');
      await cdp.ev(`__drop('MyTos.IMG', Module.FS.readFile('/roms/etos256fr.img'))`);
      await waitFor(`/ROM:/.test(document.getElementById('status').textContent)`);
      const rom = await cdp.ev(`[document.getElementById('romSel').value,
        document.getElementById('romSel').selectedOptions[0].textContent,
        document.getElementById('status').textContent]`);
      console.log(`[web-jspi] saves: dropped ROM ${JSON.stringify(rom)}`);
      check(rom[0] === '/userroms/MyTos.img' && /MyTos\.IMG \(yours\)/.test(rom[1]) &&
            /^ROM: MyTos\.IMG/.test(rom[2]), 'dropped TOS image: loaded, listed, cold boot');
      await cdp.ev(`__drop('junk.rom', new Uint8Array(1000))`);
      await waitFor(`/Not a TOS/.test(document.getElementById('status').textContent)`);
      check(/^Not a TOS image: junk\.rom/.test(await status()) &&
            (await cdp.ev("document.getElementById('romSel').value")) === '/userroms/MyTos.img',
            'dropped junk ROM: refused, previous ROM kept');
      // Même nom, image destinée au Sparrow (TOS 2.07) : le menu doit pouvoir
      // recharger la première ROM après le refus du cœur.
      await cdp.ev(`(() => { const b = Module.FS.readFile('/roms/etos256fr.img');
        b[2] = 2; b[3] = 7; __drop('MyTos.IMG', b); return 1; })()`);
      const refusedSameName = await waitFor(`/Not a usable TOS image: MyTos/.test(document.getElementById('status').textContent)`);
      const reselected = await cdp.ev(`(() => { const sel = document.getElementById('romSel');
        sel.value = '/roms/etos192us.img'; sel.dispatchEvent(new Event('change'));
        sel.value = '/userroms/MyTos.img'; sel.dispatchEvent(new Event('change'));
        return document.getElementById('status').textContent; })()`);
      check(refusedSameName && reselected === 'ROM: MyTos.img',
            'rejected same-name TOS: original still boots from the ROM menu');
      await cdp.ev("__drop('slot.state', __sv.saved[0])");
      await waitFor(`/refused/.test(document.getElementById('status').textContent)`);
      const st4 = await status();
      check(/^State refused: .*(ROM|TOS)/.test(st4), `state of another ROM refused ("${st4}")`);

      // Pendant un blit garé.
      await sleep(2500);
      cdp.logs.length = 0;
      await cdp.ev("document.getElementById('btnSaveState').click()");
      const preBlit = await cdp.ev('__sv.saved.length - 1');
      await writeDisk(cdp, disk);
      await mount(cdp, 1);
      const t0 = Date.now();
      while ((await parkedCount(cdp)) < 30 && Date.now() - t0 < 30000) await sleep(20);
      const mid = await cdp.ev(`(() => {
        const n = __sv.saved.length, shots = __sv.shots.length;
        const r = Module.ccall('neost_save_state', 'number', [], []);
        const err = Module.ccall('neost_state_error', 'string', [], []);
        Module.ccall('neost_screenshot', null, [], []);
        return { r, err, saved: __sv.saved.length - n, shotNow: __sv.shots.length - shots, shots }; })()`);
      await waitFor(`__sv.shots.length > ${mid.shots}`);
      const late = await cdp.ev(`__sv.shots.length - ${mid.shots}`);
      console.log(`[web-jspi] saves mid-blit: ${JSON.stringify(mid)}, screenshots after: ${late}`);
      check(mid.r === 0 && mid.saved === 0 && /blitter/.test(mid.err), 'mid-blit save: refused with its reason');
      check(mid.shotNow === 0 && late === 1, 'mid-blit screenshot: deferred to the next closed frame');
      const [n0, tc] = await cdp.ev(`(() => { const n = __jt.parked.length, t = performance.now();
        Module.FS.writeFile('/tmp/pre.state', __sv.saved[${preBlit}]);
        Module.ccall('neost_load_state', 'number', ['string'], ['/tmp/pre.state']);
        return [n, t]; })()`);
      await sleep(1000);
      const lateFrames = await cdp.ev(`__jt.parked.filter((t) => t > ${tc}).length`);
      const ld = await cdp.ev('__sv.loaded[__sv.loaded.length - 1]');
      console.log(`[web-jspi] saves: state loaded at parked frame ${n0}: ${JSON.stringify(ld)}, ` +
                  `${lateFrames} parked frame(s) after it`);
      if (verbose) console.log(cdp.logs.join('\n'));
      check(logsHave(/parked instruction abandoned/) && ld && ld[0] === 1 && lateFrames === 0,
            'mid-blit load: applied once the parked instruction unwinds');
    }
    // Captures pleine page des scénarios ci-dessous (--shots DOSSIER).
    const shotDir = argValue('--shots', '');
    const pageShot = async (name) => {
      if (!shotDir || browser !== 'chrome') return;
      fs.mkdirSync(shotDir, { recursive: true });
      // Page entière, réglages dépliés : l'écran du ST et les commandes du scénario.
      await cdp.ev("(document.getElementById('more').open = true, 1)");
      const m = (await cdp.send('Page.getLayoutMetrics')).result?.cssContentSize;
      const r = await cdp.send('Page.captureScreenshot', { format: 'png', captureBeyondViewport: true,
        ...(m ? { clip: { x: 0, y: 0, width: m.width, height: Math.min(m.height, 4000), scale: 1 } } : {}) });
      await cdp.ev("(document.getElementById('more').open = false, 1)");
      if (r.result?.data) fs.writeFileSync(path.join(shotDir, name + '.png'), Buffer.from(r.result.data, 'base64'));
    };
    const waitLog = async (re, ms) => {
      const end = Date.now() + ms;
      let line;
      while (!(line = cdp.logs.find((l) => re.test(l))) && Date.now() < end) await sleep(200);
      return line || null;
    };
    const waitTrue = async (expr, ms = 20000) => {
      const end = Date.now() + ms;
      let v;
      while (!(v = await cdp.ev(expr)) && Date.now() < end) await sleep(100);
      return v;
    };
    if (want('fdkeep')) {
      // Disquettes de l'utilisateur gardées dans IndexedDB (web/shell.html, « Disquettes de
      // l'utilisateur gardées ») : une copie de diskA.st déposée sur l'écran, écrite par le
      // ST (programme lancé depuis C: qui crée A:\RESULT.TXT), retrouvée dans A: après un
      // rechargement avec son écriture ; « Forget this floppy » ; stockage refusé.
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: false, fdKeep: true });
      await sleep(2500);                       // verrou de la base : la page précédente part
      const late = cdp.logs.filter((l) => /lock taken after/.test(l));
      if (late.length) console.log(`[web-jspi] fdkeep: ${late.join(' ; ')}`);
      const mounted = await cdp.ev("[fdKeep.usable, fdKeep.failed, Module.FS.lookupPath('/uploads').node.mount.type === idbfs(), " +
        "!document.getElementById('fdKeepRow').hidden && document.getElementById('fdKeep').checked]");
      check(JSON.stringify(mounted) === '[true,false,true,true]',
            'Kept floppies: IndexedDB mounted on /uploads, option shown and ticked by default');
      // Copie EN MÉMOIRE de disks/diskA.st : l'original n'est que lu.
      const diskA = fs.readFileSync(path.join(ROOT, 'disks', 'diskA.st'));
      await cdp.ev(`(() => {
        const dt = new DataTransfer();
        dt.items.add(new File([Uint8Array.from(atob('${diskA.toString('base64')}'), ch => ch.charCodeAt(0))], 'mydisk.st'));
        document.getElementById('bezel').dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true }));
        return 1; })()`);
      check(await waitTrue("driveA === '/uploads/mydisk.st'", 5000) === true, 'Kept floppies: the dropped copy is in A:');
      const imgHas = (needle) => `(() => { if (!Module.FS.analyzePath('/uploads/mydisk.st').exists) return false;
        const b = Module.FS.readFile('/uploads/mydisk.st'); const n = ${JSON.stringify(Array.from(Buffer.from(needle, 'ascii')))};
        outer: for (let i = 0; i + n.length <= b.length; i++) { for (let j = 0; j < n.length; j++) if (b[i + j] !== n[j]) continue outer; return true; }
        return false; })()`;
      check(await cdp.ev(imgHas('RESULT  TXT')) === false, 'Kept floppies: no RESULT.TXT on the floppy before the test');
      await cdp.ev(String.raw`(() => {
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\WRITEA.PRG'; auto.dispatchEvent(new Event('change'));
        const f = new File([new Uint8Array(${JSON.stringify(gemdosWriter('A'))})], 'WRITEA.PRG');
        Object.defineProperty(f, 'webkitRelativePath', { value: 'Tools/TOOLS/WRITEA.PRG' });
        hdImport('C', [f]);
        return 1; })()`);
      const wroteA = await waitTrue(imgHas('RESULT  TXT') + " && " + imgHas('OK!\r\n'), 40000);
      const savedA = await waitTrue('fdKeepSaved()', 10000);
      console.log(`[web-jspi] fdkeep: ST wrote A:\\RESULT.TXT ${wroteA}, kept ${savedA}` +
                  (savedA ? '' : ' ' + JSON.stringify(await cdp.ev("({ on: fdKeep.on, failed: fdKeep.failed, owner: fdKeep.owner, other: fdKeep.other, busy: fdSync.busy, info: document.getElementById('fdKeepInfo').textContent })"))));
      check(wroteA === true && savedA === true, 'Kept floppies: what the ST writes to A: reaches IndexedDB');
      await pageShot('fdkeep-1-written');

      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: false, fdKeep: 'leave' });
      await sleep(1500);
      const back = await cdp.ev(`({ restored: fdKeep.restored.join(), a: driveA,
        written: ${imgHas('RESULT  TXT')} && ${imgHas('OK!\r\n')},
        option: Array.from(document.getElementById('diskSel').options).filter((o) => o.value === '/uploads/mydisk.st').map((o) => o.textContent).join(),
        info: document.getElementById('fdKeepInfo').textContent, status: document.getElementById('status').textContent,
        forget: !document.getElementById('btnFdForget').disabled })`);
      console.log(`[web-jspi] fdkeep: next visit ${JSON.stringify(back)}`);
      check(back.restored === '/uploads/mydisk.st' && back.a === '/uploads/mydisk.st' && back.written &&
            back.option === 'mydisk.st (yours)' && /^Back in A: mydisk\.st/.test(back.info),
            'Kept floppies: the next visit puts the floppy back in A:, with what the ST wrote');
      await pageShot('fdkeep-2-reloaded');

      // Stockage refusé (quota plein simulé : IDBFS.reconcile échoue) : la page le dit.
      const quota = await cdp.ev(`(async () => {
        const I = idbfs(), real = I.reconcile;
        I.reconcile = (src, dst, cb) => cb(new DOMException('The quota has been exceeded.', 'QuotaExceededError'));
        Module.FS.writeFile('/uploads/extra.st', new Uint8Array(737280));
        fdSync.warned = false; fdSave(true);
        await new Promise((r) => setTimeout(r, 800));
        I.reconcile = real;
        const t = document.getElementById('fdKeepInfo').textContent;
        Module.FS.unlink('/uploads/extra.st'); fdSync.warned = false; fdKeepInfo(''); fdSave(true);
        return t; })()`);
      console.log(`[web-jspi] fdkeep: storage refused -> ${JSON.stringify(quota)}`);
      check(/^Not saved: the storage this browser gives to this page is full/.test(quota),
            'Kept floppies: a full storage is reported in the page');
      await waitTrue('fdKeepSaved()', 10000);

      // « Forget this floppy » : éjectée, effacée de la page puis de la base.
      const forgot = await cdp.ev(`(() => { window.confirm = () => true;
        document.getElementById('diskSel').value = '/uploads/mydisk.st';
        document.getElementById('diskSel').dispatchEvent(new Event('change'));
        document.getElementById('btnFdForget').click();
        return [driveA, Module.FS.analyzePath('/uploads/mydisk.st').exists]; })()`);
      await waitTrue('fdKeepSaved()', 10000);
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: false, fdKeep: 'leave' });
      const after = await cdp.ev("[fdKeep.restored.length, driveA]");
      console.log(`[web-jspi] fdkeep: forget ${JSON.stringify(forgot)}, next visit ${JSON.stringify(after)}`);
      check(forgot[0] === '' && forgot[1] === false && after[0] === 0 && after[1] === '/disks/diskA.st',
            'Kept floppies: Forget ejects and erases it; the next visit starts with the bundled floppy');
      // Case décochée : base effacée.
      await cdp.ev("(() => { const b = document.getElementById('fdKeep'); b.checked = false; b.dispatchEvent(new Event('change')); return 1; })()");
      check(await waitTrue("document.getElementById('fdKeepInfo').textContent === 'Erased from this browser.'", 5000) === true,
            'Kept floppies: unticking the option erases the base');
    }
    if (only.includes('wsboot')) {
      // NeoST Workstation dans la page : démarrage à 100 % puis accéléré (temps jusqu'au
      // bureau, lus au journal du cœur), bandeau, arrêt propre mené à son terme, redémarrage,
      // retour au rythme réel à la première touche.
      const boot = async (fast) => {
        await loadPage(cdp, base, '?profile=ws-ocean', { storage: { 'neost.wsFastBoot': fast ? '1' : '0' } });
        const t0 = Date.now();
        let seen = '', shot = false;
        while (Date.now() - t0 < 420000) {
          const t = await cdp.ev("document.getElementById('wsText').textContent + ' | ' + document.getElementById('wsHint').textContent");
          if (/\(2\/4\)|\(3\/4\)/.test(t) && !shot && fast) { shot = true; seen = t; await pageShot('wsboot-1-banner'); }
          if (!seen && /Starting NeoST Workstation/.test(t)) seen = t;
          if (cdp.logs.some((l) => /desktop ready at frame/.test(l))) break;
          await sleep(500);
        }
        const line = cdp.logs.find((l) => /desktop ready at frame/.test(l)) || '';
        const m = /at frame (\d+): ([\d.]+) s emulated, ([\d.]+) s real/.exec(line);
        console.log(`[web-jspi] wsboot ${fast ? 'fast' : '100 %'}: ${line} ; banner "${seen}"`);
        return m ? { frames: +m[1], emulated: +m[2], real: +m[3], banner: seen } : null;
      };
      const slow = await boot(false);
      const fast = await boot(true);
      check(!!slow && !!fast, 'Workstation: desktop reached at real speed and with fast start');
      if (slow && fast)
        console.log(`[web-jspi] wsboot: to the desktop ${slow.real.toFixed(1)} s at 100 %, ${fast.real.toFixed(1)} s fast ` +
                    `(${slow.frames} / ${fast.frames} frames)`);
      check(!!fast && /^Starting NeoST Workstation\.\.\. (Loading FreeMiNT|Starting XaAES) \([23]\/4\) \| Fast start, sound off/.test(fast.banner),
            'Workstation: the page shows the boot progress');
      await sleep(1500);
      await pageShot('wsboot-2-ready');
      check(await cdp.ev("document.getElementById('wsText').textContent === 'NeoST Workstation is ready' && !document.getElementById('btnWsShutdown').disabled"),
            'Workstation: ready, Shut down Workstation enabled');
      await cdp.ev("document.getElementById('btnWsShutdown').click(), 1");
      const done = await waitLog(/FreeMiNT shut down cleanly in/, 60000);
      console.log(`[web-jspi] wsboot: ${done}`);
      await sleep(500);
      const off = await cdp.ev("[document.getElementById('wsText').textContent, document.getElementById('btnWsStart').hidden, document.getElementById('btnWsShutdown').hidden]");
      await pageShot('wsboot-3-shut-down');
      check(!!done && off[0] === 'NeoST Workstation is shut down' && off[1] === false && off[2] === true,
            'Workstation: clean shutdown through XaAES, machine powered off, Start again offered');
      // Plus aucune trame tant qu'elle est éteinte.
      check(await cdp.ev("Module._neost_web_step_due(performance.now() + 1e6) === 0"), 'Workstation: no frame runs while powered off');
      cdp.logs.length = 0;
      await cdp.ev("document.getElementById('btnWsStart').click(), 1");
      const again = await waitLog(/\[workstation\] boot: fast boot/, 5000);
      await sleep(3000);
      await cdp.ev("Module.ccall('neost_key_event', null, ['number', 'number'], [0x2A, 1]), Module.ccall('neost_key_event', null, ['number', 'number'], [0x2A, 0]), 1");
      const real = await waitLog(/real speed from [\d.]+ s \(key or click\)/, 5000);
      console.log(`[web-jspi] wsboot: start again -> ${again} ; key -> ${real}`);
      check(!!again && !!real, 'Workstation: Start again boots fast; a key returns to real speed');
    }
    if (want('ikbdrom')) {
      // Vrai processeur du clavier : la page ne livre aucune ROM ; un mauvais fichier est
      // refusé (clavier simulé gardé) ; la ROM de l'utilisateur, si elle est présente ici
      // (extern/mistery/ikbd/rom/IKBD.ROM, lue sans copie), fait tourner le HD6301.
      await loadPage(cdp, base, '?machine=st&mem=1m', { storage: { 'neost.ikbdMode': null, 'neost.ikbdRom': null, 'neost.ikbdName': null } });
      const romIn = (dir) => {
        const hit = [];
        const walk = (d) => { for (const n of fs.readdirSync(d)) { const p = path.join(d, n); const st = fs.statSync(p);
          if (st.isDirectory()) walk(p); else if (st.size === 4096 && zlib.crc32 && zlib.crc32(fs.readFileSync(p)) === 0x0296915D) hit.push(p); } };
        walk(dir); return hit;
      };
      if (zlib.crc32) check(romIn(wasmDir).length === 0, 'Keyboard ROM: none in the served page');
      check(await cdp.ev("document.getElementById('ikbdSel').value === 'hle' && Module.ccall('neost_ikbd_lle', 'number', [], []) === 0"),
            'Keyboard ROM: simulated keyboard by default');
      const dropRom = (bytes, name) => cdp.ev(`(() => {
        const dt = new DataTransfer();
        dt.items.add(new File([Uint8Array.from(atob('${Buffer.from(bytes).toString('base64')}'), ch => ch.charCodeAt(0))], '${name}'));
        document.getElementById('bezel').dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true }));
        return 1; })()`);
      const fake = Buffer.alloc(4096, 0xA5);
      await dropRom(fake, 'fake.rom');
      await sleep(500);
      const refused = await cdp.ev("[document.getElementById('ikbdInfo').textContent, Module.ccall('neost_ikbd_lle', 'number', [], []), document.getElementById('ikbdSel').value]");
      console.log(`[web-jspi] ikbdrom: wrong file -> ${JSON.stringify(refused)}`);
      check(/^Refused: fake\.rom \(4096 bytes\)/.test(refused[0]) && refused[1] === 0 && refused[2] === 'hle',
            'Keyboard ROM: a wrong 4 KB file is refused, simulated keyboard kept');
      const toLle = await cdp.ev(`(() => { const s = document.getElementById('ikbdSel'); s.value = 'lle'; s.dispatchEvent(new Event('change'));
        return [s.value, document.getElementById('ikbdInfo').textContent]; })()`);
      check(toLle[0] === 'hle' && /Pick your keyboard ROM first/.test(toLle[1]), 'Keyboard ROM: real mode without a ROM stays simulated');
      await pageShot('ikbdrom-1-refused');
      // ROM privée : lue sur place (variable NEOST_IKBD_ROM, sinon roms/ikbd.rom ou le
      // sous-module MiSTery), jamais copiée dans la page servie.
      const romPath = [process.env.NEOST_IKBD_ROM, path.join(ROOT, 'roms', 'ikbd.rom'),
                       path.join(ROOT, 'extern', 'mistery', 'ikbd', 'rom', 'IKBD.ROM')].find((p) => p && fs.existsSync(p)) || '';
      if (!romPath) {
        console.log('[web-jspi]   Keyboard ROM: positive path SKIP (no local IKBD.ROM; set NEOST_IKBD_ROM)');
        skipped.push('Keyboard ROM: positive path');
      } else {
        const rom = fs.readFileSync(romPath);
        await cdp.ev("document.getElementById('ikbdKeep').checked = true, 1");
        await dropRom(rom, 'IKBD.ROM');
        const on = await waitTrue("Module.ccall('neost_ikbd_lle', 'number', [], []) === 1", 3000);
        const info = await cdp.ev("document.getElementById('ikbdInfo').textContent");
        console.log(`[web-jspi] ikbdrom: your ROM -> ${on} "${info}"`);
        check(on === true && /^Real HD6301 keyboard processor running from IKBD\.ROM, kept in this browser/.test(info),
              'Keyboard ROM: your ROM runs the real HD6301');
        // La souris passe par le vrai processeur : le pointeur bouge sur le bureau d'EmuTOS.
        await sleep(6000);
        const shotHash = () => cdp.ev(`new Promise((res) => { const prev = window.neostOnScreenshot;
          window.neostOnScreenshot = (px) => { window.neostOnScreenshot = prev; let h = 0;
            for (let i = 0; i < px.length; i += 4) h = (Math.imul(h, 31) + px[i] + 7 * px[i + 1] + 13 * px[i + 2]) >>> 0; res(h); };
          Module.ccall('neost_screenshot', null, [], []); })`);
        const h0 = await shotHash();
        for (let i = 0; i < 10; i++) { await cdp.ev("Module.ccall('neost_touch_mouse', null, ['number', 'number'], [40, 25]), 1"); await sleep(60); }
        await sleep(500);
        const h1 = await shotHash();
        check(h0 !== h1, 'Keyboard ROM: the mouse moves the GEM pointer through the real HD6301');
        await pageShot('ikbdrom-2-real');
        // Visite suivante : la ROM gardée revient d'elle-même.
        await loadPage(cdp, base, '?machine=st&mem=1m', {});
        check(await waitTrue("Module.ccall('neost_ikbd_lle', 'number', [], []) === 1 && document.getElementById('ikbdSel').value === 'lle'", 3000) === true,
              'Keyboard ROM: kept in this browser, the next visit runs the real HD6301');
        // Case décochée : ROM effacée ; visite suivante : clavier simulé, et la page le dit.
        await cdp.ev("(() => { const b = document.getElementById('ikbdKeep'); b.checked = false; b.dispatchEvent(new Event('change')); return 1; })()");
        await loadPage(cdp, base, '?machine=st&mem=1m', {});
        const fallback = await cdp.ev("[Module.ccall('neost_ikbd_lle', 'number', [], []), localStorage.getItem('neost.ikbdRom'), document.getElementById('ikbdInfo').textContent]");
        console.log(`[web-jspi] ikbdrom: forgotten -> ${JSON.stringify(fallback)}`);
        check(fallback[0] === 0 && fallback[1] === null && /needs your ROM again/.test(fallback[2]),
              'Keyboard ROM: forgotten, the next visit falls back to the simulated keyboard');
        await cdp.ev("localStorage.removeItem('neost.ikbdMode'), 1");
      }
    }
    if (want('hdkeep')) {
      // C:/D: gardés dans IndexedDB (web/shell.html, « C: et D: gardés dans le navigateur ») :
      // écrits par le ST, rendus à la visite suivante avec le programme du boot ; lien de
      // cours qui remplirait un lecteur gardé ; case décochée = base effacée.
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: true });
      const result = "Module.FS.analyzePath(hdPath('D') + '/RESULT.TXT').exists ? Module.FS.readFile(hdPath('D') + '/RESULT.TXT', { encoding: 'utf8' }) : null";
      const waitFor = async (expr, timeout = 25000) => {
        const end = Date.now() + timeout;
        let value;
        while (!(value = await cdp.ev(expr)) && Date.now() < end) await sleep(100);
        return value;
      };
      const mounted = await cdp.ev("[HD_ROOT, hdKeep.usable, hdKeep.failed, !!idbfs(), " +
        "Module.FS.lookupPath('/keep').node.mount.type === idbfs(), document.getElementById('hdKeepInfo').textContent]");
      console.log(`[web-jspi] hdkeep: mount ${JSON.stringify(mounted)}`);
      check(JSON.stringify(mounted.slice(0, 5)) === JSON.stringify(['/keep/hd', true, false, true, true]) &&
            await cdp.ev("!document.getElementById('hdKeepRow').hidden && document.getElementById('hdKeep').checked"),
            'Kept drives: IndexedDB mounted on /keep, option shown and ticked by default');
      await cdp.ev(String.raw`(() => {
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\WRITE.PRG'; auto.dispatchEvent(new Event('change'));
        document.getElementById('btnHdEmptyD').click();
        const f = new File([new Uint8Array(${JSON.stringify(gemdosWriter())})], 'WRITE.PRG');
        Object.defineProperty(f, 'webkitRelativePath', { value: 'Course/TOOLS/WRITE.PRG' });
        hdImport('C', [f]);
        return 1; })()`);
      const wrote = await waitFor(result);
      const saved = await waitFor('hdKeepSaved()', 10000);
      check(wrote === 'OK!\r\n' && saved === true, 'Kept drives: the file written by the ST reaches IndexedDB');

      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: 'leave' });
      const back = await cdp.ev(String.raw`({
        restored: hdKeep.restored.join(),
        auto: document.getElementById('hdAuto').value,
        prg: Module.FS.analyzePath(hdPath('C') + '/TOOLS/WRITE.PRG').exists,
        res: Module.FS.analyzePath(hdPath('D') + '/RESULT.TXT').exists
          ? Module.FS.readFile(hdPath('D') + '/RESULT.TXT', { encoding: 'utf8' }) : null,
        status: document.getElementById('status').textContent })`);
      console.log(`[web-jspi] hdkeep: next visit ${JSON.stringify(back)}`);
      check(back.restored === 'C,D' && back.auto === 'C:\\TOOLS\\WRITE.PRG' && back.prg &&
            back.res === 'OK!\r\n' && /^Restored C: D:/.test(back.status),
            'Kept drives: the next visit restores C:, D: and the boot program, and mounts them');
      // Le programme relancé au boot réécrit D: : preuve que GEMDOS a bien monté les lecteurs.
      await cdp.ev("Module.FS.unlink(hdPath('D') + '/RESULT.TXT'), Module.ccall('neost_hard_reset', null, [], []), 1");
      check(await waitFor(result) === 'OK!\r\n', 'Kept drives: restored drives are mounted and the boot program runs');
      await waitFor('hdKeepSaved()', 10000);

      // Fichier récrit EN PLACE par le ST (Fopen + Fwrite, même taille) : le TOS garde sa
      // date, mais le contenu nouveau doit atteindre la base quand même.
      const data = "Module.FS.analyzePath(hdPath('D') + '/DATA.TXT').exists ? Module.FS.readFile(hdPath('D') + '/DATA.TXT', { encoding: 'utf8' }) : null";
      await cdp.ev(String.raw`(() => {
        Module.FS.writeFile(hdPath('D') + '/DATA.TXT', 'OLD!\r\n');
        Module.FS.writeFile(hdPath('C') + '/TOOLS/UPDATE.PRG', new Uint8Array(${JSON.stringify(gemdosUpdater())}));
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\UPDATE.PRG'; auto.dispatchEvent(new Event('change'));
        hdMount('update test');
        return 1; })()`);
      const updated = await waitFor(String.raw`(${data}) === 'NEW!\r\n'`);
      await sleep(2500);                       // une période de l'écriture régulière
      await waitFor('hdKeepSaved()', 10000);
      await cdp.ev(String.raw`(() => {
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\WRITE.PRG'; auto.dispatchEvent(new Event('change'));
        return 1; })()`);
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: 'leave' });
      const updBack = await cdp.ev(data);
      console.log(`[web-jspi] hdkeep: in-place update ${JSON.stringify([updated, updBack])}`);
      check(updated === true && updBack === 'NEW!\r\n',
            'Kept drives: a file rewritten in place by the ST (date kept) reaches IndexedDB');
      await waitFor(result);
      await waitFor('hdKeepSaved()', 10000);

      // Deux onglets sur les mêmes lecteurs (ici une iframe : même origine, autre page) :
      // l'écriture du second ne doit pas retirer de la base ce que le premier y a mis.
      await cdp.ev(`(() => { const f = document.createElement('iframe'); f.id = 'tab2';
        f.style.cssText = 'width:640px;height:480px'; f.src = 'index.html?machine=st&mem=1m';
        document.body.appendChild(f); return 1; })()`);
      const tab2 = "document.getElementById('tab2').contentWindow";
      const tab2Ready = await waitFor(`${tab2}.ready === true`, 30000);
      await cdp.ev("(Module.FS.writeFile(hdPath('D') + '/TAB1.TXT', 'one'), hdSave(), 1)");
      await waitFor('hdKeepSaved()', 10000);
      await cdp.ev(`((w) => (w.Module.FS.writeFile(w.hdPath('D') + '/TAB2.TXT', 'two'), w.hdSave(), 1))(${tab2})`);
      await sleep(3000);
      const tab2Info = await cdp.ev(`${tab2}.document.getElementById('hdKeepInfo').textContent`);
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: 'leave' });
      const tab1Kept = await cdp.ev("Module.FS.analyzePath(hdPath('D') + '/TAB1.TXT').exists");
      console.log(`[web-jspi] hdkeep: two tabs ${JSON.stringify([tab2Ready, tab1Kept, tab2Info])}`);
      check(tab2Ready === true && tab1Kept === true && /another NeoST tab/i.test(tab2Info),
            'Kept drives: a second tab neither erases what the first one kept nor claims to keep');
      await cdp.ev("(Module.FS.unlink(hdPath('D') + '/TAB1.TXT'), 1)");
      await waitFor(result);
      await waitFor('hdKeepSaved()', 10000);

      // Lien de cours dont l'archive remplit aussi C: et D: : OK garde, Annuler remplace.
      const served = path.join(wasmDir, 'neost-keep-test.zip');
      fs.writeFileSync(served, deflateZip([
        ['C/README.TXT', Buffer.from('course')], ['C/TOOLS/WRITE.PRG', Buffer.from(gemdosWriter())], ['D/', null],
      ]));
      try {
        await loadPage(cdp, base, '?machine=st&mem=1m&hd=neost-keep-test.zip', { hdKeep: 'leave', confirmAnswer: true });
        await sleep(1500);
        const kept = await cdp.ev("[Module.FS.analyzePath(hdPath('C') + '/README.TXT').exists, Module.FS.analyzePath(hdPath('C') + '/TOOLS/WRITE.PRG').exists]");
        check(JSON.stringify(kept) === '[false,true]', 'Kept drives: course link, OK keeps the saved drives');
        // Même cours, zippé comme dossier (« Course/C/… », « Course/D/ ») : D: aussi est vu.
        const wrapped = path.join(wasmDir, 'neost-keep-wrapped.zip');
        fs.writeFileSync(wrapped, deflateZip([
          ['Course/C/README.TXT', Buffer.from('course')], ['Course/D/', null],
        ]));
        try {
          await loadPage(cdp, base, '?machine=st&mem=1m&hd=neost-keep-wrapped.zip', { hdKeep: 'leave', confirmAnswer: true });
          await sleep(1500);
          const keptW = await cdp.ev("[Module.FS.analyzePath(hdPath('C') + '/README.TXT').exists, Module.FS.analyzePath(hdPath('D') + '/RESULT.TXT').exists]");
          console.log(`[web-jspi] hdkeep: course folder zipped, OK ${JSON.stringify(keptW)}`);
          check(JSON.stringify(keptW) === '[false,true]', 'Kept drives: course link zipped as a folder, OK keeps C: and D:');
        } finally { fs.rmSync(wrapped, { force: true }); }
        await loadPage(cdp, base, '?machine=st&mem=1m&hd=neost-keep-test.zip', { hdKeep: 'leave', confirmAnswer: false });
        const replaced = await waitFor("Module.FS.analyzePath(hdPath('C') + '/README.TXT').exists", 10000);
        const dEmpty = await cdp.ev("Module.FS.readdir(hdPath('D')).length === 2 || Module.FS.readdir(hdPath('D')).join() === '.,..,RESULT.TXT'");
        check(replaced === true && dEmpty, 'Kept drives: course link, Cancel takes the archive copy');
      } finally { fs.rmSync(served, { force: true }); }

      // Case décochée puis recochée pendant une écriture : l'effacement remis à plus tard
      // ne doit pas passer une fois la case recochée (programme du boot, base).
      const flip = await cdp.ev(String.raw`(async () => {
        const b = document.getElementById('hdKeep');
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\WRITE.PRG';
        hdSync.busy = true;
        b.checked = false; b.dispatchEvent(new Event('change'));
        b.checked = true; b.dispatchEvent(new Event('change'));
        hdSync.busy = false; hdSync.again = false;
        await new Promise((r) => setTimeout(r, 600));
        return [localStorage.getItem('neost.hdAuto'), document.getElementById('hdKeepInfo').textContent]; })()`);
      console.log(`[web-jspi] hdkeep: untick + tick during a write ${JSON.stringify(flip)}`);
      check(flip[0] === 'C:\\TOOLS\\WRITE.PRG' && flip[1] !== 'Erased from this browser.',
            'Kept drives: unticked then ticked again during a write, nothing is erased');
      await waitFor('hdKeepSaved()', 10000);
      // Poste partagé : décocher efface la base ; la visite suivante repart sans lecteur.
      await cdp.ev("(() => { const b = document.getElementById('hdKeep'); b.checked = false; b.dispatchEvent(new Event('change')); return 1; })()");
      const erased = await waitFor("document.getElementById('hdKeepInfo').textContent === 'Erased from this browser.'", 5000);
      const pref = await cdp.ev("localStorage.getItem('neost.hdKeep')");
      await loadPage(cdp, base, '?machine=st&mem=1m', { hdKeep: true });
      const after = await cdp.ev("[hdKeep.restored.length, hdLetters().length, document.getElementById('hdAuto').value]");
      check(erased === true && pref === '0' && JSON.stringify(after) === '[0,0,""]',
            'Kept drives: unticking erases them, the next visit starts without drives');
      if (verbose) console.log(cdp.logs.join('\n'));
    }
    if (want('disklink')) {
      const served = path.join(wasmDir, 'neost-link-test.st');
      fs.copyFileSync(path.join(wasmDir, 'data/disks/diskA.st'), served);
      const seen = () => cdp.ev(`[driveA, document.getElementById('romSel').value,
        document.getElementById('status').textContent, fdKeep.usable]`);
      try {
        await loadPage(cdp, base, '?machine=st&mem=2m&rom=etos192fr.img&disk=neost-link-test.st', {});
        const ok = await seen();
        console.log(`[web-jspi] disklink: ${JSON.stringify(ok)}`);
        check(ok[0] === '/linked/neost-link-test.st' && ok[1] === '/roms/etos192fr.img' &&
              /^Floppy: neost-link-test\.st/.test(ok[2]) && ok[3] === false,
              'Floppy link: ?disk= is in A: at power-on, with the EmuTOS asked by ?rom=');

        await loadPage(cdp, base, '?machine=st&mem=1m&rom=../tos104uk.img&disk=neost-link-test.st', {});
        const def = await seen();
        check(def[0] === '/linked/neost-link-test.st' && def[1] === '/roms/etos192us.img',
              'Floppy link: a ROM the page does not serve is ignored, the default EmuTOS boots');

        await loadPage(cdp, base, '?machine=st&mem=1m&disk=index.html', {});
        check((await seen())[0] === '/disks/diskA.st', 'Floppy link: an address that is not a floppy image is ignored');

        let failing = true;
        srv.hook = (rel, rsp, e) => {
          if (!/neost-link-test/.test(rel) || !failing) return false;
          e.status = 503; rsp.writeHead(503); rsp.end('busy'); return true;
        };
        try {
          await cdp.navigate(`${base}/index.html?machine=st&mem=1m&disk=neost-link-test.st`);
          let shown = ['', true];
          for (const end = Date.now() + 20000; Date.now() < end; await sleep(100)) {
            try {
              shown = await cdp.ev(`[document.getElementById('status').textContent,
                document.getElementById('btnRetry').hidden]`);
            } catch {}
            if (/^Could not download/.test(shown[0])) break;
          }
          check(/^Could not download neost-link-test\.st \(HTTP 503\)/.test(shown[0]) && !shown[1],
                'Floppy link: a failed download says so and offers Retry');
          failing = false;
          await cdp.ev("document.getElementById('btnRetry').click()");
          for (const end = Date.now() + 20000; Date.now() < end; await sleep(100))
            if (await cdp.ev('ready === true')) break;
          check((await seen())[0] === '/linked/neost-link-test.st', 'Floppy link: Retry downloads the image and boots');
        } finally { srv.hook = null; }
      } finally { fs.rmSync(served, { force: true }); }
    }

    if (want('hdui')) {
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      const status = () => cdp.ev("document.getElementById('status').textContent");
      const btnState = () => cdp.ev(`['btnHdZip', 'btnHdOff'].map(i => document.getElementById(i).disabled)`);
      check(JSON.stringify(await btnState()) === '[true,true]',
            'Hard disk: export and remove disabled while nothing is mounted');
      await cdp.ev(String.raw`(() => {
        const auto = document.getElementById('hdAuto');
        auto.value = 'BAD@'; auto.dispatchEvent(new Event('change')); return 1; })()`);
      check(/^Start at boot refused/.test(await status()), 'Hard disk: invalid boot program refused');
      // D: vide, puis un dossier « Course » copié en C: — son contenu devient la racine.
      const imported = await cdp.ev(String.raw`(() => {
        const auto = document.getElementById('hdAuto');
        auto.value = 'C:\\TOOLS\\WRITE.PRG'; auto.dispatchEvent(new Event('change'));
        document.getElementById('btnHdEmptyD').click();
        const f = new File([new Uint8Array(${JSON.stringify(gemdosWriter())})], 'WRITE.PRG');
        Object.defineProperty(f, 'webkitRelativePath', { value: 'Course/TOOLS/WRITE.PRG' });
        hdImport('C', [f]);
        return 1; })()`);
      const deadline = Date.now() + 20000;
      const result = "Module.FS.analyzePath(HD_ROOT + '/D/RESULT.TXT').exists ? Module.FS.readFile(HD_ROOT + '/D/RESULT.TXT', { encoding: 'utf8' }) : null";
      let got = null;
      while (imported && !(got = await cdp.ev(result)) && Date.now() < deadline) await sleep(100);
      check(got === 'OK!\r\n' && await cdp.ev("Module.FS.analyzePath(HD_ROOT + '/C/TOOLS/WRITE.PRG').exists"),
            'Hard disk: folder copied to C: (root folder dropped), boot program run, file written on D:');
      check(JSON.stringify(await btnState()) === '[false,false]' && await cdp.ev('session.userHd === true'),
            'Hard disk: export and remove enabled, leaving the page is guarded');
      // L'export .zip, relu ici : en-têtes locaux, CRC-32 et contenu.
      const b64 = await cdp.ev(`hdZipBlob().arrayBuffer().then(b => {
        const u = new Uint8Array(b); let s = '';
        for (let i = 0; i < u.length; i += 0x8000) s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000));
        return btoa(s); })`);
      const zip = Buffer.from(b64 || '', 'base64');
      const names = [], bad = [];
      let off = 0, body = {};
      while (off + 30 <= zip.length && zip.readUInt32LE(off) === 0x04034b50) {
        const crc = zip.readUInt32LE(off + 14), size = zip.readUInt32LE(off + 18);
        const nlen = zip.readUInt16LE(off + 26), xlen = zip.readUInt16LE(off + 28);
        const name = zip.subarray(off + 30, off + 30 + nlen).toString('utf8');
        const data = zip.subarray(off + 30 + nlen + xlen, off + 30 + nlen + xlen + size);
        let c = 0xFFFFFFFF;
        for (const byte of data) { c ^= byte; for (let k = 0; k < 8; k++) c = (c >>> 1) ^ (0xEDB88320 & -(c & 1)); }
        if (((c ^ 0xFFFFFFFF) >>> 0) !== crc) bad.push(name);
        names.push(name); body[name] = data;
        off += 30 + nlen + xlen + size;
      }
      const eocd = zip.length >= 22 && zip.readUInt32LE(zip.length - 22) === 0x06054b50
        ? zip.readUInt16LE(zip.length - 12) : -1;
      console.log(`[web-jspi] hdui: zip ${zip.length} bytes, ${JSON.stringify(names)}`);
      check(JSON.stringify(names) === JSON.stringify(['C/', 'C/TOOLS/', 'C/TOOLS/WRITE.PRG', 'D/', 'D/RESULT.TXT'])
            && bad.length === 0 && eocd === names.length && String(body['D/RESULT.TXT']) === 'OK!\r\n',
            'Hard disk: .zip export holds C: and D:, CRCs and contents right');
      await cdp.ev("(() => { window.confirm = () => true; document.getElementById('btnHdOff').click(); })()");
      check(!(await cdp.ev("Module.FS.analyzePath(HD_ROOT).exists")) &&
            JSON.stringify(await btnState()) === '[true,true]' && logsHave(/GEMDOS HDD unmounted/),
            'Hard disk: remove unmounts and discards the files');

      const single = deflateZip([['HELLO.PRG', Buffer.from(gemdosWriter())]]);
      const singleOk = await cdp.ev(`hdLoadZip(Uint8Array.from(atob('${single.toString('base64')}'), c => c.charCodeAt(0)), 'single.zip')
        .then(letters => letters.join() === 'C' && Module.FS.analyzePath(HD_ROOT + '/C/HELLO.PRG').exists)`);
      check(singleOk, 'Hard disk: a single root file is imported on C:');

      // Archive « deflate » d'un dossier de cours entier, avec ses déchets macOS et une
      // entrée qui tente de sortir de son lecteur.
      const course = deflateZip([
        ['Course/', null], ['Course/C/', null], ['Course/C/TOOLS/', null],
        ['Course/C/TOOLS/WRITE.PRG', Buffer.from(gemdosWriter())],
        ['Course/C/README.TXT', Buffer.from('Devpac lives here.\r\n'.repeat(50))],
        ['Course/D/', null], ['__MACOSX/Course/._WRITE.PRG', Buffer.from('junk')],
        ['Course/.DS_Store', Buffer.from('junk')], ['Course/D/../../ESCAPE.TXT', Buffer.from('no')],
      ]);
      const loaded = await cdp.ev(`hdLoadZip(Uint8Array.from(atob('${course.toString('base64')}'), c => c.charCodeAt(0)), 'course.zip')`);
      const tree = await cdp.ev(`(() => { const out = [];
        const walk = (d) => Module.FS.readdir(d).forEach(n => { if (n === '.' || n === '..') return;
          const p = d + '/' + n; out.push(p); if (Module.FS.isDir(Module.FS.stat(p).mode)) walk(p); });
        walk(HD_ROOT); return out.map(p => '/hd' + p.slice(HD_ROOT.length)).sort(); })()`);
      console.log(`[web-jspi] hdui: loaded ${JSON.stringify(loaded)}, tree ${JSON.stringify(tree)}`);
      check(JSON.stringify(loaded) === '["C","D"]' &&
            tree.includes('/hd/C/TOOLS/WRITE.PRG') && tree.includes('/hd/C/README.TXT') &&
            tree.includes('/hd/D') && !tree.some(p => /MACOSX|DS_Store/.test(p)) &&
            tree.every(p => p.startsWith('/hd/C') || p.startsWith('/hd/D')) &&
            (await cdp.ev("Module.FS.readFile(HD_ROOT + '/C/README.TXT', { encoding: 'utf8' }).length")) === 1000,
            'Hard disk: deflate archive of a course folder fills C: and D:, junk dropped, ".." kept inside');
      // Archive qui échoue en cours de copie (un fichier et un dossier du même nom) : les
      // lecteurs déjà là restent entiers, rien de l'archive n'y entre.
      const broken = deflateZip([['C/NEW.TXT', Buffer.from('new')], ['C/X', Buffer.from('file')],
                                 ['C/X/Y.TXT', Buffer.from('inside')]]);
      const brokenRes = await cdp.ev(`hdLoadZip(Uint8Array.from(atob('${broken.toString('base64')}'), c => c.charCodeAt(0)), 'broken.zip')
        .then(letters => [letters, Module.FS.analyzePath(HD_ROOT + '/C/README.TXT').exists,
                          Module.FS.analyzePath(HD_ROOT + '/C/NEW.TXT').exists,
                          document.getElementById('status').textContent])`);
      console.log(`[web-jspi] hdui: broken archive ${JSON.stringify(brokenRes)}`);
      check(brokenRes[0] === null && brokenRes[1] === true && brokenRes[2] === false &&
            /^Cannot load broken\.zip/.test(brokenRes[3]),
            'Hard disk: an archive failing half-way leaves the drives as they were');
      // Une archive déposée qui remplacerait un lecteur rempli demande d'abord ; Annuler le garde.
      const refused = await cdp.ev(`(window.confirm = () => false,
        hdLoadZip(Uint8Array.from(atob('${single.toString('base64')}'), c => c.charCodeAt(0)), 'single.zip')
        .then(letters => [letters, Module.FS.analyzePath(HD_ROOT + '/C/README.TXT').exists,
                          Module.FS.analyzePath(HD_ROOT + '/C/HELLO.PRG').exists])
        .finally(() => { window.confirm = () => true; }))`);
      console.log(`[web-jspi] hdui: archive over a full C:, Cancel ${JSON.stringify(refused)}`);
      check(JSON.stringify(refused) === '[null,true,false]',
            'Hard disk: an archive that would replace a drive holding files asks first, Cancel keeps it');

      // Lien de cours : l'archive servie à côté de la page, monochrome, programme au boot.
      const served = path.join(wasmDir, 'neost-course-test.zip');
      fs.writeFileSync(served, course);
      try {
        await loadPage(cdp, base, String.raw`?machine=st&mem=1m&mono=1&hd=neost-course-test.zip&boot=C:\TOOLS\WRITE.PRG`, {});
        const readyFlag = await cdp.ev("window.neostReady.then(() => 'resolved')");
        const deadline2 = Date.now() + 25000;
        let got2 = null;
        while (!(got2 = await cdp.ev(result)) && Date.now() < deadline2) await sleep(100);
        const mono = await cdp.ev("document.getElementById('btnMono').classList.contains('on')");
        console.log(`[web-jspi] hdui: course link -> ${JSON.stringify([got2, mono, readyFlag, await status()])}`);
        check(got2 === 'OK!\r\n' && mono === true && readyFlag === 'resolved',
              'Hard disk: course link (?mono=1&hd=&boot=) runs the program from C: and writes D:');

        // Archive du disque dur en échec (lien de cours, démo Falcon) : message et Retry, qui la
        // retélécharge et démarre dessus. Avant (passe 9) : message seul, recharger la page.
        let failing = true;
        srv.hook = (rel, rsp, e) => {
          if (!/neost-course-test/.test(rel) || !failing) return false;
          e.status = 503; rsp.writeHead(503); rsp.end('busy'); return true;
        };
        try {
          await loadPage(cdp, base, String.raw`?machine=st&mem=1m&hd=neost-course-test.zip&boot=C:\TOOLS\WRITE.PRG`, {});
          for (const end = Date.now() + 20000; Date.now() < end; await sleep(100))
            if (await cdp.ev("/Could not download/.test(document.getElementById('status').textContent)")) break;
          const shown = await cdp.ev(`[document.getElementById('status').textContent,
            document.getElementById('btnRetry').hidden]`);
          console.log(`[web-jspi] hdui: course link failure "${shown[0]}"`);
          check(/^Could not download the hard disk neost-course-test\.zip \(HTTP 503\)/.test(shown[0]) && !shown[1],
                'Hard disk: an archive that fails to download says so and offers Retry');
          // La banque MIDI, téléchargée seule au premier octet MIDI, ne retire pas ce Retry.
          await cdp.ev('(window.neostMidiWanted(), 1)');
          for (const end = Date.now() + 30000; Date.now() < end; await sleep(100))
            if (await cdp.ev("neostFiles.has('/roms/gm/TimGM6mb.sf2')")) break;
          await sleep(300);
          const kept = await cdp.ev(`[neostFiles.has('/roms/gm/TimGM6mb.sf2'),
            document.getElementById('btnRetry').hidden, document.getElementById('status').textContent]`);
          console.log(`[web-jspi] hdui: after the MIDI bank ${JSON.stringify(kept)}`);
          check(kept[0] === true && kept[1] === false && /^Could not download the hard disk/.test(kept[2]),
                'Hard disk: the MIDI bank arriving on its own keeps the Retry of a failed archive');
          failing = false;
          await cdp.ev("document.getElementById('btnRetry').click()");
          const deadline3 = Date.now() + 25000;
          let got3 = null;
          while (!(got3 = await cdp.ev(result)) && Date.now() < deadline3) await sleep(100);
          check(got3 === 'OK!\r\n' && (await cdp.ev("document.getElementById('btnRetry').hidden")),
                'Hard disk: Retry downloads the archive again and boots on it');
        } finally { srv.hook = null; }
      } finally { fs.rmSync(served, { force: true }); }

      const uploadZip = (name, bytes, picker = false) => cdp.ev(`(() => {
        const dt = new DataTransfer();
        dt.items.add(new File([Uint8Array.from(atob('${bytes.toString('base64')}'), c => c.charCodeAt(0))], ${JSON.stringify(name)}));
        if (${picker}) {
          const input = document.getElementById('fileHdZip');
          input.files = dt.files;
          input.dispatchEvent(new Event('change'));
        } else {
          document.getElementById('bezel').dispatchEvent(new DragEvent('drop', { dataTransfer: dt, bubbles: true }));
        }
        return true;
      })()`);
      const waitFor = async (expr, timeout = 25000) => {
        const end = Date.now() + timeout;
        let value;
        while (!(value = await cdp.ev(expr)) && Date.now() < end) await sleep(100);
        return value;
      };
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      await uploadZip('run.zip', deflateZip([
        ['C/RUN.PRG', Buffer.from(gemdosWriter())], ['C/README.TXT', Buffer.from('data')], ['D/', null],
      ]), true);
      check(await waitFor(result) === 'OK!\r\n' &&
            await cdp.ev("document.getElementById('hdAuto').value") === 'C:\\RUN.PRG' &&
            await cdp.ev("Module.FS.analyzePath(HD_ROOT + '/C/README.TXT').exists"),
            'Hard disk: ZIP picker starts a root PRG and keeps its files on C:');

      await loadPage(cdp, base, '?machine=falcon&mem=4m', {});
      const tosArchive = deflateZip([
        ['Package/C/COPY.PRG', Buffer.from(gemdosWriter())],
        ['Package/C/LONGFOLD/DATA.TXT', Buffer.from('collision')],
        ['Package/C/LongFolderName/PlayDemoLong.TOS', Buffer.from(gemdosWriter())],
        ['Package/C/LongFolderName/DATA.TXT', Buffer.from('data')],
        ['Package/D/', null],
        ['__MACOSX/IGNORED.ST', Buffer.from('junk')],
      ]);
      await uploadZip('PlayDemoLong.zip', tosArchive);
      const ranTos = await waitFor(result);
      const tosPath = await cdp.ev("document.getElementById('hdAuto').value");
      check(ranTos === 'OK!\r\n' && /^C:\\[^\\]*~1\\PLAYDEMO\.TOS$/.test(tosPath) &&
            await cdp.ev("Module.FS.analyzePath(HD_ROOT + '/C/LongFolderName/DATA.TXT').exists"),
            'Hard disk: on Falcon, dropped ZIP runs the matching nested TOS through its 8.3 alias');

      await uploadZip('mixed.zip', deflateZip([
        ['package/BOOT.PRG', Buffer.from(gemdosWriter())],
        ['package/DISK.ST', Buffer.alloc(720 * 1024)],
      ]));
      check(await waitFor("/^\\/uploads\\/DISK\\.st$/.test(driveA)", 8000) &&
            await cdp.ev("document.getElementById('hdAuto').value") === tosPath,
            'Hard disk: mixed ZIP mounts its floppy in A:');
      if (verbose) console.log(cdp.logs.join('\n'));
    }
    if (want('statedisk')) {
      // Une disquette DÉPOSÉE vit dans /uploads et disparaît au rechargement : l'état
      // autonome la porte, et la reprise la recrée (Machine::loadStateWithMedia).
      const helpers = () => cdp.ev(`(() => {
        window.__sv = { saved: [], loaded: [] };
        const s = window.neostOnStateSaved, l = window.neostOnStateLoaded;
        window.neostOnStateSaved = (b) => { __sv.saved.push(b); s(b); };
        window.neostOnStateLoaded = (ok, why) => { __sv.loaded.push([ok, why]); l(ok, why); };
        window.__drop = (name, bytes, shiftKey = false) => {
          const dt = new DataTransfer(); dt.items.add(new File([bytes], name));
          document.getElementById('bezel').dispatchEvent(
            new DragEvent('drop', { dataTransfer: dt, shiftKey, bubbles: true, cancelable: true }));
        };
        window.__b64 = (u) => { let s = ''; for (let i = 0; i < u.length; i += 0x8000)
          s += String.fromCharCode.apply(null, u.subarray(i, i + 0x8000)); return btoa(s); };
        window.__unb64 = (t) => { const s = atob(t); const a = new Uint8Array(s.length);
          for (let i = 0; i < s.length; i++) a[i] = s.charCodeAt(i); return a; };
        return 1; })()`);
      const waitFor = async (expr, ms = 8000) => {
        const t0 = Date.now();
        while (!(await cdp.ev(expr)) && Date.now() - t0 < ms) await sleep(25);
        return cdp.ev(expr);
      };
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      await sleep(1500);
      await helpers();
      check(await cdp.ev("driveA === '/disks/diskA.st' && !document.querySelector('#diskSel option[value=\"/disks/diskA.st\"]') && !!document.querySelector('#more #diskSel') && !!document.querySelector('#more #btnMount')"),
            'the default floppy boots privately and the drive controls are in More settings');
      await ensureFile(cdp, '/disks/cubase_lite.st');
      await cdp.ev("callMount('/disks/cubase_lite.st', false)");
      const mountBundledInB = () => cdp.ev(`(() => {
        document.getElementById('diskSel').value = '/disks/cubase_lite.st';
        document.getElementById('btnMountB').click();
        return document.getElementById('status').textContent;
      })()`);
      check(await mountBundledInB() === 'Cannot mount cubase_lite.st in drive B.',
            'drive B reports the refusal while the selected disk is in A');
      // Simule un paquet qui propose un TOS pour les jeux, avec la ROM libre du
      // test. Un mauvais Shift+dépôt doit échouer avant le changement de ROM.
      await cdp.ev(`(() => { const rom = document.getElementById('romSel');
        window.__initialRom = rom.value;
        Module.FS.writeFile('/roms/test-tos102.img', Module.FS.readFile(rom.value));
        rom.add(new Option('tos102.img', '/roms/test-tos102.img'));
        __drop('Empty.st', new Uint8Array(0), true); return 1; })()`);
      await waitFor("document.getElementById('status').textContent.includes('Cannot mount Empty.st')");
      check(await cdp.ev(`document.getElementById('romSel').value === __initialRom && !session.userDisk &&
        !Module.FS.analyzePath('/uploads/Empty.st').exists`),
            'a refused boot floppy keeps the active ROM and discards the failed import');
      await cdp.ev(`(() => { const d = Module.FS.readFile('/disks/diskA.st').slice();
        d[0x3000] = 0xA5; __drop('Mine.st', d); return 1; })()`);
      await waitFor("driveA === '/uploads/Mine.st'");
      check(await mountBundledInB() === 'Drive B: cubase_lite.st',
            'drive B accepts the same image after it leaves A');
      await cdp.ev("document.getElementById('btnSaveState').click()");
      await waitFor('__sv.saved.length >= 1');
      const saved = await cdp.ev('__b64(__sv.saved[0])');
      const blob = Buffer.from(saved || '', 'base64');
      check(blob.length > 1 << 20 && blob.readUInt32LE(0) === 0x4D54534E,
            'state with media: saved with its NSTM container');

      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      await sleep(1500);
      await helpers();
      check(!(await cdp.ev("Module.FS.analyzePath('/uploads/Mine.st').exists")),
            'state with media: the dropped floppy is gone after the reload');
      await cdp.ev(`__drop('slot.state', __unb64('${saved}'))`);
      await waitFor('__sv.loaded.length >= 1');
      const back = await cdp.ev(`[__sv.loaded[0], driveA,
        Module.FS.analyzePath('/uploads/Mine.st').exists && Module.FS.readFile('/uploads/Mine.st')[0x3000],
        session.userDisk, document.getElementById('btnDownloadA').disabled,
        document.getElementById('status').textContent]`);
      console.log(`[web-jspi] statedisk: ${JSON.stringify(back)}`);
      check(back[0] && back[0][0] === 1 && back[1] === '/uploads/Mine.st' && back[2] === 0xA5 &&
            back[3] === true && back[4] === false,
            'state with media: the floppy comes back from the state, in A:, with its contents');

      // Un .state nu (l'état intérieur du conteneur) reste accepté.
      const len = blob.readUInt32LE(6);
      const plain = blob.subarray(14, 14 + len).toString('base64');
      await cdp.ev(`__drop('plain.state', __unb64('${plain}'))`);
      await waitFor('__sv.loaded.length >= 2');
      check((await cdp.ev('__sv.loaded[1][0]')) === 1, 'plain .state still restores');
      await cdp.ev("__drop('Mine.st', new Uint8Array(0))");
      await waitFor("document.getElementById('status').textContent.includes('Cannot mount')");
      check(await cdp.ev("driveA === '/uploads/Mine.st' && Module.FS.readFile(driveA)[0x3000] === 0xA5"),
            'a refused same-name upload preserves the mounted file used by Download A');
      await cdp.ev(`(() => { const d = Module.FS.readFile('/disks/diskA.st').slice();
        d[0x3000] = 0xB6; __drop('Mine.st', d); return 1; })()`);
      await waitFor("document.getElementById('status').textContent.includes('Inserted in A: Mine.st')");
      check(await cdp.ev(`driveA !== '/uploads/Mine.st' && Module.FS.readFile(driveA)[0x3000] === 0xB6 &&
        Module.FS.readFile('/uploads/Mine.st')[0x3000] === 0xA5 && uploadNames[driveA] === 'Mine.st'`),
            'two valid same-name uploads retain both images and the original download name');
      check(await cdp.ev(`(() => { const sel = document.getElementById('diskSel');
        sel.value = '/uploads/Mine.st'; document.getElementById('btnMountB').click();
        return document.getElementById('status').textContent === 'Drive B: Mine.st' &&
               !callMount('/uploads/Mine.st', false); })()`),
            'the restored original can be mounted in B while its namesake remains in A');
      await cdp.ev("document.getElementById('btnSaveState').click()");
      await waitFor('__sv.saved.length >= 1');
      const pair = await cdp.ev('__b64(__sv.saved[0])');
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      await sleep(1500);
      await helpers();
      await cdp.ev(`__drop('pair.state', __unb64('${pair}'))`);
      await waitFor('__sv.loaded.length >= 1');
      check(await cdp.ev(`__sv.loaded[0][0] === 1 && driveA !== '/uploads/Mine.st' &&
        Module.FS.readFile(driveA)[0x3000] === 0xB6 && Module.FS.readFile('/uploads/Mine.st')[0x3000] === 0xA5 &&
        Array.from(document.getElementById('diskSel').options).some(o => o.value === '/uploads/Mine.st')`),
            'reload restores both namesakes and keeps the B image available in the floppy menu');
      if (verbose) console.log(cdp.logs.join('\n'));
    }
    if (want('ondemand')) {
      // Fichiers de la page à la demande (0.7.8) : menus complets avant tout
      // téléchargement, un seul téléchargement pour deux demandes, progression hors de
      // l'écran du ST, échec réseau puis Retry (machine intacte), fichier tronqué, page
      // d'erreur ou altéré jamais monté, banque MIDI au premier octet MIDI (son entendu
      // après son arrivée, machine et son jamais gelés pendant), chaque modèle démarre.
      const waitFor = async (expr, ms = 20000) => {
        const t0 = Date.now();
        while (!(await cdp.ev(expr)) && Date.now() - t0 < ms) await sleep(50);
        return cdp.ev(expr);
      };
      const reqs = (re) => srv.log.filter((e) => re.test(e.path)).length;
      const status = () => cdp.ev("document.getElementById('status').textContent");
      srv.log.length = 0;
      srv.hook = null;
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      const menus = await cdp.ev(`[Array.from(document.getElementById('diskSel').options).map((o) => o.value),
        Array.from(document.getElementById('romSel').options).map((o) => o.value),
        DEMOS.filter((d) => d.file && /^\\/disks\\//.test(d.file)).map((d) => d.file),
        Object.keys(NEOST_MANIFEST.files).filter((k) => k.startsWith('/disks/') && k !== '/disks/diskA.st')]`);
      const wantRoms = ['192', '256', '512'].flatMap((k) => ['us', 'fr'].map((c) => `/roms/etos${k}${c}.img`));
      console.log(`[web-jspi] ondemand: menus ${menus[0].length} floppies, ${menus[1].length} ROMs`);
      // La liste attendue vient du manifeste livré, sans diskA.st que le menu écarte : le seuil écrit ici (8 démos) a périmé le
      // 2026-12-24, quand la Megademo est passée de /disks/ à un lien.
      check(menus[3].length > 0 && menus[3].every((f) => menus[0].includes(f)) &&
            menus[2].length > 0 && menus[2].every((f) => menus[3].includes(f)) &&
            menus[0].includes('/disks/cubase_lite.st') && wantRoms.every((r) => menus[1].includes(r)),
            'menus list every bundled floppy and ROM before any download');
      const early = srv.log.map((e) => e.path);
      check(!early.some((p) => /TimGM6mb|cuddly|nocooper|closure|overscan|demos\//.test(p)) &&
            !(await cdp.ev("neostFiles.has('/disks/nocooper.msa') || neostFiles.has('/roms/etos192fr.img')")),
            'demos, MIDI bank and other ROMs are not downloaded at start');

      // Deux demandes du même fichier pendant son téléchargement (ralenti) : une requête.
      srv.log.length = 0;
      srv.hook = (rel) => /nocooper/.test(rel) ? 1500 : false;
      await cdp.ev(`(() => { const s = document.getElementById('diskSel'); s.value = '/disks/nocooper.msa';
        document.getElementById('btnInsertA').click(); document.getElementById('btnInsertA').click(); return 1; })()`);
      await sleep(300);
      const prog = await cdp.ev("[document.getElementById('netStatus').hidden, document.getElementById('netStatus').textContent]");
      console.log(`[web-jspi] ondemand: progress "${prog[1]}"`);
      check(!prog[0] && /^Downloading nocooper\.msa — \d+ % of /.test(prog[1]),
            'download progress shown under the screen, not on the ST display');
      await waitFor("driveA === '/disks/nocooper.msa'");
      check((await cdp.ev("driveA")) === '/disks/nocooper.msa' && reqs(/nocooper/) === 1 &&
            /^Inserted in A: nocooper\.msa/.test(await status()),
            'Insert A clicked twice while downloading: one download, then inserted');
      check(await cdp.ev("document.getElementById('netStatus').hidden"), 'progress hidden once done');

      // « Boot from A: » sous EmuTOS : build local, le vrai TOS du menu est téléchargé AVANT
      // le montage puis chargé ; bundle libre, l'avertissement « only EmuTOS ».
      const realTos = await cdp.ev("Object.keys(NEOST_MANIFEST.files).some((k) => /^\\/roms\\/tos10[024]/.test(k))");
      await cdp.ev("document.getElementById('btnMount').click()");
      await waitFor(`/^Mounted: nocooper/.test(document.getElementById('status').textContent)`);
      const booted = await status();
      console.log(`[web-jspi] ondemand: Boot from A: "${booted.slice(0, 90)}"`);
      check(realTos ? /^Mounted: nocooper\.msa — ROM: tos10[024]/.test(booted) && logsHave(/TOS loaded: \/roms\/tos10/)
                    : /^Mounted: nocooper\.msa — WARNING: only EmuTOS/.test(booted),
            `Boot from A: ${realTos ? 'real TOS downloaded, then loaded' : 'EmuTOS warning (free bundle)'}`);
      if (realTos) {   // retour à EmuTOS pour la suite (menu ROM)
        await cdp.ev(`(() => { const s = document.getElementById('romSel'); s.value = '/roms/etos192us.img';
          s.dispatchEvent(new Event('change')); return 1; })()`);
        await waitFor("document.getElementById('status').textContent === 'ROM: etos192us.img'");
      }

      // Menu ROM : téléchargée, puis chargée (boot à froid).
      srv.hook = null;
      await cdp.ev(`(() => { const s = document.getElementById('romSel'); s.value = '/roms/etos192fr.img';
        s.dispatchEvent(new Event('change')); return 1; })()`);
      await waitFor("document.getElementById('status').textContent === 'ROM: etos192fr.img'");
      check((await status()) === 'ROM: etos192fr.img' && logsHave(/TOS loaded: \/roms\/etos192fr\.img/) &&
            (await cdp.ev("document.getElementById('romSel').value")) === '/roms/etos192fr.img',
            'ROM menu: a ROM not yet downloaded is fetched, then loaded');

      // Échec réseau, puis Retry.
      let failing = true;
      srv.hook = (rel, rsp, e) => {
        if (!/closure/.test(rel) || !failing) return false;
        e.status = 503; rsp.writeHead(503); rsp.end('busy'); return true;
      };
      const ticks0 = await cdp.ev('__jt.ticks.length');
      await cdp.ev(`(() => { const s = document.getElementById('diskSel'); s.value = '/disks/closure.msa';
        document.getElementById('btnInsertA').click(); return 1; })()`);
      await waitFor("/Could not download/.test(document.getElementById('status').textContent)");
      const failed = await cdp.ev(`[document.getElementById('status').textContent, document.getElementById('btnRetry').hidden,
        driveA, neostFiles.has('/disks/closure.msa')]`);
      await sleep(500);
      console.log(`[web-jspi] ondemand: failure "${failed[0]}"`);
      check(/^Could not download closure\.msa \(HTTP 503\) — machine unchanged\./.test(failed[0]) && !failed[1] &&
            failed[2] === '/disks/nocooper.msa' && !failed[3] && (await cdp.ev('__jt.ticks.length')) > ticks0,
            'network failure: clear message, Retry offered, machine and drive A untouched');
      failing = false;
      await cdp.ev("document.getElementById('btnRetry').click()");
      await waitFor("driveA === '/disks/closure.msa'");
      check((await cdp.ev("driveA")) === '/disks/closure.msa' && (await cdp.ev("document.getElementById('btnRetry').hidden")),
            'Retry downloads the file again and inserts it');

      // Demande remplacée pendant son téléchargement (passe 7, 2026-12-17) : une disquette
      // lente arrivée après une autre insérée ensuite la remplaçait en silence ; une ROM
      // abandonnée en échec affichait son erreur et un Retry inutile.
      srv.hook = (rel) => /suretrip/.test(rel) ? 2000 : false;
      await cdp.ev(`(() => { const s = document.getElementById('diskSel'); s.value = '/disks/suretrip49.msa';
        document.getElementById('btnInsertA').click(); s.value = '/disks/nocooper.msa';
        document.getElementById('btnInsertA').click(); return 1; })()`);
      await waitFor("neostFiles.has('/disks/suretrip49.msa')");
      await sleep(500);
      check((await cdp.ev("driveA")) === '/disks/nocooper.msa' && /^Inserted in A: nocooper\.msa/.test(await status()),
            'a slow floppy arriving after another insert does not replace it');
      srv.hook = (rel, rsp, e) => {
        if (!/etos256us/.test(rel)) return false;
        setTimeout(() => { e.status = 503; rsp.writeHead(503); rsp.end(); }, 1000); return true;
      };
      await cdp.ev(`(() => { const s = document.getElementById('romSel'); s.value = '/roms/etos256us.img';
        s.dispatchEvent(new Event('change')); s.value = '/roms/etos192fr.img';
        s.dispatchEvent(new Event('change')); return 1; })()`);
      await sleep(1800);
      check((await status()) === 'ROM: etos192fr.img' && (await cdp.ev("document.getElementById('btnRetry').hidden")),
            'an abandoned ROM download that fails says nothing');
      srv.hook = null;

      // Fichiers altérés : tronqué, page d'erreur servie en 200, même taille mais un octet changé.
      const good = fs.readFileSync(path.join(wasmDir, 'data/disks/overscan_demos.st'));
      const variants = {
        truncated: good.subarray(0, good.length >> 1),
        'error page': Buffer.from('<!DOCTYPE html><html><body>404 Not Found</body></html>'),
        altered: (() => { const b = Buffer.from(good); b[b.length >> 1] ^= 0xFF; return b; })(),
      };
      const driveBefore = await cdp.ev('driveA');
      for (const [what, body] of Object.entries(variants)) {
        srv.hook = (rel, rsp) => {
          if (!/overscan_demos/.test(rel)) return false;
          rsp.writeHead(200, { 'Content-Type': 'application/octet-stream' }); rsp.end(body); return true;
        };
        await cdp.ev(`(() => { const s = document.getElementById('diskSel'); s.value = '/disks/overscan_demos.st';
          document.getElementById('btnInsertA').click(); return 1; })()`);
        await waitFor("/Could not download overscan/.test(document.getElementById('status').textContent)");
        const st = await cdp.ev(`[document.getElementById('status').textContent, driveA,
          neostFiles.has('/disks/overscan_demos.st')]`);
        console.log(`[web-jspi] ondemand: ${what}: "${st[0]}"`);
        check(/^Could not download overscan_demos\.st/.test(st[0]) && st[1] === driveBefore && !st[2],
              `${what} file refused: never written nor mounted`);
        await cdp.ev("(() => { Module.setStatus(''); return 1; })()");
        await cdp.ev("(() => { document.getElementById('status').textContent = ''; return 1; })()");
      }
      srv.hook = null;

      // Copie d'une autre construction gardée par le cache HTTP sous la même URL versionnée
      // (page en cache pendant une mise en ligne, retour arrière du site) : redemandée une
      // fois sans le cache, puis montée. Avant : « reload the page » jusqu'à expiration.
      {
        let served = 0;
        const stale = Buffer.from(good); stale[stale.length >> 1] ^= 0xFF;
        srv.hook = (rel, rsp) => {
          if (!/overscan_demos/.test(rel)) return false;
          rsp.writeHead(200, { 'Content-Type': 'application/octet-stream', 'Cache-Control': 'max-age=600' });
          rsp.end(served++ ? good : stale); return true;
        };
        await cdp.ev(`(() => { const s = document.getElementById('diskSel'); s.value = '/disks/overscan_demos.st';
          document.getElementById('btnInsertA').click(); return 1; })()`);
        await waitFor("driveA === '/disks/overscan_demos.st' || /Could not/.test(document.getElementById('status').textContent)");
        console.log(`[web-jspi] ondemand: stale cached copy: ${served} request(s), "${await status()}"`);
        check((await cdp.ev('driveA')) === '/disks/overscan_demos.st' && served === 2,
              'a stale copy in the HTTP cache is fetched again past the cache, then inserted');
        srv.hook = null;
      }

      // Banque MIDI : rien avant le premier octet MIDI ; téléchargée (ralentie) pendant que
      // la machine et le son continuent ; une fois là, l'orgue s'entend.
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      srv.log.length = 0;
      await gestureAudio(cdp);
      srv.hook = (rel) => /TimGM6mb/.test(rel) ? 2500 : false;
      await cdp.ev(`(() => {
        const orig = window.neostAudioPush;
        window.__au = { e: 0, n: 0 };
        window.neostAudioPush = function (ptr, frames) {
          const a = Module.HEAPF32.subarray(ptr >> 2, (ptr >> 2) + frames * 2);
          let e = 0; for (let i = 0; i < a.length; i++) e += a[i] * a[i];
          __au.e += e; __au.n += frames;
          return orig.apply(this, arguments);
        };
        return 1; })()`);
      const md = Buffer.from(midiDisk()).toString('base64');
      await cdp.ev(`(() => { const s = atob('${md}'); const a = new Uint8Array(s.length);
        for (let i = 0; i < s.length; i++) a[i] = s.charCodeAt(i);
        Module.FS.writeFile('/disks/midi.st', a); return 1; })()`);
      await sleep(1500);
      check(reqs(/TimGM6mb/) === 0, 'MIDI bank not requested before the first MIDI byte');
      await cdp.ev("Module.ccall('neost_mount_disk', 'number', ['string', 'number'], ['/disks/midi.st', 1])");
      let tReq = 0;
      for (let i = 0; i < 300 && !tReq; i++) { await sleep(100); if (reqs(/TimGM6mb/)) tReq = Date.now(); }
      const at0 = await cdp.ev('[__au.n, __au.e]');
      await waitFor("neostFiles.has('/roms/gm/TimGM6mb.sf2')", 30000);
      const at1 = await cdp.ev('[__au.n, __au.e]');
      const wait = (Date.now() - tReq) / 1000;
      await sleep(3000);
      const at2 = await cdp.ev('[__au.n, __au.e]');
      const rate = await cdp.ev('au.ctx ? au.ctx.sampleRate : 0');
      console.log(`[web-jspi] ondemand: MIDI bank asked ${tReq ? 'yes' : 'no'}, ${wait.toFixed(1)} s download, ` +
                  `${at1[0] - at0[0]} frames during it, energy before ${(at1[1] - at0[1]).toExponential(2)}, ` +
                  `after ${(at2[1] - at1[1]).toExponential(2)}`);
      check(tReq && reqs(/TimGM6mb/) === 1, 'MIDI bank requested once, at the first MIDI byte');
      check(rate > 0 && at1[0] - at0[0] > 0.5 * rate * Math.max(0, wait - 0.5),
            'machine and sound keep running while the bank downloads');
      check(at2[1] - at1[1] > 1e-3 && logsHave(/General MIDI synth started/),
            'MIDI heard once the late bank has arrived');
      const opened = cdp.logs.find((l) => /General MIDI bank ready/.test(l));
      if (opened) console.log(`[web-jspi] ondemand: ${opened}`);
      srv.hook = null;

      // Retry réussi d'une action muette (banque MIDI) : « Retrying… » ne reste pas affiché.
      await loadPage(cdp, base, '?machine=st&mem=1m', {});
      srv.hook = (rel, rsp, e) => {
        if (!/TimGM6mb/.test(rel)) return false;
        e.status = 503; rsp.writeHead(503); rsp.end(); return true;
      };
      await cdp.ev('(window.neostMidiWanted(), 1)');
      await waitFor("/Could not download TimGM6mb/.test(document.getElementById('status').textContent)");
      srv.hook = null;
      await cdp.ev("document.getElementById('btnRetry').click()");
      await waitFor("neostFiles.has('/roms/gm/TimGM6mb.sf2')", 30000);
      await sleep(300);
      const after = await status();
      console.log(`[web-jspi] ondemand: after a MIDI bank Retry: "${after}"`);
      check(after !== 'Retrying…' && (await cdp.ev("document.getElementById('btnRetry').hidden")),
            'a successful Retry of a silent download does not stay on "Retrying…"');

      // Page ouverte depuis le disque : dire quoi faire, pas « Emulator crashed ».
      if (browser === 'chrome') {
        cdp.logs.length = 0;
        await cdp.navigate(`file://${wasmDir}/index.html`);
        await sleep(5000);
        const st = await status();
        console.log(`[web-jspi] ondemand: file:// "${st}"`);
        check(/file:\/\/.*http\.server/.test(st), 'page opened from the disk (file://): says to serve it');
      }
      // Bruits du lecteur (0.7.9) : le jeu de Steem SSE après le démarrage, celui de MAME
      // seulement quand on le choisit (puis à chaque visite, le choix étant gardé) ; jamais
      // les deux. Le bruit de l'arrêt du moteur n'existe que dans celui de MAME.
      {
        const steemRe = /\/roms\/drivesound\/epson_smd480l\//, mameRe = /\/roms\/drivesound\/mame_35\//;
        const drv = () => cdp.ev("[document.getElementById('driveSetSel').value, drive.set, Object.keys(drive.buf).sort().join(','), localStorage.getItem('neost.driveSoundSet')]");
        const decoded = (keys) => waitFor(`Object.keys(drive.buf).sort().join(',') === ${JSON.stringify(keys)}`, 15000);
        srv.log.length = 0;
        await loadPage(cdp, base, '?machine=st&mem=1m', { storage: { 'neost.driveSoundSet': null, 'neost.driveSound': null } });
        await gestureAudio(cdp);
        const steemOk = await decoded('click,seek,spin,startup');
        const first = await drv();
        console.log(`[web-jspi] ondemand: drive sounds by default ${JSON.stringify(first)}, ` +
                    `${reqs(steemRe)} Steem SSE / ${reqs(mameRe)} MAME request(s)`);
        check(steemOk && first[0] === 'steem' && reqs(steemRe) === 4 && reqs(mameRe) === 0,
              'drive sounds: Steem SSE by default, MAME samples not downloaded');
        await cdp.ev("(() => { const s = document.getElementById('driveSetSel'); s.value = 'mame'; s.dispatchEvent(new Event('change')); return 1; })()");
        const mameOk = await decoded('click,seek,spin,startup,stop');
        const picked = await drv();
        console.log(`[web-jspi] ondemand: MAME picked ${JSON.stringify(picked)}, ${reqs(mameRe)} MAME request(s)`);
        check(mameOk && picked[1] === 'mame' && picked[3] === 'mame' && reqs(mameRe) === 5,
              'drive sounds: MAME picked, its five samples downloaded then, choice kept');
        // Moteur, pas, déplacement de tête puis arrêt avec le jeu de MAME : aucune erreur.
        cdp.logs.length = 0;
        await cdp.ev("neostDriveSound(0), neostDriveSound(1), neostDriveSound(2), neostDriveSound(4), neostDriveSound(3), 1");
        await sleep(300);
        check(!logsHave(/uncaught|TypeError|decode/i) && await cdp.ev('drive.motorSrc === null'),
              'drive sounds: MAME motor, steps, seek and stop play without error');
        srv.log.length = 0;
        await loadPage(cdp, base, '?machine=st&mem=1m', {});
        await gestureAudio(cdp);
        const again = await decoded('click,seek,spin,startup,stop');
        const next = await drv();
        console.log(`[web-jspi] ondemand: next visit ${JSON.stringify(next)}, ` +
                    `${reqs(steemRe)} Steem SSE / ${reqs(mameRe)} MAME request(s)`);
        check(again && next[0] === 'mame' && reqs(steemRe) === 0 && reqs(mameRe) === 5,
              'drive sounds: the next visit keeps MAME and downloads only its samples');
        await cdp.ev("localStorage.removeItem('neost.driveSoundSet'), 1");
      }
      // Navigateur sans JSPI (simulé : WebAssembly.Suspending retiré avant le chargement) :
      // la page le dit sous l'écran, et le tait quand JSPI est là (0.7.9).
      {
        const notice = () => cdp.ev("[document.getElementById('browserNotice').hidden, document.getElementById('browserNotice').textContent]");
        const withJspi = await notice();
        const id = await cdp.addInit('WebAssembly.Suspending = undefined;');
        const jspi = await loadPage(cdp, base, '?machine=st&mem=1m', {});
        await cdp.removeInit(id);
        const without = await notice();
        console.log(`[web-jspi] ondemand: without JSPI (${jspi}): "${without[1]}"`);
        check(withJspi[0] === true && !jspi && without[0] === false && /lacks WebAssembly JSPI/.test(without[1]),
              'a browser without JSPI is told what it misses; none with JSPI');
      }
      await loadPage(cdp, base, '?machine=st&mem=1m', {});

      // Chaque modèle de la liste démarre (ROM choisie par le cœur, téléchargée avant main).
      const presets = await cdp.ev(`Array.from({ length: Module.ccall('neost_preset_count', 'number', [], []) },
        (_, i) => Module.ccall('neost_preset_id', 'string', ['number'], [i])).filter((id) => !/^ws-/.test(id))`);
      for (const id of presets) {
        let ok = false, rom = '';
        try {
          await loadPage(cdp, base, `?profile=${id}`, {});
          rom = await cdp.ev("Module.ccall('neost_boot_rom', 'string', [], [])");
          await sleep(1500);
          ok = logsHave(new RegExp(`TOS loaded: ${rom.replace(/[.*+?^${}()|[\]\\]/g, '\\$&')}`)) &&
               !(await cdp.ev("/crashed|stopped/i.test(document.getElementById('status').textContent)"));
        } catch (e) { console.log(`[web-jspi] ondemand: ${id}: ${e.message.split('\n')[0]}`); }
        console.log(`[web-jspi] ondemand: model ${id.padEnd(12)} ${rom}`);
        check(ok, `model ${id}: boots on its ROM`);
      }
    }
    if (want('demos') || only.includes('closure')) {
      // Démos embarquées (table DEMOS de web/shell.html) : chacune dans SA configuration,
      // comme la page la lance. Contrôles : le cœur a bien chargé la ROM, la disquette, la
      // machine et la RAM de la démo (journal), et après son temps de démarrage l'écran
      // montre autre chose que le bureau d'EmuTOS (une démo qui rend la main retombe au
      // bureau vert) ou qu'un écran uni. Bundle de production attendu (NEOST_WEB_FREE_ONLY).
      await loadPage(cdp, base, '', {});
      const demos = await cdp.ev('DEMOS');
      check(demos.some(d => d.id === 'closure'), 'demo list includes Closure');
      // Secondes avant la capture : le premier écran parlant de chaque démo (relevé au headless ;
      // Doom : titre BadMooD vers 20 s, page de commande vers 45 s, relevé dans la page le 2026-12-15).
      // Démos Falcon (champ hd, 2026-12-10) : archive téléchargée, C: monté par un démarrage
      // à froid, bureau d'EmuTOS 512 Ko puis programme (autostart) : bien plus long.
      const wait = { valbrume: 60, doom: 25, suretrip: 35, sono: 60, lockup: 90, electric: 60, enraged: 30 };
      for (const d of demos) {
        if (!want('demos') && d.id !== 'closure') continue;
        if (browser === 'chrome') await cdp.send('Page.bringToFront');
        const mon = d.monitor ? `&monitor=${d.monitor}` : '';
        await loadPage(cdp, base, `?machine=${d.machine}&mem=${d.mem}${mon}&demo=${d.id}`, {});
        const page = await cdp.ev(`[document.getElementById('romSel').value, driveA,
          document.getElementById('status').textContent]`);
        const logs = cdp.logs.join('\n');
        // Démo sur disque dur : attendre le programme lancé par GEMDOS (archive téléchargée,
        // démarrage à froid, bureau puis autostart), au plus 120 s, puis le délai propre à la
        // démo, compté depuis le chargement. Doom attendait 3 s fixes : jamais assez.
        const t0 = Date.now();
        if (d.hd) {
          const started = () => /gemdos/i.test(cdp.logs.join('\n')) && cdp.logs.join('\n').includes('autostart');
          while (!started() && Date.now() - t0 < 120000) await sleep(250);
          console.log(`[web-jspi] demos: ${d.id} autostart after ${((Date.now() - t0) / 1000).toFixed(1)} s`);
        }
        const left = (wait[d.id] || 20) * 1000 - (Date.now() - t0);
        if (left > 0) await sleep(left);
        const capture = () => cdp.ev(`new Promise((res) => {
          const prev = window.neostOnScreenshot;
          window.neostOnScreenshot = (px, w, h) => {
            window.neostOnScreenshot = prev;
            const n = w * h, cols = new Set(); let green = 0;
            for (let i = 0; i < px.length; i += 4) {
              cols.add((px[i] << 16) | (px[i + 1] << 8) | px[i + 2]);
              if (px[i] > 100 && px[i + 1] > 200 && px[i + 2] > 100 && px[i] < 160 && px[i + 2] < 160) green++;
            }
            res({ colors: cols.size, green: green / n });
          };
          Module.ccall('neost_screenshot', null, [], []);
        })`);
        // Un écran uni n'est pas un verdict : une démo passe par un fond vide pendant un
        // décompactage ou entre deux tableaux, et le délai fixe peut y tomber selon la
        // vitesse du serveur. Closure a encore un écran uni à 60 s sur un
        // hôte lent (CI 0.7.9). Le bureau vert peut aussi être transitoire.
        // Garder le même verdict final et borner les reprises en temps réel.
        let shot = await capture();
        const deadline = Date.now() + (d.id === 'closure' ? 100000 : 40000);
        const running = () => shot.colors >= 2 && shot.green < 0.3;
        while (!running() && Date.now() < deadline) {
          if (logsHave(/Aborted\(|RuntimeError:|unreachable executed/)) break;
          await sleep(1000);
          shot = await capture();
        }
        if (d.id === 'cubase') {
          // Empreinte du titre « ARRANGE - CUBASE-LITE » en 640×400 mono,
          // indépendante du pointeur et des compteurs de transport.
          let arrange = false;
          for (let i = 0; i < 60 && !arrange; i++) {
            arrange = await cdp.ev(`new Promise(resolve => {
              const previous = window.neostOnScreenshot;
              window.neostOnScreenshot = (px, w, h) => {
                window.neostOnScreenshot = previous;
                let hash = 2166136261;
                for (let y = 20; y < 33; y++)
                  for (let x = 220; x < 420; x++)
                    hash = Math.imul(hash ^ Number(px[4 * (y * w + x)] > 127), 16777619);
                resolve(w === 640 && h === 400 && (hash >>> 0) === 0x28820c17);
              };
              Module.ccall('neost_screenshot', null, [], []);
            })`);
            if (!arrange) await sleep(1000);
          }
          check(arrange, 'Cubase Lite opens Arrange under the bundled EmuTOS ROM');
        }
        const machTxt = `machine: ${d.machine} | RAM: ${d.mem}`;
        const file = d.file || '/disks/diskA.st';
        const logsAfter = cdp.logs.join('\n');
        const hdOk = !d.hd || (/gemdos/i.test(logsAfter) &&
          logsAfter.includes(d.resume ? '[state] load OK' : 'autostart'));
        const ok = page[0] === d.rom && page[1] === file && (/^Demo: /.test(page[2]) || !!d.hd || !!d.ide)
          && logs.includes(`TOS loaded: ${d.rom}`) && logs.includes(`drive A: ${file}`)
          && logs.includes(machTxt) && hdOk;
        console.log(`[web-jspi] demos: ${d.id.padEnd(10)} ${d.machine}/${d.mem} ` +
                    `${d.rom.split('/').pop()}  ${shot.colors} colours, ` +
                    `${(shot.green * 100).toFixed(0)} % desktop green`);
        if (verbose && !ok) console.log(page, logs.split('\n').filter((l) => /TOS|drive A|machine/.test(l)));
        check(ok, `demo ${d.id}: booted with its ROM, disk, machine and RAM`);
        check(running(), `demo ${d.id}: running, not the EmuTOS desktop`);
      }
      // Adresse courte, avec le paramètre que Facebook ajoute aux liens partagés.
      if (want('demos')) {
        try { await cdp.ev('session.leaving = true'); } catch {}   // cf. loadPage
        await cdp.navigate(`${base}/index.html?valbrume&fbclid=test`);
        let short = [];
        for (const end = Date.now() + 40000; Date.now() < end; await sleep(200)) {
          try {
            short = await cdp.ev(`[typeof ready !== 'undefined' && ready === true, location.search, driveA, document.getElementById('memSel').value,
              document.getElementById('romSel').value]`) || [];
          } catch {}
          if (short[0] && /demo=valbrume/.test(short[1])) break;
        }
        console.log(`[web-jspi] demos: ?valbrume -> ${JSON.stringify(short)}`);
        check(short[0] && /demo=valbrume/.test(short[1]) && short[2] === '/linked/Valbrume.st' &&
              short[3] === '2m' && short[4] === '/roms/etos192fr.img',
              'Short link: ?valbrume boots the game with its machine, RAM and EmuTOS');
      }
      // Le bouton : il recharge la page dans la configuration de la démo choisie.
      await loadPage(cdp, base, '', {});
      await cdp.ev("(() => { const s = document.getElementById('demoSel'); s.value = 'cuddly'; " +
                   "s.dispatchEvent(new Event('change')); document.getElementById('btnDemo').click(); return 1; })()");
      let url = '';
      for (let i = 0; i < 100; i++) {
        await sleep(100);
        // L'ancienne page a déjà ready = true : attendre la NOUVELLE (URL de la démo).
        try {
          if (await cdp.ev("/demo=/.test(location.search) && typeof ready !== 'undefined' && ready === true")) {
            url = await cdp.ev('location.search'); break;
          }
        } catch {}
      }
      console.log(`[web-jspi] demos: Run demo button -> ${url}`);
      check(/machine=st(&|$)/.test(url) && /mem=512k/.test(url) && /demo=cuddly/.test(url),
            'Run demo button: reloads with the demo configuration');
    }
    if (want('machines')) {
      // TT030 et Falcon030 (profils expérimentaux, 2026-12-04) : ?machine=tt|falcon démarre
      // sur l'EmuTOS 512 Ko embarqué, avec la RAM et le moniteur demandés, jusqu'au bureau.
      // Contrôles : ROM, machine et RAM au journal du cœur ; ROM présélectionnée dans la
      // page ; tailles de RAM proposées = celles du modèle ; puis le bureau d'EmuTOS (vert
      // couvrant) dans le délai, capture par le chemin de la page.
      const cases = [
        { q: '?machine=tt', mach: 'tt', mem: '4m', mems: '2m,4m,10m' },
        { q: '?machine=falcon', mach: 'falcon', mem: '4m', mems: '1m,4m,14m' },
        { q: '?machine=falcon&mem=14m&monitor=rgb', mach: 'falcon', mem: '14m', mems: '1m,4m,14m' },
      ];
      for (const c of cases) {
        await loadPage(cdp, base, c.q, {});
        const page = await cdp.ev(`[document.getElementById('romSel').value,
          Array.from(document.getElementById('memSel').options).map((o) => o.value).join(','),
          document.getElementById('machineBadge').textContent,
          document.getElementById('monitorSel').hidden]`);
        const t0 = Date.now();
        let shot = { colors: 0, green: 0, w: 0, h: 0 };
        // Bureau EmuTOS : ~650 trames avec diskA monté (docs/FALCON_BRINGUP.md § EmuTOS
        // 512 Kio), soit ~11 s à 60 Hz si la page tient le temps réel. Borne : 90 s.
        while (Date.now() - t0 < 90000) {
          await sleep(3000);
          shot = await cdp.ev(`new Promise((res) => {
            const prev = window.neostOnScreenshot;
            window.neostOnScreenshot = (px, w, h) => {
              window.neostOnScreenshot = prev;
              const n = w * h, cols = new Set(); let green = 0;
              for (let i = 0; i < px.length; i += 4) {
                cols.add((px[i] << 16) | (px[i + 1] << 8) | px[i + 2]);
                if (px[i + 1] > 2 * px[i] && px[i + 1] > 2 * px[i + 2] && px[i + 1] > 80) green++;
              }
              res({ colors: cols.size, green: green / n, w, h });
            };
            Module.ccall('neost_screenshot', null, [], []);
          })`);
          // 0,2 : en RGB, les bordures du VIDEL (840 × 491) ne laissent au bureau que ~30 %.
          if (shot.green > 0.2 && shot.colors >= 3) break;
        }
        const logs = cdp.logs.join('\n');
        const secs = ((Date.now() - t0) / 1000).toFixed(0);
        console.log(`[web-jspi] machines: ${c.q.padEnd(38)} ${page[0].split('/').pop()}  ` +
                    `RAM ${page[1]}  ${shot.w}x${shot.h}, ${shot.colors} colours, ` +
                    `${(shot.green * 100).toFixed(0)} % green after ${secs} s  [${page[2]}]`);
        if (verbose) console.log(logs.split('\n').filter((l) => /TOS|machine|VIDEL|monitor/i.test(l)).join('\n'));
        check(page[0] === '/roms/etos512us.img' && logs.includes('TOS loaded: /roms/etos512us.img'),
              `${c.q}: EmuTOS 512 KB preselected and loaded`);
        check(logs.includes(`machine: ${c.mach} | RAM: ${c.mem}`), `${c.q}: machine ${c.mach}, RAM ${c.mem}`);
        check(page[1] === c.mems, `${c.q}: RAM sizes offered are the model's (${c.mems})`);
        check(page[3] === (c.mach !== 'falcon'), `${c.q}: monitor selector shown on the Falcon only`);
        check(shot.green > 0.2 && shot.colors >= 3, `${c.q}: EmuTOS desktop reached`);
        check(page[2].includes(c.mem === '14m' ? '14 MB' : '4 MB'), `${c.q}: badge names the RAM built`);
      }
    }
    // Ocean utilise le disque livré par le paquet Web.
    if (only.includes('ocean')) {
      await loadPage(cdp, base, '?profile=520st', {});
      // Par chemin : l'URL porte ?v= depuis la 0.7.8, un nom exact n'y trouvait jamais rien.
      const oceanRequests = "performance.getEntriesByType('resource').filter((e) => new URL(e.name).pathname.endsWith('/ocean.img.gz')).length";
      check(await cdp.ev(oceanRequests) === 0, '520 ST does not fetch the Ocean disk');
      await cdp.ev(`(() => {
        session.leaving = true;
        const s = document.getElementById('profileSel');
        s.value = Array.from(s.options).find(o => o.textContent === 'NeoST Workstation 800x600 Ocean').value;
        s.onchange();
        return 1;
      })()`);
      let loaded = false;
      for (let i = 0; i < 300 && !loaded; i++) {
        await sleep(100);
        try {
          loaded = await cdp.ev("/profile=ws-ocean/.test(location.search) && typeof ready !== 'undefined' && ready === true");
        } catch {}
      }
      if (!loaded) throw new Error('Ocean did not start from the model selector');
      const label = await cdp.ev("document.getElementById('profileSel').selectedOptions[0].textContent");
      check(label === 'NeoST Workstation 800x600 Ocean', 'Ocean selected on boot');
      check(await cdp.ev(oceanRequests) === 1, 'Ocean fetches its disk once when selected');
      check(await cdp.ev("!document.getElementById('oceanFile')"), 'Ocean starts without a local disk chooser');
      const started = Date.now();
      let frame = {};
      while (Date.now() - started < 420000) {
        await sleep(5000);
        frame = await cdp.ev(`new Promise((resolve, reject) => {
          const previous = window.neostOnScreenshot;
          const timer = setTimeout(() => {
            window.neostOnScreenshot = previous;
            reject(new Error('Ocean screenshot timed out'));
          }, 10000);
          window.neostOnScreenshot = (px, w, h) => {
            clearTimeout(timer);
            window.neostOnScreenshot = previous;
            const rgb = (x, y) => {
              const i = 4 * (y*w+x);
              return px[i]*65536 + px[i+1]*256 + px[i+2];
            };
            resolve({ w, h, ocean: w === 800 && h === 600 && rgb(195,60) === 0x0c2749
              && rgb(330,400) === 0x244755 && rgb(645,599) === 0x05172b });
          };
          Module.ccall('neost_screenshot', null, [], []);
        })`);
        console.log('[web-jspi] Ocean', frame, Math.round((Date.now() - started)/1000), 's');
        if (frame.ocean) break;
      }
      check(frame.ocean, 'Ocean 800x600: XaAES wallpaper down to the last row');
    }
    if (want('profiles')) {
      // Modèles (core/MachinePresets.hpp, 2026-12-09) : la liste de la page vient du cœur
      // (exports neost_preset_*) ; ?profile=ID seul se développe en paramètres explicites
      // avant la construction ; un choix dans la liste recharge le modèle choisi.
      await loadPage(cdp, base, '?profile=falcon040', {});
      const st = await cdp.ev(`[location.search,
        Array.from(document.getElementById('profileSel').options).map((o) => o.textContent).join('|'),
        document.getElementById('profileSel').value,
        document.getElementById('machineBadge').textContent,
        document.getElementById('ttRamSel').hidden,
        document.getElementById('ttRamSel').value]`);
      check(await cdp.ev("!document.getElementById('btnReset')"), 'model selector starts the machine without a Reset button');
      let logs = cdp.logs.join('\n');
      console.log(`[web-jspi] profiles: ?profile=falcon040 -> ${st[0]}  [${st[3]}]`);
      console.log(`[web-jspi] profiles: list ${st[1]}`);
      check(/machine=falcon/.test(st[0]) && /mem=14m/.test(st[0]) && /ttram=64m/.test(st[0])
            && /falconcpu=68040/.test(st[0]) && /mhz=32/.test(st[0]),
            '?profile=falcon040 expands into explicit parameters');
      check(st[1].split('|').includes('NeoST Workstation 800x600 Ocean') && !st[1].includes('Graphite'),
            'Web model selector offers Ocean only among workstations');
      check(st[1].includes('Atari Falcon030 + DFB1 50 MHz') && !/Custom/.test(st[1]), 'the model list includes the DFB1 accelerator');
      check(logs.includes('generic 68040 at 32 MHz') && logs.includes('fast RAM: 64 MB')
            && logs.includes('machine: falcon | RAM: 14m'),
            'Falcon 040: generic 68040 at 32 MHz, 14 MB + 64 MB fast RAM');
      check(st[2] !== '' && /Falcon 040/.test(st[3]), 'list and badge name the Falcon 040');
      check(/vmode=001a/.test(st[0]) && logs.includes('Falcon boot mode 001A'),
            'Falcon 040: boot resolution 640 x 480 in 16 colours written to the NVRAM');
      const rom = await cdp.ev("document.getElementById('romSel').value");
      check(rom === '/roms/etos512us.img' && logs.includes('TOS loaded: /roms/etos512us.img'),
            'Falcon 040: EmuTOS 512 KB loaded and preselected');
      check(st[4] === false && st[5] === '64m', 'fast RAM selector shown, at 64 MB');
      await loadPage(cdp, base, '?profile=dfb1', {});
      const dfb = await cdp.ev("[location.search, document.getElementById('machineBadge').textContent]");
      check(/falconcpu=dfb1/.test(dfb[0]) && /mhz=50/.test(dfb[0]) && /DFB1 50 MHz/.test(dfb[1])
            && logsHave(/dfb1 at 50 MHz/i) && logsHave(/fast RAM: 64 MB/),
            'DFB1 starts at 50 MHz with 64 MB local RAM');
      await cdp.ev(`(() => { session.leaving = true; const s = document.getElementById('profileSel');
        s.value = Array.from(s.options).find((o) => o.textContent === 'Atari 520 ST').value;
        s.onchange(); return 1; })()`);
      let url = '';
      for (let i = 0; i < 300 && !url; i++) {
        await sleep(100);
        try {
          if (await cdp.ev("/profile=520st/.test(location.search) && typeof ready !== 'undefined' && ready === true"))
            url = await cdp.ev('location.search');
        } catch {}
      }
      logs = cdp.logs.join('\n');
      const badge = await cdp.ev("document.getElementById('machineBadge').textContent");
      console.log(`[web-jspi] profiles: 520 ST picked -> ${url}  [${badge}]`);
      check(/machine=st(&|$)/.test(url) && /mem=512k/.test(url) && !/falconcpu/.test(url) && !/ttram/.test(url),
            'picking 520 ST reloads with its parameters only');
      check(logs.includes('machine: st | RAM: 512k'), '520 ST built: ST, 512 KB');
      check(/520 ST/.test(badge), 'badge names the 520 ST');
      await cdp.ev(`(() => { const s = document.getElementById('machineSel');
        s.value = 'ste'; s.dispatchEvent(new Event('change')); return 1; })()`);
      let steUrl = '';
      for (let i = 0; i < 300 && !steUrl; i++) {
        await sleep(100);
        try {
          steUrl = await cdp.ev("typeof ready !== 'undefined' && ready && machineParam === 'ste' ? location.search : ''");
        } catch {}
      }
      check(steUrl && !new URLSearchParams(steUrl).has('profile'),
            'changing from the 520 ST preset to STE clears the old ROM profile');
    }
    if (want('drives')) {
      // Disque dur, CD-ROM et TT-RAM du TT et du Falcon (bloc « Hard disk and CD-ROM »,
      // liste TT-RAM) : les fichiers passent par les vrais sélecteurs de la page (DataTransfer
      // puis « change »), le cœur dit au journal ce qu'il a monté. Un disque mixte .cue
      // (piste de données + piste audio) branche le lecteur SCSI ID 6 et redémarre ; une .iso
      // s'insère ensuite à chaud ; l'éjection vide le lecteur. Un ST n'a pas le bloc.
      const pick = (id, files) => cdp.ev(`(() => {
        const dt = new DataTransfer();
        for (const [name, size, fill] of ${JSON.stringify(files)})
          dt.items.add(new File([new Uint8Array(size).fill(fill)], name));
        const el = document.getElementById('${id}');
        el.files = dt.files;
        el.dispatchEvent(new Event('change'));
        return dt.files.length; })()`);
      const status = () => cdp.ev("document.getElementById('status').textContent");
      const waitLog = async (re, ms = 8000) => {
        const t0 = Date.now();
        while (Date.now() - t0 < ms) { if (re.test(cdp.logs.join('\n'))) return true; await sleep(100); }
        return false;
      };
      // TT-RAM des cartes de tiers (2026-12-05) : grammaire de neost.cfg (parseTtRamMiB), une
      // taille hors de la liste de la page garde son entrée ; une valeur invalide est ignorée.
      await loadPage(cdp, base, '?machine=tt&ttram=48m', {});
      check(await waitLog(/TT-RAM: 48 MB/), 'drives: ?ttram=48m gives the TT a 48 MB third-party TT-RAM card');
      const sel48 = await cdp.ev(`[document.getElementById('ttRamSel').value,
        document.getElementById('ttRamSel').options.length]`);
      check(JSON.stringify(sel48) === '["48m",8]', `drives: TT-RAM list keeps the URL's 48 MB as an extra entry (${JSON.stringify(sel48)})`);
      await loadPage(cdp, base, '?machine=tt&ttram=7m', {});
      check(await waitLog(/ttram=7m ignored/), 'drives: ?ttram=7m (not a multiple of 4) is refused and said');
      await loadPage(cdp, base, '?machine=tt&ttram=512m', {});
      check(await waitLog(/ttram=512m ignored/), 'drives: ?ttram=512m (above the 256 MB cap of the page) is refused and said');
      await loadPage(cdp, base, '?machine=tt&ttram=16m', {});
      const ui = await cdp.ev(`[document.getElementById('drivesBox').hidden,
        document.getElementById('ttRamSel').hidden, document.getElementById('ttRamSel').value]`);
      check(await waitLog(/TT-RAM: 16 MB/), 'drives: ?ttram=16m gives the TT a 16 MB TT-RAM card');
      check(JSON.stringify(ui) === '[false,false,"16m"]', 'drives: TT shows the drives block and the TT-RAM list');
      await pick('fileHdImg', [['Boot.scsi', 65536, 0]]);
      check(await waitLog(/hard disk mounted: \/hdimg\/Boot\.scsi/), 'drives: TT hard disk image mounted on SCSI 0');
      const cue = 'FILE "data.iso" BINARY\n  TRACK 01 MODE1/2048\n    INDEX 01 00:00:00\n' +
                  'FILE "audio.bin" BINARY\n  TRACK 02 AUDIO\n    INDEX 01 00:00:00\n';
      await cdp.ev(`(window.__cue = ${JSON.stringify(cue)}, 1)`);
      await cdp.ev(`(() => {
        const dt = new DataTransfer();
        dt.items.add(new File([window.__cue], 'Game.cue'));
        dt.items.add(new File([new Uint8Array(20 * 2048)], 'data.iso'));
        dt.items.add(new File([new Uint8Array(75 * 2352)], 'audio.bin'));
        const el = document.getElementById('fileCd'); el.files = dt.files; el.dispatchEvent(new Event('change'));
        return 1; })()`);
      check(await waitLog(/\[cdrom\] \/cdrom\/1\/Game\.cue \(95 blocks, 2 tracks of which 1 audio/),
            'drives: .cue with its .bin read by the drive (2 tracks, 1 audio)');
      check(/CD-ROM drive connected \(SCSI ID 6\)/.test(await status()), 'drives: first disc connects the drive');
      await pick('fileCd', [['Second.iso', 30 * 2048, 0]]);
      check(await waitLog(/\[cdrom\] \/cdrom\/2\/Second\.iso \(30 blocks/), 'drives: second disc read');
      check(/^CD inserted: Second\.iso/.test(await status()), 'drives: second disc inserted at once');
      // Le MEMFS ne garde que le disque présent : le premier dossier part au changement,
      // une image refusée ne laisse rien, l'éjection vide /cdrom (fuite de la page, 2026-12-05).
      const cdDirs = () => cdp.ev("JSON.stringify(Module.FS.readdir('/cdrom').filter(n => n !== '.' && n !== '..'))");
      check(await cdDirs() === '["2"]', 'drives: the replaced disc leaves the page memory');
      await pick('fileCd', [['Bad.iso', 1000, 0]]);
      let refused = false;
      for (let t0 = Date.now(); !refused && Date.now() - t0 < 8000; await sleep(100))
        refused = /^CD refused: Bad\.iso/.test(await status());
      check(refused, 'drives: an unreadable image is refused');
      check(await cdDirs() === '["2"]', 'drives: a refused disc leaves nothing behind');
      await cdp.ev("(document.getElementById('btnCdEject').click(), 1)");
      check(/^CD ejected/.test(await status()), 'drives: CD ejected');
      check(await cdDirs() === '[]', 'drives: the ejected disc leaves the page memory');
      await pick('fileHdImg', [['Other.scsi', 65536, 0]]);
      check(await waitLog(/hard disk mounted: \/hdimg\/Other\.scsi/), 'drives: second hard disk image mounted');
      check(await cdp.ev("JSON.stringify(Module.FS.readdir('/hdimg').filter(n => n !== '.' && n !== '..'))") === '["Other.scsi"]',
            'drives: the replaced hard disk image leaves the page memory');
      await loadPage(cdp, base, '?machine=falcon', {});
      const fui = await cdp.ev(`[document.getElementById('drivesBox').hidden, document.getElementById('ttRamSel').hidden]`);
      check(JSON.stringify(fui) === '[false,true]', 'drives: Falcon shows the drives block, not the TT-RAM list');
      await pick('fileHdImg', [['Boot.ide', 65536, 0]]);
      check(await waitLog(/hard disk mounted: \/hdimg\/Boot\.ide/), 'drives: Falcon hard disk image mounted on IDE master');
      await loadPage(cdp, base, '?machine=st', {});
      check(await cdp.ev("document.getElementById('drivesBox').hidden") === true, 'drives: an ST has no drives block');
      console.log('[web-jspi] drives: TT-RAM, TT and Falcon hard disks, .cue then .iso then eject');
    }
    if (want('audioedges')) {
      await loadPage(cdp, base, '', {});
      check(await cdp.ev("neostDriveSound(0), neostDriveSound(3), !au.ctx && !document.getElementById('btnEnableAudio').hidden"),
            'audio: no context until a gesture, even with motor activity');
      await gestureAudio(cdp);
      await gestureAudio(cdp);
      for (let i=0; i<100 && !await cdp.ev('!!au.node'); i++) await sleep(50);
      check(await cdp.ev("!!au.node && (!au.ctx.audioWorklet || au.worklet) && au.ctx.state === 'running' && document.getElementById('btnEnableAudio').hidden"),
            'audio: sound starts on a keyboard gesture');
      for (const rate of [44100, 48000]) {
        const result = await cdp.ev(`(() => {
          const fade = Math.round(${rate} * 0.003);
          const fallback = {queue:[], queued:0, off:0, primed:false, fadeLevel:0,
                            fadeFrames:fade, cushionFrames:256, underruns:0};
          let sink;
          class Processor { constructor() { this.port = {postMessage() {}}; } }
          new Function('AudioWorkletProcessor', 'sampleRate', 'registerProcessor', WORKLET_SRC)(
            Processor, ${rate}, (_, Sink) => { sink = new Sink({processorOptions:{cushion:256}}); });
          let maxStep = 0, prev = 0, peak = 0, equal = true;
          for (let pass = 0; pass < 2; pass++) {
            for (const frames of [371, 397]) {
              const block = new Float32Array(frames * 2);
              for (let i=0; i<frames; i++) { block[2*i]=0.75; block[2*i+1]=-0.5; }
              sink.port.onmessage({data:block}); fallback.queue.push(block); fallback.queued += frames;
            }
            for (let q=0; q<8; q++) {
              const left=new Float32Array(128), right=new Float32Array(128);
              const a=new Float32Array(128), b=new Float32Array(128);
              readStereoQueue(fallback, left, right);
              sink.process([], [[a,b]]);
              for(let i=0;i<128;i++) {
                equal = equal && a[i]===left[i] && b[i]===right[i] && Math.abs(2*a[i]+3*b[i])<1e-6;
                maxStep=Math.max(maxStep,Math.abs(a[i]-prev)); prev=a[i]; peak=Math.max(peak,a[i]);
                if(q===2 && a[i]!==0.75) equal=false;
              }
            }
          }
          const adaptive = {queue:[new Float32Array([0,0,1,-1,2,-2]),
                                  new Float32Array([3,-3,4,-4,5,-5,6,-6,7,-7,8,-8,9,-9])],
                            off:0, queued:10, primed:true, fadeLevel:1, fadeFrames:1,
                            cushionFrames:20, adaptiveRate:true, rate:0.75, phase:0.5,
                            rateSlew:0, underruns:0};
          const left=new Float32Array(8), right=new Float32Array(8);
          readStereoQueue(adaptive, left.subarray(0,4), right.subarray(0,4));
          readStereoQueue(adaptive, left.subarray(4), right.subarray(4));
          const continuous = left.every((sample,i) => sample===0.5+i*0.75 && right[i]===-sample);
          // Vérifier la hauteur avec une sinusoïde à 440 Hz, puis couper
          // le producteur : aucun fragment ne doit tourner indéfiniment.
          const hz = ${rate}, cushion = Math.round(hz * 0.24);
          for (const supplied of [128,121,42]) {
            const slow = {queue:[], off:0, queued:0, primed:false, fadeLevel:0, fadeFrames:fade,
              cushionFrames:cushion, adaptiveRate:true, rate:1, phase:0, rateSlew:1/(hz*0.1), underruns:0};
            initStretch(slow,hz);
            const worklet = new sink.constructor({processorOptions:{cushion, adaptiveRate:true}});
            const x=new Float32Array(128), y=new Float32Array(128);
            let t=0, last=0, crossings=0;
            function feed(n) {
              const buf=new Float32Array(2*n);
              for (let i=0; i<n; i++,t++) {
                buf[2*i]=Math.sin(t*2*Math.PI*440/hz);
                buf[2*i+1]=-buf[2*i];
              }
              slow.queue.push(buf); slow.queued+=n;
              worklet.port.onmessage({data:buf});
            }
            feed(cushion);
            const a=new Float32Array(128), b=new Float32Array(128);
            for (let q=0; q<3200; q++) {
              feed(supplied);
              readStereoQueue(slow,a,b);
              worklet.process([], [[x,y]]);
              for(let i=0;i<128;i++) {
                if (a[i]!==x[i] || b[i]!==y[i]) return false;
                if (a[i]!==-b[i] || Math.abs(a[i]-last)>0.15) return false;
                if (last<=0 && a[i]>0) crossings++;
                last=a[i];
              }
            }
            if (slow.underruns || !slow.queued || (slow.stretched>0)!==(supplied<128) ||
                Math.abs(crossings*hz/(3200*128)-440)>6) return false;
            worklet.port.onmessage({data:'flush'});
            worklet.process([], [[x,y]]);
            if (worklet.repeatLeft || worklet.blendLeft || x.some(Boolean) || y.some(Boolean)) return false;
            for (let q=0;q<1000 && slow.queued;q++) readStereoQueue(slow,a,b);
            if (slow.queued || slow.repeatLeft || slow.blendLeft) return false;
          }
          return equal && peak===0.75 && maxStep<=0.75/fade+1e-6 && sink.underruns===2 &&
            fallback.underruns===2 && continuous && adaptive.underruns===0;
        })()`);
        check(result, 'audio: smooth restart and continuous stereo across block boundaries at ' + rate + ' Hz');
      }
    }
    if (want('trackpad') && browser === 'chrome') {
      await loadPage(cdp, base, '', {});
      const center = (id) => cdp.ev(`(() => {
        const el = document.getElementById('${id}'); el.scrollIntoView({block:'center'});
        const r = el.getBoundingClientRect(); return {x:r.x+r.width/2,y:r.y+r.height/2};
      })()`);
      const mouse = (type, pos, button = 'none', buttons = 0) =>
        cdp.send('Input.dispatchMouseEvent', {type, ...pos, button, buttons, clickCount:1});
      const click = async (pos, button = 'left') => {
        await mouse('mousePressed', pos, button, button === 'left' ? 1 : 2);
        await mouse('mouseReleased', pos, button);
      };
      await cdp.send('Page.bringToFront');
      await click(await center('btnMouseCapture'));
      await sleep(200);
      check(await cdp.ev("document.pointerLockElement === canvasEl && captureBtn.getAttribute('aria-pressed') === 'true'"),
            'capture button locks the Atari pointer and reports ownership');
      await cdp.ev('document.exitPointerLock()');
      await sleep(200);
      check(await cdp.ev("!document.pointerLockElement && captureBtn.getAttribute('aria-pressed') === 'false'"),
            'browser release restores the capture button');
      await cdp.ev("document.getElementById('more').open=true");
      await click(await center('btnTrackpad'));
      await cdp.ev(`(() => {
        window.__mouseInputs = [];
        const call = Module.ccall.bind(Module);
        Module.ccall = (name, ret, types, args) => {
          if (['neost_touch_mouse','neost_touch_tap'].includes(name)) __mouseInputs.push([name,...args]);
          return call(name, ret, types, args);
        };
      })()`);
      const start = await center('canvas');
      const end = {x:start.x+24, y:start.y+12};
      await mouse('mousePressed', start, 'left', 1);
      await mouse('mouseMoved', end, 'none', 1);
      await mouse('mouseReleased', end, 'left');
      await mouse('mouseMoved', start);
      await click(start);
      await sleep(150);
      await click(start, 'right');
      check(await cdp.ev(`!document.pointerLockElement && __mouseInputs.length === 3 &&
        __mouseInputs[0][0] === 'neost_touch_mouse' && __mouseInputs[0][1] > 0 && __mouseInputs[0][2] > 0 &&
        __mouseInputs[1].join() === 'neost_touch_tap,0' && __mouseInputs[2].join() === 'neost_touch_tap,1'`),
            'trackpad drag moves only while held, stationary clicks send left and right');
      await click(await center('btnTrackpad'));
    }
    if (want('touch') && browser === 'firefox') {
      // Firefox : pas d'événements tactiles pilotables ici. Le profil déclare un pointeur
      // grossier (ui.primaryPointerCapabilities, cf. launchFirefox) : disposition du
      // téléphone, page normale et repli immersif, portrait et paysage, avec captures.
      console.log('[web-jspi] touch: Firefox, layout only (touch input needs CDP, Chrome only)');
      const shots = argValue('--shots', '');
      if (shots) fs.mkdirSync(shots, { recursive: true });
      const view = async (w, h) => {
        await cdp.send('browsingContext.setViewport', { context: cdp.ctx, viewport: { width: w, height: h }, devicePixelRatio: 2 });
        await sleep(700);
      };
      const shoot = async (name) => {
        if (!shots) return;
        const r = await cdp.send('browsingContext.captureScreenshot', { context: cdp.ctx });
        if (r.result?.data) fs.writeFileSync(path.join(shots, 'firefox-' + name + '.png'), Buffer.from(r.result.data, 'base64'));
      };
      const lay = async (what) => {
        const r = await cdp.ev(TOUCH_LAYOUT);
        console.log(`[web-jspi] touch layout ${what}: picture ${r.img.join('x')}${r.keys ? ', smallest key ' + r.keys.slice(0, 2).join('x') : ''}` +
                    `${r.layout ? ', ' + r.layout : ''}${r.fails.length ? ' — ' + r.fails.join('; ') : ''}`);
        check(r.fails.length === 0, `Firefox layout ${what}: nothing on the picture, in the window, no overlap`);
      };
      await view(360, 740);
      await loadPage(cdp, base, '?machine=ste', {});
      await sleep(4000);
      check(await cdp.ev("document.documentElement.classList.contains('touch')"), 'Firefox: coarse pointer seen by the page');
      for (const m of ['mouse', 'joy', 'kbd']) {
        await cdp.ev(`(document.querySelector('#modeSel [data-mode="${m}"]').click(), 1)`);
        for (const [w, h] of [[360, 740], [740, 360]]) {
          await view(w, h); await cdp.ev('(window.scrollTo(0, 0), 1)');
          await lay(`page ${w}x${h} ${m}`); await shoot(`page-${w}x${h}-${m}`);
        }
      }
      await cdp.ev(`(() => { const b = document.getElementById('bezel');
        b.requestFullscreen = undefined; b.webkitRequestFullscreen = undefined; b.mozRequestFullScreen = undefined;
        document.getElementById('fsEnter').click(); return 1; })()`);
      for (const m of ['mouse', 'joy', 'kbd']) {
        await cdp.ev(`(document.querySelector('#modeSel [data-mode="${m}"]').click(), 1)`);
        for (const [w, h] of [[412, 915], [915, 412], [412, 915]]) {
          await view(w, h);
          await lay(`immersive ${w}x${h} ${m}`); await shoot(`fs-${w}x${h}-${m}`);
        }
      }
      await cdp.ev("(document.getElementById('fsExit').click(), 1)");
    } else if (want('touch') && browser !== 'chrome') {
      console.log('[web-jspi] touch: SKIP (needs CDP Input.dispatchTouchEvent, Chrome only)');
    } else if (want('touch')) {
      // Commandes tactiles (web/shell.html) : de vrais événements tactiles (CDP), et les
      // appels de la page au cœur relevés par enveloppe des exports (ccall les résout à
      // l'appel). Puis un effet de bout en bout : le curseur GEM amené sur la barre de
      // menus ouvre un menu d'EmuTOS, visible à la capture.
      await loadPage(cdp, base, '?machine=ste', {});
      await sleep(2500);
      await cdp.ev(`(() => {
        window.__tc = [];
        ['neost_touch_mouse', 'neost_touch_tap', 'neost_touch_buttons', 'neost_set_touch_joystick',
         'neost_key_event'].forEach((n) => {
          const f = Module['_' + n];
          Module['_' + n] = (...a) => { const r = f(...a); __tc.push([n, ...a, r]); return r; };
        });
        window.__lit = [];
        const c = window.neostOnScreenshot;
        // Plus longue suite de pixels blancs sur une ligne, sous la barre de menus (lignes ST
        // 10-19 à la taille d'affichage) : le fond du bureau est tramé, seul le cadre du menu
        // déroulé « Desk » d'EmuTOS y pose une longue suite blanche.
        window.neostOnScreenshot = (px, w, h) => {
          let best = 0;
          for (let y = 20; y < 40; y++) for (let x = 0, run = 0; x < w; x++) {
            const i = (y * w + x) * 4;
            run = px[i] + px[i + 1] + px[i + 2] > 600 ? run + 1 : 0;
            if (run > best) best = run; }
          __lit.push(best); };
        return 1; })()`);
      const calls = async (name) => cdp.ev(`__tc.filter((c) => c[0] === '${name}').map((c) => c.slice(1))`);
      const keyTrace = async () => (await calls('neost_key_event'))
        .map((c) => `${c[0].toString(16)}${c[1] ? '+' : '-'}`).join(' ');
      const clear = () => cdp.ev('(__tc.length = 0, 1)');
      const touch = (type, pts) => cdp.send('Input.dispatchTouchEvent',
        { type, touchPoints: pts.map(([x, y], i) => ({ x, y, id: i + 1 })) });
      // Le pupitre est sous l'image (page normale) : l'amener dans la fenêtre avant de toucher.
      const rect = (id) => cdp.ev(`(() => { const el = document.getElementById('${id}');
        el.scrollIntoView({block: 'nearest'}); const r = el.getBoundingClientRect();
        return [r.left, r.top, r.width, r.height]; })()`);
      const shotLit = async () => {
        const n = await cdp.ev('__lit.length');
        await cdp.ev("Module.ccall('neost_screenshot', null, [], [])");
        const t0 = Date.now();
        while ((await cdp.ev('__lit.length')) === n) {
          if (Date.now() - t0 > 10000) throw new Error('touch: no screenshot delivered within 10 s');
          await sleep(20);
        }
        return cdp.ev('__lit[__lit.length - 1]');
      };

      await cdp.ev("document.getElementById('btnTouchMouse').click()");
      const [cl, ct, cw, chh] = await rect('canvas');
      const cx = cl + cw / 2, cy = ct + chh / 2;
      await clear();
      await touch('touchStart', [[cx, cy]]);
      for (let i = 1; i <= 10; i++) await touch('touchMove', [[cx + i * 20, cy]]);
      await touch('touchEnd', []);
      const mv = await calls('neost_touch_mouse');
      const sx = mv.reduce((s, c) => s + c[0], 0), sy = mv.reduce((s, c) => s + c[1], 0);
      const want200 = 200 * 900 / cw;
      console.log(`[web-jspi] touch: drag 200 px on a ${cw.toFixed(0)} px canvas -> ` +
                  `${mv.length} moves, dx ${sx}, dy ${sy} (expected ${want200.toFixed(1)})`);
      check(Math.abs(sx - want200) <= 1 && sy === 0 && (await calls('neost_touch_tap')).length === 0,
            'touch mouse: drag = relative move at the APK scale, no click');
      await clear();
      await touch('touchStart', [[cx, cy]]);
      await touch('touchEnd', []);
      await sleep(200);                              // le maintien de 4 trames s'écoule
      await touch('touchStart', [[cx, cy], [cx + 60, cy]]);
      await touch('touchEnd', []);
      const taps = await calls('neost_touch_tap');
      console.log(`[web-jspi] touch: taps ${JSON.stringify(taps)}`);
      check(taps.length === 2 && taps[0][0] === 0 && taps[0][1] === 1 && taps[1][0] === 1 && taps[1][1] === 1,
            'touch mouse: tap = left click, two-finger tap = right click');
      // Bout en bout : le curseur part en haut à gauche (barre de menus d'EmuTOS). Le bureau
      // n'est là qu'après l'écran d'accueil d'EmuTOS, immobile plusieurs secondes : on attend
      // que l'image CHANGE (le bureau remplace l'accueil), puis qu'elle se stabilise.
      const welcome = await shotLit();
      let before = welcome;
      for (let i = 0, same = 0; i < 60 && (before === welcome || same < 3); i++) {
        await sleep(500);
        const lit = await shotLit();
        same = lit === before ? same + 1 : 0;
        before = lit;
      }
      await touch('touchStart', [[cx, cy]]);
      for (let i = 1; i <= 40; i++) await touch('touchMove', [[cx - i * 8, cy - i * 6]]);
      await touch('touchEnd', []);
      await touch('touchStart', [[cx, cy]]);
      for (let i = 1; i <= 6; i++) await touch('touchMove', [[cx + i * 5, cy]]);   // sur « Desk »
      await touch('touchEnd', []);
      await sleep(600);
      const after = await shotLit();
      console.log(`[web-jspi] touch: longest white run under the menu bar: before ${before} px, after the drag ${after} px`);
      check(before < 100 && after >= 150, 'touch mouse end to end: GEM cursor reaches the menu bar, a menu drops');

      await cdp.ev("document.getElementById('btnTouchJoy').click()");
      const [pl, pt, pw] = await rect('joyPad');
      const pcx = pl + pw / 2, pcy = pt + pw / 2, r = pw / 2 * 0.8;
      await clear();
      await touch('touchStart', [[pcx + r, pcy]]);
      await touch('touchMove', [[pcx + r * 0.7, pcy + r * 0.7]]);
      await touch('touchMove', [[pcx, pcy - r]]);
      await touch('touchMove', [[pcx - r * 0.7, pcy - r * 0.7]]);
      await touch('touchMove', [[pcx + 2, pcy]]);
      await touch('touchEnd', []);
      const [fl, ft, fw, fh] = await rect('joyFire');
      await touch('touchStart', [[fl + fw / 2, ft + fh / 2]]);
      await touch('touchEnd', []);
      await cdp.ev("(() => { const s = document.getElementById('joyPortSel'); s.value = '0'; " +
                   "s.dispatchEvent(new Event('change')); return 1; })()");
      await touch('touchStart', [[pcx - r, pcy]]);
      await touch('touchEnd', []);
      const joy = (await calls('neost_set_touch_joystick')).map((c) => `${c[0].toString(16)}@${c[1]}`);
      console.log(`[web-jspi] touch: joystick ${joy.join(' ')}`);
      check(joy.join(' ') === '8@1 a@1 1@1 5@1 0@1 80@1 0@1 0@0 4@0 0@0',   // 0@0 : état renvoyé au changement de port
            'touch joystick: eight sectors, dead zone, FIRE, port from the Joystick box');

      await cdp.ev("document.getElementById('btnKbd').click()");
      // Touche de la disposition affichée (le clavier complet et les deux couches du clavier
      // compact portent les mêmes scancodes).
      const keyRect = (sc) => cdp.ev(`(() => { const b = [...document.querySelectorAll('#kbdOverlay button')]
        .find((x) => +x.dataset.sc === ${sc} && getComputedStyle(x.closest('.kset')).display !== 'none');
        document.getElementById('kbdOverlay').scrollIntoView({block: 'nearest'});
        const r = b.getBoundingClientRect();
        return [r.left + r.width / 2, r.top + r.height / 2, b.textContent, getComputedStyle(b).display]; })()`);
      await clear();
      const sh = await keyRect(0x2A), a = await keyRect(0x1E), iso = await keyRect(0x60);
      await touch('touchStart', [[sh[0], sh[1]]]); await touch('touchEnd', []);
      await touch('touchStart', [[a[0], a[1]]]); await touch('touchEnd', []);
      const ks = await keyTrace();
      console.log(`[web-jspi] touch: keys ${ks}; label of $1E "${a[2]}", ISO key ${iso[3]}`);
      check(ks === '2a+ 1e+ 1e- 2a-' && a[2] === 'A' && iso[3] === 'none',
            'ST keyboard: sticky Shift released after the next key; US TOS labels, no ISO key');
      await clear();
      await touch('touchStart', [[a[0], a[1]]]);
      await cdp.ev('neostSetKbd(false)');
      const onClose = await keyTrace();
      await touch('touchEnd', []);
      check(onClose === '1e+ 1e-' && await keyTrace() === onClose,
            'closing the keyboard releases the held key immediately and exactly once');
      // Deux touches au même code (⏎ des deux couches du clavier compact, Return du clavier
      // complet) : chaque doigt compte, la touche n'est relâchée qu'au départ du dernier.
      await cdp.ev('neostSetKbd(true)');
      await clear();
      const twoReturns = await cdp.ev(`(() => {
        const bs = [...document.querySelectorAll('#kbdOverlay button')].filter((b) => +b.dataset.sc === 0x1C);
        const ev = (b, type, id) => b.dispatchEvent(new PointerEvent(type, { pointerId: id, bubbles: true, cancelable: true }));
        ev(bs[0], 'pointerdown', 41); ev(bs[1], 'pointerdown', 42); ev(bs[0], 'pointerup', 41);
        const afterFirst = __tc.filter((c) => c[0] === 'neost_key_event').length;
        ev(bs[1], 'pointerup', 42);
        return [bs.length, afterFirst]; })()`);
      const returns = await keyTrace();
      console.log(`[web-jspi] touch: two Return keys ${returns} (${twoReturns[0]} keys, ${twoReturns[1]} call(s) after the first release)`);
      check(twoReturns[0] >= 2 && twoReturns[1] === 1 && returns === '1c+ 1c-',
            'ST keyboard: two keys with one code are released when the last finger leaves');
      await cdp.ev('neostSetKbd(false)');
      await cdp.ev('neostSetTouchJoy(true)');        // un seul mode : le joystick remplace le clavier
      const [sl, st, sw, shgt] = await rect('joySpace');
      await clear();
      await touch('touchStart', [[sl + sw / 2, st + shgt / 2]]);
      await cdp.ev('neostSetTouchJoy(false)');
      const onJoyClose = await keyTrace();
      await touch('touchEnd', []);
      check(onJoyClose === '39+ 39-' && await keyTrace() === onJoyClose,
            'closing the joystick releases its held Space key immediately and exactly once');
      await cdp.ev('neostSetKbd(true)');
      await clear();
      await touch('touchStart', [[sh[0], sh[1]]]); await touch('touchEnd', []);
      await cdp.ev("window.dispatchEvent(new Event('blur'))");
      check(await keyTrace() === '2a+ 2a-',
            'losing window focus releases the sticky Shift key');
      // Un seul mode à la fois (2026-12-16) : clavier et joystick ne sont plus ouverts
      // ensemble. Passer du clavier au joystick relâche l'Espace tenu sur le clavier, une fois.
      const space = await keyRect(0x39);
      await clear();
      await touch('touchStart', [[space[0], space[1]]]);
      await cdp.ev('neostSetTouchJoy(true)');
      const switched = await keyTrace();
      const oneMode = await cdp.ev(`[...document.querySelectorAll('.panel.open')].map((p) => p.id).join() === 'joyOverlay' &&
        [...document.querySelectorAll('#modeSel button[aria-pressed="true"]')].map((b) => b.dataset.mode).join() === 'joy'`);
      await touch('touchEnd', []);
      check(switched === '39+ 39-' && await keyTrace() === switched && oneMode,
            'one mode at a time: opening the joystick closes the keyboard and releases its Space');
      await loadTos(cdp, '/roms/etos256fr.img');
      await cdp.ev("neostKbdRelabel()");             // ce que fait callLoadTos sur la page
      const fr = [await keyRect(0x10), await keyRect(0x1E), await keyRect(0x60)];
      console.log(`[web-jspi] touch: French TOS: $10 "${fr[0][2]}", $1E "${fr[1][2]}", ISO ${fr[2][3]}`);
      check(fr[0][2] === 'A' && fr[1][2] === 'Q' && fr[2][3] !== 'none',
            'ST keyboard: AZERTY labels and ISO key under a French TOS');

      await cdp.send('Emulation.setTouchEmulationEnabled', {enabled:true, maxTouchPoints:5});
      await loadPage(cdp, base, '?machine=ste', {});
      // Plein écran sans API (Safari sur iPhone) : repli immersif, barre flottante, sortie.
      const imm = await cdp.ev(`(() => {
        const b = document.getElementById('bezel');
        b.requestFullscreen = undefined; b.webkitRequestFullscreen = undefined;
        document.getElementById('btnFullscreen').click();
        const r = b.getBoundingClientRect();
        const on = [b.classList.contains('immersive'), getComputedStyle(document.getElementById('fsBar')).display,
                    Math.round(r.width) === innerWidth && Math.round(r.height) === innerHeight];
        document.getElementById('fsExit').click();
        return on.concat([b.classList.contains('immersive')]); })()`);
      console.log(`[web-jspi] touch: immersive fallback ${JSON.stringify(imm)}`);
      check(imm[0] === true && imm[1] === 'flex' && imm[2] === true && imm[3] === false,
            'full screen without the API: immersive fallback covers the window, ✕ leaves');

      // --- Disposition sur téléphone (2026-12-16) ------------------------------------
      // Écran tactile émulé à la taille d'un téléphone. Pour chaque mode, en page normale
      // puis en plein écran (vrai plein écran en 360×740, repli immersif en 412×915), passage
      // portrait → paysage → portrait sans recharger. À chaque étape, par rectangles : rien
      // ne recouvre l'image RÉELLEMENT affichée (object-fit: contain), les commandes sont dans
      // la fenêtre, ne se recouvrent pas et mesurent 44 px ou plus (touches : 28 px de large,
      // 44 de haut sur le clavier compact), un seul mode actif, logo visible en plein écran.
      const shots = argValue('--shots', '');
      if (shots) fs.mkdirSync(shots, { recursive: true });
      const shoot = async (name) => {
        if (!shots) return;
        await sleep(150);
        const r = await cdp.send('Page.captureScreenshot', { format: 'png' });
        if (r.result?.data) fs.writeFileSync(path.join(shots, name + '.png'), Buffer.from(r.result.data, 'base64'));
      };
      const metrics = async (w, h) => {
        await cdp.send('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 2, mobile: true,
          screenOrientation: w > h ? { type: 'landscapePrimary', angle: 90 } : { type: 'portraitPrimary', angle: 0 } });
        await sleep(600);                              // resize, puis recalcul différé de la page
      };
      const layoutCheck = async (what) => {
        const r = await cdp.ev(TOUCH_LAYOUT);
        console.log(`[web-jspi] touch layout ${what}: picture ${r.img.join('x')}${r.keys ? ', smallest key ' + r.keys.slice(0, 2).join('x') : ''}` +
                    `${r.layout ? ', ' + r.layout : ''}${r.fails.length ? ' — ' + r.fails.join('; ') : ''}`);
        check(r.fails.length === 0, `layout ${what}: nothing on the picture, in the window, no overlap`);
        return r;
      };
      const MODES = [['mouse', 'Mouse'], ['joy', 'Joystick'], ['kbd', 'Keyboard']];
      await metrics(360, 740);
      await cdp.send('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 5 });
      await loadPage(cdp, base, '?machine=ste', {});
      await sleep(4000);                               // bureau d'EmuTOS, pour les captures
      await cdp.ev(`(() => { window.__tc = [];
        ['neost_touch_mouse', 'neost_touch_tap', 'neost_touch_buttons', 'neost_set_touch_joystick',
         'neost_key_event'].forEach((n) => {
          const f = Module['_' + n];
          Module['_' + n] = (...a) => { const r = f(...a); __tc.push([n, ...a, r]); return r; };
        }); return 1; })()`);
      check(await cdp.ev("document.documentElement.classList.contains('touch') && " +
                         "[...document.querySelectorAll('#modeSel button[aria-pressed=\"true\"]')].map((b) => b.dataset.mode).join() === 'mouse'"),
            'phone: touch mouse is the default mode');
      for (const [w, h] of [[360, 740], [412, 915], [740, 360]]) {
        await metrics(w, h);
        for (const [m, label] of MODES) {
          await cdp.ev(`document.querySelector('#modeSel [data-mode="${m}"]').click()`);
          await sleep(200);
          await cdp.ev('window.scrollTo(0, 0)');
          await layoutCheck(`page ${w}x${h} ${label}`);
          await shoot(`page-${w}x${h}-${m}`);
        }
      }
      // Clavier compact sur un téléphone étroit (320 et 344 px) : 10 colonnes, touches de
      // 28 px de large et 44 de haut au moins, dans la fenêtre, sur les deux couches.
      const compactKeys = async (what) => {
        for (const l2 of [false, true]) {
          await cdp.ev(`(document.getElementById('kbdOverlay').classList.toggle('l2', ${l2}), 1)`);
          await sleep(150);
          const r = await layoutCheck(`${what} compact keyboard, layer ${l2 ? 2 : 1}`);
          check(!!r.keys && r.keys[2] === true, `${what}: the compact keyboard is shown`);
        }
        await cdp.ev("(document.getElementById('kbdOverlay').classList.remove('l2'), 1)");
      };
      for (const [w, h] of [[320, 568], [344, 640]]) {
        await metrics(w, h);
        await cdp.ev(`document.querySelector('#modeSel [data-mode="kbd"]').click()`);
        await cdp.ev('window.scrollTo(0, 0)');
        await compactKeys(`page ${w}x${h}`);
        await shoot(`page-${w}x${h}-kbd`);
      }
      // Plein écran, portrait → paysage → portrait, dans chaque mode.
      const fsPairs = [[360, 740, true], [412, 915, false]];
      const areas = {};
      for (const [w, h, real] of fsPairs) {
        await metrics(w, h);
        await cdp.ev('window.scrollTo(0, 0)');
        if (real) {
          await cdp.send('Page.bringToFront');           // sans lui, le plein écran est refusé
          await cdp.send('Runtime.evaluate', { expression: "document.getElementById('fsEnter').click()", userGesture: true });
          await sleep(800);
          check(await cdp.ev('!!document.fullscreenElement'), `full screen ${w}x${h}: entered from the mode bar`);
        } else {
          await cdp.ev(`(() => { const b = document.getElementById('bezel');
            b.requestFullscreen = undefined; b.webkitRequestFullscreen = undefined;
            document.getElementById('fsEnter').click(); return 1; })()`);
          await sleep(400);
          check(await cdp.ev("document.getElementById('bezel').classList.contains('immersive')"),
                `full screen ${w}x${h}: immersive fallback without the API`);
        }
        for (const [m, label] of MODES) {
          await cdp.ev(`document.querySelector('#modeSel [data-mode="${m}"]').click()`);
          for (const [vw, vh] of [[w, h], [h, w], [w, h]]) {
            await metrics(vw, vh);
            const r = await layoutCheck(`${real ? 'full screen' : 'immersive'} ${vw}x${vh} ${label}`);
            areas[`${vw}x${vh} ${m}`] = r.img[0] * r.img[1];
            await shoot(`fs-${vw}x${vh}-${m}`);
          }
          check(await cdp.ev(`document.querySelector('#modeSel [aria-pressed="true"]').dataset.mode === '${m}' && ` +
                             (real ? '!!document.fullscreenElement' : "document.getElementById('bezel').classList.contains('immersive')")),
                `full screen ${w}x${h} ${label}: mode and full screen kept across rotations`);
        }
        console.log(`[web-jspi] touch: picture area portrait/landscape ${w}x${h}: ` +
                    MODES.map(([m]) => `${m} ${areas[`${w}x${h} ${m}`]}/${areas[`${h}x${w} ${m}`]}`).join(', '));
        check(MODES.every(([m]) => areas[`${h}x${w} ${m}`] > areas[`${w}x${h} ${m}`] || m === 'kbd'),
              `full screen ${w}x${h}: the picture is larger in landscape (mouse, joystick)`);
        // Auto zoom coupé : le cadre s'élargit aux bordures du ST (une démo y dessine), la
        // disposition suit le nouveau rectangle affiché.
        await cdp.ev(`document.querySelector('#modeSel [data-mode="mouse"]').click()`);
        const size0 = await cdp.ev("Module.canvas.width + 'x' + Module.canvas.height");
        await cdp.ev("document.getElementById('btnZoom').click()");
        let size1 = size0;
        for (let i = 0; i < 40 && size1 === size0; i++) { await sleep(100); size1 = await cdp.ev("Module.canvas.width + 'x' + Module.canvas.height"); }
        console.log(`[web-jspi] touch: auto zoom off ${size0} -> ${size1}`);
        check(size1 !== size0, `full screen ${w}x${h}: auto zoom off changes the frame`);
        for (const [vw, vh] of [[w, h], [h, w], [w, h]]) {
          await metrics(vw, vh);
          await layoutCheck(`${real ? 'full screen' : 'immersive'} ${vw}x${vh} Mouse, auto zoom off`);
          if (vw > vh) await shoot(`fs-${vw}x${vh}-mouse-zoomoff`);
        }
        await cdp.ev("document.getElementById('btnZoom').click()");
        await cdp.ev("document.getElementById('fsExit').click()");
        await sleep(500);
        check(await cdp.ev("!document.fullscreenElement && !document.getElementById('bezel').classList.contains('immersive') && " +
                           "!document.documentElement.classList.contains('fs-ui')"), `full screen ${w}x${h}: ✕ leaves cleanly`);
      }

      // Joystick en plein écran : direction + FIRE + 2 ensemble, relâchements indépendants,
      // tout relâché au changement de mode, de port, d'orientation et à la perte de focus ;
      // SPACE indépendant. Le bouton 2 envoie le bouton gauche (port 1) ou droit (port 0).
      await metrics(360, 740);
      await cdp.ev("(() => { const s = document.getElementById('joyPortSel'); s.value = '1'; s.dispatchEvent(new Event('change')); return 1; })()");
      await cdp.ev("document.getElementById('fsEnter').click()");    // repli immersif (API retirée plus haut)
      await cdp.ev(`document.querySelector('#modeSel [data-mode="joy"]').click()`);
      await sleep(400);
      const ctr = async (id) => { const [l, t, w2, h2] = await cdp.ev(`(() => { const r = document.getElementById('${id}').getBoundingClientRect();
        return [r.left, r.top, r.width, r.height]; })()`); return [l + w2 / 2, t + h2 / 2, w2 / 2]; };
      const pts = (list) => list.map(([x, y, id]) => ({ x, y, id }));
      const tev = (type, list) => cdp.send('Input.dispatchTouchEvent', { type, touchPoints: pts(list) });
      const joyCalls = async () => (await calls('neost_set_touch_joystick')).map((c) => `${c[0].toString(16)}@${c[1]}`).join(' ');
      const btnCalls = async () => (await calls('neost_touch_buttons')).map((c) => `${c[0]}${c[1]}`).join(' ');
      for (const [vw, vh] of [[360, 740], [740, 360]]) {
        await metrics(vw, vh);
        const pad = await ctr('joyPad'), fire = await ctr('joyFire'), two = await ctr('joy2');
        const P = [pad[0] + pad[2] * 0.7, pad[1], 1], F = [fire[0], fire[1], 2], T = [two[0], two[1], 3];
        await clear();
        await tev('touchStart', [P]);
        await tev('touchStart', [P, F]);
        await tev('touchStart', [P, F, T]);
        const all3 = [await joyCalls(), await btnCalls()];
        await tev('touchEnd', [F]);                    // FIRE relâché, 2 et la direction tenus
                                                       // (touchEnd avec des points : ceux-là seuls)
        const noFire = [await joyCalls(), await btnCalls()];
        await tev('touchEnd', [P]);                    // direction relâchée
        await tev('touchEnd', []);
        const end = [await joyCalls(), await btnCalls()];
        console.log(`[web-jspi] touch: ${vw}x${vh} joystick ${end[0]} / buttons ${end[1]}`);
        check(all3[0] === '8@1 88@1' && all3[1] === '10' && noFire[0] === '8@1 88@1 8@1' && noFire[1] === '10' &&
              end[0] === '8@1 88@1 8@1 0@1' && end[1] === '10 00',
              `joystick ${vw}x${vh}: right + FIRE + 2 together (2 = left button on port 1), released one by one`);
        // Pouce posé entre FIRE et 2 : les deux.
        await clear();
        const mid = [(fire[0] * two[2] + two[0] * fire[2]) / (fire[2] + two[2]), (fire[1] * two[2] + two[1] * fire[2]) / (fire[2] + two[2]), 4];
        await tev('touchStart', [mid]); await tev('touchEnd', []);
        check(await joyCalls() === '80@1 0@1' && await btnCalls() === '10 00',
              `joystick ${vw}x${vh}: a thumb between FIRE and 2 presses both`);
        // Doigt posé hors du pavé : recentré sous le pouce (pas de direction au contact).
        const zone = await cdp.ev(`(() => { const r = document.getElementById('joyZone').getBoundingClientRect(),
          p = document.getElementById('joyPad').getBoundingClientRect();
          return [r.left + 8 + 30, r.bottom - 8 - 30, p.left, p.top]; })()`);
        await clear();
        await tev('touchStart', [[zone[0], zone[1], 5]]);
        const moved = await cdp.ev(`(() => { const p = document.getElementById('joyPad').getBoundingClientRect();
          return Math.abs(p.left - ${zone[2]}) + Math.abs(p.top - ${zone[3]}) > 4; })()`);
        await tev('touchMove', [[zone[0], zone[1] - 40, 5]]);
        await tev('touchEnd', []);
        check(moved && await joyCalls() === '1@1 0@1', `joystick ${vw}x${vh}: a thumb outside the pad recentres it, then up`);
      }
      const holdAll = async () => {
        const pad = await ctr('joyPad'), fire = await ctr('joyFire'), two = await ctr('joy2');
        await tev('touchStart', [[pad[0], pad[1] - pad[2] * 0.7, 1], [fire[0], fire[1], 2], [two[0], two[1], 3]]);
      };
      await clear(); await holdAll();
      await cdp.ev("window.dispatchEvent(new Event('blur'))");
      const afterBlur = [await joyCalls(), await btnCalls()];
      await tev('touchEnd', []);
      check(afterBlur[0] === '1@1 81@1 0@1' && afterBlur[1] === '10 00', 'joystick: losing focus releases direction, FIRE and 2');
      await clear(); await holdAll();
      await cdp.ev("(() => { const s = document.getElementById('joyPortSel'); s.value = '0'; s.dispatchEvent(new Event('change')); return 1; })()");
      const afterPort = [await joyCalls(), await btnCalls()];
      await tev('touchEnd', []);
      const two0 = await ctr('joy2');
      await clear();
      await tev('touchStart', [[two0[0], two0[1], 1]]); await tev('touchEnd', []);
      const twoPort0 = await btnCalls();
      console.log(`[web-jspi] touch: port change ${afterPort.join(' / ')}; 2 on port 0: ${twoPort0}`);
      check(afterPort[0] === '1@1 81@1 0@0' && afterPort[1] === '10 00' && twoPort0 === '01 00',
            'joystick: a port change releases everything; on port 0, 2 is the right button');
      await cdp.ev("(() => { const s = document.getElementById('joyPortSel'); s.value = '1'; s.dispatchEvent(new Event('change')); return 1; })()");
      await clear(); await holdAll();
      await cdp.ev(`document.querySelector('#modeSel [data-mode="mouse"]').click()`);
      const afterMode = [await joyCalls(), await btnCalls()];
      await tev('touchEnd', []);
      check(afterMode[0] === '1@1 81@1 0@1' && afterMode[1] === '10 00', 'joystick: switching to Mouse releases everything');
      await cdp.ev(`document.querySelector('#modeSel [data-mode="joy"]').click()`);
      await clear(); await holdAll();
      await metrics(360, 740);                         // paysage (boucle ci-dessus) → portrait
      const afterRot = [await joyCalls(), await btnCalls()];
      await tev('touchEnd', []);
      console.log(`[web-jspi] touch: turning the phone: ${afterRot.join(' / ')}`);
      check(afterRot[0] === '1@1 81@1 0@1' && afterRot[1] === '10 00', 'joystick: turning the phone releases everything');
      const sp = await ctr('joySpace'), fi = await ctr('joyFire');
      await clear();
      await tev('touchStart', [[sp[0], sp[1], 1]]);
      await tev('touchStart', [[sp[0], sp[1], 1], [fi[0], fi[1], 2]]);
      await tev('touchEnd', [[fi[0], fi[1], 2]]);
      const spaceHeld = await keyTrace();
      await tev('touchEnd', []);
      check(spaceHeld === '39+' && await keyTrace() === '39+ 39-' && await joyCalls() === '80@1 0@1',
            'joystick: SPACE is held on its own while FIRE comes and goes');
      // Souris en plein écran, paysage puis portrait : glisser sur l'image et sur le pavé.
      await cdp.ev(`document.querySelector('#modeSel [data-mode="mouse"]').click()`);
      for (const [vw, vh, el] of [[740, 360, 'canvas'], [360, 740, 'mousePad']]) {
        await metrics(vw, vh);
        const c = await ctr(el);
        await clear();
        await tev('touchStart', [[c[0], c[1], 1]]);
        for (let i = 1; i <= 5; i++) await tev('touchMove', [[c[0] + i * 6, c[1], 1]]);
        await tev('touchEnd', []);
        const mv = await calls('neost_touch_mouse');
        check(mv.reduce((s, x) => s + x[0], 0) > 0 && mv.every((x) => x[1] === 0) && (await calls('neost_touch_tap')).length === 0,
              `touch mouse ${vw}x${vh}: dragging right on the ${el} moves right`);
      }
      const L = await ctr('mouseL'), Rr = await ctr('mouseR');
      await clear();
      await tev('touchStart', [[L[0], L[1], 1]]);
      await tev('touchStart', [[L[0], L[1], 1], [Rr[0], Rr[1], 2]]);
      await cdp.ev(`document.querySelector('#modeSel [data-mode="kbd"]').click()`);
      const lr = await btnCalls();
      await tev('touchEnd', []);
      console.log(`[web-jspi] touch: L and R: ${lr}`);
      check(lr === '10 11 01 00', 'touch mouse: L and R held together, released by a mode change');
      // Fenêtre quittée en tenant L (glisser GEM) : L relâché, comme le joystick et le clavier.
      await cdp.ev(`document.querySelector('#modeSel [data-mode="mouse"]').click()`);
      const L2 = await ctr('mouseL');
      await clear();
      await tev('touchStart', [[L2[0], L2[1], 1]]);
      await cdp.ev("window.dispatchEvent(new Event('blur'))");
      const lBlur = await btnCalls();
      await tev('touchEnd', []);
      check(lBlur === '10 00' && await btnCalls() === '10 00', 'touch mouse: losing focus releases a held L');
      // Paysage court (barres du navigateur) et encoche : le clavier ne monte pas sur les
      // modes, FIRE et 2 ne se chevauchent pas (TOUCH_LAYOUT).
      for (const [vw, vh, m] of [[740, 300, 'kbd'], [568, 320, 'kbd']]) {
        await metrics(vw, vh);
        await cdp.ev(`document.querySelector('#modeSel [data-mode="${m}"]').click()`);
        await sleep(200);
        await layoutCheck(`immersive ${vw}x${vh} short landscape ${m}`);
      }
      for (const [vw, vh] of [[320, 568], [344, 640]]) {
        await metrics(vw, vh);
        await cdp.ev(`document.querySelector('#modeSel [data-mode="kbd"]').click()`);
        await compactKeys(`immersive ${vw}x${vh}`);
      }
      const sa = await cdp.send('Emulation.setSafeAreaInsetsOverride', { insets: { top: 0, right: 48, bottom: 21, left: 48 } });
      if (sa.error) console.log(`[web-jspi]   safe-area layouts SKIP (${sa.error.message})`);
      else {
        for (const [vw, vh, ins] of [[740, 360, [0, 48, 21, 48]], [640, 360, [0, 48, 21, 48]], [320, 568, [48, 0, 34, 0]]]) {
          await cdp.send('Emulation.setSafeAreaInsetsOverride', { insets: { top: ins[0], right: ins[1], bottom: ins[2], left: ins[3] } });
          await metrics(vw, vh);
          for (const m of ['joy', 'kbd']) {
            await cdp.ev(`document.querySelector('#modeSel [data-mode="${m}"]').click()`);
            await sleep(200);
            if (m === 'kbd' && vw < vh) await compactKeys(`immersive ${vw}x${vh} safe area ${ins.join(',')}`);
            else await layoutCheck(`immersive ${vw}x${vh} safe area ${ins.join(',')} ${m}`);
          }
        }
        await cdp.send('Emulation.setSafeAreaInsetsOverride', { insets: {} });
      }
      // Texte agrandi par le navigateur : ✕ s'élargit, le logo se range à côté.
      await metrics(740, 360);
      await cdp.ev("(document.documentElement.style.fontSize = '150%', neostLayoutTouch(), 1)");
      await layoutCheck('immersive 740x360 text at 150%');
      await cdp.ev("(document.documentElement.style.fontSize = '', neostLayoutTouch(), 1)");
      await cdp.ev("document.getElementById('fsExit').click()");
      await cdp.send('Emulation.clearDeviceMetricsOverride');
      await cdp.send('Emulation.setTouchEmulationEnabled', {enabled:false});
    }

    if (want('fullscreen') && browser !== 'chrome') {
      console.log('[web-jspi] fullscreen: SKIP (requires a CDP user gesture)');
    } else if (want('fullscreen')) {
      await loadPage(cdp, base, '?machine=tt', {});
      const size = () => cdp.ev("Module.canvas.width + 'x' + Module.canvas.height");
      const waitFor = async (probe, expected, stable = 1) => {
        let matches = 0;
        const deadline = Date.now() + 30000;
        while (Date.now() < deadline) {
          matches = await probe() === expected ? matches + 1 : 0;
          if (matches >= stable) return true;
          await sleep(100);
        }
        return false;
      };
      check(await cdp.ev(String.raw`(() => {
        Module.FS.mkdir('/mode');
        Module.FS.writeFile('/mode/MODE.PRG', new Uint8Array(${JSON.stringify(resolutionProgram())}));
        return Module.ccall('neost_set_autostart', 'number', ['string'], ['C:\\MODE.PRG']) === 1 &&
               Module.ccall('neost_set_gemdos', 'number', ['string', 'number'], ['/mode', 0]) === 1;
      })()`), 'full screen: autostart the TT resolution probe');
      if (!await waitFor(size, '640x400', 4)) throw new Error('TT Low probe did not start');
      await cdp.send('Page.bringToFront');
      await cdp.send('Runtime.evaluate', {
        expression: "document.getElementById('btnFullscreen').click()", userGesture: true,
      });
      const native = "document.fullscreenElement === document.getElementById('bezel')";
      const immersive = "document.getElementById('bezel').classList.contains('immersive')";
      const active = "isFullscreen()";
      check(await waitFor(() => cdp.ev(`${native} && !${immersive} && document.pointerLockElement === Module.canvas`), true),
            'full screen: one click enters browser full screen and captures the mouse');
      check(await cdp.ev(`(() => { const r = document.getElementById('bezel').getBoundingClientRect();
              return Math.round(r.width) === innerWidth && Math.round(r.height) === innerHeight &&
                     getComputedStyle(document.getElementById('fsBar')).display === 'none' &&
                     getComputedStyle(document.getElementById('fsLeave')).display === 'none'; })()`),
            'full screen: the picture covers the window, touch bar and ✕ hidden while the mouse is captured');
      await pageShot('fullscreen-1-native');
      // La capture mesure la vue émulée indépendamment du canevas du navigateur.
      await cdp.ev("window.neostProbeSize = ''; window.neostOnScreenshot = (_, w, h) => { window.neostProbeSize = w + 'x' + h; }");
      const guestSize = () => cdp.ev("Module._neost_screenshot(); window.neostProbeSize");
      if (!await waitFor(guestSize, '640x480')) throw new Error('TT Medium probe did not switch modes');
      const fullscreenSize = await size();
      console.log('[web-jspi] fullscreen: canvas after TT Medium: ' + fullscreenSize);
      check(fullscreenSize === '640x480' && await cdp.ev(native),
            'full screen: canvas grows to 640x480 without leaving fullscreen');
      // Un geste clavier réel (CDP) doit suffire, même sans clic préalable.
      const chord = async (code, repeat = false) => {
        const key = { code, key: 'Enter', windowsVirtualKeyCode: 13, isKeypad: code === 'NumpadEnter' };
        await cdp.send('Input.dispatchKeyEvent', { type: 'rawKeyDown', modifiers: 1, ...key });
        if (repeat) await cdp.send('Input.dispatchKeyEvent', { type: 'rawKeyDown', modifiers: 1, autoRepeat: true, ...key });
        await cdp.send('Input.dispatchKeyEvent', { type: 'keyUp', ...key });
      };
      await cdp.ev("window.__enterSeen = []; ['keydown','keyup'].forEach(t => window.addEventListener(t, e => { if (e.key === 'Enter') __enterSeen.push(t); }, true)), 1");
      await chord('NumpadEnter');
      check(await waitFor(() => cdp.ev(`!${active} && !document.pointerLockElement`), true),
            'Alt+keypad Enter leaves full screen and releases the mouse');
      await chord('Enter', true);
      check(await waitFor(() => cdp.ev(native), true), 'Alt+Enter enters browser full screen once');
      check(await cdp.ev('__enterSeen.length') === 0, 'shortcut and release are consumed before GLFW');
      // Échap : un seul appui quitte le mode, souris capturée ou non, et n'atteint pas le ST.
      // Le témoin est posé APRÈS la page, en capture sur window comme le port GLFW : s'il ne
      // voit pas la touche, GLFW ne la voit pas non plus (aucune touche Échap tenue au ST).
      const escKey = { key: 'Escape', code: 'Escape', windowsVirtualKeyCode: 27, nativeVirtualKeyCode: 27 };
      const pressEsc = async () => {
        await cdp.send('Input.dispatchKeyEvent', { type: 'rawKeyDown', ...escKey });
        await cdp.send('Input.dispatchKeyEvent', { type: 'keyUp', ...escKey });
        await sleep(600);
      };
      await cdp.ev("window.__escSeen = []; ['keydown', 'keyup'].forEach((t) => window.addEventListener(t, (e) => { if (e.key === 'Escape') __escSeen.push(t); }, true)), 1");
      await pressEsc();
      const afterEsc = await cdp.ev(`[${active}, !!document.pointerLockElement, __escSeen.join(',')]`);
      console.log(`[web-jspi] fullscreen: Esc with the mouse captured -> ${JSON.stringify(afterEsc)}`);
      check(afterEsc[0] === false && afterEsc[1] === false,
            'full screen: one Esc releases the mouse and leaves full screen');
      check(await waitFor(size, '640x480'), 'full screen: windowed canvas keeps the current resolution');
      await pressEsc();
      check(await cdp.ev("__escSeen.join(',')") === 'keydown,keyup', 'full screen: outside it, Esc goes to the ST again');
      await cdp.send('Page.bringToFront');
      await cdp.ev("document.getElementById('bezel').requestFullscreen = () => Promise.reject(new Error('blocked')), 1");
      await chord('Enter');
      check(await waitFor(() => cdp.ev(immersive), true), 'full screen: CSS fallback on denied request');
      await chord('Enter');
      check(await waitFor(() => cdp.ev(`!${active} && !document.pointerLockElement`), true),
            'Alt+Enter also leaves the fallback');

      // Sans capture : Échap quitte aussi, sans rien transmettre au ST.
      await cdp.send('Runtime.evaluate', { expression: "document.getElementById('btnFullscreen').click()", userGesture: true });
      await waitFor(() => cdp.ev(immersive), true);
      await cdp.ev("Module.ccall('neost_set_mouse_capture', null, ['number'], [0]), 1");
      await sleep(500);
      check(await cdp.ev(`${active} && getComputedStyle(document.getElementById('fsLeave')).display === 'block'`),
            'full screen: releasing the mouse from the page (Ctrl+Alt+G, middle button) stays in it, ✕ shown');
      await cdp.ev("__escSeen.length = 0, 1");
      await pressEsc();
      const noCapture = await cdp.ev(`[${active}, __escSeen.join(',')]`);
      check(noCapture[0] === false && noCapture[1] === '', 'full screen: Esc leaves it and is not sent to the ST (no key held)');
      // ✕ dans le coin.
      await cdp.send('Runtime.evaluate', { expression: "document.getElementById('btnFullscreen').click()", userGesture: true });
      await waitFor(() => cdp.ev(immersive), true);
      await cdp.ev("document.getElementById('fsLeave').click(), 1");
      check(await waitFor(() => cdp.ev(`!${active} && !document.pointerLockElement`), true), 'full screen: ✕ leaves it and releases the mouse');

      // Changer les modificateurs au milieu d’un appui ne transfère pas la touche.
      check(await cdp.ev(`(() => {
        const send = (type, options = {}) => !window.dispatchEvent(new KeyboardEvent(type,
          { code: 'Enter', key: 'Enter', bubbles: true, cancelable: true, ...options }));
        const normal = [send('keydown'), send('keydown', {altKey:true, repeat:true}), send('keyup')];
        const shortcut = [send('keydown', {altKey:true}), send('keydown', {ctrlKey:true, repeat:true})];
        // Le relâchement du raccourci s’est perdu. Entrée seule doit parvenir au ST.
        const fresh = [send('keydown'), send('keyup')];
        return !normal.some(Boolean) && shortcut.every(Boolean) && !fresh.some(Boolean);
      })()`), 'Enter keeps its initial destination until release or a fresh press');
      await cdp.ev("leaveFullscreen(), 1");
      // Un refus tardif de l’API ne doit pas annuler une sortie plus récente.
      await cdp.ev(`(() => {
        document.getElementById('bezel').requestFullscreen = () => new Promise((_, reject) => window.rejectFS = reject);
        document.getElementById('btnFullscreen').click();
        leaveFullscreen();
        window.rejectFS(new Error('late refusal'));
        return 1;
      })()`);
      check(!await cdp.ev(active), 'late refusal cannot reopen full screen');

      // Chrome sans écran laisse l'onglet « hidden » après l'Échap envoyé par CDP (relevé le
      // 2026-12-19, Chrome 159) : sans premier plan, plus de rAF, la page suivante ne démarre pas.
      await cdp.send('Page.bringToFront');
      await loadPage(cdp, base, '?demo=lockup', {});
      const width = () => cdp.ev('Module.canvas.width');
      if (!await waitFor(width, 640, 4)) throw new Error('Lockup RGB crop did not become 640 pixels wide');
      await cdp.ev("document.getElementById('btnZoom').click()");
      check(await waitFor(width, 840, 4), 'Falcon RGB: disabling the crop restores the 420-pixel buffer');
      await cdp.send('Page.bringToFront');
      await cdp.send('Runtime.evaluate', {
        expression: "document.getElementById('btnFullscreen').click()", userGesture: true,
      });
      check(await waitFor(() => cdp.ev(native), true),
            'Falcon RGB: enters fullscreen with auto zoom off');
      check(await waitFor(width, 840, 4), 'Falcon RGB: fullscreen respects auto zoom off');
      await cdp.ev("document.getElementById('btnZoom').click()");
      check(await waitFor(width, 640, 4), 'Falcon RGB: fullscreen crops exactly the 320 active pixels');
      await cdp.ev('leaveFullscreen(), 1');
    }
    if (want('fiber0')) {
      const jspi = await loadPage(cdp, base, '?machine=ste&fiber=0', {});
      await writeDisk(cdp, disk);
      const t0 = await cdp.ev('performance.now()');
      await mount(cdp, 1);
      const gap = await maxGapAfter(cdp, t0, 12000);
      const n = await parkedCount(cdp);
      console.log(`[web-jspi] ?fiber=0: JSPI ${jspi}, ${n} parked frames, longest rAF turn ${gap.toFixed(0)} ms`);
      check(!jspi && n === 0, '?fiber=0: no JSPI, no parked frame');
      check(gap > 200, '?fiber=0: the blit runs in one piece (one long rAF turn)');
    }
    if (want('exception')) {
      // Une exception pendant la livraison d'une trame garée remonte jusqu'à la page.
      // Attendu : la page le dit et reste vivante (rAF, boutons), la machine s'arrête,
      // et un redémarrage à froid la relance sur-le-champ — parked_ a été remis (garde RAII
      // d'EmuFiber::yield), le reset n'est donc pas différé à jamais.
      await loadPage(cdp, base, '?machine=ste', { throwAt: 30 });
      const idle0 = await cdp.ev('__jt.ticks.length');   // témoin, cf. blit()
      await sleep(2000);
      const idleHz = ((await cdp.ev('__jt.ticks.length')) - idle0) / 2;
      await writeDisk(cdp, disk);
      await mount(cdp, 1);
      const t0 = Date.now();
      while ((await cdp.ev('__jt.thrown')) === 0 && Date.now() - t0 < 30000) await sleep(20);
      await sleep(1000);
      const status = await cdp.ev("document.getElementById('status').textContent");
      const ticks0 = await cdp.ev('__jt.ticks.length');
      await sleep(500);
      const ticks1 = await cdp.ev('__jt.ticks.length');
      const n0 = await parkedCount(cdp);
      console.log(`[web-jspi] exception at parked frame 30: status "${status}", ` +
                  `${ticks1 - ticks0} rAF turns in 0.5 s, ${n0 - 30} parked frame(s) after it`);
      check(/stopped|failed|crash/i.test(status), 'exception: the page says the frame failed');
      check(ticks1 - ticks0 > 10, 'exception: the page stays alive (rAF keeps turning)');
      check(n0 === 30, 'exception: the machine stops (nothing runs on a cut instruction)');
      cdp.logs.length = 0;
      await cdp.ev("callReset()");
      const s = await waitBlit(cdp, n0, { startMs: 20000 });
      const st2 = await cdp.ev("document.getElementById('status').textContent");
      console.log(`[web-jspi] after Reset: status "${st2}", ${fmt(s)}`);
      if (verbose) console.log(cdp.logs.join('\n'));
      check(!logsHave(/parked instruction abandoned/), 'exception: parked_ cleared, Reset not deferred');
      check(s && s.frames > 100, 'exception: Reset restarts the machine (second blit)');
      if (s) s.idleHz = idleHz;
      if (timed(s, 60, 'exception: second blit at 60 Hz'))
        check(near(s.fps, 60), 'exception: second blit at 60 Hz');
    }
  } finally {
    cdp.close();
    // Le navigateur fermé AVANT d'effacer son profil (5 s au plus, puis SIGKILL).
    const exited = new Promise((r) => { if (proc.exitCode !== null || proc.signalCode !== null) r(); else proc.once('exit', r); });
    proc.kill();
    await Promise.race([exited, sleep(5000)]);
    srv.close();
    dropProfile();
  }
  if (skipped.length) console.log(`[web-jspi] skipped (host or browser too slow): ${skipped.join(', ')}`);
  console.log(`[web-jspi] ${fails.length ? 'FAILED: ' + fails.join(', ') : 'all green'}`);
  return fails.length ? 1 : 0;
}

if (typeof WebSocket === 'undefined') {           // Node 20 : WebSocket derrière un drapeau
  const r = spawn(process.execPath, ['--experimental-websocket', '--no-warnings',
    fileURLToPath(import.meta.url), ...process.argv.slice(2)], { stdio: 'inherit' });
  r.on('exit', (c) => process.exit(c ?? 1));
} else {
  main().then((c) => process.exit(c), (e) => { console.error(e); process.exit(1); });
}
