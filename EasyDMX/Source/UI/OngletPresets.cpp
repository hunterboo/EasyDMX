#include "OngletPresets.h"
#include "../Projection/Protocole.h"

using namespace ui;

// ---------------------------------------------------------------- Modèles
int OngletPresets::ModeleBanques::getNumRows()
{
    const juce::ScopedLock l (onglet.moteur.verrou);
    return (int) onglet.moteur.show.banques.size();
}

void OngletPresets::ModeleBanques::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    const juce::ScopedLock l (onglet.moteur.verrou);
    const auto& banques = onglet.moteur.show.banques;
    if (row < 0 || row >= (int) banques.size())
        return;

    if (selected)
    {
        g.setColour (accent.withAlpha (0.25f));
        g.fillRect (0, 0, w, h);
    }
    g.setColour (texteClair);
    g.setFont (police (14.0f));
    g.drawText (banques[(size_t) row].nom, 10, 0, w - 50, h, juce::Justification::centredLeft, true);
    g.setColour (texteDoux);
    g.setFont (police (12.0f));
    g.drawText (fr ("note ") + juce::String (row), w - 60, 0, 52, h, juce::Justification::centredRight);
}

void OngletPresets::ModeleBanques::selectedRowsChanged (int row)
{
    if (onglet.majEnCours || row < 0)
        return;
    {
        const juce::ScopedLock l (onglet.moteur.verrou);
        onglet.moteur.banqueActive = row;
        onglet.moteur.presetActif = -1;
    }
    onglet.rafraichir();
}

void OngletPresets::ModeleBanques::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
{
    onglet.renommerBanque();
}

int OngletPresets::ModelePresets::getNumRows()
{
    const juce::ScopedLock l (onglet.moteur.verrou);
    const auto& m = onglet.moteur;
    if (m.banqueActive < 0 || m.banqueActive >= (int) m.show.banques.size())
        return 0;
    return (int) m.show.banques[(size_t) m.banqueActive].presets.size();
}

void OngletPresets::ModelePresets::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    const juce::ScopedLock l (onglet.moteur.verrou);
    const auto& m = onglet.moteur;
    if (m.banqueActive < 0 || m.banqueActive >= (int) m.show.banques.size())
        return;
    const auto& presets = m.show.banques[(size_t) m.banqueActive].presets;
    if (row < 0 || row >= (int) presets.size())
        return;

    const auto& p = presets[(size_t) row];
    if (row == m.presetActif)
    {
        g.setColour (accent.withAlpha (0.3f));
        g.fillRect (0, 0, w, h);
        g.setColour (accent);
        g.fillRect (0, 0, 4, h);
    }

    g.setColour (texteDoux);
    g.setFont (police (12.0f));
    g.drawText (fr ("note ") + juce::String (row) + "  " + nomNote (row), 12, 0, 110, h, juce::Justification::centredLeft);

    // Prévisualisation : une jauge par projecteur (valeurs du preset, oscillateurs animés, verrous compris)
    const double temps = m.getTempsMusical();
    std::array<uint8_t, 512> valeurs = p.valeurs;
    for (size_t i = 0; i < 512; ++i)
    {
        const auto& o = p.oscillateurs[i];
        if (o.actif)
            valeurs[i] = (uint8_t) juce::jlimit (0, 255, juce::roundToInt ((float) valeurs[i]
                             + o.amount / 100.0f * 255.0f * o.onde (temps, (int) i)));
        if (m.show.cadenas[i] >= 0)
            valeurs[i] = (uint8_t) m.show.cadenas[i];
    }

    const int nbProj = (int) m.show.projecteurs.size();
    const int largeurJauge = 9, ecart = 4;
    const int largeurJauges = nbProj * (largeurJauge + ecart);
    int x = w - 115 - largeurJauges - 8;

    for (const int index : m.show.indicesParOrdre())
    {
        const auto& proj = m.show.projecteurs[(size_t) index];
        const auto a = Apercu::calculer (proj, valeurs.data());
        auto zone = juce::Rectangle<float> ((float) x, 5.0f, (float) largeurJauge, (float) h - 10.0f);
        dessinerJauge (g, zone, a);

        // Contour orange : ce projecteur a un oscillateur dans ce preset
        bool oscille = false;
        for (int i = 0; i < proj.profil.nbCanaux() && ! oscille; ++i)
        {
            const int c = proj.adresse + i;
            oscille = c >= 1 && c <= 512 && p.oscillateurs[(size_t) (c - 1)].actif;
        }
        if (oscille)
        {
            g.setColour (accent);
            g.drawRoundedRectangle (zone.expanded (1.5f), 2.5f, 1.4f);
        }
        x += largeurJauge + ecart;
    }

    // Miniature du média (image) ou icône film (vidéo)
    const int xNom = 182;
    if (p.media.isNotEmpty())
    {
        const auto f = m.resoudreMedia (p.media);
        auto zone = juce::Rectangle<float> (122.0f, 4.0f, 52.0f, (float) h - 8.0f);
        g.setColour (juce::Colours::black);
        g.fillRoundedRectangle (zone, 3.0f);

        const auto img = onglet.miniature (f);
        if (img.isValid())
        {
            g.drawImage (img, zone.reduced (1.0f), juce::RectanglePlacement::centred);
        }
        else
        {
            // Icône film : cadre + triangle "lecture"
            g.setColour (f.existsAsFile() ? texteDoux : erreur);
            g.drawRoundedRectangle (zone.reduced (1.0f), 3.0f, 1.0f);
            juce::Path tri;
            const auto c = zone.getCentre();
            tri.addTriangle (c.x - 5.0f, c.y - 7.0f, c.x - 5.0f, c.y + 7.0f, c.x + 7.0f, c.y);
            g.fillPath (tri);
        }
    }

    g.setColour (texteClair);
    g.setFont (police (14.0f, row == m.presetActif ? juce::Font::bold : juce::Font::plain));
    g.drawText (p.nom, xNom, 0, w - xNom - 115 - largeurJauges - 16, h, juce::Justification::centredLeft, true);

    g.setColour (texteDoux);
    g.setFont (police (12.0f));
    const auto fonduTexte = p.fondu <= 0.0 ? fr ("coupe franche")
                          : fr ("fondu ") + juce::String (p.fondu, 1) + (p.fonduEnTemps ? fr (" temps") : " s");
    g.drawText (fonduTexte, w - 115, 0, 105, h, juce::Justification::centredRight);
}

