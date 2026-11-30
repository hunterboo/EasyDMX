#include "OngletReglages.h"
#include "../Preferences.h"
#include "../PluginProcessor.h"

using namespace ui;

namespace
{
    juce::File dossierShows()
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("EasyDMX");
    }

    // Cherche "EasyDMX Projection.exe" à côté d'EasyDMX (exe ou VST3), en remontant les dossiers
    juce::File chercherExeProjection()
    {
        const juce::String nom ("EasyDMX Projection.exe");
        auto dossier = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
        for (int i = 0; i < 8 && dossier.exists(); ++i)
        {
            for (auto f : { dossier.getChildFile (nom),
                            dossier.getChildFile ("EasyDMX Projection").getChildFile (nom),
                            dossier.getChildFile ("EasyDMXProjection_artefacts").getChildFile ("Release").getChildFile (nom) })
                if (f.existsAsFile())
                    return f;
            const auto parent = dossier.getParentDirectory();
            if (parent == dossier)
                break;
            dossier = parent;
        }
        return {};
    }
}

OngletReglages::OngletReglages (EasyDmxProcessor& p) : proc (p)
{
    titreFichier.setText (fr ("Fichier de show"), juce::dontSendNotification);
    titreMidi.setText (fr ("Canaux MIDI"), juce::dontSendNotification);
    labelPresets.setText (fr ("Presets :"), juce::dontSendNotification);
    labelBanques.setText (fr ("Banques :"), juce::dontSendNotification);
    aideMidi.setText (fr ("Note N sur le canal des presets = preset N de la banque active. "
                          "Note N sur le canal des banques = banque N. "
                          "\"Tous\" accepte tous les canaux sauf celui des banques."),
                      juce::dontSendNotification);

    for (auto* lbl : { &titreFichier, &titreMidi })
    {
        lbl->setFont (police (15.0f, juce::Font::bold));
        lbl->setColour (juce::Label::textColourId, accent);
        addAndMakeVisible (*lbl);
    }
    for (auto* lbl : { &cheminFichier, &labelPresets, &labelBanques, &aideMidi })
    {
        lbl->setColour (juce::Label::textColourId, texteClair);
        addAndMakeVisible (*lbl);
    }
    aideMidi.setColour (juce::Label::textColourId, texteDoux);

    bNouveau.setButtonText (fr ("Nouveau (parc par défaut)"));
    bOuvrir.setButtonText (fr ("Ouvrir…"));
    bEnregistrer.setButtonText (fr ("Enregistrer"));
    bEnregistrerSous.setButtonText (fr ("Enregistrer sous…"));
    bNouveau.onClick = [this] { nouveau(); };
    bOuvrir.onClick = [this] { ouvrir(); };
    bEnregistrer.onClick = [this] { enregistrer(); };
    bEnregistrerSous.onClick = [this] { enregistrerSous(); };
    for (auto* b : { &bNouveau, &bOuvrir, &bEnregistrer, &bEnregistrerSous })
    {
        styleBouton (*b);
        addAndMakeVisible (*b);
    }

    canalPresets.addItem (fr ("Tous"), 100);
    for (int c = 1; c <= 16; ++c)
    {
        canalPresets.addItem (fr ("Canal ") + juce::String (c), c);
        canalBanques.addItem (fr ("Canal ") + juce::String (c), c);
    }
    canalPresets.onChange = [this] { appliquerCanaux(); };
    canalBanques.onChange = [this] { appliquerCanaux(); };
    addAndMakeVisible (canalPresets);
    addAndMakeVisible (canalBanques);

    // --- Projection d'images et de vidéos
    titreProjection.setText (fr ("Projection (images et vidéos)"), juce::dontSendNotification);
    titreProjection.setFont (police (15.0f, juce::Font::bold));
    titreProjection.setColour (juce::Label::textColourId, accent);
    labelEcran.setText (fr ("Écran :"), juce::dontSendNotification);
    aideProjection.setText (fr ("EasyDMX Projection affiche le média des presets en plein écran. "
                                "Lancez-la une fois par séance (bouton ci-dessus), elle reçoit les ordres d'EasyDMX en local."),
                            juce::dontSendNotification);
    for (auto* lbl : { &titreProjection, &labelEcran, &cheminExe, &aideProjection })
        addAndMakeVisible (*lbl);
    labelEcran.setColour (juce::Label::textColourId, texteClair);
    cheminExe.setColour (juce::Label::textColourId, texteClair);
    aideProjection.setColour (juce::Label::textColourId, texteDoux);

    ecran.addItem (fr ("Automatique (2e écran)"), 100);
    for (int n = 1; n <= 4; ++n)
        ecran.addItem (fr ("Écran ") + juce::String (n), n);
    ecran.setSelectedId (juce::jmax (1, preferences().getIntValue ("ecranProjection", 100)), juce::dontSendNotification);
    ecran.onChange = [this]
    {
        const int id = ecran.getSelectedId();
        preferences().setValue ("ecranProjection", id);
        proc.getProjection().ecran (id == 100 ? 0 : id);
    };
    addAndMakeVisible (ecran);

    bChoisirExe.setButtonText (fr ("Emplacement de l'application…"));
    bLancer.setButtonText (fr ("Lancer la projection"));
    bChoisirExe.onClick = [this] { choisirExeProjection(); };
    bLancer.onClick = [this] { lancerProjection(); };
    bDossierMedias.setButtonText (fr ("Dossier des médias…"));
    bDossierMedias.setTooltip (fr ("Si les images n'apparaissent pas sur cet ordinateur : choisissez le dossier qui les contient "
                                   "(les sous-dossiers sont fouillés, les fichiers sont retrouvés par leur nom)"));
    bDossierMedias.onClick = [this] { choisirDossierMedias(); };
    cheminMedias.setColour (juce::Label::textColourId, texteClair);
    addAndMakeVisible (cheminMedias);
    for (auto* b : { &bChoisirExe, &bLancer, &bDossierMedias })
    {
        styleBouton (*b);
        addAndMakeVisible (*b);
    }

    // --- Langue de l'interface
    titreLangue.setText (fr ("Langue"), juce::dontSendNotification);
    titreLangue.setFont (police (15.0f, juce::Font::bold));
    titreLangue.setColour (juce::Label::textColourId, accent);
    labelLangue.setText (fr ("Langue :"), juce::dontSendNotification);
    labelLangue.setColour (juce::Label::textColourId, texteClair);
    aideLangue.setText (fr ("Changement immédiat, mémorisé sur cet ordinateur."),
                        juce::dontSendNotification);
    aideLangue.setColour (juce::Label::textColourId, texteDoux);
    for (auto* lbl : { &titreLangue, &labelLangue, &aideLangue })
        addAndMakeVisible (*lbl);

    // Noms des langues toujours écrits dans leur propre langue
    langue.addItem (fr ("Automatique (langue de Windows)"), 1 + (int) easydmx::ChoixLangue::Automatique);
    langue.addItem (juce::String::fromUTF8 ("Français"), 1 + (int) easydmx::ChoixLangue::Francais);
    langue.addItem ("English", 1 + (int) easydmx::ChoixLangue::Anglais);
    langue.setSelectedId (1 + (int) easydmx::choixLangue(), juce::dontSendNotification);
    langue.onChange = [this]
    {
        const auto choix = (easydmx::ChoixLangue) (langue.getSelectedId() - 1);
        const bool avant = easydmx::interfaceEnAnglais();
        easydmx::choisirLangue (choix);
        if (easydmx::interfaceEnAnglais() != avant && onLangueChangee != nullptr)
            onLangueChangee();
    };
    addAndMakeVisible (langue);

    rafraichir();
}

