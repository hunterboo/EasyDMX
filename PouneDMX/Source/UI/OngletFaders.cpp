#include "OngletFaders.h"

using namespace ui;

// ---------------------------------------------------------------- Bande
BandeFader::BandeFader (Moteur& m, int c, const juce::String& n, juce::Colour col)
    : canal (c), moteur (m), couleur (col)
{
    nom.setText (n, juce::dontSendNotification);
    nom.setJustificationType (juce::Justification::centred);
    nom.setFont (police (12.0f, juce::Font::bold));
    nom.setColour (juce::Label::textColourId, texteClair);
    nom.setTooltip ("Canal " + juce::String (canal));
    addAndMakeVisible (nom);

    fader.setSliderStyle (juce::Slider::LinearBarVertical);
    fader.setRange (0.0, 255.0, 1.0);
    fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    fader.setColour (juce::Slider::trackColourId, couleur.withAlpha (0.75f));
    fader.setColour (juce::Slider::backgroundColourId, panneau);
    fader.setVelocityBasedMode (false);
    fader.onValueChange = [this]
    {
        if (miseAJourEnCours)
            return;

        const int v = (int) fader.getValue();
        moteur.setValeur (canal, v);

        // Un canal verrouillé suit le fader
        const juce::ScopedLock l (moteur.verrou);
        auto& cad = moteur.show.cadenas[(size_t) (canal - 1)];
        if (cad >= 0)
            cad = v;
    };
    addAndMakeVisible (fader);

    valeur.setJustificationType (juce::Justification::centred);
    valeur.setColour (juce::Label::textColourId, texteClair);
    valeur.setFont (police (12.0f));
    addAndMakeVisible (valeur);

    libelle.setJustificationType (juce::Justification::centred);
    libelle.setColour (juce::Label::textColourId, texteDoux);
    libelle.setFont (police (10.5f));
    libelle.setMinimumHorizontalScale (0.6f);
    addAndMakeVisible (libelle);

    cadenas.setButtonText ("Verrou");
    cadenas.setClickingTogglesState (true);
    cadenas.setTooltip (fr ("Verrouiller ce canal à sa valeur actuelle (ignoré par les presets et le noir)"));
    cadenas.setColour (juce::TextButton::buttonColourId, panneau);
    cadenas.setColour (juce::TextButton::buttonOnColourId, accent);
    cadenas.setColour (juce::TextButton::textColourOffId, texteDoux);
    cadenas.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    cadenas.onClick = [this]
    {
        const juce::ScopedLock l (moteur.verrou);
        moteur.show.cadenas[(size_t) (canal - 1)] = cadenas.getToggleState() ? (int) fader.getValue() : -1;
    };
    addAndMakeVisible (cadenas);
}

void BandeFader::resized()
{
    auto r = getLocalBounds().reduced (3, 0);
    nom.setBounds (r.removeFromTop (20));
    cadenas.setBounds (r.removeFromBottom (24));
    r.removeFromBottom (2);
    libelle.setBounds (r.removeFromBottom (16));
    valeur.setBounds (r.removeFromBottom (18));
    fader.setBounds (r.reduced (8, 2));
}

void BandeFader::paint (juce::Graphics& g)
{
    g.setColour (panneau.withAlpha (0.5f));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f);
}

void BandeFader::mettreAJour (int v, int cad, const juce::String& lib)
{
    if (! fader.isMouseButtonDown())
    {
        miseAJourEnCours = true;
        fader.setValue (v, juce::dontSendNotification);
        miseAJourEnCours = false;
    }

    valeur.setText (juce::String (v), juce::dontSendNotification);
    libelle.setText (lib, juce::dontSendNotification);
    cadenas.setToggleState (cad >= 0, juce::dontSendNotification);
}

