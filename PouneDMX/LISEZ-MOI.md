# Poune DMX — V1, étape 1

Squelette du VST : il compile un **VST3** et une version **autonome (.exe)**, avec :

- les quatre onglets (Patch, Faders, Presets, Réglages), encore vides ;
- le **voyant Enttec** : vert = connectée, orange = déjà utilisée, rouge = absente ou pilote manquant ;
- l'affichage de la **dernière note MIDI** reçue (numéro, nom façon Ableton, canal) ;
- le **tempo** et l'état lecture/arrêt d'Ableton ;
- un bouton **« Test : tout en rouge »** qui allume les 4 projecteurs en rouge (patch actuel).

## Compiler (Visual Studio)

1. Ouvrir Visual Studio, puis **Fichier > Ouvrir > Dossier…** et choisir le dossier du dépôt (`AnimateYourSounds`).
2. Visual Studio détecte le `CMakeLists.txt` et lance la configuration. La première fois, il **télécharge JUCE**
   depuis GitHub : compter quelques minutes (barre de sortie en bas).
3. En haut, dans la liste des configurations, choisir **x64 Release**.
4. **Générer > Générer tout** (Ctrl+Maj+B).

Résultats (dans `out\build\x64-release\PouneDMX\PouneDMX_artefacts\Release\`) :

- `VST3\Poune DMX.vst3`
- `Standalone\Poune DMX.exe`

Si la compilation échoue, copier le texte de la fenêtre **Sortie** et l'envoyer à Claude.

## Tester

1. **Fermer Show Buddy** (il bloque l'Enttec).
2. Lancer `Poune DMX.exe` : le voyant doit passer au **vert**. Cliquer sur « Test : tout en rouge ».
3. Dans Ableton : **Préférences > Plug-ins**, activer le dossier VST3 personnalisé et pointer sur le dossier `VST3`
   ci-dessus, puis « Rescan ». Charger **Poune DMX** sur une piste MIDI, lancer un clip :
   la dernière note et le tempo doivent s'afficher.
4. Ne pas lancer l'exe et le VST en même temps : le second affichera « Enttec déjà utilisée » (voyant orange).
