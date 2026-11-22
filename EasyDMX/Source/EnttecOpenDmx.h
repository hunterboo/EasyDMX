#pragma once

#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <cstdint>

// Sortie DMX vers une Enttec Open DMX (puce FTDI, interface "passive").
// L'ordinateur doit renvoyer l'univers complet en continu (~40 trames/s).
// Le pilote FTDI (ftd2xx.dll) est chargé dynamiquement : aucun SDK n'est nécessaire.
// Une seule instance peut piloter l'interface à la fois (verrou inter-processus).
class EnttecOpenDmx : private juce::Thread
{
public:
    enum class Etat
    {
        Arrete,          // sortie non démarrée
        Connecte,        // trames envoyées normalement
        Absent,          // aucune interface FTDI détectée
        Occupe,          // interface utilisée par un autre logiciel ou une autre instance
        PiloteManquant   // ftd2xx.dll introuvable
    };

    EnttecOpenDmx();
    ~EnttecOpenDmx() override;

    void demarrer();
    void arreter();

    // canal : 1 à 512
    void setCanal (int canal, uint8_t valeur);
    void toutAZero();
    void setUnivers (const std::array<uint8_t, 512>& valeurs);

    Etat getEtat() const noexcept { return etat.load(); }
    juce::String getMessage() const;

private:
    void run() override;
    bool chargerPilote();
    bool ouvrir();
    void fermer();
    bool envoyerTrame();

    using FT_HANDLE = void*;
    using FT_STATUS = unsigned long;

   #if JUCE_WINDOWS
    #define EASYDMX_FTAPI __stdcall
   #else
    #define EASYDMX_FTAPI
   #endif

    using PfnCreateDeviceInfoList = FT_STATUS (EASYDMX_FTAPI*) (unsigned long*);
    using PfnOpen                 = FT_STATUS (EASYDMX_FTAPI*) (int, FT_HANDLE*);
    using PfnHandle               = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE);
    using PfnSetBaudRate          = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE, unsigned long);
    using PfnSetDataChars         = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE, unsigned char, unsigned char, unsigned char);
    using PfnSetFlowControl       = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE, unsigned short, unsigned char, unsigned char);
    using PfnPurge                = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE, unsigned long);
    using PfnWrite                = FT_STATUS (EASYDMX_FTAPI*) (FT_HANDLE, void*, unsigned long, unsigned long*);

    juce::DynamicLibrary dll;
    bool piloteCharge = false;

    PfnCreateDeviceInfoList ftCreateDeviceInfoList = nullptr;
    PfnOpen           ftOpen           = nullptr;
    PfnHandle         ftClose          = nullptr;
    PfnHandle         ftResetDevice    = nullptr;
    PfnSetBaudRate    ftSetBaudRate    = nullptr;
    PfnSetDataChars   ftSetDataChars   = nullptr;
    PfnSetFlowControl ftSetFlowControl = nullptr;
    PfnHandle         ftClrRts         = nullptr;
    PfnPurge          ftPurge          = nullptr;
    PfnHandle         ftSetBreakOn     = nullptr;
    PfnHandle         ftSetBreakOff    = nullptr;
    PfnWrite          ftWrite          = nullptr;

    FT_HANDLE handle = nullptr;
    std::unique_ptr<juce::InterProcessLock> verrou;
    bool verrouTenu = false;

    std::atomic<Etat> etat { Etat::Arrete };

    juce::SpinLock verrouDonnees;
    std::array<uint8_t, 513> univers {};   // [0] = start code (0), [1..512] = canaux

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (EnttecOpenDmx)
};