void OngletPresets::ModelePresets::listBoxItemClicked (int row, const juce::MouseEvent&)
{
    int banque = 0;
    {
        const juce::ScopedLock l (onglet.moteur.verrou);
        banque = onglet.moteur.banqueActive;
    }
    onglet.moteur.rappelerPreset (banque, row);
    onglet.rafraichir();
}

void OngletPresets::ModelePresets::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
{
    onglet.renommerPreset();
}

// ---------------------------------------------------------------- Onglet
OngletPresets::OngletPresets (Moteur& m) : moteur (m)
{
    titreBanques.setText (fr ("Banques (canal MIDI des banques)"), juce::dontSendNotification);
    titrePresets.setText (fr ("Presets de la banque active : un clic rappelle la scène"), juce::dontSendNotification);
    labelFondu.setText (fr ("Fondu du preset :"), juce::dontSendNotification);
    aide.setText (fr ("\"Nouveau\" et \"Enregistrer\" capturent l'état actuel des faders. "
                      "Note MIDI N = preset N de la banque active. Jauges : aperçu animé par projecteur (contour orange = oscillateur)."),
                  juce::dontSendNotification);
    for (auto* lbl : { &titreBanques, &titrePresets, &labelFondu, &aide })
    {
        lbl->setColour (juce::Label::textColourId, texteDoux);
        addAndMakeVisible (*lbl);
    }

    listeBanques.setModel (&modeleBanques);
    listePresets.setModel (&modelePresets);
    for (auto* lb : { &listeBanques, &listePresets })
    {
        lb->setRowHeight (34);
        lb->setColour (juce::ListBox::backgroundColourId, panneau);
        addAndMakeVisible (*lb);
    }

    struct Def { juce::TextButton* b; const char* texte; std::function<void()> action; };
    const Def defs[] = {
        { &bNouvelleBanque,  "Nouvelle",           [this] { nouvelleBanque(); } },
        { &bRenommerBanque,  "Renommer",           [this] { renommerBanque(); } },
        { &bSupprimerBanque, "Supprimer",          [this] { supprimerBanque(); } },
        { &bNouveau,         "Nouveau (capture)",  [this] { nouveauPreset(); } },
        { &bEnregistrer,     "Enregistrer",        [this] { enregistrerPreset(); } },
        { &bRenommer,        "Renommer",           [this] { renommerPreset(); } },
        { &bSupprimer,       "Supprimer",          [this] { supprimerPreset(); } },
        { &bMonter,          "Monter",             [this] { deplacerPreset (-1); } },
        { &bDescendre,       "Descendre",          [this] { deplacerPreset (1); } },
        { &bMedia,           "Média…",             [this] { choisirMedia(); } },
    };
    for (const auto& d : defs)
    {
        d.b->setButtonText (fr (d.texte));
        d.b->onClick = d.action;
        styleBouton (*d.b);
        addAndMakeVisible (*d.b);
    }
    bEnregistrer.setTooltip (fr ("Remplace le preset en surbrillance par l'état actuel des faders"));

    fondu.setSliderStyle (juce::Slider::LinearHorizontal);
    fondu.setRange (0.0, 16.0, 0.1);
    fondu.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 22);
    fondu.onValueChange = [this] { appliquerFondu(); };
    styleCurseur (fondu);
    addAndMakeVisible (fondu);

    uniteFondu.addItem (fr ("secondes"), 1);
    uniteFondu.addItem (fr ("temps (au tempo)"), 2);
    uniteFondu.onChange = [this] { appliquerFondu(); };
    addAndMakeVisible (uniteFondu);

    rafraichir();
}

