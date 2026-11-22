#pragma once

#include <juce_core/juce_core.h>
#include <juce_graphics/juce_graphics.h>
#include <vector>

// Une plage de valeurs d'un canal (format DMXis) : type D (variateur), V (variable) ou S (fixe)
struct Plage
{
    juce::juce_wchar type = 'V';
    int min = 0;
    int max = 255;
    juce::String libelle;
};

// Typologie d'un canal : elle décide du fondu, du master, du noir et de la prévisualisation
enum class TypeCanal
{
    Intensite,   // dimmer : niveau du projecteur
    Couleur,     // participe à la couleur (avec une teinte)
    Strobe,      // strobe / shutter
    Mouvement,   // rotation, position, pan, tilt
    Vitesse,     // vitesse d'un programme ou d'un mouvement
    Mode,        // fonction, mode, programme interne
    Autre
};

namespace typologie
{
    juce::String nom (TypeCanal t);              // libellé français
    juce::String abrege (TypeCanal t);           // pictogramme texte (INT, STR...)
    juce::String versCle (TypeCanal t);          // clé de sauvegarde
    TypeCanal depuisCle (const juce::String& cle);
    bool fondu (TypeCanal t);                    // le canal suit-il les fondus ?

    struct Teinte { const char* nom; juce::uint32 argb; };
    const std::vector<Teinte>& teintes();        // liste fixe des teintes proposées
    juce::String nomTeinte (juce::Colour c);     // nom si la teinte est dans la liste, sinon vide
}

struct CanalProfil
{
    juce::String nom;
    std::vector<Plage> plages;
    TypeCanal type = TypeCanal::Autre;
    juce::Colour teinte { 0xffffffff };   // utilisée si type == Couleur

    // Libellé de la plage contenant la valeur (vide si aucune)
    juce::String libellePour (int valeur) const;
    // Résumé lisible des plages, ex. "0-5 Off · 6-255 Strobe"
    juce::String resumePlages() const;
    // Détermine type et teinte d'après le nom et les libellés de plages
    void detecterType();
};

struct Profil
{
    juce::String fabricant;
    juce::String modele;
    std::vector<CanalProfil> canaux;
    // Sans canal d'intensité : les couleurs font le niveau et le master s'y applique
    bool masterSurCouleurs = false;

    int nbCanaux() const { return (int) canaux.size(); }
    bool aUneIntensite() const;
    void detecterTypologie();   // tous les canaux + masterSurCouleurs

    // Import d'un fichier .dmx de la bibliothèque DMXis / Show Buddy (typologie détectée)
    static bool importerDmxis (const juce::File& fichier, Profil& resultat, juce::String& erreur);
    static bool importerDmxisTexte (const juce::String& texte, const juce::String& fabricant,
                                    const juce::String& modele, Profil& resultat, juce::String& erreur);

    juce::var versVar() const;
    static Profil depuisVar (const juce::var& v);
};
