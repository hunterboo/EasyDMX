#pragma once

#include <map>

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include "Model/Show.h"
#include "EnttecOpenDmx.h"
#include <atomic>
#include <functional>

// Le moteur : valeurs courantes des 512 canaux, fondus, rappel des presets,
// master, noir, cadenas, et envoi vers la sortie DMX (~40 fois par seconde).
// Tout accès à "show" ou aux valeurs depuis l'interface se fait sous "verrou".
class Moteur : private juce::HighResolutionTimer
{
public:
    explicit Moteur (EnttecOpenDmx& sortie);
    ~Moteur() override;

    juce::CriticalSection verrou;
    Show show;                 // protégé par verrou
    int banqueActive = 0;      // protégé par verrou
    int presetActif = -1;      // protégé par verrou

    // À appeler (sous verrou) après toute modification des projecteurs / du patch
    void majTopologie();
    // Remplace tout le show (chargement de fichier, état du projet)
    void remplacerShow (const Show& nouveau);

    // Valeurs en direct (faders)
    void setValeur (int canal, int valeur);
    std::array<uint8_t, 512> getValeurs() const;
    std::array<uint8_t, 512> getSortie() const;
    // Valeurs des faders oscillateurs compris (avant verrous, noir et master)
    std::array<uint8_t, 512> getValeursOscillees() const;

    // Oscillateurs en direct (ceux du preset rappelé, modifiables dans l'onglet Faders)
    void setOscillateur (int canal, const Oscillateur& o);
    Oscillateur getOscillateur (int canal) const;
    bool aUnOscillateur (int canal) const;

    // Horloge musicale : position de l'hôte (en temps), écrite par le thread audio
    void majPositionHote (double ppq, bool lecture) noexcept;
    double getTempsMusical() const noexcept { return tempsMusical.load(); }

    // Médias : dossier du fichier de show (pour les chemins relatifs) et rappel vers la projection
    juce::File dossierShow;   // protégé par verrou ; vide si le show n'est pas enregistré
    juce::File dossierMedias; // protégé par verrou ; dossier choisi dans Réglages (propre à cet ordinateur)
    void viderCacheMedias();  // à appeler quand dossierShow ou dossierMedias change
    juce::File resoudreMedia (const juce::String& chemin) const;
    std::function<void (const Preset&, double fonduSecondes)> onPresetRappele;   // appelé sous verrou

    // Presets
    void rappelerPreset (int banque, int preset);        // depuis l'interface
    void capturerDans (int banque, int preset);           // valeurs courantes -> preset existant
    bool presetModifie() const;        // faders ou oscillateurs différents du preset actif
    juce::String nomPresetActif() const;
    int  ajouterPresetCapture (int banque, const juce::String& nom);

    // Depuis le thread audio (sans verrou)
    void demanderPresetMidi (int note) noexcept  { presetDemande = note; }
    void demanderBanqueMidi (int note) noexcept  { banqueDemandee = note; }
    std::atomic<int> canalPresets { 0 };
    std::atomic<int> canalBanques { 15 };

    std::atomic<float> master { 1.0f };
    std::atomic<bool>  noir { false };
    std::atomic<double> tempo { 120.0 };

    // Compteurs pour rafraîchir l'interface
    std::atomic<int> versionTopologie { 0 };
    std::atomic<int> versionSelection { 0 };

private:
    void hiResTimerCallback() override;
    void rappelerPresetInterne (int banque, int preset);   // sous verrou

    EnttecOpenDmx& sortie;

    std::array<float, 512> actuel {};
    std::array<float, 512> depart {};
    std::array<float, 512> cible {};
    std::array<bool, 512> aPalier {};      // pas de fondu (strobe, mode, vitesse...)
    std::array<bool, 512> masterApplique {};
    std::array<bool, 512> estCouleur {};   // mis à 0 par le bouton Noir
    std::array<uint8_t, 512> dernierEnvoi {};
    std::array<uint8_t, 512> oscillees {};

    bool fonduEnCours = false;
    double fonduDuree = 0.0;
    double fonduDebut = 0.0;

    std::array<Oscillateur, 512> oscillateurs {};   // protégé par verrou
    mutable std::map<juce::String, juce::File> cacheMedias;   // protégé par verrou

    // Horloge : en lecture, on suit la position d'Ableton ; à l'arrêt, on continue au dernier tempo
    std::atomic<double> ppqHote { 0.0 };
    std::atomic<double> instantHote { 0.0 };    // secondes (horloge haute résolution)
    std::atomic<bool> lectureHote { false };
    std::atomic<double> tempsMusical { 0.0 };
    double dernierTick = 0.0;

    std::atomic<int> presetDemande { -1 };
    std::atomic<int> banqueDemandee { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Moteur)
};