void OngletPresets::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void OngletPresets::resized()
{
    auto zone = getLocalBounds().reduced (10);
    aide.setBounds (zone.removeFromBottom (24));

    auto gauche = zone.removeFromLeft (260);
    titreBanques.setBounds (gauche.removeFromTop (22));
    auto bb = gauche.removeFromBottom (34);
    const int wb = bb.getWidth() / 3;
    bNouvelleBanque.setBounds (bb.removeFromLeft (wb).reduced (2));
    bRenommerBanque.setBounds (bb.removeFromLeft (wb).reduced (2));
    bSupprimerBanque.setBounds (bb.reduced (2));
    listeBanques.setBounds (gauche.withTrimmedBottom (4));

    zone.removeFromLeft (14);
    titrePresets.setBounds (zone.removeFromTop (22));

    auto ligneFondu = zone.removeFromBottom (32);
    labelFondu.setBounds (ligneFondu.removeFromLeft (120));
    uniteFondu.setBounds (ligneFondu.removeFromRight (170).reduced (2));
    fondu.setBounds (ligneFondu.reduced (2));

    auto bp = zone.removeFromBottom (36).withTrimmedTop (2);
    const int wp = bp.getWidth() / 7;
    for (auto* b : { &bNouveau, &bEnregistrer, &bRenommer, &bSupprimer, &bMonter, &bDescendre, &bMedia })
        b->setBounds (bp.removeFromLeft (wp).reduced (2));

    listePresets.setBounds (zone.withTrimmedBottom (4));
}

void OngletPresets::animer()
{
    // Les jauges des presets avec oscillateurs bougent en continu
    if (isShowing())
        listePresets.repaint();
}

void OngletPresets::rafraichir()
{
    majEnCours = true;
    int banque = 0;
    {
        const juce::ScopedLock l (moteur.verrou);
        banque = moteur.banqueActive;
    }
    listeBanques.updateContent();
    listeBanques.selectRow (banque, true, true);
    listePresets.updateContent();
    listeBanques.repaint();
    listePresets.repaint();
    majEnCours = false;
    afficherFondu();
}

void OngletPresets::afficherFondu()
{
    double valeur = 0.0;
    bool enTemps = false;
    bool actif = false;
    {
        const juce::ScopedLock l (moteur.verrou);
        const int b = moteur.banqueActive, p = moteur.presetActif;
        if (b >= 0 && b < (int) moteur.show.banques.size()
            && p >= 0 && p < (int) moteur.show.banques[(size_t) b].presets.size())
        {
            const auto& pr = moteur.show.banques[(size_t) b].presets[(size_t) p];
            valeur = pr.fondu;
            enTemps = pr.fonduEnTemps;
            actif = true;
        }
    }

    majEnCours = true;
    fondu.setValue (valeur, juce::dontSendNotification);
    uniteFondu.setSelectedId (enTemps ? 2 : 1, juce::dontSendNotification);
    fondu.setEnabled (actif);
    uniteFondu.setEnabled (actif);
    majEnCours = false;
}

void OngletPresets::appliquerFondu()
{
    if (majEnCours)
        return;

    {
        const juce::ScopedLock l (moteur.verrou);
        const int b = moteur.banqueActive, p = moteur.presetActif;
        if (b < 0 || b >= (int) moteur.show.banques.size())
            return;
        auto& presets = moteur.show.banques[(size_t) b].presets;
        if (p < 0 || p >= (int) presets.size())
            return;
        presets[(size_t) p].fondu = fondu.getValue();
        presets[(size_t) p].fonduEnTemps = uniteFondu.getSelectedId() == 2;
    }
    listePresets.repaint();
}

