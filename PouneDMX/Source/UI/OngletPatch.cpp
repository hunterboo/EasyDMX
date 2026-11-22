#include "OngletPatch.h"

using namespace ui;

// ---------------------------------------------------------------- Grille
juce::Rectangle<float> GrilleCanaux::cellule (int canal) const
{
    const int i = canal - 1;
    const float w = (float) getWidth() / colonnes;
    const float h = (float) getHeight() / lignes;
    return { (float) (i % colonnes) * w, (float) (i / colonnes) * h, w, h };
}

void GrilleCanaux::paint (juce::Graphics& g)
{
    g.fillAll (fond);
    g.setFont (police (10.0f));

    const juce::ScopedLock l (moteur.verrou);
    const auto& show = moteur.show;

    for (int c = 1; c <= 512; ++c)
    {
        auto r = cellule (c).reduced (1.0f);
        const int nb = show.nbProprietaires (c);
        const int p = show.proprietaire (c);

        juce::Colour couleurFond = panneau;
        juce::Colour couleurTexte = texteDoux.withAlpha (0.6f);

        if (nb > 1)
        {
            couleurFond = erreur;
            couleurTexte = juce::Colours::white;
        }
        else if (p >= 0)
        {
            const auto col = show.projecteurs[(size_t) p].couleur;
            couleurFond = p == selection ? col : col.withAlpha (0.35f);
            couleurTexte = p == selection ? juce::Colours::white : texteClair;
        }

        g.setColour (couleurFond);
        g.fillRoundedRectangle (r, 2.0f);

        g.setColour (couleurTexte);
        g.drawText (juce::String (c), r, juce::Justification::centred, false);

        // Canal verrouillé : contour orange + barre diagonale (canal inutilisable)
        if (show.cadenas[(size_t) (c - 1)] >= 0)
        {
            g.setColour (accent);
            g.drawRoundedRectangle (r, 2.0f, 1.2f);
            g.drawLine (r.getX() + 2.0f, r.getBottom() - 2.0f, r.getRight() - 2.0f, r.getY() + 2.0f, 1.6f);
        }
    }
}

void GrilleCanaux::mouseDown (const juce::MouseEvent& e)
{
    const int col = juce::jlimit (0, colonnes - 1, (int) (e.position.x / ((float) getWidth() / colonnes)));
    const int lig = juce::jlimit (0, lignes - 1, (int) (e.position.y / ((float) getHeight() / lignes)));
    const int canal = lig * colonnes + col + 1;

    int p = -1;
    {
        const juce::ScopedLock l (moteur.verrou);
        p = moteur.show.proprietaire (canal);
    }
    if (p >= 0 && onSelection)
        onSelection (p);
}

// ---------------------------------------------------------------- Détail
void DetailProjecteur::paint (juce::Graphics& g)
{
    g.setColour (panneau);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 8.0f);

    const juce::ScopedLock l (moteur.verrou);
    const auto& show = moteur.show;
    auto zone = getLocalBounds().reduced (12, 8);

    if (selection < 0 || selection >= (int) show.projecteurs.size())
    {
        g.setColour (texteDoux);
        g.drawText (fr ("Sélectionnez un projecteur"), zone, juce::Justification::centred);
        return;
    }

    const auto& p = show.projecteurs[(size_t) selection];
    g.setColour (texteClair);
    g.setFont (police (15.0f, juce::Font::bold));
    g.drawText (p.nom + "  -  " + p.profil.fabricant + " " + p.profil.modele,
                zone.removeFromTop (24), juce::Justification::centredLeft, true);

    g.setFont (police (13.0f));
    for (int i = 0; i < p.profil.nbCanaux(); ++i)
    {
        const auto& c = p.profil.canaux[(size_t) i];
        const int canal = p.adresse + i;
        auto ligne = zone.removeFromTop (20);

        g.setColour (texteDoux);
        g.drawText ("ch " + juce::String (canal), ligne.removeFromLeft (60), juce::Justification::centredLeft);
        g.setColour (texteClair);
        g.drawText (c.nom, ligne.removeFromLeft (110), juce::Justification::centredLeft, true);

        auto zoneType = ligne.removeFromLeft (150);
        if (c.type == TypeCanal::Couleur)
        {
            g.setColour (c.teinte);
            g.fillEllipse (zoneType.removeFromLeft (14).withSizeKeepingCentre (10, 10).toFloat());
            zoneType.removeFromLeft (4);
            const auto nomT = typologie::nomTeinte (c.teinte);
            g.setColour (texteClair);
            g.drawText (fr ("Couleur ") + (nomT.isNotEmpty() ? nomT.toLowerCase() : fr ("perso")), zoneType,
                        juce::Justification::centredLeft, true);
        }
        else
        {
            g.setColour (texteClair);
            g.drawText (typologie::nom (c.type), zoneType, juce::Justification::centredLeft, true);
        }

        const int verrou = canal >= 1 && canal <= 512 ? show.cadenas[(size_t) (canal - 1)] : -1;
        if (verrou >= 0)
        {
            g.setColour (accent);
            g.drawText (fr ("verrouillé à ") + juce::String (verrou), ligne.removeFromRight (130),
                        juce::Justification::centredRight);
        }

        g.setColour (texteDoux);
        g.drawText (c.resumePlages(), ligne, juce::Justification::centredLeft, true);
    }
}

