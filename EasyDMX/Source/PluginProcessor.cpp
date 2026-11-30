#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Langue.h"
#include "Preferences.h"

EasyDmxProcessor::EasyDmxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Sortie", juce::AudioChannelSet::stereo(), true))
{
    sortie.demarrer();

    // Dossier des médias propre à cet ordinateur (Réglages)
    {
        const juce::String d = easydmx::preferences().getValue ("dossierMedias");
        const juce::ScopedLock l (moteur.verrou);
        moteur.dossierMedias = d.isNotEmpty() ? juce::File (d) : juce::File();
    }

    // Au rappel d'un preset : envoyer son média à EasyDMX Projection
    moteur.onPresetRappele = [this] (const Preset& p, double fondu)
    {
        if (p.media.isNotEmpty())
            projection.media (moteur.resoudreMedia (p.media), fondu, p.mediaSon, p.mediaFin);
        else if (p.mediaNoirSiVide)
            projection.media ({}, fondu, false, 0);
    };
}

void EasyDmxProcessor::setFichierShow (const juce::File& f)
{
    fichierShow = f;
    const juce::ScopedLock l (moteur.verrou);
    moteur.dossierShow = f == juce::File() ? juce::File() : f.getParentDirectory();
    moteur.viderCacheMedias();
}

EasyDmxProcessor::~EasyDmxProcessor()
{
    sortie.arreter();
}

void EasyDmxProcessor::prepareToPlay (double, int) {}
void EasyDmxProcessor::releaseResources() {}

bool EasyDmxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void EasyDmxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear(); // le plugin ne produit aucun son

    if (auto* tete = getPlayHead())
    {
        if (auto pos = tete->getPosition())
        {
            if (auto bpm = pos->getBpm())
                moteur.tempo = *bpm;
            enLecture = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition())
                moteur.majPositionHote (*ppq, pos->getIsPlaying());
        }
    }

    const int chPresets = moteur.canalPresets.load();
    const int chBanques = moteur.canalBanques.load();

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (! msg.isNoteOn())
            continue;

        const int canal = msg.getChannel();
        const int note = msg.getNoteNumber();

        derniereNote = note;
        dernierCanal = canal;
        ++compteurNotes;

        if (canal == chBanques)
            moteur.demanderBanqueMidi (note);
        else if (chPresets == 0 || canal == chPresets)
            moteur.demanderPresetMidi (note);
    }
}

bool EasyDmxProcessor::enregistrerShow (const juce::File& f)
{
    juce::String json;
    {
        const juce::ScopedLock l (moteur.verrou);
        json = moteur.show.versJson();
    }

    f.getParentDirectory().createDirectory();
    if (! f.replaceWithText (json, false, false, "\n"))
        return false;

    setFichierShow (f);
    return true;
}

bool EasyDmxProcessor::ouvrirShow (const juce::File& f, juce::String& erreur)
{
    Show s;
    if (! s.depuisJson (f.loadFileAsString()))
    {
        erreur = easydmx::tr ("Ce fichier n'est pas un show valide : ") + f.getFileName();
        return false;
    }

    moteur.remplacerShow (s);
    setFichierShow (f);
    return true;
}

juce::AudioProcessorEditor* EasyDmxProcessor::createEditor()
{
    return new EasyDmxEditor (*this);
}

void EasyDmxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // Le projet Ableton garde une copie complète du show + le chemin du fichier
    auto* o = new juce::DynamicObject();
    o->setProperty ("version", 1);
    o->setProperty ("fichierShow", fichierShow.getFullPathName());
    {
        const juce::ScopedLock l (moteur.verrou);
        o->setProperty ("show", moteur.show.versVar());
        o->setProperty ("banqueActive", moteur.banqueActive);
    }
    o->setProperty ("master", (double) moteur.master.load());

    const auto json = juce::JSON::toString (juce::var (o), true);
    destData.replaceAll (json.toRawUTF8(), json.getNumBytesAsUTF8());
}

void EasyDmxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto json = juce::String::fromUTF8 (static_cast<const char*> (data), sizeInBytes);
    juce::var v;
    if (juce::JSON::parse (json, v).failed() || ! v.isObject())
        return;

    const auto chemin = v.getProperty ("fichierShow", {}).toString();
    setFichierShow (chemin.isNotEmpty() ? juce::File (chemin) : juce::File());

    Show s;
    s.depuisVar (v.getProperty ("show", {}));
    moteur.remplacerShow (s);
    {
        const juce::ScopedLock l (moteur.verrou);
        moteur.banqueActive = juce::jlimit (0, juce::jmax (0, (int) moteur.show.banques.size() - 1),
                                            (int) v.getProperty ("banqueActive", 0));
    }
    moteur.master = (float) (double) v.getProperty ("master", 1.0);
}

// Point d'entrée exigé par JUCE
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EasyDmxProcessor();
}
