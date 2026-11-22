#include "Profil.h"

bool CanalProfil::estIntensite() const
{
    for (const auto& p : plages)
        if (p.type == 'D')
            return true;

    return nom.toLowerCase().contains ("dim");
}

bool CanalProfil::estAPalier() const
{
    if (plages.size() > 1)
        return true;

    for (const auto& p : plages)
        if (p.type == 'S')
            return true;

    return false;
}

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

bool Profil::importerDmxis (const juce::File& fichier, Profil& resultat, juce::String& erreur)
{
    if (! fichier.existsAsFile())
    {
        erreur = juce::String::fromUTF8 ("Fichier introuvable : ") + fichier.getFullPathName();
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
                erreur = juce::String::fromUTF8 ("Plage trouvée avant tout nom de canal : ") + ligne;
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
        erreur = juce::String::fromUTF8 ("Aucun canal trouvé dans le profil.");
        return false;
    }

    // Un canal sans plage devient une plage variable 0-255
    for (auto& c : p.canaux)
        if (c.plages.empty())
            c.plages.push_back (Plage {});

    resultat = p;
    return true;
}

juce::var Profil::versVar() const
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("fabricant", fabricant);
    o->setProperty ("modele", modele);

    juce::Array<juce::var> listeCanaux;
    for (const auto& c : canaux)
    {
        auto* oc = new juce::DynamicObject();
        oc->setProperty ("nom", c.nom);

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

            p.canaux.push_back (c);
        }
    }
    return p;
}
