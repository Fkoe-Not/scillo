#!/usr/bin/env python3
"""
download_bibles.py — Télécharge les Bibles depuis getbible.net
Usage: python download_bibles.py
Les fichiers JSON sont créés dans le dossier courant.
"""

import requests
import json
import os
import sys

VERSIONS = [
    ("lsg",    "fr", "Louis Segond 1910"),
    ("neg",    "fr", "Nouvelle Édition de Genève"),
    ("sg21",   "fr", "Segond 21"),
    ("kjv",    "en", "King James Version"),
    ("asv",    "en", "American Standard Version"),
    ("web",    "en", "World English Bible"),
    ("nkjv",   "en", "New King James Version"),
]

def download_bible(version_id: str, lang: str, name: str, output_dir: str = "."):
    print(f"⏳ Téléchargement {name} ({version_id})...")
    url = f"https://getbible.net/v2/{version_id}.json"

    try:
        r = requests.get(url, timeout=30)
        r.raise_for_status()
        raw = r.json()
    except Exception as e:
        print(f"  ✗ Erreur: {e}")
        return False

    output = {
        "version":  version_id.upper(),
        "name":     name,
        "language": lang,
        "books":    {}
    }

    for book_abbr, book_data in raw.items():
        book_name = book_data.get("name", book_abbr)
        output["books"][book_name] = {}

        for ch_num_str, ch_data in book_data.get("chapters", {}).items():
            ch_num = str(int(ch_num_str))  # normalize
            output["books"][book_name][ch_num] = {}

            for v_num_str, v_data in ch_data.get("verses", {}).items():
                v_num = str(int(v_num_str))
                text = v_data.get("verse", "").strip()
                output["books"][book_name][ch_num][v_num] = text

    out_path = os.path.join(output_dir, f"{version_id.lower()}.json")
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(output, f, ensure_ascii=False, separators=(',', ':'))

    size_kb = os.path.getsize(out_path) / 1024
    book_count = len(output["books"])
    print(f"  ✓ {book_count} livres — {size_kb:.0f} KB → {out_path}")
    return True


def generate_versions_index(output_dir: str, downloaded: list):
    index = []
    for version_id, lang, name in downloaded:
        file = version_id.lower() + ".json"
        if os.path.exists(os.path.join(output_dir, file)):
            index.append({
                "id":       version_id.upper(),
                "name":     name,
                "language": lang,
                "file":     file
            })

    out_path = os.path.join(output_dir, "versions.json")
    with open(out_path, "w", encoding="utf-8") as f:
        json.dump(index, f, ensure_ascii=False, indent=2)
    print(f"\n✓ Index généré: {out_path} ({len(index)} versions)")


if __name__ == "__main__":
    output_dir = sys.argv[1] if len(sys.argv) > 1 else "bible_data"
    os.makedirs(output_dir, exist_ok=True)

    print(f"📖 Téléchargement des Bibles vers: {output_dir}\n")
    downloaded = []
    for version_id, lang, name in VERSIONS:
        if download_bible(version_id, lang, name, output_dir):
            downloaded.append((version_id, lang, name))

    generate_versions_index(output_dir, downloaded)
    print(f"\n✅ Terminé! {len(downloaded)}/{len(VERSIONS)} versions téléchargées.")
    print("Copiez le dossier bible_data/ dans le répertoire de données du plugin Schillo.")