// ---------------------------------------------------------------- Onglet
OngletPatch::OngletPatch (Moteur& m) : moteur (m), grille (m), detail (m)
{
    titreListe.setText ("Projecteurs", juce::dontSendNotification);
    titreGrille.setText (fr ("Univers 1 : 512 canaux (rouge = chevauchement, barré orange = canal verrouillé)"),
                         juce::dontSendNotification);
    for (auto* lbl : { &titreListe, &titreGrille, &infoConflits })
    {
        lbl->setColour (juce::Label::textColourId, texteDoux);
        addAndMakeVisible (*lbl);
    }
    infoConflits.setColour (juce::Label::textColourId, erreur);

    liste.setModel (this);
    liste.setRowHeight (40);
    liste.setColour (juce::ListBox::backgroundColourId, panneau);
    addAndMakeVisible (liste);

    grille.onSelection = [this] (int p) { selectionner (p); };
    addAndMakeVisible (grille);
    addAndMakeVisible (detail);

    boutonAjouter.setButtonText (fr ("Ajouter (profil DMXis)…"));
    boutonRenommer.setButtonText ("Renommer");
    boutonAdresse.setButtonText (fr ("Adresse…"));
    boutonSupprimer.setButtonText ("Supprimer");
    boutonAjouter.onClick   = [this] { ajouterProjecteur(); };
    boutonRenommer.onClick  = [this] { renommer(); };
    boutonAdresse.onClick   = [this] { changerAdresse(); };
    boutonSupprimer.onClick = [this] { supprimer(); };
    boutonTypologie.setButtonText (fr ("Typologie…"));
    boutonTypologie.onClick = [this] { modifierTypologie(); };
    for (auto* b : { &boutonAjouter, &boutonRenommer, &boutonAdresse, &boutonSupprimer, &boutonTypologie })
    {
        styleBouton (*b);
        addAndMakeVisible (*b);
    }

    rafraichir();
}

void OngletPatch::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void OngletPatch::resized()
{
    auto zone = getLocalBounds().reduced (10);

    auto gauche = zone.removeFromLeft (260);
    titreListe.setBounds (gauche.removeFromTop (22));
    auto boutons = gauche.removeFromBottom (102);
    liste.setBounds (gauche.withTrimmedBottom (6));
    auto l1 = boutons.removeFromTop (32);
    boutonAjouter.setBounds (l1.reduced (2));
    auto l0 = boutons.removeFromTop (34).withTrimmedTop (2);
    boutonTypologie.setBounds (l0.reduced (2));
    auto l2 = boutons.removeFromTop (34).withTrimmedTop (2);
    const int w = l2.getWidth() / 3;
    boutonRenommer.setBounds (l2.removeFromLeft (w).reduced (2));
    boutonAdresse.setBounds (l2.removeFromLeft (w).reduced (2));
    boutonSupprimer.setBounds (l2.reduced (2));

    zone.removeFromLeft (12);
    titreGrille.setBounds (zone.removeFromTop (22));
    grille.setBounds (zone.removeFromTop (juce::jmin (320, zone.getHeight() / 2)));
    infoConflits.setBounds (zone.removeFromTop (22));
    detail.setBounds (zone.withTrimmedTop (4));
}

void OngletPatch::rafraichir()
{
    int nbConflits = 0;
    {
        const juce::ScopedLock l (moteur.verrou);
        for (int c = 1; c <= 512; ++c)
            if (moteur.show.nbProprietaires (c) > 1)
                ++nbConflits;
    }
    infoConflits.setText (nbConflits > 0 ? juce::String (nbConflits) + fr (" canal(aux) utilisé(s) par plusieurs projecteurs")
                                         : juce::String(),
                          juce::dontSendNotification);
    liste.updateContent();
    liste.repaint();
    grille.repaint();
    detail.repaint();
}

int OngletPatch::getNumRows()
{
    const juce::ScopedLock l (moteur.verrou);
    return (int) moteur.show.projecteurs.size();
}

void OngletPatch::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    const juce::ScopedLock l (moteur.verrou);
    if (row < 0 || row >= (int) moteur.show.projecteurs.size())
        return;

    const auto& p = moteur.show.projecteurs[(size_t) row];
    if (selected)
    {
        g.setColour (p.couleur.withAlpha (0.25f));
        g.fillRect (0, 0, w, h);
    }

    g.setColour (p.couleur);
    g.fillRect (0, 4, 4, h - 8);

    g.setColour (texteClair);
    g.setFont (police (14.0f, juce::Font::bold));
    g.drawText (p.nom, 12, 3, w - 16, 18, juce::Justification::centredLeft, true);

    g.setColour (texteDoux);
    g.setFont (police (12.0f));
    g.drawText (p.profil.fabricant + fr (" · canaux ") + juce::String (p.adresse) + fr (" à ")
                    + juce::String (p.dernierCanal()),
                12, 21, w - 16, 16, juce::Justification::centredLeft, true);
}

