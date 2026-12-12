#!/usr/bin/env python3
"""Corpus des démos Falcon, TT et STE : téléchargement, vérification, extraction.

Freeware de la scène, jamais versionné (docs/TEST_SOFTWARE.md § Démos Falcon et TT).
Utilisé par tools/run_falcon_demos.py (--fetch DIR, puis --corpus DIR).

Disposition : DIR/archives/<nom> (archives, SHA-256 vérifié) et un dossier par titre. Le
témoin DIR/archives/<nom>.extracted porte l'empreinte de l'archive extraite : un second
appel ne télécharge ni n'extrait rien. Un témoin dans le dossier du titre serait visible
sur le lecteur C: de la démo.

(c) 2026 VERHILLE Arnaud — projet NeoST.
"""
import hashlib
import http.client
import os
import shutil
import struct
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from collections import namedtuple
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MAX_ARCHIVE = 64 << 20
UA = {"User-Agent": "NeoST-demo-corpus/1.0"}    # scene.org refuse (403) un « Mozilla/5.0 » sans navigateur

# name : nom local ; dest : dossier d'extraction relatif au corpus.
Archive = namedtuple("Archive", "name dest url sha256")
ARCHIVES = [
    Archive("django01-final.zip", "falcon/django01-final",
            "https://files.scene.org/get/parties/2021/deadline21/wild/django01-final.zip",
            "7b80fe6819f99e0388b2a7f5d4fc0add7e82f24964a57c3a1f1b4827d6c0539c"),
    Archive("r_u_exp.zip", "falcon/r_u_exp",
            "http://falcdemos.atari.org/archive/extremly_kriminal_organisation/1994.are_you_experienced/r_u_exp.zip",
            "40fb02d796c6d0b5d5420a07681b707d2e0869c32850c90abb3d7c86a3ea057f"),
    Archive("ELECTRIC.ZIP", "falcon/electric",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/DUNE/ELECTRIC.ZIP",
            "e74a0daaafb7abc4df1d0fe2c2cf7d9f2b56649fc0ebf6e0d7560e9820274b1a"),
    Archive("in2ition.zip", "falcon/in2ition",
            "http://files.dhs.nu/party/sillyventure2013/in2ition.zip",
            "6691a592e38660abfef3d2bc2cac1f76d9c65ae91c7895f0d8482e9abae014aa"),
    Archive("JOY11.ZIP", "falcon/joy11",
            "http://nb.atari.org/productions/JOY11.ZIP",
            "72f5f7e039600308e1fb3ccb2cdb7a19ed9f91f5301256d554d872ec76b32f08"),
    Archive("1600x600.zip", "falcon/1600x600",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/arch/1600x600.zip",
            "8d29c72908bf1d2ae665ff3cc7ded93e6bf120f3eb5991e15ec89b7b954a9645"),
    Archive("exosys.zip", "falcon/exosys",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/eko/exosys.zip",
            "1d09c50f38be60ecd6621cfe53a5f174f41d68cec3f04aaf36268b1838da9fcc"),
    Archive("hmmm.zip", "falcon/hmmm",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/escape/hmmm.zip",
            "33f58c6f69ea1e785f6a661c5878f9dfc580ddb90fcee4643cfe6873c56ddf86"),
    Archive("sono1_2.zip", "falcon/sono1_2",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/avena/sono1_2.zip",
            "46553d544df743be2bb6b5cd471a03c6bb5ba270888d11f4e1ea3dab0480b4f8"),
    Archive("BLUBB.ZIP", "falcon/blubb",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/LAZER/BLUBB.ZIP",
            "90c1ed85cd9a2345384aee705164643eb727f63542d0bbcfb1b34efc379ec242"),
    Archive("bladerun.zip", "falcon/bladerun",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/eko/bladerun.zip",
            "248353d735004ecad1d8dfc7b802b7603b06630079961940d9da389a999d2c71"),
    Archive("warum.zip", "falcon/warum",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/lazer/warum.zip",
            "0a59b93cf118c1b01849063027532ac7a85f1630b0af9d2238452f75d40455c0"),
    Archive("autoverb.zip", "falcon/autoverb",
            "http://falcdemos.atari.org/archive/lazer/1994.autowashen_verboten/autoverb.zip",
            "6071c1a8e7910f9b26ba91de1eb46536a006ecdbce2847ebd59cdb77addb4cb6"),
    Archive("obnox.zip", "falcon/obnox",
            "http://falcdemos.atari.org/archive/inter/1995.obnoxious/obnox.zip",
            "285985e8147cc4602b8b02e181d427f064a97b9bf307ee6995d1af0b399b46aa"),
    Archive("ENRAGE.ZIP", "falcon/enrage",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/AVENA/ENRAGE.ZIP",
            "8e8f556e43e6cb0b1486021fd442cd9fcce58117a51b634fe69064c976be4967"),
    Archive("Lockup_v13.zip", "falcon/lockup_v13",
            "http://files.dhs.nu/files_demo/Lockup_v13.zip",
            "27fb4a54c12f33eadef553ce146574358ec847bbe7bb0823af7e171c56b3fe58"),
    Archive("BEAMS_V01.ZIP", "tt/beams_v01",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/BEAMS_V01.ZIP",
            "80b7a9c063b06f11bc4a21bc1e7b97f2f6ee9136a57b42831bf567bd90e857f8"),
    Archive("delta.zip", "falcon/delta",
            "http://files.dhs.nu/files_demo/delta.zip",
            "a2b86bf34ef20edc7e458027f66d2d41c5d164455db346362050989be0f3348c"),
    Archive("YEPYHA.ZIP", "falcon/yepyha",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TOONS/YEPYHA.ZIP",
            "450ebde719ea08c50b2d4e1fa0a55f80429c604fb0f4e1f12f9c066a4efd66d2"),
    Archive("xtasie.zip", "falcon/xtasie",
            "http://pmandin.atari.org/download/bin/xtasie.zip",
            "30d75fec3eea19702d8ddfa68c6cb8b0bed8ba05889add0c10664574f8d0bd58"),
    Archive("whirl.zip", "falcon/whirl",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/xtream/whirl.zip",
            "52f83db26fba48417729ae102cfd89c82c67ce2ba457ebe980e157a76995f7a8"),
    Archive("124beers.zip", "falcon/124beers",
            "http://pmandin.atari.org/download/bin/124beers.zip",
            "01ca95fd656c241105eb3ee3075f93bab0787b48aed09b226de13aa73ce7c29d"),
    Archive("chaosad.zip", "falcon/chaosad",
            "http://no-fragments.atari.org/no_fragments_04/archive/demos/dnt_crew/chaosad.zip",
            "2d817dcefb26d38e6e9e9016ac1264802f0d377671e1a2888b8bd70cf546b29d"),
    Archive("agony.zip", "falcon/agony",
            "http://falcdemos.atari.org/archive/dnt_crew/1994.agony/agony.zip",
            "3a855ea717cbc028fbecb414effc4e95812451f2b2c1b3a73d9122f18b62f11e"),
    Archive("tt_hires.zip", "tt/tt_hires",
            "http://files.dhs.nu/files_demo/tt_hires.zip",
            "514921f633dbaac72c589f73c89c6b273e3c87e32eeec91ccb4a1e99dc4ffc0f"),
    Archive("dynamite.zip", "tt/dynamite",
            "http://files.dhs.nu/files_demo/dynamite.zip",
            "a1acf940f30c04bb1c97c642245aa4428bc4d966a5eefe49efe510c34e8439ba"),
    Archive("GLASSTRO.ZIP", "tt/glasstro",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/TT/TSCC/GLASSTRO.ZIP",
            "a37517d4a490937139111e97fbb53008043267c7fd2910b16c9f969db9a3fdb2"),
    Archive("MANDEL.ZIP", "tt/mandel",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/TT/TSCC/MANDEL.ZIP",
            "fa3146f976dea1b83c3ffdd5e1a3da190dcfed2f1761d72e3d2675644a248673"),
    Archive("TTNOISE.ZIP", "tt/ttnoise",
            "https://www.fujiology.org/TT/KUA/TTNOISE.ZIP",
            "d8592fc1eef76ac7374ce05b3df4769c10fed11fba7c4abf53d147a16466d01c"),
    Archive("monscape.zip", "tt/monscape",
            "http://files.dhs.nu/party/sommarhack2022/demo/monscape.zip",
            "d8511d8d84a7d72393e024b383151e8ef2c19a856935594bb65a2f954d44ea5b"),
    Archive("elegant.zip", "tt/elegant",
            "http://files.dhs.nu/files_demo/elegant.zip",
            "3287f3a211b0bba7efc3dbe5d3134b9e70076a5a8a4dc2a726df0b083a52cfda"),
    Archive("entracte.zip", "falcon2/entracte",
            "http://falcdemos.atari.org/archive/exa/1996.entracte.96k/entracte.zip",
            "21a79d1adb68601f18eb5ce90392783ebd9d8234ade93ea68b027865acfda87d"),
    Archive("knockout.zip", "falcon2/knockout",
            "http://falcdemos.atari.org/archive/mugwumps/cycedelic_knockout/knockout.zip",
            "57bb67a77f54372dca9ff8b86a86a8edc5cf5f2e566e7d127ff8324c7aa10146"),
    Archive("sv2019inv.zip", "falcon2/sv2019inv",
            "http://files.dhs.nu/files_demo/sv2019inv.zip",
            "17f4259ecfdefc2479f4ee968d34389945117e0e8cf7dcb2e26e8d2ddae1b892"),
    Archive("bound4.zip", "falcon2/bound4",
            "http://falcdemos.atari.org/archive/crac/1994.bound4/bound4.zip",
            "4818be8c8478f7fdbb6bdb44541bec3f403fce1bf50c2272a2af35130451527b"),
    Archive("stocasto.zip", "falcon2/stocasto",
            "http://files.dhs.nu/files_demo/stocasto.zip",
            "6e4bc549d77ac4f03408ee7f2246f1c1c32763db7c8fab9e464225507bd1f21d"),
    Archive("UKDEMOS.ZIP", "falcon2/UKDEMOS",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/BSS/UKDEMOS.ZIP",
            "e533a6900c80d78b547ee319c4b70f36ab2a5ce78517a0a0272b02d722b60fc5"),
    Archive("time_out.zip", "falcon2/time_out",
            "http://falcdemos.atari.org/archive/mystic_bytes/1998.time_out/time_out.zip",
            "a6fc5aa28ad17fefee5a07a7266b727e1a2b58718363b5b3cead49455c1c05ee"),
    Archive("TERRORF.ZIP", "falcon2/TERRORF",
            "https://ftp.untergrund.net/users/ltk_tscc/fujiology/FALCON/TSCC/TERRORF.ZIP",
            "0bc2e09265df9828196829ca204f178a3264c6fa546daf4a62ee09cdfcbe0c13"),
    Archive("BRAGG256.ZIP", "tt/bragg",
            "https://fujiology.org/TT/TSCC/BRAGG256.ZIP",
            "0d5e32ac679cfe8f66685ff23ea3891a05398b123ad17f0f6e719a124f59c506"),
    Archive("BEAMS_V01-fujiology.ZIP", "falcon",
            "https://fujiology.org/FALCON/TSCC/BEAMS_V01.ZIP",
            "966aed1c4fe32357d2373734199dd7db1908bbbcd102b5af171f31842d080e24"),
    Archive("falkenflug_030.zip", "falcon/falkenflug",
            "https://files.scene.org/get/parties/2026/breakout26/wild/falkenflug_030.zip",
            "fe8a7cfce14f365c04c8f9c1dccf535553004aeedce6f4538d31c9f84a5e3669"),
    Archive("4kssst.zip", "ste/super-scaler",
            "https://files.dhs.nu/party/sillyventure2026/4kssst.zip",
            "bc5d9444208097da24d89e11a923ddc597b4a6b2204d79e703f2d6320152f972"),
]


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def resolve(root, rel):
    """Chemin `rel` sous `root` sans tenir compte de la casse (les archives mêlent les deux,
    et Linux les distingue). Le nom exact l'emporte ; None si un élément manque."""
    at = Path(root)
    for part in Path(rel).parts:
        if not at.is_dir():
            return None
        names = sorted(p.name for p in at.iterdir())
        name = part if part in names else next((n for n in names if n.casefold() == part.casefold()), None)
        if name is None:
            return None
        at = at / name
    return at


