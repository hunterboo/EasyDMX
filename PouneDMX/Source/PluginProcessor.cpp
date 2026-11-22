#include "PluginProcessor.h"
#include "PluginEditor.h"

PouneDmxProcessor::PouneDmxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Sortie", juce::AudioChannelSet::stereo(), true))
{
    sortie.demarrer();
}

PouneDmxProcessor::~PouneDmxProcessor()
{
    sortie.arreter();
}

void PouneDmxProcessor::prepareToPlay (double, int) {}
void PouneDmxProcessor::releaseResources() {}

bool PouneDmxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PouneDmxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear(); // le plugin ne produit aucun son

    if (auto* tete = getPlayHead())
    {
        if (auto pos = tete->getPosition())
        {
            if (auto bpm = pos->getBpm())
                tempo = *bpm;
            enLecture = pos->getIsPlaying();
        }
    }

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            derniereNote = msg.getNoteNumber();
            dernierCanal = msg.getChannel();
            ++compteurNotes;
        }
    }
}

void PouneDmxProcessor::testRouge (bool actif)
{
    testRougeActif = actif;
    sortie.toutAZero();

    if (! actif)
        return;

    // Patch actuel (cf. cahier des charges) : intensités + rouge à fond
    sortie.setCanal (2, 255);   // Hellball : rouge
    sortie.setCanal (7, 255);   // Contest : rouge
    sortie.setCanal (13, 255);  // Contest : dimmer
    sortie.setCanal (15, 255);  // PAR 1 : dimmer
    sortie.setCanal (16, 255);  // PAR 1 : rouge
    sortie.setCanal (23, 255);  // PAR 2 : dimmer
    sortie.setCanal (24, 255);  // PAR 2 : rouge
}

juce::AudioProcessorEditor* PouneDmxProcessor::createEditor()
{
    return new PouneDmxEditor (*this);
}

void PouneDmxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // V1 étape 1 : rien à sauvegarder encore
    juce::ValueTree etatPlugin ("PouneDMX");
    etatPlugin.setProperty ("version", "0.1.0", nullptr);
    juce::MemoryOutputStream flux (destData, false);
    etatPlugin.writeToStream (flux);
}

void PouneDmxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (juce::ValueTree::readFromData (data, (size_t) sizeInBytes));
}

// Point d'entrée exigé par JUCE
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PouneDmxProcessor();
}
