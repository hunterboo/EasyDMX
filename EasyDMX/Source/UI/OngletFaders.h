#pragma once

#include "Commun.h"
#include "../Moteur.h"
#include "Jauge.h"

// Bouton cadenas (dessiné, orange quand le canal est verrouillé)
class BoutonVerrou : public juce::Button
{
public:
    BoutonVerrou() : juce::Button ("Verrou") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool survol, bool enfonce) override;
};

// Un fader étroit pour un canal DMX : nom (2 lignes), fader, valeur, cadenas.
// Le libellé de plage s'affiche en info-bulle.
class BandeFader : public juce::Component
{
public:
    BandeFader (Moteur& m, int canal, const CanalProfil& profilCanal);

    void resized() override;
    void paint (juce::Graphics&) override;
    // valeur affichée (oscillateur compris) et valeur de référence (position de base du fader)
    void mettreAJour (int valeur, int reference, int cadenas, const juce::String& libelle, bool oscillateur);
    void paintOverChildren (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void setSelectionne (bool s) { if (s != selectionne) { selectionne = s; repaint(); } }

    const int canal;
    std::function<void (int)> onClic;

private:
    Moteur& moteur;
    juce::Colour couleur;
    juce::String nomCanal;
    juce::Label nom, type, valeur;
    juce::Slider fader;
    BoutonVerrou cadenas;
    bool miseAJourEnCours = false;
    bool selectionne = false;
    bool oscille = false;
    int reference = 0;
    juce::String abregeType;
};

class ContenuFaders : public juce::Component
{
public:
    explicit ContenuFaders (Moteur& m) : moteur (m) {}

    void reconstruire();
    void mettreAJourValeurs();
    void paint (juce::Graphics&) override;
    void resized() override;
    int largeurIdeale() const;
    void selectionner (int canal);

    int canalSelectionne = -1;
    std::function<void (int)> onSelection;

private:
    struct Groupe
    {
        juce::String nom;
        juce::Colour couleur;
        int premier = 0;   // index de la première bande
        int nombre = 0;
        int projecteur = 0;
    };

    Moteur& moteur;
    std::vector<std::unique_ptr<BandeFader>> bandes;
    std::vector<Groupe> groupes;
    std::vector<Apercu> apercus;
    static constexpr int largeurBande = 30;
    static constexpr int ecartGroupe = 12;
    static constexpr int hauteurEntete = 30;
};

// Réglage de l'oscillateur du canal sélectionné
class PanneauOscillateur : public juce::Component
{
public:
    explicit PanneauOscillateur (Moteur& m);
    void resized() override;
    void paint (juce::Graphics&) override;
    void afficher (int canal);   // -1 = aucun canal

private:
    void appliquer();
    Moteur& moteur;
    int canal = -1;
    bool majEnCours = false;
    juce::Label titre;
    juce::ToggleButton actif;
    juce::ComboBox forme, vitesse;
    juce::Slider amount, offset, shape;
    juce::Label lForme, lVitesse, lAmount, lOffset, lShape;
};

class OngletFaders : public juce::Component
{
public:
    explicit OngletFaders (Moteur& m);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir (bool topologieModifiee);

private:
    void majPreset();

    Moteur& moteur;
    juce::TextButton bModifierPreset { "Modifier le preset" };
    juce::Label nomPreset;
    juce::Viewport vue;
    ContenuFaders contenu;
    PanneauOscillateur oscillateur;
    int moteurVersionSelection = -1;
};
