#pragma once

#include <juce_core/juce_core.h>
#include <vector>

// Une plage de valeurs d'un canal (format DMXis) : type D (variateur), V (variable) ou S (fixe)
struct Plage
{
    juce::juce_wchar type = 'V';
    int min = 0;
    int max = 255;
    juce::String libelle;
};

struct CanalProfil
{
    juce::String nom;
    std::vector<Plage> plages;

    // Canal d'intensité ou de couleur : le master s'y applique
    bool estIntensite() const;
    // Canal "à paliers" (modes, strobe...) : pas de fondu, changement franc
    bool estAPalier() const;
    // Libellé de la plage contenant la valeur (vide si aucune)
    juce::String libellePour (int valeur) const;
    // Résumé lisible des plages, ex. "0-5 Off · 6-255 Strobe"
    juce::String resumePlages() const;
};

struct Profil
{
    juce::String fabricant;
    juce::String modele;
    std::vector<CanalProfil> canaux;

    int nbCanaux() const { return (int) canaux.size(); }

    // Import d'un fichier .dmx de la bibliothèque DMXis / Show Buddy
    static bool importerDmxis (const juce::File& fichier, Profil& resultat, juce::String& erreur);
    static bool importerDmxisTexte (const juce::String& texte, const juce::String& fabricant,
                                    const juce::String& modele, Profil& resultat, juce::String& erreur);

    juce::var versVar() const;
    static Profil depuisVar (const juce::var& v);
};