// ---------------------------------------------------------------- Contenu
void ContenuFaders::reconstruire()
{
    bandes.clear();
    groupes.clear();

    {
        const juce::ScopedLock l (moteur.verrou);
        for (const auto& p : moteur.show.projecteurs)
        {
            Groupe gr;
            gr.nom = p.nom;
            gr.couleur = p.couleur;
            gr.premier = (int) bandes.size();

            for (int i = 0; i < p.profil.nbCanaux(); ++i)
            {
                const int canal = p.adresse + i;
                if (canal < 1 || canal > 512)
                    continue;
                bandes.push_back (std::make_unique<BandeFader> (moteur, canal, p.profil.canaux[(size_t) i].nom, p.couleur));
            }

            gr.nombre = (int) bandes.size() - gr.premier;
            groupes.push_back (gr);
        }
    }

    for (auto& b : bandes)
        addAndMakeVisible (*b);

    setSize (largeurIdeale(), juce::jmax (getHeight(), 300));
    resized();
    mettreAJourValeurs();
    repaint();
}

int ContenuFaders::largeurIdeale() const
{
    return (int) bandes.size() * largeurBande + (int) groupes.size() * ecartGroupe + 20;
}

void ContenuFaders::resized()
{
    int x = 10;
    for (const auto& gr : groupes)
    {
        for (int i = 0; i < gr.nombre; ++i)
        {
            auto& b = bandes[(size_t) (gr.premier + i)];
            b->setBounds (x, hauteurEntete + 4, largeurBande, getHeight() - hauteurEntete - 8);
            x += largeurBande;
        }
        x += ecartGroupe;
    }
}

void ContenuFaders::paint (juce::Graphics& g)
{
    g.fillAll (fond);

    int x = 10;
    for (const auto& gr : groupes)
    {
        const int w = gr.nombre * largeurBande;
        auto r = juce::Rectangle<int> (x, 2, w, hauteurEntete - 4).toFloat();
        g.setColour (gr.couleur.withAlpha (0.3f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (gr.couleur);
        g.drawRoundedRectangle (r, 6.0f, 1.2f);
        g.setColour (texteClair);
        g.setFont (police (14.0f, juce::Font::bold));
        g.drawText (gr.nom, r.toNearestInt().reduced (8, 0), juce::Justification::centredLeft, true);
        x += w + ecartGroupe;
    }
}

void ContenuFaders::mettreAJourValeurs()
{
    if (bandes.empty())
        return;

    const auto valeurs = moteur.getValeurs();
    const juce::ScopedLock l (moteur.verrou);

    for (auto& b : bandes)
    {
        const int i = b->canal - 1;
        const int cad = moteur.show.cadenas[(size_t) i];
        const int v = cad >= 0 ? cad : (int) valeurs[(size_t) i];
        const auto* cp = moteur.show.canalProfil (b->canal);
        b->mettreAJour (v, cad, cp != nullptr ? cp->libellePour (v) : juce::String());
    }
}

// ---------------------------------------------------------------- Onglet
OngletFaders::OngletFaders (Moteur& m) : moteur (m), contenu (m)
{
    aide.setText (fr ("Réglez les faders, puis enregistrez la scène dans l'onglet Presets. "
                      "\"Verrou\" fige un canal (ex. FUNC des PAR à 0)."),
                  juce::dontSendNotification);
    aide.setColour (juce::Label::textColourId, texteDoux);
    addAndMakeVisible (aide);

    vue.setViewedComponent (&contenu, false);
    vue.setScrollBarsShown (false, true);
    addAndMakeVisible (vue);

    contenu.reconstruire();
}

void OngletFaders::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void OngletFaders::resized()
{
    auto zone = getLocalBounds().reduced (8);
    aide.setBounds (zone.removeFromTop (24));
    vue.setBounds (zone);
    contenu.setSize (juce::jmax (contenu.largeurIdeale(), vue.getWidth()),
                     vue.getHeight() - vue.getScrollBarThickness());
}

void OngletFaders::rafraichir (bool topologieModifiee)
{
    if (topologieModifiee)
    {
        contenu.reconstruire();
        resized();
    }
    contenu.mettreAJourValeurs();
}
