#include "PluginEditor.h"

using namespace ui;

EasyDmxEditor::EasyDmxEditor (EasyDmxProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    titre.setText ("EasyDMX", juce::dontSendNotification);
    titre.setFont (police (22.0f, juce::Font::bold));
    titre.setColour (juce::Label::textColourId, accent);
    addAndMakeVisible (titre);

    addAndMakeVisible (voyant);

    etatSortie.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (etatSortie);

    infoMidi.setColour (juce::Label::textColourId, juce::Colours::lightgreen);
    infoMidi.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (infoMidi);

    infoTempo.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
    infoTempo.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (infoTempo);

    labelMaster.setColour (juce::Label::textColourId, texteDoux);
    labelMaster.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (labelMaster);

    master.setSliderStyle (juce::Slider::LinearHorizontal);
    master.setRange (0.0, 100.0, 1.0);
    master.setTextValueSuffix (" %");
    master.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 22);
    master.setValue (p.getMoteur().master.load() * 100.0, juce::dontSendNotification);
    master.onValueChange = [this] { proc.getMoteur().master = (float) (master.getValue() / 100.0); };
    styleCurseur (master);
    addAndMakeVisible (master);

    boutonNoir.setClickingTogglesState (true);
    boutonNoir.setColour (juce::TextButton::buttonColourId, panneau.brighter (0.15f));
    boutonNoir.setColour (juce::TextButton::buttonOnColourId, erreur);
    boutonNoir.setToggleState (p.getMoteur().noir.load(), juce::dontSendNotification);
    boutonNoir.onClick = [this] { proc.getMoteur().noir = boutonNoir.getToggleState(); };
    addAndMakeVisible (boutonNoir);

    boutonNoirImage.setClickingTogglesState (true);
    boutonNoirImage.setColour (juce::TextButton::buttonColourId, panneau.brighter (0.15f));
    boutonNoirImage.setColour (juce::TextButton::buttonOnColourId, erreur);
    boutonNoirImage.setToggleState (p.noirImage.load(), juce::dontSendNotification);
    boutonNoirImage.onClick = [this]
    {
        proc.noirImage = boutonNoirImage.getToggleState();
        proc.getProjection().masque (proc.noirImage.load());
    };
    addAndMakeVisible (boutonNoirImage);

    appliquerTextes();
    construireOnglets();
    addAndMakeVisible (onglets);

    setResizable (true, true);
    setResizeLimits (1000, 600, 3000, 2000);
    setSize (1200, 720);

    timerCallback();
    startTimerHz (15);
}

void EasyDmxEditor::appliquerTextes()
{
    labelMaster.setText (fr ("Master"), juce::dontSendNotification);
    boutonNoir.setButtonText (fr ("NOIR"));
    boutonNoirImage.setButtonText (fr ("NOIR IMAGE"));
    boutonNoirImage.setTooltip (fr ("Masque l'image ou la vidéo projetée (sans toucher à la lumière)"));
}

void EasyDmxEditor::construireOnglets()
{
    const int ongletCourant = onglets.getCurrentTabIndex();
    onglets.clearTabs();

    ongletPatch = std::make_unique<OngletPatch> (proc.getMoteur());
    ongletFaders = std::make_unique<OngletFaders> (proc.getMoteur());
    ongletPresets = std::make_unique<OngletPresets> (proc.getMoteur());
    ongletReglages = std::make_unique<OngletReglages> (proc);

    ongletReglages->onShowRemplace = [this]
    {
        vuTopologie = -1;
        vuSelection = -1;
    };

    // Le changement de langue est demandé depuis l'onglet Réglages, qui va être recréé :
    // la reconstruction se fait après le retour de son callback.
    ongletReglages->onLangueChangee = [this]
    {
        juce::Component::SafePointer<EasyDmxEditor> editeur (this);
        juce::MessageManager::callAsync ([editeur]
        {
            if (editeur != nullptr)
            {
                editeur->appliquerTextes();
                editeur->construireOnglets();
            }
        });
    };

    onglets.addTab (fr ("Presets"), panneau, ongletPresets.get(),  false);
    onglets.addTab (fr ("Faders"),  panneau, ongletFaders.get(),   false);
    onglets.addTab (fr ("Univers DMX"), panneau, ongletPatch.get(), false);
    onglets.addTab (fr ("Réglages"), panneau, ongletReglages.get(), false);
    onglets.setCurrentTabIndex (juce::jmax (0, ongletCourant));

    vuTopologie = -1;
    vuSelection = -1;
    if (isTimerRunning())
        timerCallback();
}

