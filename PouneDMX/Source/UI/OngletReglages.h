#pragma once

#include "Commun.h"

class PouneDmxProcessor;

class OngletReglages : public juce::Component
{
public:
    explicit OngletReglages (PouneDmxProcessor& p);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir();

    std::function<void()> onShowRemplace;   // l'éditeur reconstruit les autres onglets

private:
    void nouveau();
    void ouvrir();
    void enregistrer();
    void enregistrerSous();
    void appliquerCanaux();

    PouneDmxProcessor& proc;
    juce::Label titreFichier, cheminFichier, titreMidi, labelPresets, labelBanques, aideMidi;
    juce::TextButton bNouveau, bOuvrir, bEnregistrer, bEnregistrerSous;
    juce::ComboBox canalPresets, canalBanques;
    std::unique_ptr<juce::FileChooser> selecteur;
    bool majEnCours = false;
};
