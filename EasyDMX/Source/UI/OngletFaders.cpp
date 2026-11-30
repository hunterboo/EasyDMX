#include "OngletFaders.h"
#include <iterator>
#include <cmath>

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

    abregeType = typologie::abrege (cp.type);
    type.setText (abregeType, juce::dontSendNotification);
    type.setInterceptsMouseClicks (false, false);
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
    nom.setTooltip (n + fr (" (canal ") + juce::String (canal) + fr (") : cliquer pour régler son oscillateur"));
    nom.setInterceptsMouseClicks (false, false);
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
    if (selectionne)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 3.0f, 1.5f);
    }
}

void BandeFader::mouseDown (const juce::MouseEvent&)
{
    if (onClic)
        onClic (canal);
}

void BandeFader::paintOverChildren (juce::Graphics& g)
{
    if (! oscille)
        return;

    // Repère de la valeur de référence pendant que le fader suit l'oscillateur
    const auto zone = fader.getBounds().toFloat();
    const float y = zone.getBottom() - zone.getHeight() * (float) reference / 255.0f;
    g.setColour (accent);
    g.fillRect (zone.getX() - 3.0f, y - 1.0f, zone.getWidth() + 6.0f, 2.0f);
}

void BandeFader::mettreAJour (int v, int ref, int cad, const juce::String& lib, bool osc)
{
    if (osc != oscille || ref != reference)
    {
        oscille = osc;
        reference = ref;
        repaint();
    }

    const auto texteType = osc ? (abregeType.isEmpty() ? juce::String ("~") : abregeType + " ~") : abregeType;
    if (type.getText() != texteType)
    {
        type.setText (texteType, juce::dontSendNotification);
        type.setColour (juce::Label::textColourId, osc ? accent : texteDoux);
    }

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
        for (const int index : moteur.show.indicesParOrdre())
        {
            const auto& p = moteur.show.projecteurs[(size_t) index];
            Groupe gr;
            gr.nom = juce::String (p.ordre) + ". " + p.nom;
            gr.couleur = p.couleur;
            gr.premier = (int) bandes.size();
            gr.projecteur = index;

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
    {
        b->onClic = [this] (int c) { selectionner (c); };
        b->setSelectionne (b->canal == canalSelectionne);
        addAndMakeVisible (*b);
    }

    setSize (largeurIdeale(), juce::jmax (getHeight(), 300));
    resized();
    mettreAJourValeurs();
    repaint();
}

void ContenuFaders::selectionner (int canal)
{
    canalSelectionne = canal;
    for (auto& b : bandes)
        b->setSelectionne (b->canal == canal);
    if (onSelection)
        onSelection (canal);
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
    const auto oscillees = moteur.getValeursOscillees();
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
        const bool osc = moteur.aUnOscillateur (b->canal);
        const int ref = cad >= 0 ? cad : (int) valeurs[(size_t) i];
        const int v = cad >= 0 ? cad : (osc ? (int) oscillees[(size_t) i] : ref);
        const auto* cp = moteur.show.canalProfil (b->canal);
        b->mettreAJour (v, ref, cad, cp != nullptr ? cp->libellePour (v) : juce::String(), osc);
    }
}

// ---------------------------------------------------------------- Oscillateur
namespace
{
    struct ChoixVitesse { const char* nom; double temps; };
    const ChoixVitesse vitesses[] = {
        // Même liste que Show Buddy / DMXIS (en temps, mesure de 4 temps)
        { "1/16 mesure", 0.25 }, { "1/8 mesure", 0.5 }, { "3/16 mesure", 0.75 }, { "1/4 mesure", 1.0 },
        { "3/8 mesure", 1.5 }, { "1/2 mesure", 2.0 }, { "3/4 mesure", 3.0 }, { "1 mesure", 4.0 },
        { "2 mesures", 8.0 }, { "3 mesures", 12.0 }, { "4 mesures", 16.0 }, { "6 mesures", 24.0 },
        { "8 mesures", 32.0 }, { "12 mesures", 48.0 }, { "16 mesures", 64.0 }, { "24 mesures", 96.0 },
        { "32 mesures", 128.0 }, { "48 mesures", 192.0 }, { "64 mesures", 256.0 }, { "96 mesures", 384.0 },
        { "128 mesures", 512.0 },
    };
}

