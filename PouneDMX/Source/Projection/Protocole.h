#pragma once

#include <juce_core/juce_core.h>

// Messages OSC (UDP, en local) entre EasyDMX et EasyDMX Projection
namespace protocole
{
    constexpr int port = 9123;

    // /easydmx/media  s:chemin absolu ("" = noir)  f:fondu en secondes  i:son (0/1)  i:fin vidéo (0 figer, 1 boucle, 2 noir)
    constexpr const char* media  = "/easydmx/media";
    // /easydmx/masque i:1 = noir image, 0 = affichage normal
    constexpr const char* masque = "/easydmx/masque";
    // /easydmx/ecran  i:numéro d'écran (1, 2...), 0 = automatique (2e écran)
    constexpr const char* ecran  = "/easydmx/ecran";

    inline bool estVideo (const juce::String& extension)
    {
        return juce::StringArray { ".mp4", ".m4v", ".mov", ".wmv", ".avi", ".mkv" }
                   .contains (extension.toLowerCase());
    }

    inline bool estImage (const juce::String& extension)
    {
        return juce::StringArray { ".jpg", ".jpeg", ".png", ".bmp", ".gif" }
                   .contains (extension.toLowerCase());
    }
}
