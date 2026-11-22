#pragma once

#include "Commun.h"
#include <juce_data_structures/juce_data_structures.h>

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
    void choisirExeProjection();
    void lancerProjection();
    juce::PropertiesFile& preferences();

    PouneDmxProcessor& proc;
    juce::Label titreFichier, cheminFichier, titreMidi, labelPresets, labelBanques, aideMidi;
    juce::TextButton bNouveau, bOuvrir, bEnregistrer, bEnregistrerSous;
    juce::ComboBox canalPresets, canalBanques;
    juce::Label titreProjection, labelEcran, cheminExe, aideProjection;
    juce::ComboBox ecran;
    juce::TextButton bChoisirExe, bLancer;
    std::unique_ptr<juce::PropertiesFile> prefs;
    std::unique_ptr<juce::FileChooser> selecteur;
    bool majEnCours = false;
};
