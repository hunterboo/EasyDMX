#include "PluginEditor.h"

using namespace ui;

PouneDmxEditor::PouneDmxEditor (PouneDmxProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      ongletPatch (p.getMoteur()),
      ongletFaders (p.getMoteur()),
      ongletPresets (p.getMoteur()),
      ongletReglages (p)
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

    labelMaster.setText ("Master", juce::dontSendNotification);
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

    boutonNoir.setButtonText ("NOIR");
    boutonNoir.setClickingTogglesState (true);
    boutonNoir.setColour (juce::TextButton::buttonColourId, panneau.brighter (0.15f));
    boutonNoir.setColour (juce::TextButton::buttonOnColourId, erreur);
    boutonNoir.setToggleState (p.getMoteur().noir.load(), juce::dontSendNotification);
    boutonNoir.onClick = [this] { proc.getMoteur().noir = boutonNoir.getToggleState(); };
    addAndMakeVisible (boutonNoir);

    boutonNoirImage.setButtonText ("NOIR IMAGE");
    boutonNoirImage.setClickingTogglesState (true);
    boutonNoirImage.setTooltip (fr ("Masque l'image ou la vidéo projetée (sans toucher à la lumière)"));
    boutonNoirImage.setColour (juce::TextButton::buttonColourId, panneau.brighter (0.15f));
    boutonNoirImage.setColour (juce::TextButton::buttonOnColourId, erreur);
    boutonNoirImage.setToggleState (p.noirImage.load(), juce::dontSendNotification);
    boutonNoirImage.onClick = [this]
    {
        proc.noirImage = boutonNoirImage.getToggleState();
        proc.getProjection().masque (proc.noirImage.load());
    };
    addAndMakeVisible (boutonNoirImage);

    ongletReglages.onShowRemplace = [this]
    {
        vuTopologie = -1;
        vuSelection = -1;
    };

    onglets.addTab ("Presets", panneau, &ongletPresets,  false);
    onglets.addTab ("Faders",  panneau, &ongletFaders,   false);
    onglets.addTab ("Univers DMX", panneau, &ongletPatch, false);
    onglets.addTab (fr ("Réglages"), panneau, &ongletReglages, false);
    onglets.setCurrentTabIndex (0);
    addAndMakeVisible (onglets);

    setResizable (true, true);
    setResizeLimits (1000, 560, 3000, 2000);
    setSize (1200, 720);

    timerCallback();
    startTimerHz (15);
}

PouneDmxEditor::~PouneDmxEditor()
{
    stopTimer();
    onglets.clearTabs();
}

void PouneDmxEditor::paint (juce::Graphics& g)
{
    g.fillAll (fond);
    g.setColour (panneau);
    g.fillRect (getLocalBounds().removeFromTop (56));
}

void PouneDmxEditor::resized()
{
    auto zone = getLocalBounds();
    auto haut = zone.removeFromTop (56).reduced (12, 8);

    titre.setBounds (haut.removeFromLeft (140));
    voyant.setBounds (haut.removeFromLeft (22).withSizeKeepingCentre (18, 18));
    haut.removeFromLeft (6);
    etatSortie.setBounds (haut.removeFromLeft (330));

    boutonNoirImage.setBounds (haut.removeFromRight (110).withSizeKeepingCentre (110, 32));
    haut.removeFromRight (6);
    boutonNoir.setBounds (haut.removeFromRight (80).withSizeKeepingCentre (80, 32));
    haut.removeFromRight (8);
    master.setBounds (haut.removeFromRight (190).withSizeKeepingCentre (190, 26));
    labelMaster.setBounds (haut.removeFromRight (56));
    haut.removeFromRight (12);

    auto infos = haut;
    infoMidi.setBounds (infos.removeFromTop (infos.getHeight() / 2));
    infoTempo.setBounds (infos);

    onglets.setBounds (zone.reduced (8));
}

void PouneDmxEditor::timerCallback()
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
        ongletPatch.rafraichir();
        ongletReglages.rafraichir();
    }
    if (sel != vuSelection || topoModifiee)
    {
        vuSelection = sel;
        ongletPresets.rafraichir();
    }

    ongletFaders.rafraichir (topoModifiee);
    ongletPresets.animer();
}