juce::PropertiesFile& OngletReglages::preferences()
{
    return easydmx::preferences();
}

void OngletReglages::choisirDossierMedias()
{
    juce::File actuel;
    {
        const juce::ScopedLock l (proc.getMoteur().verrou);
        actuel = proc.getMoteur().dossierMedias;
    }
    selecteur = std::make_unique<juce::FileChooser> (fr ("Dossier où se trouvent les images et vidéos sur cet ordinateur"),
                                                     actuel.isDirectory() ? actuel : proc.fichierShow.getParentDirectory());
    selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                            [this] (const juce::FileChooser& fc)
    {
        const auto d = fc.getResult();
        if (! d.isDirectory())
            return;
        preferences().setValue ("dossierMedias", d.getFullPathName());
        preferences().saveIfNeeded();
        {
            auto& m = proc.getMoteur();
            const juce::ScopedLock l (m.verrou);
            m.dossierMedias = d;
        }
        proc.getMoteur().viderCacheMedias();
        rafraichir();
        if (onShowRemplace)
            onShowRemplace();   // redessine les miniatures des presets
    });
}

juce::File OngletReglages::exeProjection()
{
    const juce::File memorise (preferences().getValue ("exeProjection"));
    if (memorise.existsAsFile())
        return memorise;
    return chercherExeProjection();
}

