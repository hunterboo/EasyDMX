#include "Moteur.h"
#include "Langue.h"

Moteur::Moteur (EnttecOpenDmx& s) : sortie (s)
{
    show = Show::parDefaut();
    majTopologie();
    startTimer (25);
}

Moteur::~Moteur()
{
    stopTimer();
}

void Moteur::majTopologie()
{
    for (int c = 1; c <= 512; ++c)
    {
        const auto i = (size_t) (c - 1);
        const int proj = show.proprietaire (c);
        const auto* cp = show.canalProfil (c);

        if (cp == nullptr || proj < 0)
        {
            aPalier[i] = false;
            masterApplique[i] = false;
            estCouleur[i] = false;
            continue;
        }

        const bool masterSurCouleurs = show.projecteurs[(size_t) proj].profil.masterSurCouleurs;
        aPalier[i] = ! typologie::fondu (cp->type);
        estCouleur[i] = cp->type == TypeCanal::Couleur;
        masterApplique[i] = cp->type == TypeCanal::Intensite || (estCouleur[i] && masterSurCouleurs);
    }

    canalPresets = show.canalPresets;
    canalBanques = show.canalBanques;

    if (show.banques.empty())
    {
        Banque b;
        b.nom = easydmx::tr ("Banque 1");
        show.banques.push_back (b);
    }
    banqueActive = juce::jlimit (0, (int) show.banques.size() - 1, banqueActive);

    ++versionTopologie;
}

void Moteur::remplacerShow (const Show& nouveau)
{
    const juce::ScopedLock l (verrou);
    show = nouveau;
    banqueActive = 0;
    presetActif = -1;
    majTopologie();
    ++versionSelection;
}

void Moteur::setValeur (int canal, int valeur)
{
    if (canal < 1 || canal > 512)
        return;

    const juce::ScopedLock l (verrou);
    const auto v = (float) juce::jlimit (0, 255, valeur);
    const auto i = (size_t) (canal - 1);
    actuel[i] = depart[i] = cible[i] = v;
}

std::array<uint8_t, 512> Moteur::getValeurs() const
{
    std::array<uint8_t, 512> r {};
    const juce::ScopedLock l (verrou);
    for (size_t i = 0; i < 512; ++i)
        r[i] = (uint8_t) juce::roundToInt (actuel[i]);
    return r;
}

std::array<uint8_t, 512> Moteur::getSortie() const
{
    const juce::ScopedLock l (verrou);
    return dernierEnvoi;
}

void Moteur::setOscillateur (int canal, const Oscillateur& o)
{
    if (canal < 1 || canal > 512)
        return;
    const juce::ScopedLock l (verrou);
    oscillateurs[(size_t) (canal - 1)] = o;
}

Oscillateur Moteur::getOscillateur (int canal) const
{
    if (canal < 1 || canal > 512)
        return {};
    const juce::ScopedLock l (verrou);
    return oscillateurs[(size_t) (canal - 1)];
}

bool Moteur::aUnOscillateur (int canal) const
{
    if (canal < 1 || canal > 512)
        return false;
    const juce::ScopedLock l (verrou);
    return oscillateurs[(size_t) (canal - 1)].actif;
}

void Moteur::majPositionHote (double ppq, bool lecture) noexcept
{
    ppqHote = ppq;
    instantHote = juce::Time::getMillisecondCounterHiRes() / 1000.0;
    lectureHote = lecture;
}

std::array<uint8_t, 512> Moteur::getValeursOscillees() const
{
    const juce::ScopedLock l (verrou);
    return oscillees;
}

void Moteur::rappelerPreset (int banque, int preset)
{
    const juce::ScopedLock l (verrou);
    banqueActive = juce::jlimit (0, juce::jmax (0, (int) show.banques.size() - 1), banque);
    rappelerPresetInterne (banqueActive, preset);
}

