#include "Show.h"
#include "../Langue.h"
#include <cmath>
#include <algorithm>
#include <numeric>

namespace
{
    // Profils DMXis du parc actuel (copies des fichiers .dmx)
    const char* profilHellball =
        "S\nS,0,5,Off\nV,6,255,Strobe\nR\nD,0,255,\nG\nD,0,255,\nB\nD,0,255,\n"
        "R\nS,0,5,Still\nV,6,127,Pos\nS,128,255,Speed\nSh\nS,0,5,Off\nV,6,127,Show\nS,128,255,Sound\n";

    const char* profilContest =
        "Red\nV,0,255,\nGreen\nV,0,255,\nBleu\nV,0,255,\nWhite\nV,0,255,\nAmber\nV,0,255,\n"
        "UV\nV,0,255,\nDimmer Gen\nV,0,255,\nStrob\nV,0,8,ChC8\n";

    const char* profilPar =
        "Dim\nD,0,255,\nR\nD,0,255,\nG\nD,0,255,\nB\nD,0,255,\nW\nD,0,255,\n"
        "STR\nV,0,255,\nFUNC\nV,0,255,\nFN SPD\nV,0,255,\n";

    juce::var tableauVersVar (const std::array<uint8_t, 512>& t)
    {
        juce::Array<juce::var> a;
        a.ensureStorageAllocated (512);
        for (auto v : t)
            a.add ((int) v);
        return a;
    }

    void varVersTableau (const juce::var& v, std::array<uint8_t, 512>& t)
    {
        t.fill (0);
        if (auto* a = v.getArray())
            for (int i = 0; i < juce::jmin (512, a->size()); ++i)
                t[(size_t) i] = (uint8_t) juce::jlimit (0, 255, (int) a->getReference (i));
    }
}

float Oscillateur::onde (double temps, int graine) const
{
    const double cycles = temps / juce::jmax (0.0625, vitesse) + (double) offset;
    const double index = std::floor (cycles);
    double p = cycles - index;   // phase 0..1

    // Shape : déformation de la phase (rapport cyclique)
    const double sh = juce::jlimit (0.02, 0.98, (double) shape);
    p = p < sh ? 0.5 * p / sh : 0.5 + 0.5 * (p - sh) / (1.0 - sh);

    switch (forme)
    {
        case Triangle:        return (float) (p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p);
        case ScieMontante:    return (float) (2.0 * p - 1.0);
        case ScieDescendante: return (float) (1.0 - 2.0 * p);
        case Carre:           return p < 0.5 ? 1.0f : -1.0f;
        case Aleatoire:
        {
            // Une valeur tirée au hasard par cycle (toujours la même pour un cycle donné)
            juce::Random r ((juce::int64) index * 7919 + graine * 104729 + 17);
            return r.nextFloat() * 2.0f - 1.0f;
        }
        case Sinus:
        default:              return (float) std::sin (p * juce::MathConstants<double>::twoPi);
    }
}

Show::Show()
{
    cadenas.fill (-1);
}

juce::Colour Show::couleurParDefaut (int index)
{
    static const juce::uint32 palette[] = { 0xff7f77dd, 0xff1d9e75, 0xffd85a30, 0xffd4537e,
                                            0xff378add, 0xffba7517, 0xff639922, 0xff888780 };
    return juce::Colour (palette[(size_t) (index % 8)]);
}

Show Show::parDefaut()
{
    Show s;

    auto ajouter = [&s] (const juce::String& nom, int adresse, const char* texte,
                         const juce::String& fabricant, const juce::String& modele)
    {
        Projecteur p;
        p.nom = nom;
        p.adresse = adresse;
        juce::String erreur;
        Profil::importerDmxisTexte (juce::String::fromUTF8 (texte), fabricant, modele, p.profil, erreur);
        p.couleur = couleurParDefaut ((int) s.projecteurs.size());
        p.ordre = (int) s.projecteurs.size() + 1;
        s.projecteurs.push_back (p);
    };

    ajouter ("Hellball",   1, profilHellball, "Varytec", "LED Hellball 3 RGB 6C");
    ajouter ("Contest",    7, profilContest,  "CONTEST", "irLEDFlat 12x12SIxb ChC8");
    ajouter ("PAR 1",     15, profilPar,      "UKing",   "LED Par Light RGBW 8 Channel");
    ajouter ("PAR 2",     23, profilPar,      "UKing",   "LED Par Light RGBW 8 Channel");

    // Les canaux Mode / Programme sont verrouillés à 0 (ex. FUNC des PAR : au-delà de 3, programmes internes)
    for (const auto& p : s.projecteurs)
        for (int i = 0; i < p.profil.nbCanaux(); ++i)
            if (p.profil.canaux[(size_t) i].type == TypeCanal::Mode)
                s.cadenas[(size_t) (p.adresse + i - 1)] = 0;

    Banque b;
    b.nom = easydmx::tr ("Banque 1");
    s.banques.push_back (b);
    return s;
}

