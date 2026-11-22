#pragma once

#include "Commun.h"
#include "../Model/Apercu.h"

namespace ui
{
    // Jauge verticale : remplie selon le niveau, de la teinte obtenue ; hachurée si strobe
    inline void dessinerJauge (juce::Graphics& g, juce::Rectangle<float> r, const Apercu& a)
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r, 2.0f);

        if (a.niveau > 0.0f)
        {
            auto plein = r.withTop (r.getBottom() - r.getHeight() * a.niveau);
            g.setColour (a.teinte);
            g.fillRoundedRectangle (plein, 2.0f);

            if (a.strobe)
            {
                g.saveState();
                g.reduceClipRegion (plein.toNearestInt());
                g.setColour (juce::Colours::black.withAlpha (0.55f));
                for (float y = plein.getY() - r.getWidth(); y < plein.getBottom(); y += 5.0f)
                    g.drawLine (r.getX(), y + r.getWidth(), r.getRight(), y, 1.4f);
                g.restoreState();
            }
        }

        g.setColour (texteDoux.withAlpha (0.6f));
        g.drawRoundedRectangle (r, 2.0f, 0.8f);
    }
}