void OngletReglages::choisirExeProjection()
{
    const auto actuel = exeProjection();
    selecteur = std::make_unique<juce::FileChooser> (fr ("Où se trouve « EasyDMX Projection.exe » ?"),
                                                     actuel.existsAsFile() ? actuel : juce::File(), "*.exe");
    selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                            [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult().existsAsFile())
        {
            preferences().setValue ("exeProjection", fc.getResult().getFullPathName());
            preferences().saveIfNeeded();
            rafraichir();
        }
    });
}

void OngletReglages::lancerProjection()
{
    const auto exe = exeProjection();
    if (! exe.existsAsFile())
    {
        choisirExeProjection();
        return;
    }
    const int id = ecran.getSelectedId();
    exe.startAsProcess ("--ecran " + juce::String (id == 100 ? 0 : id));
}

void OngletReglages::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void OngletReglages::resized()
{
    auto zone = getLocalBounds().reduced (16);

    titreFichier.setBounds (zone.removeFromTop (26));
    cheminFichier.setBounds (zone.removeFromTop (24));
    auto lb = zone.removeFromTop (36);
    for (auto* b : { &bNouveau, &bOuvrir, &bEnregistrer, &bEnregistrerSous })
        b->setBounds (lb.removeFromLeft (190).reduced (3));

    zone.removeFromTop (24);
    titreMidi.setBounds (zone.removeFromTop (26));
    auto l1 = zone.removeFromTop (32);
    labelPresets.setBounds (l1.removeFromLeft (90));
    canalPresets.setBounds (l1.removeFromLeft (160).reduced (2));
    auto l2 = zone.removeFromTop (32);
    labelBanques.setBounds (l2.removeFromLeft (90));
    canalBanques.setBounds (l2.removeFromLeft (160).reduced (2));
    aideMidi.setBounds (zone.removeFromTop (44));

    zone.removeFromTop (16);
    titreProjection.setBounds (zone.removeFromTop (26));
    cheminExe.setBounds (zone.removeFromTop (24));
    auto l3 = zone.removeFromTop (34);
    labelEcran.setBounds (l3.removeFromLeft (60));
    ecran.setBounds (l3.removeFromLeft (220).reduced (2));
    l3.removeFromLeft (10);
    bChoisirExe.setBounds (l3.removeFromLeft (240).reduced (3));
    bLancer.setBounds (l3.removeFromLeft (190).reduced (3));
    auto l4 = zone.removeFromTop (34);
    bDossierMedias.setBounds (l4.removeFromLeft (240).reduced (3));
    l4.removeFromLeft (10);
    cheminMedias.setBounds (l4);
    aideProjection.setBounds (zone.removeFromTop (40));

    zone.removeFromTop (12);
    auto l5 = zone.removeFromTop (32);
    titreLangue.setBounds (l5.removeFromLeft (110));
    labelLangue.setBounds (l5.removeFromLeft (90));
    langue.setBounds (l5.removeFromLeft (300).reduced (2));
    l5.removeFromLeft (12);
    aideLangue.setBounds (l5);
}

