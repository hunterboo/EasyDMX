# EasyDMX

Le dossier produit deux programmes :

- **EasyDMX** : un **VST3** pour Ableton et une version **autonome (.exe)** ;
- **EasyDMX Projection** : l'application qui affiche les images et vidéos des presets.

## Compiler (Visual Studio)

1. Ouvrir Visual Studio, puis **Fichier > Ouvrir > Dossier…** et choisir le dossier du dépôt (`EasyDMX`).
2. Visual Studio détecte le `CMakeLists.txt` et lance la configuration. La première fois, il **télécharge JUCE**
   depuis GitHub : compter quelques minutes (fenêtre Sortie en bas).
3. En haut, dans la liste des configurations, choisir **x64 Release**.
4. **Générer > Tout générer** (Ctrl+Maj+B).

Résultats, dans `out\build\x64-release\EasyDMX\` :

- `EasyDMX_artefacts\Release\VST3\EasyDMX.vst3`
- `EasyDMX_artefacts\Release\Standalone\EasyDMX.exe`
- `EasyDMXProjection_artefacts\Release\EasyDMX Projection.exe`

Si la compilation échoue, copier le contenu de la **Liste d'erreurs** ou de la fenêtre **Sortie**.

## Tester

1. **Fermer Show Buddy** (il bloque l'Enttec).
2. Lancer `EasyDMX.exe` : le voyant doit passer au **vert**.
3. Dans Ableton : **Préférences > Plug-ins**, activer le dossier VST3 personnalisé et pointer sur le dossier `VST3`
   ci-dessus, puis « Rescan ». Charger **EasyDMX** sur une piste MIDI.
4. Ne pas lancer l'exe et le VST en même temps : le second affichera « Enttec déjà utilisée » (voyant orange).

Les shows sont enregistrés par défaut dans `Documents\EasyDMX`, avec leurs médias dans un sous-dossier `medias`.

## EasyDMX Projection (images et vidéos)

1. Onglet **Réglages** : EasyDMX trouve l'application tout seul si elle est à sa place après la compilation ;
   sinon, **Emplacement de l'application…** pour l'indiquer.
2. **Lancer la projection** : la fenêtre s'ouvre en plein écran sur le 2e écran (F11, Échap ou double-clic : fenêtre / plein écran).
3. Onglet **Presets** > **Média…** : associer une image ou une vidéo au preset sélectionné.
4. **Sur un autre ordinateur**, si les images n'apparaissent pas : **Réglages > Dossier des médias…** et choisir le dossier
   qui contient les images (sous-dossiers compris). EasyDMX retrouve chaque média par son nom de fichier.
5. Le bouton **NOIR IMAGE** du bandeau masque la projection sans toucher à la lumière.

## Langue / Language

L'interface est en français si Windows est en français, en anglais sinon. Pour la changer :
onglet **Réglages > Langue** (Automatique, Français ou English). Le changement est immédiat et mémorisé
sur cet ordinateur ; EasyDMX Projection prend la langue choisie à son prochain lancement.

The interface is in French when Windows is in French, in English otherwise. To change it:
**Settings > Language** tab (Automatic, Français or English). The change applies immediately and is
remembered on this computer; EasyDMX Projection uses the chosen language the next time it starts.

Pour traduire un nouveau texte : l'écrire en français avec `fr ("...")` et ajouter sa traduction dans
`Source/Langue.cpp`.

## Compilation automatique sur GitHub (GitHub Actions)

Le fichier `.github/workflows/build-windows.yml` compile EasyDMX sur une machine Windows de GitHub,
avec les mêmes étapes que « Générer > Tout générer ».

- **Quand** : à chaque push sur `main`, ou à la demande (onglet **Actions** > **Build Windows** > **Run workflow**).
- **Résultat** : en bas de la page du run, le zip **EasyDMX-windows** (VST3, `EasyDMX.exe`, `EasyDMX Projection.exe`),
  conservé 30 jours. Compter 10 à 15 minutes.
- **Version publiée** : créer un tag `v0.2.0` (par exemple) publie aussi le zip dans **Releases**.
- Les exe ne sont pas signés : Windows SmartScreen peut demander une confirmation au premier lancement.
