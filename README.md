# MBK TRACK Bass - Log Drum VST3

Synthé Log Drum (Amapiano / Afro) : clavier jouable à la souris ou par un contrôleur MIDI externe,
21 paramètres analogiques (pitch drop, glide, LFO, ADSR, body, click, drive, sub, filtre + enveloppe).

## Compiler avec GitHub (rien à installer sur ton PC)
1. Crée un dépôt sur github.com (ex: `MBK-TRACK-Bass`).
2. Envoie TOUT le contenu de ce dossier à la racine du dépôt (y compris le dossier caché `.github`).
3. Onglet **Actions** : le build démarre tout seul (15-25 min la 1re fois, JUCE est téléchargé).
4. Quand c'est vert : ouvre le run > **Artifacts** > télécharge `MBK_TRACK_Bass_Installer` (le Setup.exe).
5. Lance le Setup, puis rescanne les plugins dans ton DAW (FL Studio : Options > Manage plugins > Find installed plugins).

Release publique : `git tag v1.0.0 && git push --tags` -> le Setup.exe apparaît dans **Releases**.

## Modifier le son / l'interface
- Valeurs par défaut et paramètres : `Source/PluginProcessor.cpp` (fonction `createLayout`)
- Moteur sonore : `Source/LogDrumVoice.h`
- Interface : `Source/PluginEditor.cpp`
- Version de l'installeur : `installer/MBK_TRACK_Bass.iss` (ligne `AppVersion`)
