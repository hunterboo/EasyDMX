#include "PluginEditor.h"

namespace
{
    juce::String fr (const char* texte) { return juce::String::fromUTF8 (texte); }

    const juce::Colour fond     { 0xff1e2430 };
    const juce::Colour bandeau  { 0xff2a3140 };
}

PouneDmxEditor::PouneDmxEditor (PouneDmxProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    titre.setText ("Poune DMX", juce::dontSendNotification);
    titre.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    titre.setColour (juce::Label::textColourId, juce::Colour (0xfff2a93b));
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

    boutonTest.setButtonText (fr ("Test : tout en rouge"));
    boutonTest.setClickingTogglesState (true);
    boutonTest.onClick = [this] { proc.testRouge (boutonTest.getToggleState()); };
    boutonTest.setToggleState (proc.isTestRougeActif(), juce::dontSendNotification);
    addAndMakeVisible (boutonTest);

    const auto couleurOnglet = juce::Colour (0xff2a3140);
    onglets.addTab ("Patch",   couleurOnglet, new OngletAVenir (fr ("Patch : projecteurs, adresses, profils DMXis — à venir")), true);
    onglets.addTab ("Faders",  couleurOnglet, new OngletAVenir (fr ("Faders : un fader par canal, plages, cadenas — à venir")), true);
    onglets.addTab ("Presets", couleurOnglet, new OngletAVenir (fr ("Presets et banques — à venir")), true);
    onglets.addTab (fr ("Réglages"), couleurOnglet, new OngletAVenir (fr ("Réglages : sortie DMX, canaux MIDI, fichier de show — à venir")), true);
    addAndMakeVisible (onglets);

    setResizable (true, true);
    setResizeLimits (760, 480, 2400, 1600);
    setSize (1000, 640);

    timerCallback();
    startTimerHz (10);
}

void PouneDmxEditor::paint (juce::Graphics& g)
{
    g.fillAll (fond);
    g.setColour (bandeau);
    g.fillRect (getLocalBounds().removeFromTop (56));
}

void PouneDmxEditor::resized()
{
    auto zone = getLocalBounds();
    auto haut = zone.removeFromTop (56).reduced (12, 8);

    titre.setBounds (haut.removeFromLeft (150));
    voyant.setBounds (haut.removeFromLeft (22).withSizeKeepingCentre (18, 18));
    haut.removeFromLeft (6);
    etatSortie.setBounds (haut.removeFromLeft (380));

    boutonTest.setBounds (haut.removeFromRight (170).withSizeKeepingCentre (170, 30));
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
        infoMidi.setText (fr ("Dernière note : ") + juce::String (note)
                          + " (" + juce::MidiMessage::getMidiNoteName (note, true, true, 3) + ")"
                          + fr (", canal ") + juce::String (proc.dernierCanal.load())
                          + "  [" + juce::String (proc.compteurNotes.load()) + "]",
                          juce::dontSendNotification);

    infoTempo.setText (juce::String (proc.tempo.load(), 1) + " BPM"
                       + (proc.enLecture.load() ? fr ("  ·  lecture") : fr ("  ·  arrêt")),
                       juce::dontSendNotification);
}
