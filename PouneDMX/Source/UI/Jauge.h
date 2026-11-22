#pragma once

#include "Commun.h"
#include "../Model/Apercu.h"
#include <cmath>

namespace ui
{
    // Jauge verticale : remplie selon le niveau, de la teinte obtenue.
    // Strobe : jauge noire avec un éclair bref, de 0,75 Hz à 3 Hz selon la valeur du canal
    // (plafonné à 3 éclairs par seconde, seuil recommandé pour les personnes photosensibles).
    inline void dessinerJauge (juce::Graphics& g, juce::Rectangle<float> r, const Apercu& a)
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r, 2.0f);

        bool allume = true;
        if (a.strobe)
        {
            const double frequence = 0.75 + (3.0 - 0.75) * juce::jlimit (0.0f, 1.0f, a.vitesseStrobe);
            const double periode = 1.0 / frequence;
            const double t = juce::Time::getMillisecondCounterHiRes() / 1000.0;
            const double phase = std::fmod (t, periode);
            allume = phase < juce::jmin (0.12, periode * 0.4);
        }

        if (a.niveau > 0.0f && allume)
        {
            auto plein = r.withTop (r.getBottom() - r.getHeight() * a.niveau);
            g.setColour (a.teinte);
            g.fillRoundedRectangle (plein, 2.0f);
        }

        g.setColour ((a.strobe ? juce::Colours::white : texteDoux).withAlpha (0.6f));
        g.drawRoundedRectangle (r, 2.0f, 0.8f);
    }
}
