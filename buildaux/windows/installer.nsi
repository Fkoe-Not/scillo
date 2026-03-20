; Schillo OBS Plugin - Windows Installer (NSIS)
; Compile avec: makensis installer.nsi

Unicode True
!define PLUGIN_NAME    "Schillo"
!define PLUGIN_VERSION "1.0.0"
!define PLUGIN_AUTHOR  "Schillo Project"
!define PLUGIN_DESC    "Affichage Biblique pour OBS Studio"
!define PLUGIN_FILE    "schillo.dll"
!define PLUGIN_GUID    "{A1B2C3D4-E5F6-7890-ABCD-EF1234567890}"

; ── Pages ──────────────────────────────────────────────────────────────────
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "nsDialogs.nsh"

Name "${PLUGIN_NAME} - ${PLUGIN_DESC}"
OutFile "schillo-${PLUGIN_VERSION}-windows-installer.exe"
InstallDir "$PROGRAMFILES64\obs-studio"
InstallDirRegKey HKLM "Software\OBS Studio" ""
RequestExecutionLevel admin
BrandingText "${PLUGIN_NAME} v${PLUGIN_VERSION}"
ShowInstDetails show

; MUI Settings
!define MUI_ABORTWARNING
!define MUI_ICON "schillo.ico"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "header.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP "welcome.bmp"

; Pages
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "..\..\LICENSE"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; Languages
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "English"

; ── Installation ─────────────────────────────────────────────────────────────
Section "Plugin Schillo" SecMain
  SectionIn RO

  ; Vérifier qu'OBS est installé
  IfFileExists "$INSTDIR\bin\64bit\obs64.exe" obs_found obs_not_found
  obs_not_found:
    MessageBox MB_OK|MB_ICONEXCLAMATION \
      "OBS Studio n'a pas été trouvé dans le dossier sélectionné.$\nVeuillez sélectionner le bon dossier d'installation d'OBS Studio."
    Abort
  obs_found:

  ; Copier le plugin DLL
  SetOutPath "$INSTDIR\obs-plugins\64bit"
  File "..\..\install\obs-plugins\64bit\schillo.dll"

  ; Copier les données (overlay + bible_data)
  SetOutPath "$INSTDIR\data\obs-plugins\schillo"
  File /r "..\..\install\data\obs-plugins\schillo\*.*"

  ; Copier le script de téléchargement des Bibles
  SetOutPath "$INSTDIR\data\obs-plugins\schillo"
  File "..\..\download_bibles.py"

  ; Créer les raccourcis
  CreateDirectory "$SMPROGRAMS\Schillo"
  CreateShortcut "$SMPROGRAMS\Schillo\Télécharger les Bibles.lnk" \
    "python.exe" \
    '"$INSTDIR\data\obs-plugins\schillo\download_bibles.py" "$INSTDIR\data\obs-plugins\schillo\bible_data"' \
    "" 0

  ; Écrire les informations de désinstallation
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "DisplayName" "${PLUGIN_NAME} - ${PLUGIN_DESC}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "UninstallString" "$INSTDIR\data\obs-plugins\schillo\Uninstall.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "DisplayVersion" "${PLUGIN_VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "Publisher" "${PLUGIN_AUTHOR}"
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "NoModify" 1
  WriteRegDWORD HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}" \
    "NoRepair" 1

  WriteUninstaller "$INSTDIR\data\obs-plugins\schillo\Uninstall.exe"

  ; Message de succès
  MessageBox MB_OK|MB_ICONINFORMATION \
    "✝ Schillo a été installé avec succès!$\n$\nProchaines étapes:$\n1. Redémarrer OBS Studio$\n2. Outils → Schillo — Affichage Biblique$\n3. Ajouter une Source Navigateur → http://127.0.0.1:9876$\n$\nPour télécharger les Bibles:$\n• Démarrer → Schillo → Télécharger les Bibles"
SectionEnd

; ── Désinstallation ───────────────────────────────────────────────────────────
Section "Uninstall"
  Delete "$INSTDIR\obs-plugins\64bit\schillo.dll"
  RMDir /r "$INSTDIR\data\obs-plugins\schillo"
  RMDir /r "$SMPROGRAMS\Schillo"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PLUGIN_NAME}"
  MessageBox MB_OK "Schillo a été désinstallé."
SectionEnd