void Moteur::rappelerPresetInterne (int banque, int preset)
{
    if (banque < 0 || banque >= (int) show.banques.size())
        return;

    const auto& b = show.banques[(size_t) banque];
    if (preset < 0 || preset >= (int) b.presets.size())
        return;

    const auto& p = b.presets[(size_t) preset];

    for (size_t i = 0; i < 512; ++i)
    {
        depart[i] = actuel[i];
        cible[i] = (float) p.valeurs[i];
    }

    oscillateurs = p.oscillateurs;

    const double t = tempo.load();
    fonduDuree = p.fonduEnTemps ? p.fondu * 60.0 / juce::jmax (1.0, t) : p.fondu;

    if (fonduDuree <= 0.0)
    {
        actuel = cible;
        fonduEnCours = false;
    }
    else
    {
        fonduDebut = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        fonduEnCours = true;
    }

    presetActif = preset;
    ++versionSelection;

    if (onPresetRappele)
        onPresetRappele (p, juce::jmax (0.0, fonduDuree));
}

// Retrouve le fichier d'un média, même si le show a changé d'ordinateur ou de dossier :
// 1. le chemin enregistré (absolu, ou relatif au fichier de show) ;
// 2. sinon, le même nom de fichier dans les dossiers habituels (medias, images) près du show ;
// 3. sinon, le même nom de fichier n'importe où dans le dossier des médias choisi dans Réglages.
juce::File Moteur::resoudreMedia (const juce::String& chemin) const
{
    if (chemin.isEmpty())
        return {};

    const juce::ScopedLock l (verrou);
    if (auto it = cacheMedias.find (chemin); it != cacheMedias.end())
        return it->second;

    const bool absolu = juce::File::isAbsolutePath (chemin);
    juce::File prevu;
    if (absolu)
        prevu = juce::File (chemin);
    else if (dossierShow != juce::File())
        prevu = dossierShow.getChildFile (chemin);

    auto trouve = [&]() -> juce::File
    {
        if (prevu.existsAsFile())
            return prevu;

        const auto nom = chemin.fromLastOccurrenceOf ("/", false, false)
                               .fromLastOccurrenceOf ("\\", false, false);
        if (nom.isEmpty())
            return {};

        for (const auto& base : { dossierMedias, dossierShow })
        {
            if (base == juce::File() || ! base.isDirectory())
                continue;
            for (const auto& f : { base.getChildFile (nom),
                                   base.getChildFile ("medias").getChildFile (nom),
                                   base.getChildFile ("images").getChildFile (nom),
                                   base.getParentDirectory().getChildFile ("medias").getChildFile (nom),
                                   base.getParentDirectory().getChildFile ("images").getChildFile (nom) })
                if (f.existsAsFile())
                    return f;
        }

        if (dossierMedias.isDirectory())
        {
            const auto trouves = dossierMedias.findChildFiles (juce::File::findFiles, true, nom);
            if (! trouves.isEmpty())
                return trouves.getFirst();
        }
        return {};
    }();

    const auto resultat = trouve != juce::File() ? trouve : prevu;
    cacheMedias[chemin] = resultat;
    return resultat;
}

void Moteur::viderCacheMedias()
{
    const juce::ScopedLock l (verrou);
    cacheMedias.clear();
}

void Moteur::capturerDans (int banque, int preset)
{
    const juce::ScopedLock l (verrou);
    if (banque < 0 || banque >= (int) show.banques.size())
        return;

    auto& b = show.banques[(size_t) banque];
    if (preset < 0 || preset >= (int) b.presets.size())
        return;

    for (size_t i = 0; i < 512; ++i)
        b.presets[(size_t) preset].valeurs[i] = (uint8_t) juce::roundToInt (actuel[i]);
    b.presets[(size_t) preset].oscillateurs = oscillateurs;
}

namespace
{
    bool memeOscillateur (const Oscillateur& a, const Oscillateur& b)
    {
        if (a.actif != b.actif)
            return false;
        if (! a.actif)
            return true;
        return a.forme == b.forme
            && std::abs (a.amount - b.amount) < 0.01f
            && std::abs (a.offset - b.offset) < 0.001f
            && std::abs (a.vitesse - b.vitesse) < 1.0e-6
            && std::abs (a.shape - b.shape) < 0.001f;
    }
}