PanneauOscillateur::PanneauOscillateur (Moteur& m) : moteur (m)
{
    titre.setFont (police (13.0f, juce::Font::bold));
    titre.setColour (juce::Label::textColourId, accent);
    addAndMakeVisible (titre);

    actif.setButtonText (fr ("Actif"));
    actif.setColour (juce::ToggleButton::textColourId, texteClair);
    actif.onClick = [this] { appliquer(); };
    addAndMakeVisible (actif);

    forme.addItem (fr ("Sinus"), 1);
    forme.addItem (fr ("Triangle"), 2);
    forme.addItem (fr ("Scie montante"), 3);
    forme.addItem (fr ("Scie descendante"), 4);
    forme.addItem (fr ("Carré"), 5);
    forme.addItem (fr ("Aléatoire"), 6);
    forme.onChange = [this] { appliquer(); };
    addAndMakeVisible (forme);

    for (int i = 0; i < (int) std::size (vitesses); ++i)
        vitesse.addItem (fr (vitesses[i].nom), i + 1);
    vitesse.onChange = [this] { appliquer(); };
    addAndMakeVisible (vitesse);

    auto prepare = [this] (juce::Slider& sl, double mini, double maxi, double pas, const juce::String& suffixe)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setRange (mini, maxi, pas);
        sl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 20);
        sl.setTextValueSuffix (suffixe);
        sl.onValueChange = [this] { appliquer(); };
        styleCurseur (sl);
        addAndMakeVisible (sl);
    };
    prepare (amount, 0.0, 100.0, 1.0, " %");
    prepare (offset, 0.0, 1.0, 0.01, {});
    prepare (shape, 0.0, 1.0, 0.01, {});

    const std::pair<juce::Label*, const char*> libelles[] = {
        { &lForme, "Forme" }, { &lVitesse, "Vitesse" }, { &lAmount, "Amount" }, { &lOffset, "Offset" }, { &lShape, "Shape" }
    };
    for (const auto& l : libelles)
    {
        l.first->setText (fr (l.second), juce::dontSendNotification);
        l.first->setColour (juce::Label::textColourId, texteDoux);
        l.first->setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (*l.first);
    }

    afficher (-1);
}

void PanneauOscillateur::paint (juce::Graphics& g)
{
    g.setColour (panneau);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 6.0f);
}

void PanneauOscillateur::resized()
{
    auto r = getLocalBounds().reduced (8, 4);
    auto haut = r.removeFromTop (24);
    titre.setBounds (haut.removeFromLeft (haut.getWidth() - 80));
    actif.setBounds (haut);

    auto bas = r.withTrimmedTop (4);
    const int w = bas.getWidth() / 5;
    auto place = [&bas, w] (juce::Label& l, juce::Component& c)
    {
        auto zone = bas.removeFromLeft (w).reduced (2, 0);
        l.setBounds (zone.removeFromLeft (62));
        c.setBounds (zone.withSizeKeepingCentre (zone.getWidth(), 24));
    };
    place (lForme, forme);
    place (lVitesse, vitesse);
    place (lAmount, amount);
    place (lOffset, offset);
    place (lShape, shape);
}

void PanneauOscillateur::afficher (int c)
{
    canal = c;
    const bool ok = canal >= 1 && canal <= 512;

    juce::String nomCanal;
    Oscillateur o;
    if (ok)
    {
        o = moteur.getOscillateur (canal);
        const juce::ScopedLock l (moteur.verrou);
        const int p = moteur.show.proprietaire (canal);
        const auto* cp = moteur.show.canalProfil (canal);
        if (p >= 0 && cp != nullptr)
            nomCanal = moteur.show.projecteurs[(size_t) p].nom + fr (" · ") + cp->nom;
    }

    titre.setText (ok ? fr ("Oscillateur : ") + nomCanal + fr (" (canal ") + juce::String (canal) + ")"
                      : fr ("Oscillateur : cliquez sur le nom d'un fader pour le régler"),
                   juce::dontSendNotification);

    majEnCours = true;
    actif.setToggleState (o.actif, juce::dontSendNotification);
    forme.setSelectedId (o.forme + 1, juce::dontSendNotification);
    int idVitesse = 8; // 1 mesure
    for (int i = 0; i < (int) std::size (vitesses); ++i)
        if (std::abs (vitesses[i].temps - o.vitesse) < 1.0e-6)
            idVitesse = i + 1;
    vitesse.setSelectedId (idVitesse, juce::dontSendNotification);
    amount.setValue (o.amount, juce::dontSendNotification);
    offset.setValue (o.offset, juce::dontSendNotification);
    shape.setValue (o.shape, juce::dontSendNotification);
    majEnCours = false;

    for (auto* comp : std::initializer_list<juce::Component*> { &actif, &forme, &vitesse, &amount, &offset, &shape })
        comp->setEnabled (ok);
}

