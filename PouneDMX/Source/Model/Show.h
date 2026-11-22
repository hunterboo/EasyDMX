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
    int ordre = 1;                // position d'affichage (Faders, jauges des presets)

    int dernierCanal() const { return adresse + profil.nbCanaux() - 1; }
};

// Oscillateur d'un canal : la valeur du fader varie autour de sa position, calé sur le tempo
struct Oscillateur
{
    enum Forme { Sinus = 0, Triangle, ScieMontante, ScieDescendante, Carre, Aleatoire };

    bool actif = false;
    int forme = Sinus;
    float amount = 50.0f;      // amplitude en % de 255, autour de la valeur du fader
    float offset = 0.0f;       // décalage dans le cycle (0 à 1) : effet de vague entre projecteurs
    double vitesse = 4.0;      // durée d'un cycle en temps (4 = 1 mesure en 4/4)
    float shape = 0.5f;        // forme (rapport cyclique, 0.5 = symétrique)

    // Valeur de l'onde entre -1 et 1 pour une position musicale (en temps)
    float onde (double temps, int graine) const;
};

struct Preset
{
    juce::String nom;
    std::array<uint8_t, 512> valeurs {};
    std::array<Oscillateur, 512> oscillateurs {};
    double fondu = 0.0;           // 0 = coupe franche
    bool fonduEnTemps = false;    // false = secondes, true = temps musicaux

    // Média affiché par EasyDMX Projection au rappel du preset
    enum FinVideo { Figer = 0, Boucle, FonduNoir };
    juce::String media;           // chemin relatif au dossier du show (ex. "medias/feu.mp4") ou absolu
    bool mediaNoirSiVide = false; // sans média : passer l'écran au noir (sinon l'image en cours reste)
    bool mediaSon = false;        // son de la vidéo
    int mediaFin = Figer;         // comportement en fin de vidéo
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
    std::vector<int> indicesParOrdre() const; // index des projecteurs triés par ordre
    void renumeroterOrdres();                 // ordres 1..N sans trou, ordre relatif conservé
    int prochainOrdre() const { return (int) projecteurs.size() + 1; }
    int nbProprietaires (int canal) const;    // > 1 = chevauchement
    int prochaineAdresseLibre (int nbCanaux) const;
    const CanalProfil* canalProfil (int canal) const;

    juce::var versVar() const;
    void depuisVar (const juce::var& v);
    juce::String versJson() const;
    bool depuisJson (const juce::String& json);

    static juce::Colour couleurParDefaut (int index);
};
