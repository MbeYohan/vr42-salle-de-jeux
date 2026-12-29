"""Essaie etude/passation.py avec un faux VR42, qui écrit la ligne d'un essai comme le vrai.

    python tests/passation_test.py
"""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "etude"))
import passation

TITRES = "personne,rang,mode,temps_s,collisions,mal_poses,distance_m,sauts,abandon,image_mediane_ms,images_lentes,inconfort\n"
RENSEIGNEMENTS = ["oui", "22P005", "21", "génie civil, 3e année", "droite", "parfois", "non", "ras"]


class TestPassation(unittest.TestCase):
    def setUp(self):
        temporaire = tempfile.TemporaryDirectory()
        self.addCleanup(temporaire.cleanup)
        self.dossier = Path(temporaire.name)
        (self.dossier / "etude").mkdir()
        self.lances = []
        self.abandon = "non"

    def faux_vr42(self, dossier, *options):
        self.lances.append(" ".join(options))
        if options[0] == "--etude":
            fichier = dossier / "etude/essais.csv"
            if not fichier.exists():
                fichier.write_bytes(TITRES.encode())
            with open(fichier, "a", newline="") as f:
                f.write(f"{options[1]},{options[3]},{options[5]},61.250,2,0,31.500,0,{self.abandon},6.933,0,\n")

    def passer(self, personne, reponses):
        """Mène la passation en donnant ces réponses. Une réponse en trop ou qui manque fait échouer le test."""
        reste = iter(reponses)
        with patch("builtins.input", lambda question: "" if question.startswith("Entrée") else next(reste)), \
                patch("builtins.print"), patch.object(passation, "lancer", self.faux_vr42), \
                patch.object(passation, "empreinte", lambda: self.version):
            passation.noter_personne(self.dossier, personne)
            for rang, mode in enumerate(passation.ordre(personne), start=1):
                passation.mener_essai(self.dossier, personne, rang, mode)
        self.assertEqual(list(reste), [])

    version = "aaaaaaaaaaaa"

    def essais(self):
        return passation.lire_lignes(self.dossier / "etude/essais.csv")

    def test_l_ordre_des_modes_alterne(self):
        premiers = [passation.ordre(f"P{n}")[0] for n in range(1, 7)]
        self.assertEqual(premiers, ["continu", "saut"] * 3)

    def test_une_passation_complete(self):
        self.passer("P2", RENSEIGNEMENTS + ["3", "j'ai la tete qui tourne, un peu", "ras", "onze", "11", "10", "ras", "ras"])
        self.assertEqual(self.lances, ["--entrainement --mode saut", "--etude P2 --essai 1 --mode saut",
                                       "--entrainement --mode continu", "--etude P2 --essai 2 --mode continu"])
        self.assertEqual([e["inconfort"] for e in self.essais()], ["3", "10"])
        self.assertEqual([e["temps_s"] for e in self.essais()], ["61.250", "61.250"])
        personne = passation.lire_lignes(self.dossier / "etude/personnes.csv")[0]
        self.assertEqual(personne["filiere_ou_metier"], "génie civil, 3e année")
        self.assertIn("j'ai la tete qui tourne, un peu", (self.dossier / "etude/notes.md").read_text(encoding="utf-8"))

    def test_reprendre_apres_un_arret(self):
        with self.assertRaises(StopIteration):  # le script s'arrête après l'essai 1, avant la note
            self.passer("P1", RENSEIGNEMENTS)
        self.passer("P1", ["0", "ras", "ras", "1", "ras", "ras"])
        self.assertEqual(self.lances.count("--etude P1 --essai 1 --mode continu"), 1)
        self.assertEqual([e["inconfort"] for e in self.essais()], ["0", "1"])

    def test_un_abandon_demande_pourquoi(self):
        self.abandon = "oui"
        self.passer("P1", RENSEIGNEMENTS + ["8", "nausée", "ras", "ras", "9", "nausée", "ras", "ras"])
        self.assertIn("Abandon : nausée", (self.dossier / "etude/notes.md").read_text(encoding="utf-8"))

    def test_sans_accord_rien_n_est_ecrit(self):
        with self.assertRaises(SystemExit):
            self.passer("P1", ["non"])
        self.assertEqual(list((self.dossier / "etude").iterdir()), [])

    def test_un_programme_qui_a_change_est_signale(self):
        self.passer("P1", RENSEIGNEMENTS + ["0", "ras", "ras"] * 2)
        self.version = "bbbbbbbbbbbb"
        with self.assertRaises(SystemExit):
            self.passer("P2", ["non"])
        self.assertEqual(len(passation.lire_lignes(self.dossier / "etude/personnes.csv")), 1)

    def test_les_phrases_viennent_du_protocole(self):
        self.assertTrue(passation.citation("La consigne").startswith("Tu es dans une salle de jeux qui vient d'ouvrir."))
        self.assertTrue(passation.citation("La consigne").endswith("si tu ne te sens pas bien."))
        self.assertTrue(passation.citation("Les commandes", "Saut :").startswith("Vise le sol et garde E enfoncée"))
        self.assertTrue(passation.citation("Les commandes", "Continu :").startswith("Z avance"))


if __name__ == "__main__":
    unittest.main()
