"""Mène une passation de l'étude dans l'ordre de docs/PROTOCOLE.md.

    python etude/passation.py P1    une personne de l'étude, de P1 à P6
    python etude/passation.py P9    une répétition : tout s'écrit dans logs/repetition, rien dans etude/

Le programme VR42 mesure. Ce script lance les étapes dans l'ordre et écrit ce que la personne répond.
S'il s'arrête en route, on le relance avec le même code : il reprend à ce qui manque.
"""
import csv
import hashlib
import os
import shutil
import subprocess
import sys
from datetime import datetime
from pathlib import Path

RACINE = Path(__file__).resolve().parent.parent
PROGRAMME = RACINE / "Build/Bin/Release-Windows/VR42/VR42.exe"
COLONNES = ["personne", "date", "heure", "meneur", "age", "filiere_ou_metier", "main", "jeux_video", "casque_vr",
            "points_communs", "commit", "programme"]


def demander(question, choix=None):
    """Repose la question tant que la réponse est vide ou n'est pas dans choix."""
    while True:
        reponse = input(question + (f" ({'/'.join(choix)})" if choix else "") + " : ").strip()
        if reponse and (choix is None or reponse in choix):
            return reponse
        print("  Réponse attendue :", "/".join(choix) if choix else "quelques mots, ou ras")


def citation(section, debut=""):
    """Le texte entre guillemets qui suit debut dans une section du protocole : la phrase lue ne peut pas s'en écarter."""
    protocole = (RACINE / "docs/PROTOCOLE.md").read_text(encoding="utf-8")
    texte = protocole.split("\n## " + section, 1)[1].split("\n" + debut, 1)[1]
    return texte.split("«", 1)[1].split("»", 1)[0].strip()


def ordre(personne):
    """P1, P3, P5 commencent par le continu, P2, P4, P6 par le saut."""
    return ["continu", "saut"] if int(personne[1]) % 2 == 1 else ["saut", "continu"]


def empreinte():
    """Un résumé du programme et de la salle : s'il change, les personnes n'ont pas eu la même version."""
    resume = hashlib.sha256()
    for fichier in [PROGRAMME, *sorted((RACINE / "data").glob("*.txt"))]:
        resume.update(fichier.read_bytes())
    return resume.hexdigest()[:12]


def lire_lignes(fichier):
    if not fichier.exists():
        return []
    with open(fichier, encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def trouver_essai(dossier, personne, rang):
    """La ligne que le programme a écrite pour cet essai, ou None."""
    for ligne in lire_lignes(dossier / "etude/essais.csv"):
        if ligne["personne"] == personne and ligne["rang"] == str(rang):
            return ligne
    return None


def attendre_libre(fichier):
    """Excel bloque un fichier ouvert : on attend qu'il soit fermé."""
    while fichier.exists():
        try:
            open(fichier, "a").close()
            return
        except PermissionError:
            input(f"{fichier.name} est ouvert ailleurs : ferme-le, puis Entrée. ")


def noter_inconfort(dossier, personne, rang, note):
    """Ajoute la note au bout de la ligne de l'essai, sans toucher au reste du fichier."""
    fichier = dossier / "etude/essais.csv"
    attendre_libre(fichier)
    lignes = fichier.read_bytes().decode("utf-8").splitlines(keepends=True)
    for i, ligne in enumerate(lignes):
        if ligne.startswith(f"{personne},{rang},"):
            texte = ligne.rstrip("\r\n")
            lignes[i] = texte + note + ligne[len(texte):]
    fichier.write_bytes("".join(lignes).encode("utf-8"))


def noter_personne(dossier, personne):
    """Les renseignements demandés avant la passation. La personne donne d'abord son accord."""
    fichier = dossier / "etude/personnes.csv"
    deja = lire_lignes(fichier)
    if any(ligne["personne"] == personne for ligne in deja):
        return
    version = empreinte()
    if any(ligne["programme"] != version for ligne in deja):
        print("ATTENTION : le programme ou la salle a changé depuis la personne d'avant. Les temps ne se comparent plus.")
        if demander("Continuer quand même ? Si oui, écris-le dans docs/ETUDE.md", ["oui", "non"]) == "non":
            sys.exit(1)
    if demander("La personne accepte que ses résultats soient gardés dans le dépôt, sans son nom", ["oui", "non"]) == "non":
        sys.exit("Pas d'accord : rien n'est écrit.")
    maintenant = datetime.now()
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=RACINE, capture_output=True, text=True).stdout.strip()
    reponses = [personne, maintenant.strftime("%d/%m/%Y"), maintenant.strftime("%H:%M"),
                demander("Qui mène la passation", ["22P005", "24P817"]),
                demander("Âge"),
                demander("Filière ou métier"),
                demander("Main dominante", ["droite", "gauche"]),
                demander("Joue aux jeux vidéo", ["jamais", "parfois", "souvent"]),
                demander("A déjà porté un casque de réalité virtuelle", ["oui", "non"]),
                demander("Points communs avec les autres personnes (famille, filière, âge), ou ras"),
                commit, version]
    nouveau = not fichier.exists()
    with open(fichier, "a", encoding="utf-8", newline="") as f:
        tableau = csv.writer(f)
        if nouveau:
            tableau.writerow(COLONNES)
        tableau.writerow(reponses)