void OngletPatch::selectedRowsChanged (int lastRowSelected)
{
    grille.selection = lastRowSelected;
    detail.selection = lastRowSelected;
    grille.repaint();
    detail.repaint();
}

void OngletPatch::listBoxItemDoubleClicked (int, const juce::MouseEvent&)
{
    renommer();
}

void OngletPatch::selectionner (int index)
{
    liste.selectRow (index);
}

void OngletPatch::ajouterProjecteur()
{
    auto dossier = juce::File ("C:/Users/Public/Documents/db-audioware/Show Buddy Active/DmxLibrary");
    if (! dossier.isDirectory())
        dossier = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);

    selecteur = std::make_unique<juce::FileChooser> (fr ("Importer un profil DMXis (.dmx)"), dossier, "*.dmx");
    selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                            [this] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (! f.existsAsFile())
            return;

        Profil profil;
        juce::String err;
        if (! Profil::importerDmxis (f, profil, err))
        {
            message (this, fr ("Import impossible"), err);
            return;
        }

        EditeurTypologie::ouvrir (this, fr ("Typologie du projecteur importé"), profil, true,
                                  [this] (const Profil& confirme, const std::vector<bool>& verrouiller)
        {
            int index = 0;
            {
                const juce::ScopedLock l (moteur.verrou);
                auto& show = moteur.show;
                Projecteur p;
                p.profil = confirme;
                p.nom = confirme.modele;
                p.adresse = show.prochaineAdresseLibre (confirme.nbCanaux());
                p.couleur = Show::couleurParDefaut ((int) show.projecteurs.size());

                for (int i = 0; i < (int) verrouiller.size(); ++i)
                {
                    const int canal = p.adresse + i;
                    if (verrouiller[(size_t) i] && canal >= 1 && canal <= 512)
                        show.cadenas[(size_t) (canal - 1)] = 0;
                }

                show.projecteurs.push_back (p);
                index = (int) show.projecteurs.size() - 1;
                moteur.majTopologie();
            }
            rafraichir();
            selectionner (index);
        });
    });
}

void OngletPatch::renommer()
{
    const int i = liste.getSelectedRow();
    juce::String nom;
    {
        const juce::ScopedLock l (moteur.verrou);
        if (i < 0 || i >= (int) moteur.show.projecteurs.size())
            return;
        nom = moteur.show.projecteurs[(size_t) i].nom;
    }

    demanderTexte (this, "Nom du projecteur", nom, [this, i] (juce::String nouveau)
    {
        if (nouveau.isEmpty())
            return;
        {
            const juce::ScopedLock l (moteur.verrou);
            if (i < (int) moteur.show.projecteurs.size())
                moteur.show.projecteurs[(size_t) i].nom = nouveau;
            moteur.majTopologie();
        }
        rafraichir();
    });
}

void OngletPatch::changerAdresse()
{
    const int i = liste.getSelectedRow();
    int adresse = 1;
    {
        const juce::ScopedLock l (moteur.verrou);
        if (i < 0 || i >= (int) moteur.show.projecteurs.size())
            return;
        adresse = moteur.show.projecteurs[(size_t) i].adresse;
    }

    demanderTexte (this, fr ("Adresse DMX (1 à 512)"), juce::String (adresse), [this, i] (juce::String texte)
    {
        const int a = texte.getIntValue();
        if (a < 1 || a > 512)
        {
            message (this, fr ("Adresse invalide"), fr ("Saisissez un nombre entre 1 et 512."));
            return;
        }
        {
            const juce::ScopedLock l (moteur.verrou);
            if (i < (int) moteur.show.projecteurs.size())
                moteur.show.projecteurs[(size_t) i].adresse = a;
            moteur.majTopologie();
        }
        rafraichir();
    });
}

void OngletPatch::supprimer()
{
    const int i = liste.getSelectedRow();
    {
        const juce::ScopedLock l (moteur.verrou);
        if (i < 0 || i >= (int) moteur.show.projecteurs.size())
            return;
        moteur.show.projecteurs.erase (moteur.show.projecteurs.begin() + i);
        moteur.majTopologie();
    }
    liste.deselectAllRows();
    rafraichir();
}

void OngletPatch::modifierTypologie()
{
    const int i = liste.getSelectedRow();
    Profil profil;
    {
        const juce::ScopedLock l (moteur.verrou);
        if (i < 0 || i >= (int) moteur.show.projecteurs.size())
            return;
        profil = moteur.show.projecteurs[(size_t) i].profil;
    }

    EditeurTypologie::ouvrir (this, fr ("Typologie : ") + profil.modele, profil, false,
                              [this] (const Profil& confirme, const std::vector<bool>&)
    {
        {
            // Appliqué à tous les projecteurs du même modèle (ex. les deux PAR)
            const juce::ScopedLock l (moteur.verrou);
            for (auto& p : moteur.show.projecteurs)
                if (p.profil.fabricant == confirme.fabricant && p.profil.modele == confirme.modele
                    && p.profil.nbCanaux() == confirme.nbCanaux())
                    p.profil = confirme;
            moteur.majTopologie();
        }
        rafraichir();
    });
}
