#include "Profil.h"
#include "../Langue.h"

// ---------------------------------------------------------------- Typologie
namespace typologie
{
    juce::String nom (TypeCanal t)
    {
        switch (t)
        {
            case TypeCanal::Intensite: return easydmx::tr ("Intensité");
            case TypeCanal::Couleur:   return easydmx::tr ("Couleur");
            case TypeCanal::Strobe:    return easydmx::tr ("Strobe");
            case TypeCanal::Mouvement: return easydmx::tr ("Mouvement");
            case TypeCanal::Vitesse:   return easydmx::tr ("Vitesse");
            case TypeCanal::Mode:      return easydmx::tr ("Mode / Programme");
            case TypeCanal::Autre:
            default:                   return easydmx::tr ("Autre");
        }
    }

    juce::String abrege (TypeCanal t)
    {
        const bool en = easydmx::interfaceEnAnglais();
        switch (t)
        {
            case TypeCanal::Intensite: return "INT";
            case TypeCanal::Couleur:   return {};
            case TypeCanal::Strobe:    return "STR";
            case TypeCanal::Mouvement: return en ? "MOV" : "MVT";
            case TypeCanal::Vitesse:   return en ? "SPD" : "VIT";
            case TypeCanal::Mode:      return "MODE";
            case TypeCanal::Autre:
            default:                   return "-";
        }
    }

    juce::String versCle (TypeCanal t)
    {
        switch (t)
        {
            case TypeCanal::Intensite: return "intensite";
            case TypeCanal::Couleur:   return "couleur";
            case TypeCanal::Strobe:    return "strobe";
            case TypeCanal::Mouvement: return "mouvement";
            case TypeCanal::Vitesse:   return "vitesse";
            case TypeCanal::Mode:      return "mode";
            case TypeCanal::Autre:
            default:                   return "autre";
        }
    }

    TypeCanal depuisCle (const juce::String& cle)
    {
        if (cle == "intensite") return TypeCanal::Intensite;
        if (cle == "couleur")   return TypeCanal::Couleur;
        if (cle == "strobe")    return TypeCanal::Strobe;
        if (cle == "mouvement") return TypeCanal::Mouvement;
        if (cle == "vitesse")   return TypeCanal::Vitesse;
        if (cle == "mode")      return TypeCanal::Mode;
        return TypeCanal::Autre;
    }

    bool fondu (TypeCanal t)
    {
        return t == TypeCanal::Intensite || t == TypeCanal::Couleur || t == TypeCanal::Mouvement;
    }

    const std::vector<Teinte>& teintes()
    {
        static const std::vector<Teinte> liste = {
            { "Rouge",       0xffff2020 },
            { "Vert",        0xff20e040 },
            { "Bleu",        0xff3060ff },
            { "Blanc",       0xffffffff },
            { "Blanc chaud", 0xffffd9a0 },
            { "Ambre",       0xffffa000 },
            { "UV",          0xff8a2be2 },
            { "Lime",        0xffb6ff00 },
            { "Cyan",        0xff00e5ff },
            { "Magenta",     0xffff20d0 },
            { "Jaune",       0xffffe020 },
        };
        return liste;
    }

    juce::String nomTeinte (juce::Colour c)
    {
        for (const auto& t : teintes())
            if (juce::Colour (t.argb) == c)
                return easydmx::tr (t.nom);
        return {};
    }
}

// ---------------------------------------------------------------- Canal
juce::String CanalProfil::libellePour (int valeur) const
{
    for (const auto& p : plages)
        if (valeur >= p.min && valeur <= p.max)
            return p.libelle;

    return {};
}

juce::String CanalProfil::resumePlages() const
{
    juce::StringArray parts;
    for (const auto& p : plages)
    {
        auto s = juce::String (p.min) + "-" + juce::String (p.max);
        if (p.libelle.isNotEmpty())
            s << " " << p.libelle;
        parts.add (s);
    }
    return parts.joinIntoString (juce::String::fromUTF8 (" · "));
}

namespace
{
    juce::Colour teinteNommee (const char* nom)
    {
        for (const auto& t : typologie::teintes())
            if (juce::String (t.nom) == nom)
                return juce::Colour (t.argb);
        return juce::Colours::white;
    }

    bool contientMot (const juce::StringArray& mots, const std::vector<const char*>& candidats)
    {
        for (auto* c : candidats)
            if (mots.contains (c))
                return true;
        return false;
    }
}

