#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "UI/OngletPatch.h"
#include "UI/OngletFaders.h"
#include "UI/OngletPresets.h"
#include "UI/OngletReglages.h"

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

class EasyDmxEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit EasyDmxEditor (EasyDmxProcessor&);
    ~EasyDmxEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void appliquerTextes();      // textes du bandeau (langue courante)
    void construireOnglets();    // (re)crée les onglets, par exemple après un changement de langue

    EasyDmxProcessor& proc;

    juce::Label titre;
    Voyant voyant;
    juce::Label etatSortie;
    juce::Label infoMidi;
    juce::Label infoTempo;
    juce::Label labelMaster;
    juce::Slider master;
    juce::TextButton boutonNoir, boutonNoirImage;

    std::unique_ptr<OngletPatch> ongletPatch;
    std::unique_ptr<OngletFaders> ongletFaders;
    std::unique_ptr<OngletPresets> ongletPresets;
    std::unique_ptr<OngletReglages> ongletReglages;
    juce::TabbedComponent onglets { juce::TabbedButtonBar::TabsAtTop };
    juce::TooltipWindow infobulles { this, 500 };

    int vuTopologie = -1;
    int vuSelection = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EasyDmxEditor)
};
