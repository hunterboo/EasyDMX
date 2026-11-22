#pragma once

#include "Profil.h"
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <cstdint>

struct Projecteur
{
    juce::String nom;
    int adresse = 1;              // premier canal DMX (1 à 512)
    Profil profil;
    juce::Colour couleur;

    int dernierCanal() const { return adresse + profil.nbCanaux() - 1; }
};

struct Preset
{
    juce::String nom;
    std::array<uint8_t, 512> valeurs {};
    double fondu = 0.0;           // 0 = coupe franche
    bool fonduEnTemps = false;    // false = secondes, true = temps musicaux
};

struct Banque
{
    juce::String nom;
    std::vector<Preset> presets;
};

// Le show complet : projecteurs, patch, cadenas, banques et réglages MIDI.
// Il est sauvegardé dans un fichier JSON lisible, et copié dans le projet Ableton.
struct Show
{
    std::vector<Projecteur> projecteurs;
    std::vector<Banque> banques;
    std::array<int, 512> cadenas;  // -1 = libre, sinon valeur imposée
    int canalPresets = 0;          // 0 = tous les canaux sauf celui des banques
    int canalBanques = 15;

    Show();

    static Show parDefaut();       // le parc actuel de la session Poune

    int proprietaire (int canal) const;       // index du projecteur, -1 si aucun
    int nbProprietaires (int canal) const;    // > 1 = chevauchement
    int prochaineAdresseLibre (int nbCanaux) const;
    const CanalProfil* canalProfil (int canal) const;

    juce::var versVar() const;
    void depuisVar (const juce::var& v);
    juce::String versJson() const;
    bool depuisJson (const juce::String& json);

    static juce::Colour couleurParDefaut (int index);
};