def download(archive, path):
    """Écrit l'archive après vérification : un fichier présent sous `path` est toujours bon."""
    request = urllib.request.Request(archive.url, headers=UA)
    for attempt in range(3):
        try:
            with urllib.request.urlopen(request, timeout=60) as reply:
                data = reply.read(MAX_ARCHIVE + 1)
            break
        except urllib.error.HTTPError:
            raise
        except (OSError, http.client.HTTPException):        # coupure : les vieux miroirs en font
            if attempt == 2:
                raise
            time.sleep(2 + 3 * attempt)
    if len(data) > MAX_ARCHIVE:
        raise ValueError(f"larger than {MAX_ARCHIVE >> 20} MiB")
    got = hashlib.sha256(data).hexdigest()
    if got != archive.sha256:
        raise ValueError(f"SHA-256 {got}, expected {archive.sha256}")
    part = path.with_name(path.name + ".part")
    part.write_bytes(data)
    part.replace(path)


def msa_to_st(data):
    """Décode une image MSA : en-tête de cinq mots, puis par piste une longueur et des
    données brutes ou compressées ($E5, octet, répétitions sur un mot)."""
    magic, spt, sides, first, last = struct.unpack_from(">5H", data)
    if magic != 0x0E0F or not 1 <= spt <= 36 or sides > 1 or not first <= last <= 90:
        raise ValueError("not an MSA image")
    out, pos, size = bytearray(), 10, spt * 512
    for _ in range((last - first + 1) * (sides + 1)):
        length, = struct.unpack_from(">H", data, pos)
        chunk, pos = data[pos + 2:pos + 2 + length], pos + 2 + length
        if length != size:
            track, i = bytearray(), 0
            while i < len(chunk) and len(track) < size:
                if chunk[i] == 0xE5:
                    track += chunk[i + 1:i + 2] * struct.unpack_from(">H", chunk, i + 2)[0]
                    i += 4
                else:
                    track.append(chunk[i])
                    i += 1
            chunk = bytes(track)
        if len(chunk) != size:
            raise ValueError("damaged MSA track")
        out += chunk
    return bytes(out)


