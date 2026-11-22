#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "EnttecOpenDmx.h"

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

    // --- Accès pour l'interface ---
    EnttecOpenDmx& getSortie() noexcept { return sortie; }

    // Dernière note MIDI reçue (pour vérifier la chaîne Ableton -> VST)
    std::atomic<int> derniereNote { -1 };
    std::atomic<int> dernierCanal { 0 };
    std::atomic<int> compteurNotes { 0 };

    // Tempo et transport de l'hôte (préparation de la V2)
    std::atomic<double> tempo { 120.0 };
    std::atomic<bool> enLecture { false };

    // Test de la chaîne DMX : tous les projecteurs du parc actuel en rouge
    void testRouge (bool actif);
    bool isTestRougeActif() const noexcept { return testRougeActif; }

private:
    EnttecOpenDmx sortie;
    bool testRougeActif = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PouneDmxProcessor)
};