def lancer(dossier, *options):
    """Lance VR42 et attend qu'il se ferme. Sa sortie est cachée : la personne n'y lit pas ses résultats."""
    variables = dict(os.environ, NK_GFX_BACKEND="vulkan")
    variables.pop("NK_XR_SIM_POSE", None)  # elle fige la tête, elle ne sert qu'aux captures
    fin = subprocess.run([str(PROGRAMME), *options], cwd=dossier, env=variables, stdout=subprocess.DEVNULL,
                         stderr=subprocess.DEVNULL)
    if fin.returncode != 0:
        sys.exit(f"VR42 s'est arrêté avec le code {fin.returncode}. La raison est dans {dossier / 'logs'}.")


def mener_essai(dossier, personne, rang, mode):
    """Un mode : 1 minute d'entraînement, l'essai chronométré, puis la note et les remarques."""
    ligne = trouver_essai(dossier, personne, rang)
    if ligne is None:
        print(f"\n--- Essai {rang} : {mode} ---\nÀ dire :")
        print(" ", citation("Les commandes", "Pour les deux modes :"))
        print(" ", citation("Les commandes", mode.capitalize() + " :"))
        input("Entrée pour lancer l'entraînement, il se ferme seul après 1 minute. ")
        lancer(dossier, "--entrainement", "--mode", mode)
        input("Entrée pour lancer l'essai. Il se ferme seul 10 s après la dernière manette. ")
        attendre_libre(dossier / "etude/essais.csv")
        lancer(dossier, "--etude", personne, "--essai", str(rang), "--mode", mode)
        ligne = trouver_essai(dossier, personne, rang)
        if ligne is None:
            sys.exit("L'essai n'est pas dans etude/essais.csv. Fenêtre fermée avant le premier pas : relance le script. "
                     "Sinon, regarde etude/essais-secours.csv.")
    if ligne["inconfort"]:
        return
    note = demander("Sur 10, à quel point tu t'es senti mal pendant ce déplacement ?", [str(n) for n in range(11)])
    pourquoi = demander("Essai abandonné. Pourquoi ?") if ligne["abandon"] == "oui" else ""
    dit = demander("Ce que la personne a dit, mot pour mot, ou ras")
    inattendu = demander("Inattendu : commande redite, bruit, interruption, ou ras")
    with open(dossier / "etude/notes.md", "a", encoding="utf-8") as f:
        f.write(f"## {personne}, essai {rang}, {mode}\n\n")
        if pourquoi:
            f.write(f"Abandon : {pourquoi}\n\n")
        f.write(f"Dit : {dit}\n\nInattendu : {inattendu}\n\n")
    noter_inconfort(dossier, personne, rang, note)  # en dernier : c'est elle qui dit que l'essai est complet


def main():
    personne = sys.argv[1] if len(sys.argv) == 2 else ""
    if personne not in ["P1", "P2", "P3", "P4", "P5", "P6", "P9"]:
        sys.exit("Usage : python etude/passation.py P1 (de P1 à P6, ou P9 pour une répétition)")
    if not PROGRAMME.exists():
        sys.exit("VR42.exe n'existe pas : jenga build --config Release")
    dossier = RACINE
    if personne == "P9":
        dossier = RACINE / "logs/repetition"
        shutil.rmtree(dossier, ignore_errors=True)
        shutil.copytree(RACINE / "data", dossier / "data")
        (dossier / "etude").mkdir()
        print("Répétition : tout s'écrit dans logs/repetition, effacé à la prochaine répétition.")
    noter_personne(dossier, personne)
    if trouver_essai(dossier, personne, 1) is None:
        print("\n--- Consigne, à lire mot pour mot ---\n" + citation("La consigne"))
    for rang, mode in enumerate(ordre(personne), start=1):
        mener_essai(dossier, personne, rang, mode)
    print(f"\n{personne} : les 2 essais sont complets dans {dossier / 'etude'}.")


if __name__ == "__main__":
    main()