void CanalProfil::detecterType()
{
    // 1) Les libellés de plages sont les plus parlants (canaux à plusieurs fonctions)
    juce::String libelles;
    for (const auto& p : plages)
        libelles << " " << p.libelle.toLowerCase();

    const auto n = nom.toLowerCase().trim();
    juce::StringArray mots;
    mots.addTokens (n.replaceCharacters ("_-./", "    "), " ", "");
    mots.removeEmptyStrings();

    if (libelles.contains ("still") || libelles.contains ("pos") || libelles.contains ("rot"))
    { type = TypeCanal::Mouvement; return; }
    if (libelles.contains ("show") || libelles.contains ("sound") || libelles.contains ("prog") || libelles.contains ("auto"))
    { type = TypeCanal::Mode; return; }
    if (libelles.contains ("strob") || libelles.contains ("shutter"))
    { type = TypeCanal::Strobe; return; }

    // 2) Le nom du canal
    if (n.contains ("dim") || n.contains ("intens") || n == "master")
    { type = TypeCanal::Intensite; return; }
    if (n.contains ("strob") || contientMot (mots, { "str", "shutter", "shut", "s" }))
    { type = TypeCanal::Strobe; return; }
    if (n.contains ("func") || n.contains ("mode") || n.contains ("prog") || n.contains ("macro")
        || (contientMot (mots, { "sh", "show", "sound", "son", "fn" }) && ! n.contains ("spd")))
    { type = TypeCanal::Mode; return; }
    if (n.contains ("spd") || n.contains ("speed") || n.contains ("vitesse"))
    { type = TypeCanal::Vitesse; return; }
    if (n.contains ("pan") || n.contains ("tilt") || n.contains ("rot") || n.contains ("pos") || n.contains ("mov"))
    { type = TypeCanal::Mouvement; return; }

    struct Regle { std::vector<const char*> mots; const char* teinte; };
    const Regle regles[] = {
        { { "r", "red", "rouge" },                 "Rouge" },
        { { "g", "green", "vert" },                "Vert" },
        { { "b", "blue", "bleu" },                 "Bleu" },
        { { "ww", "warm" },                        "Blanc chaud" },
        { { "w", "white", "blanc" },               "Blanc" },
        { { "a", "amber", "ambre" },               "Ambre" },
        { { "uv" },                                "UV" },
        { { "l", "lime" },                         "Lime" },
        { { "c", "cyan" },                         "Cyan" },
        { { "m", "mag", "magenta" },               "Magenta" },
        { { "y", "yellow", "jaune" },              "Jaune" },
    };
    for (const auto& r : regles)
    {
        if (contientMot (mots, r.mots))
        {
            type = TypeCanal::Couleur;
            teinte = teinteNommee (r.teinte);
            return;
        }
    }

    // 3) Un variateur DMXis sans autre indice : intensité
    for (const auto& p : plages)
        if (p.type == 'D')
        { type = TypeCanal::Intensite; return; }

    type = TypeCanal::Autre;
}

// ---------------------------------------------------------------- Profil
bool Profil::aUneIntensite() const
{
    for (const auto& c : canaux)
        if (c.type == TypeCanal::Intensite)
            return true;
    return false;
}

void Profil::detecterTypologie()
{
    for (auto& c : canaux)
        c.detecterType();
    masterSurCouleurs = ! aUneIntensite();
}

bool Profil::importerDmxis (const juce::File& fichier, Profil& resultat, juce::String& erreur)
{
    if (! fichier.existsAsFile())
    {
        erreur = easydmx::tr ("Fichier introuvable : ") + fichier.getFullPathName();
        return false;
    }

    return importerDmxisTexte (fichier.loadFileAsString(),
                               fichier.getParentDirectory().getFileName(),
                               fichier.getFileNameWithoutExtension(),
                               resultat, erreur);
}

