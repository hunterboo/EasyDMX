#pragma once

#include "Commun.h"

// Association d'un média (image ou vidéo) à un preset
class EditeurMedia : public juce::Component
{
public:
    struct Reglages
    {
        juce::File fichier;          // vide = pas de média
        bool son = false;
        int fin = 0;                 // 0 figer, 1 boucle, 2 fondu au noir
        bool noirSiVide = false;
    };
    using Callback = std::function<void (const Reglages&)>;

    EditeurMedia (const Reglages& r, Callback onValider);
    void resized() override;
    void paint (juce::Graphics&) override;

    static void ouvrir (juce::Component* parent, const juce::String& titre, const Reglages& r, Callback onValider);

private:
    void majEtat();
    void fermer();

    Reglages reglages;
    Callback onValider;
    std::unique_ptr<juce::FileChooser> selecteur;

    juce::Label titreFichier, nomFichier, titreVideo, aide;
    juce::TextButton choisir, retirer, valider, annuler;
    juce::ToggleButton son, noirSiVide;
    juce::ComboBox fin;
    juce::Label labelFin;
};
