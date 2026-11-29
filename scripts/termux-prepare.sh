#!/data/data/com.termux/files/usr/bin/bash
set -euo pipefail
pkg update -y
pkg upgrade -y
pkg install -y git curl wget unzip zip openssh
termux-setup-storage
printf '\nTermux source-management environment is ready.\n'
printf 'Architecture: '
uname -m
printf '\nQt Android cross-compilation is performed by GitHub Actions.\n'
