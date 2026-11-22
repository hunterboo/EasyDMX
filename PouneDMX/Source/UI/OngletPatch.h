#pragma once

#include "Commun.h"
#include "../Moteur.h"
#include "FenetreTypologie.h"

// Grille des 512 canaux DMX, colorée par projecteur
class GrilleCanaux : public juce::Component
{
public:
    explicit GrilleCanaux (Moteur& m) : moteur (m) {}

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

    int selection = -1;
    std::function<void (int)> onSelection;

private:
    juce::Rectangle<float> cellule (int canal) const;
    Moteur& moteur;
    static constexpr int colonnes = 32;
    static constexpr int lignes = 16;
};

// Détail des canaux du projecteur sélectionné
class DetailProjecteur : public juce::Component
{
public:
    explicit DetailProjecteur (Moteur& m) : moteur (m) {}
    void paint (juce::Graphics&) override;
    int selection = -1;
private:
    Moteur& moteur;
};

class OngletPatch : public juce::Component, private juce::ListBoxModel
{
public:
    explicit OngletPatch (Moteur& m);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir();   // appelé par l'éditeur (topologie modifiée)

private:
    int getNumRows() override;
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void selectedRowsChanged (int lastRowSelected) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;

    void selectionner (int index);
    void ajouterProjecteur();
    void renommer();
    void changerAdresse();
    void supprimer();
    void modifierTypologie();
    void changerOrdre();
    int indexSelectionne();          // index du projecteur sélectionné (-1 si aucun)
    int indexDeLigne (int ligne);    // la liste est triée par ordre

    Moteur& moteur;
    GrilleCanaux grille;
    DetailProjecteur detail;
    juce::ListBox liste;
    juce::Label titreListe, titreGrille, infoConflits;
    juce::TextButton boutonAjouter, boutonRenommer, boutonAdresse, boutonSupprimer, boutonTypologie, boutonOrdre;
    std::unique_ptr<juce::FileChooser> selecteur;
};
