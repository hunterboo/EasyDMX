#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

// Voyant rond (vert / orange / rouge)
class Voyant : public juce::Component
{
public:
    void setCouleur (juce::Colour c) { if (c != couleur) { couleur = c; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (couleur);
        g.fillEllipse (r);
        g.setColour (couleur.darker (0.6f));
        g.drawEllipse (r, 1.0f);
    }
private:
    juce::Colour couleur { juce::Colours::grey };
};

// Onglet provisoire : sera remplacé au fil de la V1
class OngletAVenir : public juce::Component
{
public:
    explicit OngletAVenir (const juce::String& texte)
    {
        message.setText (texte, juce::dontSendNotification);
        message.setJustificationType (juce::Justification::centred);
        message.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        addAndMakeVisible (message);
    }
    void resized() override { message.setBounds (getLocalBounds()); }
private:
    juce::Label message;
};

class PouneDmxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PouneDmxEditor (PouneDmxProcessor&);
    ~PouneDmxEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    PouneDmxProcessor& proc;

    juce::Label titre;
    Voyant voyant;
    juce::Label etatSortie;
    juce::Label infoMidi;
    juce::Label infoTempo;
    juce::TextButton boutonTest;
    juce::TabbedComponent onglets { juce::TabbedButtonBar::TabsAtTop };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PouneDmxEditor)
};