void OngletPresets::nouvelleBanque()
{
    demanderTexte (this, fr ("Nom de la nouvelle banque"), fr ("Nouvelle banque"), [this] (juce::String nom)
    {
        if (nom.isEmpty())
            return;
        {
            const juce::ScopedLock l (moteur.verrou);
            Banque b;
            b.nom = nom;
            moteur.show.banques.push_back (b);
            moteur.banqueActive = (int) moteur.show.banques.size() - 1;
            moteur.presetActif = -1;
        }
        rafraichir();
    });
}

void OngletPresets::renommerBanque()
{
    juce::String nom;
    int b = 0;
    {
        const juce::ScopedLock l (moteur.verrou);
        b = moteur.banqueActive;
        if (b < 0 || b >= (int) moteur.show.banques.size())
            return;
        nom = moteur.show.banques[(size_t) b].nom;
    }
    demanderTexte (this, fr ("Nom de la banque"), nom, [this, b] (juce::String nouveau)
    {
        if (nouveau.isEmpty())
            return;
        {
            const juce::ScopedLock l (moteur.verrou);
            if (b < (int) moteur.show.banques.size())
                moteur.show.banques[(size_t) b].nom = nouveau;
        }
        rafraichir();
    });
}

void OngletPresets::supprimerBanque()
{
    juce::String nom;
    {
        const juce::ScopedLock l (moteur.verrou);
        if (moteur.show.banques.size() <= 1)
        {
            message (this, fr ("Suppression impossible"), fr ("Il faut garder au moins une banque."));
            return;
        }
        nom = moteur.show.banques[(size_t) moteur.banqueActive].nom;
    }

    juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, fr ("Supprimer la banque"),
        fr ("Supprimer la banque \"") + nom + fr ("\" et tous ses presets ?"), fr ("Supprimer"), fr ("Annuler"), this,
        juce::ModalCallbackFunction::create ([this] (int r)
        {
            if (r != 1)
                return;
            {
                const juce::ScopedLock l (moteur.verrou);
                auto& banques = moteur.show.banques;
                if (banques.size() > 1)
                    banques.erase (banques.begin() + moteur.banqueActive);
                moteur.banqueActive = juce::jlimit (0, (int) banques.size() - 1, moteur.banqueActive);
                moteur.presetActif = -1;
            }
            rafraichir();
        }));
}

void OngletPresets::nouveauPreset()
{
    int nb = 0;
    {
        const juce::ScopedLock l (moteur.verrou);
        if (moteur.banqueActive >= 0 && moteur.banqueActive < (int) moteur.show.banques.size())
            nb = (int) moteur.show.banques[(size_t) moteur.banqueActive].presets.size();
    }

    const auto defaut = juce::String (nb).paddedLeft ('0', 2) + " Preset";
    demanderTexte (this, fr ("Nom du nouveau preset (état actuel des faders)"), defaut, [this] (juce::String nom)
    {
        if (nom.isEmpty())
            return;
        int b = 0;
        {
            const juce::ScopedLock l (moteur.verrou);
            b = moteur.banqueActive;
        }
        moteur.ajouterPresetCapture (b, nom);
        rafraichir();
    });
}

void OngletPresets::enregistrerPreset()
{
    int b = 0, p = -1;
    {
        const juce::ScopedLock l (moteur.verrou);
        b = moteur.banqueActive;
        p = moteur.presetActif;
    }
    if (p < 0)
    {
        message (this, fr ("Aucun preset sélectionné"), fr ("Cliquez d'abord sur le preset à remplacer."));
        return;
    }
    moteur.capturerDans (b, p);
    listePresets.repaint();
}

void OngletPresets::renommerPreset()
{
    juce::String nom;
    int b = 0, p = -1;
    {
        const juce::ScopedLock l (moteur.verrou);
        b = moteur.banqueActive;
        p = moteur.presetActif;
        if (b < 0 || b >= (int) moteur.show.banques.size()
            || p < 0 || p >= (int) moteur.show.banques[(size_t) b].presets.size())
            return;
        nom = moteur.show.banques[(size_t) b].presets[(size_t) p].nom;
    }
    demanderTexte (this, fr ("Nom du preset"), nom, [this, b, p] (juce::String nouveau)
    {
        if (nouveau.isEmpty())
            return;
        {
            const juce::ScopedLock l (moteur.verrou);
            if (b < (int) moteur.show.banques.size() && p < (int) moteur.show.banques[(size_t) b].presets.size())
                moteur.show.banques[(size_t) b].presets[(size_t) p].nom = nouveau;
        }
        rafraichir();
    });
}

