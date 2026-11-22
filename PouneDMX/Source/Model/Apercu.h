#pragma once

#include "Show.h"

// État visible d'un projecteur, calculé à partir des valeurs DMX :
// la teinte obtenue (mélange additif des canaux Couleur) et son niveau (0 à 1).
// Sert à la jauge de l'onglet Faders et, plus tard, à la prévisualisation des presets.
struct Apercu
{
    juce::Colour teinte { juce::Colours::black };
    float niveau = 0.0f;
    bool strobe = false;
    float vitesseStrobe = 0.0f;   // 0 (lent) à 1 (rapide), au-delà du seuil "Off" du canal

    static Apercu calculer (const Projecteur& p, const uint8_t* univers512)
    {
        Apercu a;
        float r = 0.0f, g = 0.0f, b = 0.0f, intensite = 1.0f;
        bool aIntensite = false;

        for (int i = 0; i < p.profil.nbCanaux(); ++i)
        {
            const int canal = p.adresse + i;
            if (canal < 1 || canal > 512)
                continue;

            const auto& c = p.profil.canaux[(size_t) i];
            const float v = univers512[canal - 1] / 255.0f;

            switch (c.type)
            {
                case TypeCanal::Couleur:
                    r += v * c.teinte.getFloatRed();
                    g += v * c.teinte.getFloatGreen();
                    b += v * c.teinte.getFloatBlue();
                    break;
                case TypeCanal::Intensite:
                    intensite = aIntensite ? juce::jmin (intensite, v) : v;
                    aIntensite = true;
                    break;
                case TypeCanal::Strobe:
                {
                    // Seuil : fin de la plage "Off" du profil si elle existe, sinon 0
                    int seuil = 0;
                    for (const auto& pl : c.plages)
                        if (pl.min == 0 && pl.libelle.toLowerCase().contains ("off"))
                            seuil = pl.max;

                    const int valeur = univers512[canal - 1];
                    if (valeur > seuil)
                    {
                        a.strobe = true;
                        a.vitesseStrobe = juce::jmax (a.vitesseStrobe,
                                                      (float) (valeur - seuil - 1) / (float) juce::jmax (1, 254 - seuil));
                    }
                    break;
                }
                default:
                    break;
            }
        }

        const float maxi = juce::jmax (r, g, b);
        if (maxi <= 0.001f)
            return a;

        // Teinte pure (composante la plus forte à 1), niveau = force des couleurs x intensité
        a.teinte = juce::Colour::fromFloatRGBA (r / maxi, g / maxi, b / maxi, 1.0f);
        a.niveau = juce::jlimit (0.0f, 1.0f, juce::jmin (1.0f, maxi) * (aIntensite ? intensite : 1.0f));
        return a;
    }
};
