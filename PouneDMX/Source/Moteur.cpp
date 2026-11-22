#include "Moteur.h"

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
        b.nom = "Banque 1";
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

    auto& b = show.banques[(size_t) banque];
    b.presets.push_back (p);
    presetActif = (int) b.presets.size() - 1;
    ++versionSelection;
    return presetActif;
}

void Moteur::hiResTimerCallback()
{
    std::array<uint8_t, 512> trame {};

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