void PanneauOscillateur::appliquer()
{
    if (majEnCours || canal < 1)
        return;

    Oscillateur o;
    o.actif = actif.getToggleState();
    o.forme = juce::jmax (0, forme.getSelectedId() - 1);
    const int iv = juce::jlimit (0, (int) std::size (vitesses) - 1, vitesse.getSelectedId() - 1);
    o.vitesse = vitesses[iv].temps;
    o.amount = (float) amount.getValue();
    o.offset = (float) offset.getValue();
    o.shape = (float) shape.getValue();
    moteur.setOscillateur (canal, o);
}

// ---------------------------------------------------------------- Onglet
OngletFaders::OngletFaders (Moteur& m) : moteur (m), contenu (m), oscillateur (m)
{
    addAndMakeVisible (oscillateur);
    contenu.onSelection = [this] (int c) { oscillateur.afficher (c); };

    // Enregistre les faders et oscillateurs courants dans le preset actif, sans changer d'onglet
    bModifierPreset.setButtonText (fr ("Modifier le preset"));
    styleBouton (bModifierPreset);
    bModifierPreset.setTooltip (fr ("Enregistre les valeurs des faders et les oscillateurs dans le preset en cours"));
    bModifierPreset.setEnabled (false);
    bModifierPreset.onClick = [this]
    {
        int b = 0, p = -1;
        {
            const juce::ScopedLock l (moteur.verrou);
            b = moteur.banqueActive;
            p = moteur.presetActif;
        }
        if (p >= 0)
            moteur.capturerDans (b, p);
        majPreset();
    };
    addAndMakeVisible (bModifierPreset);

    nomPreset.setFont (police (22.0f, juce::Font::bold));
    nomPreset.setColour (juce::Label::textColourId, accent);
    nomPreset.setTooltip (fr ("Preset en cours. Cadenas = canal figé, survol d'un fader = plage, "
                              "clic sur le nom d'un fader = réglage de son oscillateur."));
    addAndMakeVisible (nomPreset);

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
    auto haut = zone.removeFromTop (32);
    bModifierPreset.setBounds (haut.removeFromLeft (170).reduced (0, 2));
    haut.removeFromLeft (14);
    nomPreset.setBounds (haut);
    zone.removeFromTop (4);
    oscillateur.setBounds (zone.removeFromBottom (68));
    zone.removeFromBottom (6);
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
    if (moteurVersionSelection != moteur.versionSelection.load())
    {
        // Un preset a été rappelé : ses oscillateurs remplacent ceux affichés
        moteurVersionSelection = moteur.versionSelection.load();
        oscillateur.afficher (contenu.canalSelectionne);
    }
    contenu.mettreAJourValeurs();
    majPreset();
}

void OngletFaders::majPreset()
{
    const auto nom = moteur.nomPresetActif();
    const auto texte = nom.isEmpty() ? fr ("Aucun preset") : nom;
    if (nomPreset.getText() != texte)
        nomPreset.setText (texte, juce::dontSendNotification);

    const bool modifie = nom.isNotEmpty() && moteur.presetModifie();
    if (bModifierPreset.isEnabled() != modifie)
    {
        bModifierPreset.setEnabled (modifie);
        // Actif : bouton orange pour signaler des modifications non enregistrées
        bModifierPreset.setColour (juce::TextButton::buttonColourId,
                                   modifie ? accent.darker (0.2f) : panneau.brighter (0.15f));
    }
}