EasyDmxEditor::~EasyDmxEditor()
{
    stopTimer();
    onglets.clearTabs();
}

void EasyDmxEditor::paint (juce::Graphics& g)
{
    g.fillAll (fond);
    g.setColour (panneau);
    g.fillRect (getLocalBounds().removeFromTop (56));
}

void EasyDmxEditor::resized()
{
    auto zone = getLocalBounds();
    auto haut = zone.removeFromTop (56).reduced (12, 8);

    titre.setBounds (haut.removeFromLeft (140));
    voyant.setBounds (haut.removeFromLeft (22).withSizeKeepingCentre (18, 18));
    haut.removeFromLeft (6);
    etatSortie.setBounds (haut.removeFromLeft (330));

    boutonNoirImage.setBounds (haut.removeFromRight (110).withSizeKeepingCentre (110, 32));
    haut.removeFromRight (6);
    boutonNoir.setBounds (haut.removeFromRight (96).withSizeKeepingCentre (96, 32));
    haut.removeFromRight (8);
    master.setBounds (haut.removeFromRight (190).withSizeKeepingCentre (190, 26));
    labelMaster.setBounds (haut.removeFromRight (56));
    haut.removeFromRight (12);

    auto infos = haut;
    infoMidi.setBounds (infos.removeFromTop (infos.getHeight() / 2));
    infoTempo.setBounds (infos);

    onglets.setBounds (zone.reduced (8));
}

void EasyDmxEditor::timerCallback()
{
    auto& sortie = proc.getSortie();
    switch (sortie.getEtat())
    {
        case EnttecOpenDmx::Etat::Connecte:       voyant.setCouleur (juce::Colours::limegreen); break;
        case EnttecOpenDmx::Etat::Occupe:         voyant.setCouleur (juce::Colours::orange);    break;
        case EnttecOpenDmx::Etat::Absent:
        case EnttecOpenDmx::Etat::PiloteManquant: voyant.setCouleur (juce::Colours::red);       break;
        case EnttecOpenDmx::Etat::Arrete:
        default:                                  voyant.setCouleur (juce::Colours::grey);      break;
    }
    etatSortie.setText (sortie.getMessage(), juce::dontSendNotification);

    const int note = proc.derniereNote.load();
    if (note < 0)
        infoMidi.setText (fr ("Aucune note MIDI reçue"), juce::dontSendNotification);
    else
        infoMidi.setText (fr ("Dernière note : ") + juce::String (note) + " (" + nomNote (note) + ")"
                          + fr (", canal ") + juce::String (proc.dernierCanal.load())
                          + "  [" + juce::String (proc.compteurNotes.load()) + "]",
                          juce::dontSendNotification);

    auto& m = proc.getMoteur();
    infoTempo.setText (juce::String (m.tempo.load(), 1) + " BPM"
                       + (proc.enLecture.load() ? fr ("  ·  lecture") : fr ("  ·  arrêt")),
                       juce::dontSendNotification);

    if (boutonNoir.getToggleState() != m.noir.load())
        boutonNoir.setToggleState (m.noir.load(), juce::dontSendNotification);

    const int topo = m.versionTopologie.load();
    const int sel = m.versionSelection.load();
    const bool topoModifiee = topo != vuTopologie;

    if (topoModifiee)
    {
        vuTopologie = topo;
        ongletPatch->rafraichir();
        ongletReglages->rafraichir();
    }
    if (sel != vuSelection || topoModifiee)
    {
        vuSelection = sel;
        ongletPresets->rafraichir();
    }

    ongletFaders->rafraichir (topoModifiee);
    ongletPresets->animer();
}
