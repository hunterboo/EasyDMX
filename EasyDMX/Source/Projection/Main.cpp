// EasyDMX Projection : affiche en plein écran les images et vidéos demandées par EasyDMX (OSC, en local).
// Lancement : "EasyDMX Projection.exe" [--ecran N]   (N = numéro d'écran, 0 = automatique : 2e écran)

#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_osc/juce_osc.h>
#include <juce_video/juce_video.h>
#include "Protocole.h"
#include "../Langue.h"

namespace
{
    juce::String fr (const char* t) { return easydmx::tr (t); }

    juce::Rectangle<int> ajuster (juce::Rectangle<int> image, juce::Rectangle<int> zone)
    {
        if (image.isEmpty() || zone.isEmpty())
            return {};
        const double r = juce::jmin ((double) zone.getWidth() / image.getWidth(),
                                     (double) zone.getHeight() / image.getHeight());
        const int w = juce::roundToInt (image.getWidth() * r), h = juce::roundToInt (image.getHeight() * r);
        return { zone.getX() + (zone.getWidth() - w) / 2, zone.getY() + (zone.getHeight() - h) / 2, w, h };
    }
}

// ---------------------------------------------------------------- Contenu affiché
class Ecran : public juce::Component,
              private juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>,
              private juce::Timer
{
public:
    Ecran()
    {
        setOpaque (true);
        setWantsKeyboardFocus (true);
        ecouteOk = recepteur.connect (protocole::port);
        recepteur.addListener (this);
        startTimerHz (30);
    }

    ~Ecran() override
    {
        stopTimer();
        recepteur.removeListener (this);
        recepteur.disconnect();
    }

    bool ecouteActive() const { return ecouteOk; }
    std::function<void (int)> onChangementEcran;
    std::function<void()> onBasculePleinEcran;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black);

        if (masque)
            return;

        auto dessiner = [this, &g] (const juce::Image& img, float alpha)
        {
            if (! img.isValid() || alpha <= 0.0f)
                return;
            g.setOpacity (alpha);
            g.drawImage (img, ajuster (img.getBounds(), getLocalBounds()).toFloat());
            g.setOpacity (1.0f);
        };

        dessiner (precedente, 1.0f - progression);
        dessiner (actuelle, progression);

        if (! ecouteOk)
        {
            g.setColour (juce::Colours::orange);
            g.drawText (fr ("Port ") + juce::String (protocole::port) + fr (" déjà utilisé : une autre projection est-elle ouverte ?"),
                        getLocalBounds().removeFromBottom (40), juce::Justification::centred);
        }
    }

    void resized() override
    {
        if (video != nullptr)
            video->setBounds (getLocalBounds());
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::F11Key || k == juce::KeyPress::escapeKey)
        {
            if (onBasculePleinEcran)
                onBasculePleinEcran();
            return true;
        }
        return false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (onBasculePleinEcran)
            onBasculePleinEcran();
    }

