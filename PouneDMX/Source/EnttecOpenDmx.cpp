#include "EnttecOpenDmx.h"
#include <algorithm>

namespace
{
    constexpr unsigned char FT_BITS_8        = 8;
    constexpr unsigned char FT_STOP_BITS_2   = 2;
    constexpr unsigned char FT_PARITY_NONE   = 0;
    constexpr unsigned short FT_FLOW_NONE    = 0x0000;
    constexpr unsigned long FT_PURGE_RX_TX   = 1 | 2;
    constexpr unsigned long FT_OK            = 0;
    constexpr int intervalleTrameMs          = 25;   // ~40 trames par seconde
    constexpr int intervalleReessaiMs        = 2000;
}

EnttecOpenDmx::EnttecOpenDmx() : juce::Thread ("Poune DMX - Enttec")
{
    univers.fill (0);
}

EnttecOpenDmx::~EnttecOpenDmx()
{
    arreter();
}

void EnttecOpenDmx::demarrer()
{
    if (! isThreadRunning())
        startThread (juce::Thread::Priority::high);
}

void EnttecOpenDmx::arreter()
{
    stopThread (2000);
    etat = Etat::Arrete;
}

void EnttecOpenDmx::setCanal (int canal, uint8_t valeur)
{
    if (canal < 1 || canal > 512)
        return;

    const juce::SpinLock::ScopedLockType l (verrouDonnees);
    univers[(size_t) canal] = valeur;
}

void EnttecOpenDmx::toutAZero()
{
    const juce::SpinLock::ScopedLockType l (verrouDonnees);
    univers.fill (0);
}

void EnttecOpenDmx::setUnivers (const std::array<uint8_t, 512>& valeurs)
{
    const juce::SpinLock::ScopedLockType l (verrouDonnees);
    std::copy (valeurs.begin(), valeurs.end(), univers.begin() + 1);
}

juce::String EnttecOpenDmx::getMessage() const
{
    switch (etat.load())
    {
        case Etat::Connecte:       return juce::String::fromUTF8 ("Enttec Open DMX connectée");
        case Etat::Absent:         return juce::String::fromUTF8 ("Aucune Enttec détectée (branchée ?)");
        case Etat::Occupe:         return juce::String::fromUTF8 ("Enttec déjà utilisée (Show Buddy ou une autre instance ?)");
        case Etat::PiloteManquant: return juce::String::fromUTF8 ("Pilote FTDI (ftd2xx.dll) introuvable");
        case Etat::Arrete:
        default:                   return juce::String::fromUTF8 ("Sortie DMX arrêtée");
    }
}

bool EnttecOpenDmx::chargerPilote()
{
    if (piloteCharge)
        return true;

    if (! dll.open ("ftd2xx.dll"))
        return false;

    auto f = [this] (const char* nom) { return dll.getFunction (nom); };

    ftCreateDeviceInfoList = (PfnCreateDeviceInfoList) f ("FT_CreateDeviceInfoList");
    ftOpen           = (PfnOpen)           f ("FT_Open");
    ftClose          = (PfnHandle)         f ("FT_Close");
    ftResetDevice    = (PfnHandle)         f ("FT_ResetDevice");
    ftSetBaudRate    = (PfnSetBaudRate)    f ("FT_SetBaudRate");
    ftSetDataChars   = (PfnSetDataChars)   f ("FT_SetDataCharacteristics");
    ftSetFlowControl = (PfnSetFlowControl) f ("FT_SetFlowControl");
    ftClrRts         = (PfnHandle)         f ("FT_ClrRts");
    ftPurge          = (PfnPurge)          f ("FT_Purge");
    ftSetBreakOn     = (PfnHandle)         f ("FT_SetBreakOn");
    ftSetBreakOff    = (PfnHandle)         f ("FT_SetBreakOff");
    ftWrite          = (PfnWrite)          f ("FT_Write");

    piloteCharge = ftCreateDeviceInfoList && ftOpen && ftClose && ftResetDevice && ftSetBaudRate
                && ftSetDataChars && ftSetFlowControl && ftClrRts && ftPurge
                && ftSetBreakOn && ftSetBreakOff && ftWrite;

    if (! piloteCharge)
        dll.close();

    return piloteCharge;
}

bool EnttecOpenDmx::ouvrir()
{
    if (! chargerPilote())
    {
        etat = Etat::PiloteManquant;
        return false;
    }

    // Une seule instance (tous processus confondus) pilote l'interface
    if (verrou == nullptr)
        verrou = std::make_unique<juce::InterProcessLock> ("PouneDMX-EnttecOpenDmx");

    if (! verrouTenu)
        verrouTenu = verrou->enter (0);

    if (! verrouTenu)
    {
        etat = Etat::Occupe;
        return false;
    }

    unsigned long nb = 0;
    if (ftCreateDeviceInfoList (&nb) != FT_OK || nb == 0)
    {
        etat = Etat::Absent;
        return false;
    }

    FT_HANDLE h = nullptr;
    if (ftOpen (0, &h) != FT_OK || h == nullptr)
    {
        etat = Etat::Occupe;
        return false;
    }

    handle = h;
    ftResetDevice (handle);
    ftSetBaudRate (handle, 250000);
    ftSetDataChars (handle, FT_BITS_8, FT_STOP_BITS_2, FT_PARITY_NONE);
    ftSetFlowControl (handle, FT_FLOW_NONE, 0, 0);
    ftClrRts (handle);
    ftPurge (handle, FT_PURGE_RX_TX);

    etat = Etat::Connecte;
    return true;
}

void EnttecOpenDmx::fermer()
{
    if (handle != nullptr)
    {
        ftClose (handle);
        handle = nullptr;
    }

    if (verrouTenu && verrou != nullptr)
    {
        verrou->exit();
        verrouTenu = false;
    }
}

bool EnttecOpenDmx::envoyerTrame()
{
    std::array<uint8_t, 513> trame;
    {
        const juce::SpinLock::ScopedLockType l (verrouDonnees);
        trame = univers;
    }
    trame[0] = 0; // start code DMX

    // BREAK (> 88 µs) puis MARK AFTER BREAK, puis les 513 octets
    if (ftSetBreakOn (handle) != FT_OK)  return false;
    juce::Thread::sleep (1);
    if (ftSetBreakOff (handle) != FT_OK) return false;

    unsigned long ecrits = 0;
    if (ftWrite (handle, trame.data(), (unsigned long) trame.size(), &ecrits) != FT_OK)
        return false;

    return ecrits == trame.size();
}

void EnttecOpenDmx::run()
{
    while (! threadShouldExit())
    {
        if (handle == nullptr)
        {
            if (! ouvrir())
            {
                // Le verrou n'est gardé que si l'interface est réellement ouverte
                if (verrouTenu)
                {
                    verrou->exit();
                    verrouTenu = false;
                }
                wait (intervalleReessaiMs);
                continue;
            }
        }

        const auto debut = juce::Time::getMillisecondCounter();

        if (! envoyerTrame())
        {
            // Interface débranchée ou erreur : on referme et on réessaie plus tard
            fermer();
            etat = Etat::Absent;
            wait (intervalleReessaiMs);
            continue;
        }

        const auto ecoule = (int) (juce::Time::getMillisecondCounter() - debut);
        wait (juce::jmax (1, intervalleTrameMs - ecoule));
    }

    fermer();
}