bool Profil::importerDmxisTexte (const juce::String& texte, const juce::String& fabricant,
                                 const juce::String& modele, Profil& resultat, juce::String& erreur)
{
    Profil p;
    p.fabricant = fabricant;
    p.modele = modele;

    juce::StringArray lignes;
    lignes.addLines (texte);

    for (auto ligne : lignes)
    {
        ligne = ligne.trim();
        if (ligne.isEmpty())
            continue;

        juce::StringArray morceaux;
        morceaux.addTokens (ligne, ",", "");

        const bool estPlage = morceaux.size() >= 3
                           && morceaux[0].trim().length() == 1
                           && morceaux[1].trim().containsOnly ("0123456789")
                           && morceaux[2].trim().containsOnly ("0123456789")
                           && morceaux[1].trim().isNotEmpty()
                           && morceaux[2].trim().isNotEmpty();

        if (estPlage)
        {
            if (p.canaux.empty())
            {
                erreur = easydmx::tr ("Plage trouvée avant tout nom de canal : ") + ligne;
                return false;
            }

            Plage pl;
            pl.type = morceaux[0].trim().toUpperCase()[0];
            pl.min = juce::jlimit (0, 255, morceaux[1].trim().getIntValue());
            pl.max = juce::jlimit (0, 255, morceaux[2].trim().getIntValue());

            juce::StringArray reste;
            for (int i = 3; i < morceaux.size(); ++i)
                reste.add (morceaux[i]);
            pl.libelle = reste.joinIntoString (",").trim();

            p.canaux.back().plages.push_back (pl);
        }
        else
        {
            CanalProfil c;
            c.nom = ligne;
            p.canaux.push_back (c);
        }
    }

    if (p.canaux.empty())
    {
        erreur = easydmx::tr ("Aucun canal trouvé dans le profil.");
        return false;
    }

    // Un canal sans plage devient une plage variable 0-255
    for (auto& c : p.canaux)
        if (c.plages.empty())
            c.plages.push_back (Plage {});

    p.detecterTypologie();
    resultat = p;
    return true;
}

juce::var Profil::versVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("fabricant", fabricant);
    o->setProperty ("modele", modele);
    o->setProperty ("masterSurCouleurs", masterSurCouleurs);

    juce::Array<juce::var> listeCanaux;
    for (const auto& c : canaux)
    {
        auto* oc = new juce::DynamicObject();
        oc->setProperty ("nom", c.nom);
        oc->setProperty ("type", typologie::versCle (c.type));
        if (c.type == TypeCanal::Couleur)
            oc->setProperty ("teinte", c.teinte.toDisplayString (true));

        juce::Array<juce::var> listePlages;
        for (const auto& pl : c.plages)
        {
            auto* op = new juce::DynamicObject();
            op->setProperty ("type", juce::String::charToString (pl.type));
            op->setProperty ("min", pl.min);
            op->setProperty ("max", pl.max);
            op->setProperty ("libelle", pl.libelle);
            listePlages.add (juce::var (op));
        }
        oc->setProperty ("plages", listePlages);
        listeCanaux.add (juce::var (oc));
    }
    o->setProperty ("canaux", listeCanaux);
    return juce::var (o);
}

Profil Profil::depuisVar (const juce::var& v)
{
    Profil p;
    p.fabricant = v.getProperty ("fabricant", {}).toString();
    p.modele = v.getProperty ("modele", {}).toString();

    bool typologiePresente = true;

    if (auto* canaux = v.getProperty ("canaux", {}).getArray())
    {
        for (const auto& vc : *canaux)
        {
            CanalProfil c;
            c.nom = vc.getProperty ("nom", {}).toString();

            if (auto* plages = vc.getProperty ("plages", {}).getArray())
            {
                for (const auto& vp : *plages)
                {
                    Plage pl;
                    const auto t = vp.getProperty ("type", "V").toString();
                    pl.type = t.isNotEmpty() ? t[0] : (juce::juce_wchar) 'V';
                    pl.min = (int) vp.getProperty ("min", 0);
                    pl.max = (int) vp.getProperty ("max", 255);
                    pl.libelle = vp.getProperty ("libelle", {}).toString();
                    c.plages.push_back (pl);
                }
            }

            if (c.plages.empty())
                c.plages.push_back (Plage {});

            if (vc.hasProperty ("type"))
            {
                c.type = typologie::depuisCle (vc.getProperty ("type", {}).toString());
                c.teinte = juce::Colour::fromString (vc.getProperty ("teinte", "ffffffff").toString());
            }
            else
            {
                typologiePresente = false;
            }

            p.canaux.push_back (c);
        }
    }

    // Show d'une version précédente : typologie détectée automatiquement
    if (typologiePresente && v.hasProperty ("masterSurCouleurs"))
        p.masterSurCouleurs = (bool) v.getProperty ("masterSurCouleurs", false);
    else
        p.detecterTypologie();

    return p;
}