int Show::proprietaire (int canal) const
{
    for (int i = 0; i < (int) projecteurs.size(); ++i)
    {
        const auto& p = projecteurs[(size_t) i];
        if (canal >= p.adresse && canal <= p.dernierCanal())
            return i;
    }
    return -1;
}

std::vector<int> Show::indicesParOrdre() const
{
    std::vector<int> idx ((size_t) projecteurs.size());
    std::iota (idx.begin(), idx.end(), 0);
    std::stable_sort (idx.begin(), idx.end(), [this] (int a, int b)
    {
        const auto& pa = projecteurs[(size_t) a];
        const auto& pb = projecteurs[(size_t) b];
        return pa.ordre != pb.ordre ? pa.ordre < pb.ordre : pa.adresse < pb.adresse;
    });
    return idx;
}

void Show::renumeroterOrdres()
{
    const auto idx = indicesParOrdre();
    for (int r = 0; r < (int) idx.size(); ++r)
        projecteurs[(size_t) idx[(size_t) r]].ordre = r + 1;
}

int Show::nbProprietaires (int canal) const
{
    int n = 0;
    for (const auto& p : projecteurs)
        if (canal >= p.adresse && canal <= p.dernierCanal())
            ++n;
    return n;
}

int Show::prochaineAdresseLibre (int nbCanaux) const
{
    for (int debut = 1; debut + nbCanaux - 1 <= 512; ++debut)
    {
        bool libre = true;
        for (int c = debut; c < debut + nbCanaux && libre; ++c)
            libre = nbProprietaires (c) == 0;
        if (libre)
            return debut;
    }
    return 1;
}

const CanalProfil* Show::canalProfil (int canal) const
{
    const int i = proprietaire (canal);
    if (i < 0)
        return nullptr;

    const auto& p = projecteurs[(size_t) i];
    const int index = canal - p.adresse;
    if (index < 0 || index >= p.profil.nbCanaux())
        return nullptr;

    return &p.profil.canaux[(size_t) index];
}

juce::var Show::versVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("format", "EasyDMX.show");
    o->setProperty ("version", 1);
    o->setProperty ("canalPresets", canalPresets);
    o->setProperty ("canalBanques", canalBanques);

    juce::Array<juce::var> listeProj;
    for (const auto& p : projecteurs)
    {
        auto* op = new juce::DynamicObject();
        op->setProperty ("nom", p.nom);
        op->setProperty ("adresse", p.adresse);
        op->setProperty ("ordre", p.ordre);
        op->setProperty ("couleur", p.couleur.toDisplayString (true));
        op->setProperty ("profil", p.profil.versVar());
        listeProj.add (juce::var (op));
    }
    o->setProperty ("projecteurs", listeProj);

    juce::Array<juce::var> listeCadenas;
    for (int c = 0; c < 512; ++c)
    {
        if (cadenas[(size_t) c] >= 0)
        {
            auto* oc = new juce::DynamicObject();
            oc->setProperty ("canal", c + 1);
            oc->setProperty ("valeur", cadenas[(size_t) c]);
            listeCadenas.add (juce::var (oc));
        }
    }
    o->setProperty ("cadenas", listeCadenas);

    juce::Array<juce::var> listeBanques;
    for (const auto& b : banques)
    {
        auto* ob = new juce::DynamicObject();
        ob->setProperty ("nom", b.nom);

        juce::Array<juce::var> listePresets;
        for (const auto& pr : b.presets)
        {
            auto* opr = new juce::DynamicObject();
            opr->setProperty ("nom", pr.nom);
            opr->setProperty ("fondu", pr.fondu);
            opr->setProperty ("fonduEnTemps", pr.fonduEnTemps);
            opr->setProperty ("media", pr.media);
            opr->setProperty ("mediaNoirSiVide", pr.mediaNoirSiVide);
            opr->setProperty ("mediaSon", pr.mediaSon);
            opr->setProperty ("mediaFin", pr.mediaFin);
            opr->setProperty ("valeurs", tableauVersVar (pr.valeurs));

            juce::Array<juce::var> listeOsc;
            for (int c = 0; c < 512; ++c)
            {
                const auto& osc = pr.oscillateurs[(size_t) c];
                if (! osc.actif)
                    continue;
                auto* oo = new juce::DynamicObject();
                oo->setProperty ("canal", c + 1);
                oo->setProperty ("forme", osc.forme);
                oo->setProperty ("amount", osc.amount);
                oo->setProperty ("offset", osc.offset);
                oo->setProperty ("vitesse", osc.vitesse);
                oo->setProperty ("shape", osc.shape);
                listeOsc.add (juce::var (oo));
            }
            opr->setProperty ("oscillateurs", listeOsc);
            listePresets.add (juce::var (opr));
        }
        ob->setProperty ("presets", listePresets);
        listeBanques.add (juce::var (ob));
    }
    o->setProperty ("banques", listeBanques);

    return juce::var (o);
}