bool Moteur::presetModifie() const
{
    const juce::ScopedLock l (verrou);
    if (fonduEnCours || banqueActive < 0 || banqueActive >= (int) show.banques.size())
        return false;

    const auto& b = show.banques[(size_t) banqueActive];
    if (presetActif < 0 || presetActif >= (int) b.presets.size())
        return false;

    const auto& pr = b.presets[(size_t) presetActif];
    for (size_t i = 0; i < 512; ++i)
    {
        if ((uint8_t) juce::roundToInt (actuel[i]) != pr.valeurs[i])
            return true;
        if (! memeOscillateur (oscillateurs[i], pr.oscillateurs[i]))
            return true;
    }
    return false;
}

juce::String Moteur::nomPresetActif() const
{
    const juce::ScopedLock l (verrou);
    if (banqueActive < 0 || banqueActive >= (int) show.banques.size())
        return {};
    const auto& b = show.banques[(size_t) banqueActive];
    if (presetActif < 0 || presetActif >= (int) b.presets.size())
        return {};
    return b.presets[(size_t) presetActif].nom;
}

int Moteur::ajouterPresetCapture (int banque, const juce::String& nom)
{
    const juce::ScopedLock l (verrou);
    if (banque < 0 || banque >= (int) show.banques.size())
        return -1;

    Preset p;
    p.nom = nom;
    for (size_t i = 0; i < 512; ++i)
        p.valeurs[i] = (uint8_t) juce::roundToInt (actuel[i]);
    p.oscillateurs = oscillateurs;

    auto& b = show.banques[(size_t) banque];
    b.presets.push_back (p);
    presetActif = (int) b.presets.size() - 1;
    ++versionSelection;
    return presetActif;
}

void Moteur::hiResTimerCallback()
{
    std::array<uint8_t, 512> trame {};

    // Horloge musicale
    {
        const double maintenant = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        const double bpm = juce::jmax (1.0, tempo.load());
        double t = tempsMusical.load();

        if (lectureHote.load())
            t = ppqHote.load() + (maintenant - instantHote.load()) * bpm / 60.0;
        else if (dernierTick > 0.0)
            t += (maintenant - dernierTick) * bpm / 60.0;

        // Hôte silencieux depuis plus d'une seconde (version autonome, transport coupé) : horloge interne
        if (lectureHote.load() && maintenant - instantHote.load() > 1.0)
            lectureHote = false;

        tempsMusical = t;
        dernierTick = maintenant;
    }
    const double temps = tempsMusical.load();

    {
        const juce::ScopedLock l (verrou);

        // Demandes MIDI venues du thread audio
        const int b = banqueDemandee.exchange (-1);
        if (b >= 0 && b < (int) show.banques.size())
        {
            banqueActive = b;
            ++versionSelection;
        }

        const int p = presetDemande.exchange (-1);
        if (p >= 0)
            rappelerPresetInterne (banqueActive, p);

        // Fondu
        if (fonduEnCours)
        {
            const double maintenant = juce::Time::getMillisecondCounterHiRes() / 1000.0;
            const float avance = (float) juce::jlimit (0.0, 1.0, (maintenant - fonduDebut) / fonduDuree);

            for (size_t i = 0; i < 512; ++i)
                actuel[i] = aPalier[i] ? cible[i] : depart[i] + (cible[i] - depart[i]) * avance;

            if (avance >= 1.0f)
                fonduEnCours = false;
        }

        // Calcul de la sortie : cadenas, noir (couleurs à 0), master (intensités, ou couleurs sans dimmer)
        const bool toutNoir = noir.load();
        const float m = juce::jlimit (0.0f, 1.0f, master.load());

        for (size_t i = 0; i < 512; ++i)
        {
            float v = actuel[i];

            const auto& osc = oscillateurs[i];
            if (osc.actif)
                v = juce::jlimit (0.0f, 255.0f, v + osc.amount / 100.0f * 255.0f * osc.onde (temps, (int) i));
            oscillees[i] = (uint8_t) juce::roundToInt (v);

            if (show.cadenas[i] >= 0)
                v = (float) show.cadenas[i];
            else if (toutNoir && estCouleur[i])
                v = 0.0f;
            else if (masterApplique[i])
                v *= m;

            trame[i] = (uint8_t) juce::jlimit (0, 255, juce::roundToInt (v));
        }

        dernierEnvoi = trame;
    }

    sortie.setUnivers (trame);
}
