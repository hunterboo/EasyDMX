#pragma once

#include "Commun.h"
#include "../Model/Profil.h"
#include <juce_gui_extra/juce_gui_extra.h>   // ColourSelector

// Fenêtre de confirmation de la typologie d'un profil (import DMXis ou modification).
// Un menu "type" et un menu "teinte" par canal, l'option "master sur les couleurs"
// et, à l'import, le verrouillage à 0 des canaux Mode / Programme.
class EditeurTypologie : public juce::Component
{
public:
    // verrouiller[i] = true : verrouiller le canal i à 0
    using Callback = std::function<void (const Profil&, const std::vector<bool>& verrouiller)>;

    EditeurTypologie (const Profil& profil, bool proposerVerrou, Callback onValider);
    ~EditeurTypologie() override;

    void resized() override;
    void paint (juce::Graphics&) override;

    static void ouvrir (juce::Component* parent, const juce::String& titre, const Profil& profil,
                        bool proposerVerrou, Callback onValider);

private:
    class Ligne;
    void valider();
    void fermer();

    Profil profil;
    bool proposerVerrou;
    Callback onValider;

    juce::Label entete, explication;
    juce::Viewport vue;
    juce::Component contenu;
    std::vector<std::unique_ptr<Ligne>> lignes;
    juce::ToggleButton masterSurCouleurs;
    juce::TextButton boutonValider, boutonAnnuler;
};
