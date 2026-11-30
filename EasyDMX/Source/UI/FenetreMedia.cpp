#include "FenetreMedia.h"
#include "../Projection/Protocole.h"

using namespace ui;

EditeurMedia::EditeurMedia (const Reglages& r, Callback cb) : reglages (r), onValider (std::move (cb))
{
    titreFichier.setText (fr ("Média affiché au rappel du preset"), juce::dontSendNotification);
    titreVideo.setText (fr ("Vidéo"), juce::dontSendNotification);
    for (auto* l : { &titreFichier, &titreVideo })
    {
        l->setFont (police (14.0f, juce::Font::bold));
        l->setColour (juce::Label::textColourId, accent);
        addAndMakeVisible (*l);
    }
    nomFichier.setColour (juce::Label::textColourId, texteClair);
    addAndMakeVisible (nomFichier);

    aide.setText (fr ("Images : JPG, PNG. Vidéos : MP4 (H.264), MOV, WMV. "
                      "Si le show est enregistré, le fichier est copié dans son dossier \"medias\"."),
                  juce::dontSendNotification);
    aide.setColour (juce::Label::textColourId, texteDoux);
    addAndMakeVisible (aide);

    choisir.setButtonText (fr ("Choisir…"));
    retirer.setButtonText (fr ("Retirer"));
    valider.setButtonText (fr ("Valider"));
    annuler.setButtonText (fr ("Annuler"));
    for (auto* b : { &choisir, &retirer, &valider, &annuler })
    {
        styleBouton (*b);
        addAndMakeVisible (*b);
    }
    valider.setColour (juce::TextButton::buttonColourId, accent.darker (0.3f));

    choisir.onClick = [this]
    {
        auto depart = reglages.fichier.existsAsFile() ? reglages.fichier
                                                      : juce::File::getSpecialLocation (juce::File::userPicturesDirectory);
        selecteur = std::make_unique<juce::FileChooser> (fr ("Choisir une image ou une vidéo"), depart,
                                                         "*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.mp4;*.m4v;*.mov;*.wmv;*.avi;*.mkv");
        selecteur->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                [this] (const juce::FileChooser& fc)
        {
            if (fc.getResult().existsAsFile())
            {
                reglages.fichier = fc.getResult();
                majEtat();
            }
        });
    };
    retirer.onClick = [this] { reglages.fichier = juce::File(); majEtat(); };

    son.setButtonText (fr ("Diffuser le son de la vidéo"));
    son.setToggleState (reglages.son, juce::dontSendNotification);
    noirSiVide.setButtonText (fr ("Sans média : passer l'écran au noir (sinon l'image en cours reste)"));
    noirSiVide.setToggleState (reglages.noirSiVide, juce::dontSendNotification);
    for (auto* t : { &son, &noirSiVide })
    {
        t->setColour (juce::ToggleButton::textColourId, texteClair);
        addAndMakeVisible (*t);
    }

    labelFin.setText (fr ("Fin de la vidéo :"), juce::dontSendNotification);
    labelFin.setColour (juce::Label::textColourId, texteClair);
    addAndMakeVisible (labelFin);
    fin.addItem (fr ("Figer sur la dernière image"), 1);
    fin.addItem (fr ("En boucle"), 2);
    fin.addItem (fr ("Fondu au noir"), 3);
    fin.setSelectedId (reglages.fin + 1, juce::dontSendNotification);
    addAndMakeVisible (fin);

    valider.onClick = [this]
    {
        reglages.son = son.getToggleState();
        reglages.fin = juce::jmax (0, fin.getSelectedId() - 1);
        reglages.noirSiVide = noirSiVide.getToggleState();
        if (onValider)
            onValider (reglages);
        fermer();
    };
    annuler.onClick = [this] { fermer(); };

    majEtat();
    setSize (640, 300);
}

void EditeurMedia::majEtat()
{
    const bool aFichier = reglages.fichier != juce::File();
    const bool estVideo = aFichier && protocole::estVideo (reglages.fichier.getFileExtension());

    nomFichier.setText (aFichier ? reglages.fichier.getFileName() + (estVideo ? fr ("  (vidéo)") : fr ("  (image)"))
                                 : fr ("Aucun média"),
                        juce::dontSendNotification);
    retirer.setEnabled (aFichier);
    for (auto* c : std::initializer_list<juce::Component*> { &son, &fin, &labelFin, &titreVideo })
    {
        c->setEnabled (estVideo);
        c->setAlpha (estVideo ? 1.0f : 0.4f);
    }
    noirSiVide.setEnabled (! aFichier);
    noirSiVide.setAlpha (aFichier ? 0.4f : 1.0f);
}

void EditeurMedia::paint (juce::Graphics& g)
{
    g.fillAll (fond);
}

void EditeurMedia::resized()
{
    auto r = getLocalBounds().reduced (14);
    titreFichier.setBounds (r.removeFromTop (24));
    auto l1 = r.removeFromTop (34);
    retirer.setBounds (l1.removeFromRight (100).reduced (2));
    choisir.setBounds (l1.removeFromRight (110).reduced (2));
    nomFichier.setBounds (l1);
    noirSiVide.setBounds (r.removeFromTop (28));
    r.removeFromTop (8);
    titreVideo.setBounds (r.removeFromTop (24));
    son.setBounds (r.removeFromTop (28));
    auto l2 = r.removeFromTop (32);
    labelFin.setBounds (l2.removeFromLeft (130));
    fin.setBounds (l2.removeFromLeft (240).reduced (0, 3));

    auto bas = r.removeFromBottom (34);
    valider.setBounds (bas.removeFromRight (110).reduced (2));
    annuler.setBounds (bas.removeFromRight (110).reduced (2));
    aide.setBounds (r);
}

void EditeurMedia::fermer()
{
    if (auto* dw = findParentComponentOfClass<juce::DialogWindow>())
        dw->exitModalState (0);
}

void EditeurMedia::ouvrir (juce::Component* parent, const juce::String& titre, const Reglages& r, Callback cb)
{
    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned (new EditeurMedia (r, std::move (cb)));
    o.dialogTitle = titre;
    o.dialogBackgroundColour = fond;
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.componentToCentreAround = parent;
    o.launchAsync();
}