void OngletPresets::supprimerPreset()
{
    {
        const juce::ScopedLock l (moteur.verrou);
        const int b = moteur.banqueActive, p = moteur.presetActif;
        if (b < 0 || b >= (int) moteur.show.banques.size())
            return;
        auto& presets = moteur.show.banques[(size_t) b].presets;
        if (p < 0 || p >= (int) presets.size())
            return;
        presets.erase (presets.begin() + p);
        moteur.presetActif = -1;
    }
    rafraichir();
}

void OngletPresets::deplacerPreset (int sens)
{
    {
        const juce::ScopedLock l (moteur.verrou);
        const int b = moteur.banqueActive, p = moteur.presetActif;
        if (b < 0 || b >= (int) moteur.show.banques.size())
            return;
        auto& presets = moteur.show.banques[(size_t) b].presets;
        const int q = p + sens;
        if (p < 0 || p >= (int) presets.size() || q < 0 || q >= (int) presets.size())
            return;
        std::swap (presets[(size_t) p], presets[(size_t) q]);
        moteur.presetActif = q;
    }
    rafraichir();
}

juce::Image OngletPresets::miniature (const juce::File& f)
{
    if (! f.existsAsFile() || ! protocole::estImage (f.getFileExtension()))
        return {};

    const auto cle = f.getFullPathName();
    auto it = miniatures.find (cle);
    if (it != miniatures.end())
        return it->second;

    auto img = juce::ImageFileFormat::loadFrom (f);
    if (img.isValid())
        img = img.rescaled (juce::jmax (1, img.getWidth() * 60 / juce::jmax (1, img.getHeight())), 60,
                            juce::Graphics::mediumResamplingQuality);
    miniatures[cle] = img;
    return img;
}

void OngletPresets::choisirMedia()
{
    int b = 0, p = -1;
    EditeurMedia::Reglages r;
    juce::String nom;
    {
        const juce::ScopedLock l (moteur.verrou);
        b = moteur.banqueActive;
        p = moteur.presetActif;
        if (b < 0 || b >= (int) moteur.show.banques.size()
            || p < 0 || p >= (int) moteur.show.banques[(size_t) b].presets.size())
        {
            p = -1;
        }
        else
        {
            const auto& pr = moteur.show.banques[(size_t) b].presets[(size_t) p];
            nom = pr.nom;
            r.son = pr.mediaSon;
            r.fin = pr.mediaFin;
            r.noirSiVide = pr.mediaNoirSiVide;
            r.fichier = moteur.resoudreMedia (pr.media);
        }
    }
    if (p < 0)
    {
        message (this, fr ("Aucun preset sélectionné"), fr ("Cliquez d'abord sur le preset auquel associer un média."));
        return;
    }

    EditeurMedia::ouvrir (this, fr ("Média : ") + nom, r, [this, b, p] (const EditeurMedia::Reglages& choix)
    {
        juce::String chemin;
        bool avertir = false;

        if (choix.fichier != juce::File())
        {
            juce::File dossier;
            {
                const juce::ScopedLock l (moteur.verrou);
                dossier = moteur.dossierShow;
            }

            if (dossier != juce::File())
            {
                // Copie dans le dossier "medias" du show, chemin relatif (show transportable)
                auto medias = dossier.getChildFile ("medias");
                medias.createDirectory();
                auto cible = medias.getChildFile (choix.fichier.getFileName());
                if (! choix.fichier.isAChildOf (medias))
                {
                    if (cible.existsAsFile() && cible.getSize() != choix.fichier.getSize())
                        cible = cible.getNonexistentSibling();
                    if (! cible.existsAsFile())
                        choix.fichier.copyFileTo (cible);
                }
                else
                {
                    cible = choix.fichier;
                }
                chemin = cible.getRelativePathFrom (dossier).replaceCharacter ('\\', '/');
            }
            else
            {
                chemin = choix.fichier.getFullPathName();
                avertir = true;
            }
        }

        {
            const juce::ScopedLock l (moteur.verrou);
            if (b < (int) moteur.show.banques.size() && p < (int) moteur.show.banques[(size_t) b].presets.size())
            {
                auto& pr = moteur.show.banques[(size_t) b].presets[(size_t) p];
                pr.media = chemin;
                pr.mediaSon = choix.son;
                pr.mediaFin = choix.fin;
                pr.mediaNoirSiVide = choix.noirSiVide;
            }
        }
        listePresets.repaint();

        if (avertir)
            message (this, fr ("Show non enregistré"),
                     fr ("Le média est référencé par son chemin complet. Enregistrez le show (onglet Réglages) puis "
                         "réassociez le média pour qu'il soit copié dans le dossier \"medias\" du show."));
    });
}
