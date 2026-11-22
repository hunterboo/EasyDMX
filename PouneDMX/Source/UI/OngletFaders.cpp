#include "OngletFaders.h"

using namespace ui;

// ---------------------------------------------------------------- Verrou
void BoutonVerrou::paintButton (juce::Graphics& g, bool survol, bool)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    const bool actif = getToggleState();

    g.setColour (actif ? accent : panneau.brighter (survol ? 0.25f : 0.1f));
    g.fillRoundedRectangle (r, 3.0f);

    // Cadenas : anse + corps
    const auto c = r.getCentre();
    const float w = juce::jmin (r.getWidth(), r.getHeight()) * 0.55f;
    auto corps = juce::Rectangle<float> (w, w * 0.7f).withCentre ({ c.x, c.y + w * 0.18f });
    const juce::Colour trait = actif ? juce::Colours::black : texteDoux;

    juce::Path anse;
    anse.addCentredArc (c.x, corps.getY(), w * 0.3f, w * 0.38f, 0.0f,
                        -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
    g.setColour (trait);
    g.strokePath (anse, juce::PathStrokeType (1.4f));
    g.fillRoundedRectangle (corps, 1.5f);
}

// ---------------------------------------------------------------- Bande
BandeFader::BandeFader (Moteur& m, int c, const CanalProfil& cp)
    : canal (c), moteur (m),
      couleur (cp.type == TypeCanal::Couleur ? cp.teinte : texteDoux),
      nomCanal (cp.nom)
{
    const auto& n = cp.nom;

    type.setText (typologie::abrege (cp.type), juce::dontSendNotification);
    type.setJustificationType (juce::Justification::centred);
    type.setFont (police (8.0f));
    type.setColour (juce::Label::textColourId, texteDoux);
    type.setBorderSize (juce::BorderSize<int> (0));
    type.setTooltip (typologie::nom (cp.type));
    addAndMakeVisible (type);

    nom.setText (n, juce::dontSendNotification);
    nom.setJustificationType (juce::Justification::centredBottom);
    nom.setFont (police (9.0f, juce::Font::bold));
    nom.setColour (juce::Label::textColourId, texteClair);
    nom.setMinimumHorizontalScale (0.75f);
    nom.setBorderSize (juce::BorderSize<int> (0));
    nom.setTooltip (n + " (canal " + juce::String (canal) + ")");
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
    valeur.setFont (police (9.0f));
    valeur.setBorderSize (juce::BorderSize<int> (0));
    addAndMakeVisible (valeur);

    cadenas.setTooltip (fr ("Verrouiller ce canal à sa valeur actuelle (ignoré par les presets et le noir)"));
    cadenas.onClick = [this]
    {
        const juce::ScopedLock l (moteur.verrou);
        moteur.show.cadenas[(size_t) (canal - 1)] = cadenas.getToggleState() ? (int) fader.getValue() : -1;
    };
    addAndMakeVisible (cadenas);
}

void BandeFader::resized()
{
    auto r = getLocalBounds().reduced (1, 0);
    nom.setBounds (r.removeFromTop (24));
    type.setBounds (r.removeFromTop (11));
    r.removeFromTop (2);
    cadenas.setBounds (r.removeFromBottom (18).reduced (2, 0));
    r.removeFromBottom (2);
    valeur.setBounds (r.removeFromBottom (14));
    fader.setBounds (r.reduced (5, 1));
}

void BandeFader::paint (juce::Graphics& g)
{
    g.setColour (panneau.withAlpha (0.5f));
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 3.0f);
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
    cadenas.setToggleState (cad >= 0, juce::dontSendNotification);

    const auto infobulle = nomCanal + " : " + juce::String (v) + (lib.isNotEmpty() ? " (" + lib + ")" : juce::String())
                         + fr (" · canal ") + juce::String (canal);
    if (fader.getTooltip() != infobulle)
        fader.setTooltip (infobulle);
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
            gr.projecteur = (int) groupes.size();

            for (int i = 0; i < p.profil.nbCanaux(); ++i)
            {
                const int canal = p.adresse + i;
                if (canal < 1 || canal > 512)
                    continue;
                bandes.push_back (std::make_unique<BandeFader> (moteur, canal, p.profil.canaux[(size_t) i]));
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
        // Jauge d'état du projecteur (sortie réelle : master, noir et verrous compris)
        auto zoneJauge = r.removeFromRight (16.0f).reduced (3.0f, 3.0f);
        if (gr.projecteur < (int) apercus.size())
            dessinerJauge (g, zoneJauge, apercus[(size_t) gr.projecteur]);

        g.setColour (texteClair);
        g.setFont (police (13.0f, juce::Font::bold));
        g.drawText (gr.nom, r.toNearestInt().reduced (6, 0), juce::Justification::centredLeft, true);
        x += w + ecartGroupe;
    }
}

void ContenuFaders::mettreAJourValeurs()
{
    if (bandes.empty())
        return;

    const auto valeurs = moteur.getValeurs();
    const auto sortie = moteur.getSortie();
    const juce::ScopedLock l (moteur.verrou);

    apercus.clear();
    for (const auto& p : moteur.show.projecteurs)
        apercus.push_back (Apercu::calculer (p, sortie.data()));
    repaint (0, 0, getWidth(), hauteurEntete);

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
                      "Le cadenas fige un canal (ex. FUNC des PAR à 0). Survolez un fader pour voir sa plage."),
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
