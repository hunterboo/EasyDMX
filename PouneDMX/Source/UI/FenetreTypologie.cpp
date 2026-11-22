#include "FenetreTypologie.h"
#include <iterator>

using namespace ui;

namespace
{
    const TypeCanal typesOrdre[] = { TypeCanal::Intensite, TypeCanal::Couleur, TypeCanal::Strobe,
                                     TypeCanal::Mouvement, TypeCanal::Vitesse, TypeCanal::Mode,
                                     TypeCanal::Autre };
    constexpr int idTeintePerso = 98;
    constexpr int idTeinteAutre = 99;

    // Sélecteur de couleur libre (dans une bulle)
    struct SelecteurTeinte : public juce::ColourSelector, private juce::ChangeListener
    {
        explicit SelecteurTeinte (juce::Colour c)
            : juce::ColourSelector (juce::ColourSelector::showColourspace | juce::ColourSelector::showSliders)
        {
            setCurrentColour (c);
            setSize (280, 260);
            addChangeListener (this);
        }
        ~SelecteurTeinte() override { removeChangeListener (this); }
        void changeListenerCallback (juce::ChangeBroadcaster*) override
        {
            if (onChange)
                onChange (getCurrentColour());
        }
        std::function<void (juce::Colour)> onChange;
    };
}

// ---------------------------------------------------------------- Ligne
class EditeurTypologie::Ligne : public juce::Component
{
public:
    Ligne (CanalProfil& c, bool verrouPropose) : canal (c)
    {
        nom.setText (canal.nom, juce::dontSendNotification);
        nom.setFont (police (14.0f, juce::Font::bold));
        nom.setColour (juce::Label::textColourId, texteClair);
        addAndMakeVisible (nom);

        plages.setText (canal.resumePlages(), juce::dontSendNotification);
        plages.setFont (police (11.5f));
        plages.setColour (juce::Label::textColourId, texteDoux);
        addAndMakeVisible (plages);

        for (int i = 0; i < (int) std::size (typesOrdre); ++i)
            type.addItem (typologie::nom (typesOrdre[i]), i + 1);
        for (int i = 0; i < (int) std::size (typesOrdre); ++i)
            if (typesOrdre[i] == canal.type)
                type.setSelectedId (i + 1, juce::dontSendNotification);
        type.onChange = [this]
        {
            canal.type = typesOrdre[type.getSelectedId() - 1];
            majEtat();
        };
        addAndMakeVisible (type);

        remplirTeintes();
        teinte.onChange = [this] { choisirTeinte(); };
        addAndMakeVisible (teinte);

        verrou.setButtonText (fr ("Verrouiller à 0"));
        verrou.setToggleState (canal.type == TypeCanal::Mode, juce::dontSendNotification);
        verrou.setColour (juce::ToggleButton::textColourId, texteClair);
        verrou.setVisible (verrouPropose);
        addChildComponent (verrou);
        verrouVisible = verrouPropose;

        majEtat();
    }

    bool verrouiller() const { return verrouVisible && canal.type == TypeCanal::Mode && verrou.getToggleState(); }

    void resized() override
    {
        auto r = getLocalBounds().reduced (6, 4);
        auto gauche = r.removeFromLeft (230);
        nom.setBounds (gauche.removeFromTop (gauche.getHeight() / 2));
        plages.setBounds (gauche);
        r.removeFromLeft (8);
        type.setBounds (r.removeFromLeft (170).withSizeKeepingCentre (170, 26));
        r.removeFromLeft (8);
        apercu = r.removeFromLeft (22).withSizeKeepingCentre (18, 18);
        r.removeFromLeft (6);
        teinte.setBounds (r.removeFromLeft (170).withSizeKeepingCentre (170, 26));
        r.removeFromLeft (10);
        verrou.setBounds (r.withSizeKeepingCentre (r.getWidth(), 26));
    }

    void paint (juce::Graphics& g) override
    {
        g.setColour (panneau);
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 6.0f);

        if (canal.type == TypeCanal::Couleur)
        {
            g.setColour (canal.teinte);
            g.fillEllipse (apercu.toFloat());
            g.setColour (texteDoux);
            g.drawEllipse (apercu.toFloat(), 1.0f);
        }
    }

