#pragma once

#include "Commun.h"
#include <juce_data_structures/juce_data_structures.h>

class EasyDmxProcessor;

class OngletReglages : public juce::Component
{
public:
    explicit OngletReglages (EasyDmxProcessor& p);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir();

    std::function<void()> onShowRemplace;   // l'éditeur reconstruit les autres onglets
    std::function<void()> onLangueChangee;  // l'éditeur reconstruit toute l'interface

private:
    void nouveau();
    void ouvrir();
    void enregistrer();
    void enregistrerSous();
    void appliquerCanaux();
    void choisirExeProjection();
    juce::File exeProjection();
    void lancerProjection();
    juce::PropertiesFile& preferences();
    void choisirDossierMedias();

    EasyDmxProcessor& proc;
    juce::Label titreFichier, cheminFichier, titreMidi, labelPresets, labelBanques, aideMidi;
    juce::TextButton bNouveau, bOuvrir, bEnregistrer, bEnregistrerSous;
    juce::ComboBox canalPresets, canalBanques;
    juce::Label titreProjection, labelEcran, cheminExe, aideProjection, cheminMedias;
    juce::ComboBox ecran;
    juce::TextButton bChoisirExe, bLancer, bDossierMedias;
    juce::Label titreLangue, labelLangue, aideLangue;
    juce::ComboBox langue;
    std::unique_ptr<juce::FileChooser> selecteur;
    bool majEnCours = false;
};
