#pragma once

#include <juce_core/juce_core.h>

// Langue de l'interface (français ou anglais).
// Les textes sont écrits en français dans le code ; tr() renvoie la traduction anglaise
// (table de Langue.cpp) quand l'interface est en anglais.
// Choix mémorisé dans les préférences : automatique (langue de Windows), français ou anglais.
namespace easydmx
{
    enum class ChoixLangue { Automatique = 0, Francais = 1, Anglais = 2 };

    ChoixLangue choixLangue();
    void choisirLangue (ChoixLangue choix);   // enregistre le choix et l'applique
    bool interfaceEnAnglais();

    juce::String tr (const juce::String& texteFrancais);
    inline juce::String tr (const char* texteFrancaisUtf8) { return tr (juce::String::fromUTF8 (texteFrancaisUtf8)); }
}
