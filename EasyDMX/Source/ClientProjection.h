#pragma once

#include <juce_osc/juce_osc.h>
#include "Projection/Protocole.h"

// Envoie les ordres d'affichage à l'application EasyDMX Projection (OSC en local)
class ClientProjection
{
public:
    void media (const juce::File& fichier, double fondu, bool son, int fin)
    {
        envoyer (juce::OSCMessage (juce::OSCAddressPattern (juce::String (protocole::media)),
                                   fichier == juce::File() ? juce::String() : fichier.getFullPathName(),
                                   (float) fondu, (juce::int32) (son ? 1 : 0), (juce::int32) fin));
    }

    void masque (bool actif)  { envoyer (juce::OSCMessage (juce::OSCAddressPattern (juce::String (protocole::masque)), (juce::int32) (actif ? 1 : 0))); }
    void ecran (int numero)   { envoyer (juce::OSCMessage (juce::OSCAddressPattern (juce::String (protocole::ecran)), (juce::int32) numero)); }

private:
    void envoyer (const juce::OSCMessage& m)
    {
        const juce::ScopedLock l (verrou);
        if (! connecte)
            connecte = emetteur.connect ("127.0.0.1", protocole::port);
        if (connecte)
            emetteur.send (m);
    }

    juce::CriticalSection verrou;
    juce::OSCSender emetteur;
    bool connecte = false;
};
