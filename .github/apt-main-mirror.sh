#!/usr/bin/env bash
# Avant tout « apt-get update » d'un job : remplace le miroir régional du runner par
# l'archive principale d'Ubuntu et borne chaque téléchargement.
#
# POURQUOI. Les runners x86 pointent sur un miroir régional (azure.archive.ubuntu.com,
# puis us-west-2.ec2.archive.ubuntu.com). Quand il traîne, apt attend sans limite sur un
# seul fichier et le job meurt à sa limite de temps, sans qu'aucun test ait tourné :
# job NAT le 2026-11-05 (Azure), jobs NAT et GUI le 2026-12-08 (EC2, 29 min sur un
# index). Le job NAT passe en 7 min une fois le miroir remplacé.
#
# Sans effet sur les runners ARM (ports.ubuntu.com) et dans les conteneurs.
set -euo pipefail
for source in /etc/apt/apt-mirrors*.txt /etc/apt/sources.list.d/ubuntu.sources /etc/apt/sources.list; do
  if [ -f "$source" ]; then
    sudo sed -i -E 's@http://[a-z0-9.-]+\.archive\.ubuntu\.com/ubuntu@http://archive.ubuntu.com/ubuntu@g' "$source"
  fi
done
printf 'Acquire::Retries "3";\nAcquire::http::Timeout "30";\nAcquire::https::Timeout "30";\n' \
  | sudo tee /etc/apt/apt.conf.d/99neost-ci >/dev/null
