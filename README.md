# ✝ Schillo — Plugin OBS pour l'Affichage Biblique

[![Build](https://github.com/VOTRE_USERNAME/schillo/actions/workflows/build.yml/badge.svg)](https://github.com/VOTRE_USERNAME/schillo/actions)
[![Release](https://img.shields.io/github/v/release/VOTRE_USERNAME/schillo)](https://github.com/VOTRE_USERNAME/schillo/releases)
[![License: MIT](https://img.shields.io/badge/License-MIT-gold.svg)](LICENSE)

**Plugin OBS Studio** pour afficher des versets bibliques animés en overlay — avec accès à toutes les versions de la Bible (LSG, NEG, SG21, KJV, NIV...), recherche intégrée et fenêtres animées dorées style liturgique.

---

## 📥 Installation (aucun prérequis)

### Windows
1. Télécharger `schillo-x.x.x-windows-installer.exe` dans les [Releases](../../releases)
2. Double-cliquer → Suivant → Terminer
3. Redémarrer OBS

### macOS
1. Télécharger `schillo-x.x.x-macos.pkg` dans les [Releases](../../releases)
2. Double-cliquer → Installer
3. Redémarrer OBS

### Linux (Ubuntu/Debian)
```bash
sudo dpkg -i schillo-x.x.x-linux-x86_64.deb
# Redémarrer OBS
```

---

## 🚀 Utilisation

### 1. Télécharger les Bibles (une seule fois)
```bash
# Windows: dans le dossier C:\Program Files\obs-studio\data\obs-plugins\schillo\
python download_bibles.py

# macOS/Linux:
python3 /usr/share/obs/obs-plugins/schillo/download_bibles.py
```
> Télécharge automatiquement LSG, NEG, SG21, KJV, NIV depuis getbible.net (~30MB)

### 2. Configurer l'overlay dans OBS
1. Dans OBS → **Ajouter une source → Navigateur**
2. URL : `http://127.0.0.1:9876`
3. Largeur : `1920` | Hauteur : `1080`
4. Cochez **"Actualiser quand la scène devient active"**
5. Positionner par-dessus vos autres sources (en haut de la pile)

### 3. Afficher des versets
1. **Outils → ✝ Schillo — Affichage Biblique**
2. Choisir la version de la Bible
3. Naviguer : Livre → Chapitre → Verset
4. **Double-cliquer** sur un verset ou cliquer **📡 Envoyer à l'écran**
5. Cliquer **✕ Effacer** pour masquer

---

## ✨ Fonctionnalités

- 📖 **Bible complète** — LSG, NEG, SG21, KJV, NIV, ASV et plus (format JSON ouvert)
- 🔍 **Recherche plein texte** dans toute la Bible
- 📡 **Envoi temps réel** — le verset apparaît instantanément dans OBS
- 🎨 **Overlay animé** — style liturgique doré, animations fluides
- 📋 **Historique** — retrouvez les versets récemment affichés
- 🌍 **Multilingue** — Français, Anglais, et toute langue disponible sur getbible.net
- ⚡ **Serveur local** — aucune dépendance internet pendant le stream

---

## 🏗️ Contribuer / Compiler soi-même

```bash
git clone https://github.com/VOTRE_USERNAME/schillo
cd schillo
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DENABLE_QT=ON
cmake --build . --parallel
```

Pour générer les installateurs : pusher un tag `1.0.0` — GitHub Actions compile tout automatiquement.

---

## 📁 Structure du projet

```
schillo/
├── .github/workflows/build.yml   ← CI/CD : compile + package automatiquement
├── src/                          ← Code C++/C du plugin
│   ├── schillo-plugin.c          ← Point d'entrée OBS
│   ├── schillo-bible.h/.cpp      ← Gestionnaire de données bibliques
│   ├── schillo-server.h/.cpp     ← Serveur HTTP/SSE overlay
│   └── schillo-ui.cpp            ← Interface Qt
├── overlay/index.html            ← Page overlay animée (Browser Source)
├── bible_data/versions.json      ← Index des versions
├── buildaux/windows/installer.nsi← Script installateur Windows
├── download_bibles.py            ← Script téléchargement Bibles
└── CMakeLists.txt
```

---

*Que la Parole soit visible. — Schillo*
