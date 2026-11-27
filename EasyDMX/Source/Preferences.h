#pragma once

#include <juce_data_structures/juce_data_structures.h>

// Réglages propres à cet ordinateur (emplacement de la projection, dossier des médias...),
// partagés par le processeur et l'interface.
namespace easydmx
{
    inline juce::PropertiesFile& preferences()
    {
        static std::unique_ptr<juce::PropertiesFile> prefs;
        if (prefs == nullptr)
        {
            juce::PropertiesFile::Options o;
            o.applicationName = "EasyDMX";
            o.filenameSuffix = ".settings";
            o.folderName = "EasyDMX";
            o.osxLibrarySubFolder = "Application Support";
            prefs = std::make_unique<juce::PropertiesFile> (o);
        }
        return *prefs;
    }
}