private:
    void remplirTeintes()
    {
        teinte.clear (juce::dontSendNotification);
        const auto& liste = typologie::teintes();
        int choisi = 0;
        for (int i = 0; i < (int) liste.size(); ++i)
        {
            teinte.addItem (juce::String::fromUTF8 (liste[(size_t) i].nom), i + 1);
            if (juce::Colour (liste[(size_t) i].argb) == canal.teinte)
                choisi = i + 1;
        }
        if (choisi == 0)
        {
            teinte.addItem (fr ("Personnalisée"), idTeintePerso);
            choisi = idTeintePerso;
        }
        teinte.addSeparator();
        teinte.addItem (fr ("Autre couleur…"), idTeinteAutre);
        teinte.setSelectedId (choisi, juce::dontSendNotification);
    }

    void choisirTeinte()
    {
        const int id = teinte.getSelectedId();
        const auto& liste = typologie::teintes();

        if (id >= 1 && id <= (int) liste.size())
        {
            canal.teinte = juce::Colour (liste[(size_t) (id - 1)].argb);
            remplirTeintes();
            repaint();
        }
        else if (id == idTeinteAutre)
        {
            auto selecteur = std::make_unique<SelecteurTeinte> (canal.teinte);
            selecteur->onChange = [this] (juce::Colour c)
            {
                canal.teinte = c;
                repaint();
            };
            juce::CallOutBox::launchAsynchronously (std::move (selecteur), teinte.getScreenBounds(), nullptr);
            remplirTeintes();
            teinte.setSelectedId (idTeintePerso, juce::dontSendNotification);
        }
    }

    void majEtat()
    {
        const bool estCouleur = canal.type == TypeCanal::Couleur;
        teinte.setEnabled (estCouleur);
        teinte.setAlpha (estCouleur ? 1.0f : 0.35f);
        verrou.setEnabled (canal.type == TypeCanal::Mode);
        verrou.setAlpha (canal.type == TypeCanal::Mode ? 1.0f : 0.35f);
        repaint();
    }

    CanalProfil& canal;
    juce::Label nom, plages;
    juce::ComboBox type, teinte;
    juce::ToggleButton verrou;
    juce::Rectangle<int> apercu;
    bool verrouVisible = false;
};

// ---------------------------------------------------------------- Éditeur
EditeurTypologie::EditeurTypologie (const Profil& p, bool verrouPropose, Callback cb)
    : profil (p), proposerVerrou (verrouPropose), onValider (std::move (cb))
{
    entete.setText (profil.fabricant + "  -  " + profil.modele + "  (" + juce::String (profil.nbCanaux())
                        + " canaux)", juce::dontSendNotification);
    entete.setFont (police (16.0f, juce::Font::bold));
    entete.setColour (juce::Label::textColourId, accent);
    addAndMakeVisible (entete);

    explication.setText (fr ("Vérifiez le type de chaque canal (détecté d'après son nom) et la teinte des canaux Couleur. "
                             "Le type décide du fondu, du master, du bouton Noir et de la prévisualisation."),
                         juce::dontSendNotification);
    explication.setColour (juce::Label::textColourId, texteDoux);
    addAndMakeVisible (explication);

    for (auto& c : profil.canaux)
    {
        lignes.push_back (std::make_unique<Ligne> (c, proposerVerrou));
        contenu.addAndMakeVisible (*lignes.back());
    }
    vue.setViewedComponent (&contenu, false);
    vue.setScrollBarsShown (true, false);
    addAndMakeVisible (vue);

    masterSurCouleurs.setButtonText (fr ("Pas de dimmer : l'intensité des couleurs fait le niveau (le master s'applique aux couleurs)"));
    masterSurCouleurs.setToggleState (profil.masterSurCouleurs, juce::dontSendNotification);
    masterSurCouleurs.setColour (juce::ToggleButton::textColourId, texteClair);
    addAndMakeVisible (masterSurCouleurs);

    boutonValider.setButtonText ("Valider");
    boutonAnnuler.setButtonText ("Annuler");
    boutonValider.onClick = [this] { valider(); };
    boutonAnnuler.onClick = [this] { fermer(); };
    styleBouton (boutonValider);
    styleBouton (boutonAnnuler);
    boutonValider.setColour (juce::TextButton::buttonColourId, accent.darker (0.3f));
    addAndMakeVisible (boutonValider);
    addAndMakeVisible (boutonAnnuler);

    setSize (820, juce::jmin (720, 190 + 48 * profil.nbCanaux()));
}

EditeurTypologie::~EditeurTypologie() = default;

void EditeurTypologie::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void EditeurTypologie::resized()
{
    auto r = getLocalBounds().reduced (14);
    entete.setBounds (r.removeFromTop (26));
    explication.setBounds (r.removeFromTop (40));

    auto bas = r.removeFromBottom (36);
    boutonValider.setBounds (bas.removeFromRight (120).reduced (2));
    boutonAnnuler.setBounds (bas.removeFromRight (120).reduced (2));
    masterSurCouleurs.setBounds (r.removeFromBottom (30));
    r.removeFromBottom (6);

    vue.setBounds (r);
    const int largeur = r.getWidth() - vue.getScrollBarThickness();
    contenu.setSize (largeur, 48 * (int) lignes.size());
    for (int i = 0; i < (int) lignes.size(); ++i)
        lignes[(size_t) i]->setBounds (0, i * 48, largeur, 46);
}

void EditeurTypologie::valider()
{
    profil.masterSurCouleurs = masterSurCouleurs.getToggleState();

    std::vector<bool> verrouiller;
    for (auto& l : lignes)
        verrouiller.push_back (l->verrouiller());

    if (onValider)
        onValider (profil, verrouiller);

    fermer();
}

void EditeurTypologie::fermer()
{
    if (auto* dw = findParentComponentOfClass<juce::DialogWindow>())
        dw->exitModalState (0);
}

void EditeurTypologie::ouvrir (juce::Component* parent, const juce::String& titre, const Profil& profil,
                               bool proposerVerrou, Callback onValider)
{
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (new EditeurTypologie (profil, proposerVerrou, std::move (onValider)));
    o.dialogTitle = titre;
    o.dialogBackgroundColour = fond;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = true;
    o.componentToCentreAround = parent;
    o.launchAsync();
}
