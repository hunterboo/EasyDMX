#pragma once

#include "Commun.h"
#include "../Moteur.h"
#include "Jauge.h"

class OngletPresets : public juce::Component
{
public:
    explicit OngletPresets (Moteur& m);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir();   // sélection / contenu modifiés
    void animer();       // appelé à chaque tick de l'éditeur

private:
    // Liste des banques
    struct ModeleBanques : public juce::ListBoxModel
    {
        explicit ModeleBanques (OngletPresets& o) : onglet (o) {}
        int getNumRows() override;
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
        void selectedRowsChanged (int) override;
        void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override;
        OngletPresets& onglet;
    };

    // Liste des presets de la banque active
    struct ModelePresets : public juce::ListBoxModel
    {
        explicit ModelePresets (OngletPresets& o) : onglet (o) {}
        int getNumRows() override;
        void paintListBoxItem (int, juce::Graphics&, int, int, bool) override;
        void listBoxItemClicked (int, const juce::MouseEvent&) override;
        void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override;
        OngletPresets& onglet;
    };

    void nouvelleBanque();
    void renommerBanque();
    void supprimerBanque();
    void nouveauPreset();
    void enregistrerPreset();
    void renommerPreset();
    void supprimerPreset();
    void deplacerPreset (int sens);
    void appliquerFondu();
    void afficherFondu();

    Moteur& moteur;
    ModeleBanques modeleBanques { *this };
    ModelePresets modelePresets { *this };
    juce::ListBox listeBanques, listePresets;
    juce::Label titreBanques, titrePresets, labelFondu, aide;
    juce::TextButton bNouvelleBanque, bRenommerBanque, bSupprimerBanque;
    juce::TextButton bNouveau, bEnregistrer, bRenommer, bSupprimer, bMonter, bDescendre;
    juce::Slider fondu;
    juce::ComboBox uniteFondu;
    bool majEnCours = false;
};
