#pragma once

#include "Commun.h"
#include "../Moteur.h"

// Un fader pour un canal DMX : nom, fader, valeur, libellé de plage, cadenas
class BandeFader : public juce::Component
{
public:
    BandeFader (Moteur& m, int canal, const juce::String& nom, juce::Colour couleur);

    void resized() override;
    void paint (juce::Graphics&) override;
    void mettreAJour (int valeur, int cadenas, const juce::String& libelle);

    const int canal;

private:
    Moteur& moteur;
    juce::Colour couleur;
    juce::Label nom, valeur, libelle;
    juce::Slider fader;
    juce::TextButton cadenas;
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
    };

    Moteur& moteur;
    std::vector<std::unique_ptr<BandeFader>> bandes;
    std::vector<Groupe> groupes;
    static constexpr int largeurBande = 60;
    static constexpr int ecartGroupe = 18;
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
