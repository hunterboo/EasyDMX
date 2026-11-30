#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <functional>
#include "../Langue.h"

namespace ui
{
    // Texte d'interface écrit en français, traduit en anglais si l'interface est en anglais
    inline juce::String fr (const char* texte) { return easydmx::tr (texte); }

    const juce::Colour fond        { 0xff1e2430 };
    const juce::Colour panneau     { 0xff2a3140 };
    const juce::Colour texteClair  { 0xffe8e8e8 };
    const juce::Colour texteDoux   { 0xff9aa3b2 };
    const juce::Colour accent      { 0xfff2a93b };
    const juce::Colour erreur      { 0xffe24b4a };

    inline juce::Font police (float hauteur, int style = juce::Font::plain)
    {
        return juce::Font (juce::FontOptions (hauteur, style));
    }

    inline juce::String nomNote (int note)
    {
        return juce::MidiMessage::getMidiNoteName (note, true, true, 3);
    }

    // Petite fenêtre de saisie de texte (asynchrone)
    inline void demanderTexte (juce::Component* parent, const juce::String& titre,
                               const juce::String& valeur, std::function<void (juce::String)> ok)
    {
        auto* w = new juce::AlertWindow (titre, {}, juce::MessageBoxIconType::NoIcon, parent);
        w->addTextEditor ("t", valeur);
        w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton (fr ("Annuler"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, ok] (int r)
        {
            if (r == 1 && ok != nullptr)
                ok (w->getTextEditorContents ("t").trim());
        }), true);
    }

    inline void message (juce::Component* parent, const juce::String& titre, const juce::String& texte)
    {
        juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                          .withIconType (juce::MessageBoxIconType::WarningIcon)
                                          .withTitle (titre)
                                          .withMessage (texte)
                                          .withButton ("OK")
                                          .withAssociatedComponent (parent),
                                      nullptr);
    }

    // Curseur horizontal : rail sombre toujours visible, partie remplie en couleur
    inline void styleCurseur (juce::Slider& s)
    {
        s.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff0b0e14));
        s.setColour (juce::Slider::trackColourId, juce::Colour (0xff5b8fd6));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xff4aa3e0));
        s.setColour (juce::Slider::textBoxOutlineColourId, panneau.brighter (0.3f));
    }

    inline void styleBouton (juce::TextButton& b)
    {
        b.setColour (juce::TextButton::buttonColourId, panneau.brighter (0.15f));
        b.setColour (juce::TextButton::textColourOffId, texteClair);
    }
}
