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
    void mettreAJour (int valeur, int cadenas, const juce::String& libelle);

    const int canal;

private:
    Moteur& moteur;
    juce::Colour couleur;
    juce::String nomCanal;
    juce::Label nom, type, valeur;
    juce::Slider fader;
    BoutonVerrou cadenas;
    bool miseAJourEnCours = false;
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

class OngletFaders : public juce::Component
{
public:
    explicit OngletFaders (Moteur& m);

    void resized() override;
    void paint (juce::Graphics&) override;
    void rafraichir (bool topologieModifiee);

private:
    Moteur& moteur;
    juce::Label aide;
    juce::Viewport vue;
    ContenuFaders contenu;
};
