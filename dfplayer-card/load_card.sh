#!/usr/bin/env bash
# Copy card/ onto the DFPlayer's microSD card and check every file.
set -euo pipefail
card="${1:?Usage: ./load_card.sh \"/Volumes/NO NAME\"}"
here="$(cd "$(dirname "$0")/card" && pwd)"
case "$card" in /Volumes/?*) ;; *) echo "Not a card: $card" >&2; exit 1 ;; esac
mount | grep -F " on ${card%/} (msdos" >/dev/null || { echo "Not a mounted FAT card: $card" >&2; exit 1; }
for folder in 01 02; do
    ls "$here/$folder/"*.mp3 >/dev/null 2>&1 || { echo "No music in card/$folder" >&2; exit 1; }
done
export COPYFILE_DISABLE=1
for folder in 01 02 mp3; do
    mkdir -p "$card/$folder"
    rm -f "$card/$folder/"*.mp3 "$card/$folder/"._*
    # One at a time, in order: some players go by the order files were written.
    for file in "$here/$folder/"*.mp3; do cp -X "$file" "$card/$folder/"; done
done
dot_clean -m "$card" 2>/dev/null || true
sync
# Unmount and mount again so the check reads the card, not the Mac's memory.
disk="$(df "$card" | awk 'NR==2 {print $1}')"
diskutil unmount "$disk" >/dev/null && diskutil mount "$disk" >/dev/null
for folder in 01 02 mp3; do
    for file in "$here/$folder/"*.mp3; do
        cmp "$file" "$card/$folder/$(basename "$file")"
        echo "ok $folder/$(basename "$file")"
    done
done
diskutil eject "$disk" >/dev/null && echo "Card checked and ejected."
