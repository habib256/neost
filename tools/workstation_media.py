"""Acquisition locale des archives binaires utilisées par le poste de travail."""

from __future__ import annotations

from dataclasses import dataclass
import hashlib
from http.client import HTTPException
from pathlib import Path
import tempfile
from urllib.request import urlopen


@dataclass(frozen=True)
class Archive:
    name: str
    url: str
    sha256: str
    size: int


# Le serveur de publication est utilisé par le CI de FreeMiNT et de fVDI.
# Sources et conditions de copie par composant :
# https://github.com/freemint/freemint/blob/816d5f70/COPYING
# https://github.com/freemint/fvdi/blob/57454496eceb4e4b3e093333d22e8ac4d24ff451/fvdi/readme.now
MINT = Archive(
    "freemint-1-19-816d5f70-tt_falcon_clones.zip",
    "https://atari.joska.no/snapshots/freemint/bootable/freemint-1-19-816d5f70-tt_falcon_clones.zip",
    "d3fbff3c42b936ad56312d85cd79c8ccec98ea8f4855d94b94e39805b38c601e",
    9_552_706,
)
FVDI = Archive(
    "fvdi-0.96a-57454496-020.zip",
    "https://atari.joska.no/snapshots/fvdi/fvdi-0.96a-57454496-020.zip",
    "673620b17940ebd6d0d569d83ba17cfd06f86cea59a9db16eed6de0583bb5058",
    126_313,
)


def validate(path: Path, archive: Archive) -> None:
    if not path.is_file():
        raise ValueError(f"{path}: archive file missing")
    if path.stat().st_size != archive.size:
        raise ValueError(f"{path}: unexpected size (expected {archive.size} bytes)")
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != archive.sha256:
        raise ValueError(f"{path}: SHA-256 mismatch (expected {archive.sha256})")


def download(destination: Path, archive: Archive) -> None:
    temporary = None
    try:
        # Le fichier dans le même répertoire permet un remplacement atomique,
        # y compris lorsque plusieurs préparations remplissent le même cache.
        destination.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.NamedTemporaryFile(
            dir=destination.parent, prefix=f".{archive.name}.", suffix=".part", delete=False
        ) as output:
            temporary = Path(output.name)
            with urlopen(archive.url, timeout=30) as response:
                remaining = archive.size
                while chunk := response.read(min(1024 * 1024, remaining + 1)):
                    remaining -= len(chunk)
                    if remaining < 0:
                        raise ValueError(f"{archive.name}: download exceeds pinned size")
                    output.write(chunk)
        validate(temporary, archive)
        temporary.replace(destination)
    except (OSError, ValueError, HTTPException) as exc:
        raise RuntimeError(f"Cannot acquire {archive.name} from {archive.url}: {exc}") from exc
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)


def acquire_one(cache: Path, local: Path | None, archive: Archive, offline: bool) -> Path:
    if local is not None:
        local = local.expanduser().resolve()
        validate(local, archive)
        return local

    destination = cache / archive.name
    try:
        validate(destination, archive)
    except (OSError, ValueError) as exc:
        if offline:
            raise RuntimeError(f"Offline cache has no verified {archive.name}: {exc}") from exc
        download(destination, archive)
    return destination


def acquire(
    cache: Path, mint: Path | None, fvdi: Path | None, offline: bool
) -> tuple[Path, Path]:
    """Renvoie les deux archives épinglées après validation de leurs empreintes."""
    cache = cache.expanduser().resolve()
    return acquire_one(cache, mint, MINT, offline), acquire_one(cache, fvdi, FVDI, offline)