private:
    void oscMessageReceived (const juce::OSCMessage& m) override
    {
        const auto adresse = m.getAddressPattern().toString();

        if (adresse == protocole::media && m.size() >= 1 && m[0].isString())
        {
            const auto chemin = m[0].getString();
            const double fondu = m.size() > 1 && m[1].isFloat32() ? (double) m[1].getFloat32() : 0.0;
            const bool son = m.size() > 2 && m[2].isInt32() && m[2].getInt32() != 0;
            const int fin = m.size() > 3 && m[3].isInt32() ? m[3].getInt32() : 0;
            afficher (chemin, fondu, son, fin);
        }
        else if (adresse == protocole::masque && m.size() >= 1 && m[0].isInt32())
        {
            masque = m[0].getInt32() != 0;
            if (video != nullptr)
                video->setVisible (! masque);
            repaint();
        }
        else if (adresse == protocole::ecran && m.size() >= 1 && m[0].isInt32())
        {
            if (onChangementEcran)
                onChangementEcran (m[0].getInt32());
        }
    }

    void afficher (const juce::String& chemin, double fondu, bool son, int fin)
    {
        // Même média déjà affiché : il continue (un clip qui boucle ne relance pas la vidéo)
        if (chemin.isNotEmpty() && chemin == cheminActuel)
            return;

        cheminActuel = chemin;
        const juce::File f (chemin);
        const auto ext = f.getFileExtension();

        // L'image actuelle devient la précédente (fondu sortant)
        precedente = video != nullptr ? juce::Image() : actuelle;
        arreterVideo();

        if (chemin.isNotEmpty() && f.existsAsFile() && protocole::estImage (ext))
        {
            actuelle = juce::ImageFileFormat::loadFrom (f);
        }
        else if (chemin.isNotEmpty() && f.existsAsFile() && protocole::estVideo (ext))
        {
            actuelle = {};
            demarrerVideo (f, son, fin);
        }
        else
        {
            actuelle = {};   // noir (ou fichier introuvable)
        }

        dureeFondu = juce::jmax (0.0, fondu);
        debutFondu = juce::Time::getMillisecondCounterHiRes() / 1000.0;
        progression = dureeFondu > 0.0 ? 0.0f : 1.0f;
        repaint();
    }

    void demarrerVideo (const juce::File& f, bool son, int fin)
    {
        video = std::make_unique<juce::VideoComponent> (false);
        const auto res = video->load (f);
        if (res.failed())
        {
            video.reset();
            return;
        }
        finVideo = fin;
        videoTerminee = false;
        video->setAudioVolume (son ? 1.0f : 0.0f);
        video->setBounds (getLocalBounds());
        video->setVisible (! masque);
        video->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (*video);
        video->play();
    }

    void arreterVideo()
    {
        if (video != nullptr)
        {
            video->stop();
            removeChildComponent (video.get());
            video.reset();
        }
    }

    void timerCallback() override
    {
        // Fondus
        if (progression < 1.0f)
        {
            const double t = juce::Time::getMillisecondCounterHiRes() / 1000.0;
            progression = (float) juce::jlimit (0.0, 1.0, (t - debutFondu) / juce::jmax (0.001, dureeFondu));
            if (progression >= 1.0f)
                precedente = {};
            repaint();
        }

        // Fin de vidéo : figer, boucler ou passer au noir
        if (video != nullptr && ! videoTerminee)
        {
            const double duree = video->getVideoDuration();
            const double pos = video->getPlayPosition();
            if (duree > 0.2 && pos >= duree - 0.12)
            {
                if (finVideo == 1)
                {
                    video->setPlayPosition (0.0);
                    video->play();
                }
                else if (finVideo == 2)
                {
                    videoTerminee = true;
                    arreterVideo();
                    cheminActuel = {};
                    repaint();
                }
                else
                {
                    videoTerminee = true;
                    video->stop();   // reste sur la dernière image
                }
            }
        }
    }

    juce::OSCReceiver recepteur;
    bool ecouteOk = false;

    juce::String cheminActuel;
    juce::Image actuelle, precedente;
    float progression = 1.0f;
    double dureeFondu = 0.0, debutFondu = 0.0;
    bool masque = false;

    std::unique_ptr<juce::VideoComponent> video;
    int finVideo = 0;
    bool videoTerminee = false;
};

// ---------------------------------------------------------------- Fenêtre
class FenetreProjection : public juce::DocumentWindow
{
public:
    explicit FenetreProjection (int numeroEcran)
        : juce::DocumentWindow ("EasyDMX Projection", juce::Colours::black, juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
        auto* e = new Ecran();
        e->onChangementEcran = [this] (int n) { placer (n); };
        e->onBasculePleinEcran = [this] { basculer(); };
        setContentOwned (e, false);
        setResizable (true, false);
        setVisible (true);
        placer (numeroEcran);
        e->grabKeyboardFocus();
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    void placer (int numero)
    {
        const auto& ecrans = juce::Desktop::getInstance().getDisplays().displays;
        const juce::Displays::Display* cible = nullptr;

        if (numero >= 1 && numero <= ecrans.size())
            cible = &ecrans.getReference (numero - 1);
        if (cible == nullptr)
            for (const auto& d : ecrans)
                if (! d.isMain) { cible = &d; break; }

        if (cible != nullptr)
        {
            pleinEcran = true;
            setTitleBarHeight (0);
            setUsingNativeTitleBar (false);
            setBounds (cible->totalArea);
            setAlwaysOnTop (true);
        }
        else
        {
            // Un seul écran : fenêtre classique (F11 ou double-clic pour le plein écran)
            pleinEcran = false;
            setUsingNativeTitleBar (true);
            centreWithSize (960, 540);
            setAlwaysOnTop (false);
        }
    }

    void basculer()
    {
        if (pleinEcran)
        {
            pleinEcran = false;
            setAlwaysOnTop (false);
            setUsingNativeTitleBar (true);
            centreWithSize (960, 540);
        }
        else
        {
            const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
            pleinEcran = true;
            setUsingNativeTitleBar (false);
            setTitleBarHeight (0);
            if (d != nullptr)
                setBounds (d->totalArea);
            setAlwaysOnTop (true);
        }
    }

private:
    bool pleinEcran = false;
};

// ---------------------------------------------------------------- Application
class ApplicationProjection : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "EasyDMX Projection"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise (const juce::String& ligneDeCommande) override
    {
        int ecran = 0;
        juce::StringArray args;
        args.addTokens (ligneDeCommande, true);
        const int i = args.indexOf ("--ecran");
        if (i >= 0 && i + 1 < args.size())
            ecran = args[i + 1].getIntValue();

        fenetre = std::make_unique<FenetreProjection> (ecran);
    }

    void shutdown() override { fenetre.reset(); }
    void systemRequestedQuit() override { quit(); }
    void anotherInstanceStarted (const juce::String&) override
    {
        if (fenetre != nullptr)
            fenetre->toFront (true);
    }

private:
    std::unique_ptr<FenetreProjection> fenetre;
};

START_JUCE_APPLICATION (ApplicationProjection)
