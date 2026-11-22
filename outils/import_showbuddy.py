# Convertit une sauvegarde Show Buddy Active (.sab dézippé) en show EasyDMX.
# Usage : python import_showbuddy.py <dossier SbaBackup> <sortie.json>
import json, xml.etree.ElementTree as ET, os, sys
base = sys.argv[1]; out = sys.argv[2]
P = os.path.join(base, "Presets"); L = os.path.join(base, "DmxLibrary")

def profil(path, fab, mod):
    lines = [l.strip() for l in open(path, encoding="utf-8", errors="replace").read().replace("\r","").split("\n")]
    canaux = []
    for l in lines:
        if not l: continue
        parts = l.split(",")
        if len(parts) >= 3 and parts[0] in ("D","V","S","B") and parts[1].strip().isdigit():
            canaux[-1]["plages"].append({"type": parts[0], "min": int(parts[1]), "max": int(parts[2]), "libelle": ",".join(parts[3:])})
        else:
            canaux.append({"nom": l, "plages": []})
    return {"fabricant": fab, "modele": mod, "canaux": canaux}

proj = [("Hellball", 1, "Varytec/LED Hellball 3 RGB 6C.dmx", "Varytec", "LED Hellball 3 RGB 6C", "ff7f77dd"),
        ("Contest", 7, "CONTEST/irLEDFlat 12x12SIxb ChC8 ChC8.dmx", "CONTEST", "irLEDFlat 12x12SIxb ChC8", "ff1d9e75"),
        ("PAR 1", 15, "UKing/LED Par Light RGBW 8 Channel.dmx", "UKing", "LED Par Light RGBW 8 Channel", "ffd85a30"),
        ("PAR 2", 23, "UKing/LED Par Light RGBW 8 Channel.dmx", "UKing", "LED Par Light RGBW 8 Channel", "ffd4537e")]
projecteurs = [{"nom": n, "adresse": a, "ordre": i + 1, "couleur": c, "profil": profil(os.path.join(L, f), fab, mod)}
               for i, (n, a, f, fab, mod, c) in enumerate(proj)]

VITESSES = [0.25, 0.5, 0.75, 1, 1.5, 2, 3, 4, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 384, 512]
FORMES = {1: 0, 2: 4, 3: 2, 4: 3, 5: 1, 6: 5}   # SBA -> EasyDMX (Sinus, Carré, Scie montante ; 4-6 supposés)

def preset(path, nom, xfade):
    r = ET.fromstring(open(path, "rb").read().rstrip(b"\x00\r\n "))
    vals = [0] * 512
    for p in r.iter("Param"):
        n = p.get("nm")
        if n.isdigit() and 1 <= int(n) <= 30:      # seuls les canaux patchés (1-30)
            vals[int(n) - 1] = max(0, min(255, round(float(p.get("v")) * 255)))
    oscs = []
    for c in r.iter("c"):
        t = int(c.get("t", "0"))
        if t == 0: continue
        oscs.append({"canal": int(c.get("n")) + 1, "forme": FORMES.get(t, 0),
                     "amount": round(float(c.get("a", "0.5")) * 100, 2),
                     "offset": float(c.get("p", "0")),
                     "vitesse": VITESSES[int(c.get("s", "7"))],
                     "shape": float(c.get("sh", "0.5"))})
    return {"nom": nom, "fondu": xfade, "fonduEnTemps": False, "media": "", "mediaNoirSiVide": False,
            "mediaSon": False, "mediaFin": 0, "valeurs": vals, "oscillateurs": oscs}

def banque(nom):
    b = ET.parse(os.path.join(P, nom, "bank.xml")).getroot()
    return {"nom": nom, "presets": [preset(os.path.join(P, nom, e.get("name") + ".prt"), e.get("name"), float(e.get("crossfade", "0")))
                                    for e in b.iter("Preset")]}

show = {"format": "EasyDMX.show", "version": 1, "canalPresets": 0, "canalBanques": 15,
        "projecteurs": projecteurs,
        "cadenas": [{"canal": c, "valeur": 0} for c in (6, 21, 29)],
        "banques": [banque("Poune Scenario 1"), banque("General")]}
json.dump(show, open(out, "w", encoding="utf-8"), ensure_ascii=False, indent=1)
for b in show["banques"]:
    print(b["nom"])
    for i, p in enumerate(b["presets"]):
        print(f"  note {i:2d}  {p['nom']:22s} osc={len(p['oscillateurs'])}")