void OngletReglages::rafraichir()
{
    cheminFichier.setText (proc.fichierShow == juce::File()
                               ? fr ("Pas encore enregistré (le show est gardé dans le projet Ableton)")
                               : proc.fichierShow.getFullPathName(),
                           juce::dontSendNotification);

    const auto exe = exeProjection();
    cheminExe.setText (exe.existsAsFile() ? exe.getFullPathName()
                                          : fr ("Application EasyDMX Projection : emplacement à indiquer"),
                       juce::dontSendNotification);

    auto& m = proc.getMoteur();
    int cp = 0, cb = 15;
    juce::File medias;
    {
        const juce::ScopedLock l (m.verrou);
        cp = m.show.canalPresets;
        cb = m.show.canalBanques;
        medias = m.dossierMedias;
    }
    cheminMedias.setText (medias.isDirectory() ? medias.getFullPathName()
                                               : fr ("Médias cherchés à côté du fichier de show (dossiers medias et images)"),
                          juce::dontSendNotification);
    majEnCours = true;
    canalPresets.setSelectedId (cp == 0 ? 100 : cp, juce::dontSendNotification);
    canalBanques.setSelectedId (cb, juce::dontSendNotification);
    majEnCours = false;
}

void OngletReglages::appliquerCanaux()
{
    if (majEnCours)
        return;

    auto& m = proc.getMoteur();
    const juce::ScopedLock l (m.verrou);
    const int id = canalPresets.getSelectedId();
    m.show.canalPresets = id == 100 ? 0 : id;
    m.show.canalBanques = juce::jmax (1, canalBanques.getSelectedId());
    m.majTopologie();
}

void OngletReglages::nouveau()
{
    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, fr ("Nouveau show"),
        fr ("Remplacer le show actuel par le parc par défaut (4 projecteurs, une banque vide) ?"),
        fr ("Remplacer"), fr ("Annuler"), this,
        juce::ModalCallbackFunction::create ([this] (int r)
        {
            if (r != 1)
                return;
            proc.getMoteur().remplacerShow (Show::parDefaut());
            proc.setFichierShow (juce::File());
            rafraichir();
            if (onShowRemplace)
                onShowRemplace();
        }));
}

void OngletReglages::ouvrir()
{
    dossierShows().createDirectory();
    selecteur = std::make_unique<juce::FileChooser> (fr ("Ouvrir un show"), dossierShows(), "*.json");
    selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                            [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile())
            return;

        juce::String err;
        if (! proc.ouvrirShow (f, err))
        {
            message (this, fr ("Ouverture impossible"), err);
            return;
        }
        rafraichir();
        if (onShowRemplace)
            onShowRemplace();
    });
}

void OngletReglages::enregistrer()
{
    if (proc.fichierShow == juce::File())
    {
        enregistrerSous();
        return;
    }

    if (! proc.enregistrerShow (proc.fichierShow))
        message (this, fr ("Enregistrement impossible"), proc.fichierShow.getFullPathName());
    rafraichir();
}

void OngletReglages::enregistrerSous()
{
    dossierShows().createDirectory();
    const auto defaut = proc.fichierShow != juce::File() ? proc.fichierShow
                                                         : dossierShows().getChildFile ("Mon show.json");
    selecteur = std::make_unique<juce::FileChooser> (fr ("Enregistrer le show"), defaut, "*.json");
    selecteur->launchAsync (juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting,
                            [this] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File())
            return;
        if (! f.hasFileExtension ("json"))
            f = f.withFileExtension ("json");

        if (! proc.enregistrerShow (f))
            message (this, fr ("Enregistrement impossible"), f.getFullPathName());
        rafraichir();
    });
}