def fat12_root_files(image):
    """Fichiers de la racine d'une disquette FAT12 : {nom: octets}."""
    bps, spc, reserved, fats, entries = struct.unpack_from("<HBHBH", image, 11)
    spf, = struct.unpack_from("<H", image, 22)
    if bps != 512 or not spc or not spf:
        raise ValueError("not a FAT12 floppy")
    fat = reserved * bps
    root = fat + fats * spf * bps
    data = root + entries * 32
    out = {}
    for at in range(root, data, 32):
        if image[at] == 0:
            break
        if image[at] == 0xE5 or image[at + 11] & 0x18:          # effacé, label, dossier
            continue
        name = image[at:at + 8].decode("ascii", "replace").rstrip()
        ext = image[at + 8:at + 11].decode("ascii", "replace").rstrip()
        if not all(c.isalnum() or c in "_-!#$&~" for c in name + ext):
            raise ValueError(f"unexpected file name {name!r}.{ext!r}")
        cluster, size = struct.unpack_from("<HI", image, at + 26)
        body = bytearray()
        while 2 <= cluster < 0xFF0 and len(body) < size:
            off = data + (cluster - 2) * spc * bps
            body += image[off:off + spc * bps]
            link, = struct.unpack_from("<H", image, fat + cluster * 3 // 2)
            cluster = link >> 4 if cluster & 1 else link & 0xFFF
        if len(body) < size:
            raise ValueError(f"{name}.{ext}: broken cluster chain")
        out[f"{name}.{ext}" if ext else name] = bytes(body[:size])
    return out


def extract(archive_path, dest, cmake="cmake"):
    """Extrait dans `dest`. `cmake -E tar` rend lisibles les archives faites sur Atari, dont
    `unzip` crée les fichiers en mode 000. Les fichiers d'une disquette .msa vont à la racine de `dest`."""
    dest.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        tmp = Path(tmp)
        subprocess.run([cmake, "-E", "tar", "xf", str(archive_path.resolve())], cwd=tmp, check=True,
                       capture_output=True)
        for msa in [p for p in tmp.rglob("*") if p.suffix.lower() == ".msa"]:
            for name, body in fat12_root_files(msa_to_st(msa.read_bytes())).items():
                (tmp / name).write_bytes(body)
        dest.mkdir(exist_ok=True)
        for item in sorted(tmp.iterdir()):
            target = dest / item.name
            if target.is_dir():
                shutil.rmtree(target)
            elif target.exists():
                target.unlink()
            item.rename(target)


def fetch(corpus, names=None):
    """Complète le corpus ; `names` limite aux archives nommées. Rend le nombre d'échecs."""
    corpus = Path(corpus)
    store = corpus / "archives"
    store.mkdir(parents=True, exist_ok=True)
    failures = 0
    for archive in ARCHIVES:
        if names is not None and archive.name not in names:
            continue
        path, mark = store / archive.name, store / (archive.name + ".extracted")
        try:
            if path.exists() and digest(path) != archive.sha256:
                raise ValueError(f"{path} does not have the expected SHA-256; remove it to download again")
            local = ROOT / "disks" / "etalons" / "falcon" / archive.name
            if not path.exists():
                mark.unlink(missing_ok=True)
                if local.exists() and digest(local) == archive.sha256:
                    shutil.copyfile(local, path)
                else:
                    download(archive, path)
            if mark.exists() and mark.read_text() == archive.sha256 and (corpus / archive.dest).is_dir():
                print(f"OK    {archive.name}: already in {archive.dest}")
                continue
            extract(path, corpus / archive.dest)
            mark.write_text(archive.sha256)
            print(f"FETCH {archive.name} -> {archive.dest}")
        except (OSError, ValueError, struct.error, subprocess.CalledProcessError, http.client.HTTPException) as error:
            failures += 1
            print(f"FAIL  {archive.name}: {error}")
    return failures


def unreadable(folder):
    return [p for p in folder.rglob("*") if p.is_file() and not os.access(p, os.R_OK)]
