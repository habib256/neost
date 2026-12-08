# lib_fetch_doc.sh — téléchargement d'un document à empreinte épinglée (à « sourcer »).
#
# fetch_doc <destination> <sha256> <url> [gz]
#   Rend 0 quand <destination> porte l'empreinte attendue, 1 sinon (raison sur stderr).
#   Le téléchargement va dans un fichier temporaire, vérifié AVANT de prendre le nom
#   final : rien d'autre que le document épinglé n'existe jamais sous ce nom.
#   Avant le 2026-12-08, curl écrivait droit dans la destination : un transfert coupé ou
#   une page d'erreur y restait, et comme un fichier non vide n'était plus retéléchargé,
#   chaque relance s'arrêtait sur « empreinte inattendue » jusqu'à suppression à la main.
#   Un fichier présent mais faux est donc retéléchargé ; il n'est remplacé que par le bon.
#   [gz] : l'URL sert le document compressé par gzip, l'empreinte est celle du document.
#
# (c) 2026 VERHILLE Arnaud — projet NeoST. Outil de test (domaine public).

sha256_of() {
  if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1" | cut -d' ' -f1
  else sha256sum "$1" | cut -d' ' -f1
  fi
}

fetch_doc() {
  local dest=$1 want=$2 url=$3 gz=${4:-} tmp got
  if [[ -s "$dest" && "$(sha256_of "$dest")" == "$want" ]]; then return 0; fi
  tmp=$(mktemp "$dest.part.XXXXXX") || return 1
  if [[ -n "$gz" ]]; then
    curl -fsSL -A 'Mozilla/5.0' "$url" | gunzip > "$tmp"
  else
    curl -fsSL -A 'Mozilla/5.0' -o "$tmp" "$url"
  fi || { rm -f "$tmp"; echo "téléchargement en échec : $(basename "$dest") ← $url" >&2; return 1; }
  got=$(sha256_of "$tmp")
  if [[ "$got" != "$want" ]]; then
    rm -f "$tmp"
    echo "empreinte inattendue : $(basename "$dest") (reçu $got)" >&2
    return 1
  fi
  mv -f "$tmp" "$dest"
}