void Show::depuisVar (const juce::var& v)
{
    projecteurs.clear();
    banques.clear();
    cadenas.fill (-1);

    canalPresets = juce::jlimit (0, 16, (int) v.getProperty ("canalPresets", 0));
    canalBanques = juce::jlimit (1, 16, (int) v.getProperty ("canalBanques", 15));

    if (auto* a = v.getProperty ("projecteurs", {}).getArray())
    {
        for (const auto& vp : *a)
        {
            Projecteur p;
            p.nom = vp.getProperty ("nom", {}).toString();
            p.adresse = juce::jlimit (1, 512, (int) vp.getProperty ("adresse", 1));
            p.couleur = juce::Colour::fromString (vp.getProperty ("couleur", "ff888780").toString());
            p.profil = Profil::depuisVar (vp.getProperty ("profil", {}));
            p.ordre = (int) vp.getProperty ("ordre", (int) projecteurs.size() + 1);
            projecteurs.push_back (p);
        }
    }

    renumeroterOrdres();

    if (auto* a = v.getProperty ("cadenas", {}).getArray())
    {
        for (const auto& vc : *a)
        {
            const int c = (int) vc.getProperty ("canal", 0);
            if (c >= 1 && c <= 512)
                cadenas[(size_t) (c - 1)] = juce::jlimit (0, 255, (int) vc.getProperty ("valeur", 0));
        }
    }

    if (auto* a = v.getProperty ("banques", {}).getArray())
    {
        for (const auto& vb : *a)
        {
            Banque b;
            b.nom = vb.getProperty ("nom", {}).toString();

            if (auto* ap = vb.getProperty ("presets", {}).getArray())
            {
                for (const auto& vpr : *ap)
                {
                    Preset pr;
                    pr.nom = vpr.getProperty ("nom", {}).toString();
                    pr.fondu = (double) vpr.getProperty ("fondu", 0.0);
                    pr.fonduEnTemps = (bool) vpr.getProperty ("fonduEnTemps", false);
                    pr.media = vpr.getProperty ("media", {}).toString();
                    pr.mediaNoirSiVide = (bool) vpr.getProperty ("mediaNoirSiVide", false);
                    pr.mediaSon = (bool) vpr.getProperty ("mediaSon", false);
                    pr.mediaFin = juce::jlimit (0, 2, (int) vpr.getProperty ("mediaFin", 0));
                    varVersTableau (vpr.getProperty ("valeurs", {}), pr.valeurs);

                    if (auto* ao = vpr.getProperty ("oscillateurs", {}).getArray())
                    {
                        for (const auto& vo : *ao)
                        {
                            const int c = (int) vo.getProperty ("canal", 0);
                            if (c < 1 || c > 512)
                                continue;
                            auto& o = pr.oscillateurs[(size_t) (c - 1)];
                            o.actif = true;
                            o.forme = juce::jlimit (0, 5, (int) vo.getProperty ("forme", 0));
                            o.amount = (float) (double) vo.getProperty ("amount", 50.0);
                            o.offset = (float) (double) vo.getProperty ("offset", 0.0);
                            o.vitesse = (double) vo.getProperty ("vitesse", 4.0);
                            o.shape = (float) (double) vo.getProperty ("shape", 0.5);
                        }
                    }
                    b.presets.push_back (pr);
                }
            }
            banques.push_back (b);
        }
    }

    if (banques.empty())
    {
        Banque b;
        b.nom = easydmx::tr ("Banque 1");
        banques.push_back (b);
    }
}

juce::String Show::versJson() const
{
    return juce::JSON::toString (versVar(), false);
}

bool Show::depuisJson (const juce::String& json)
{
    juce::var v;
    const auto res = juce::JSON::parse (json, v);
    if (res.failed() || ! v.isObject())
        return false;

    depuisVar (v);
    return true;
}
