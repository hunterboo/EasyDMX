#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EnttecOpenDmx.h"
#include "Moteur.h"
#include "ClientProjection.h"

class PouneDmxProcessor : public juce::AudioProcessor
{
public:
    PouneDmxProcessor();
    ~PouneDmxProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    EnttecOpenDmx& getSortie() noexcept { return sortie; }
    Moteur& getMoteur() noexcept { return moteur; }

    // Fichier de show (vide = pas encore enregistré)
    juce::File fichierShow;
    void setFichierShow (const juce::File& f);

    // Projection d'images et de vidéos (application EasyDMX Projection)
    ClientProjection& getProjection() noexcept { return projection; }
    std::atomic<bool> noirImage { false };
    bool enregistrerShow (const juce::File& f);
    bool ouvrirShow (const juce::File& f, juce::String& erreur);

    // Dernière note MIDI reçue (affichée dans le bandeau)
    std::atomic<int> derniereNote { -1 };
    std::atomic<int> dernierCanal { 0 };
    std::atomic<int> compteurNotes { 0 };
    std::atomic<bool> enLecture { false };

private:
    EnttecOpenDmx sortie;   // déclarée avant le moteur (le moteur l'utilise)
    Moteur moteur { sortie };
    ClientProjection projection;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PouneDmxProcessor)
};
