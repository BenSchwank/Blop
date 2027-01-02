import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(__file__)))

from material_profile import detect_material_profile


ENGLISH_VOCAB = """
Unit 4 Vocabulary
apple - Apfel
because - weil
enough - genug
through - durch
thought - Gedanke
although - obwohl
borrow - leihen
lend - verleihen
already - schon
quiet - ruhig
The pupils learn new English words and translate short sentences.
Present perfect: I have already finished the exercise.
CEFR B1 word list for the test.
"""

FRENCH_VOCAB = """
Unité 3 Vocabulaire
bonjour - guten Tag
merci - danke
beaucoup - viel
toujours - immer
Les élèves apprennent les mots et les phrases.
Grammatik: passé composé mit avoir.
"""

MATH_NOTES = """
Die Ableitung der Funktion f(x) = x^2 ist f'(x) = 2x.
Das Integral über [0,1] von 2x dx ergibt 1.
Satz des Pythagoras: a^2 + b^2 = c^2.
Löse die Gleichung 3x + 2 = 11.
Matrix A mit Eigenwert lambda.
"""

GERMAN_HISTORY = """
Im 19. Jahrhundert veränderte die Revolution von 1848 die politische Ordnung.
Der Krieg und der anschließende Vertrag prägten das Reich.
Die Quelle beschreibt die Epoche des Kaiserreichs.
"""


class MaterialProfileTests(unittest.TestCase):
    def test_english_vocab_steers_to_language_flashcards(self):
        profile = detect_material_profile(ENGLISH_VOCAB)
        self.assertEqual(profile["subject"], "language")
        self.assertEqual(profile["target_language"], "en")
        self.assertEqual(profile["learn_content_mode"], "flashcards")
        self.assertIn("matching", profile["smart_check_types"])
        self.assertIn("short_answer", profile["quiz_task_types"])
        self.assertIn("Englisch", profile["subject_label"])

    def test_french_vocab_is_not_forced_to_english(self):
        profile = detect_material_profile(FRENCH_VOCAB)
        self.assertEqual(profile["subject"], "language")
        self.assertEqual(profile["target_language"], "fr")
        self.assertIn("Französisch", profile["subject_label"])

    def test_math_notes_prefer_concept_checks(self):
        profile = detect_material_profile(MATH_NOTES)
        self.assertEqual(profile["subject"], "math")
        self.assertEqual(profile["learn_content_mode"], "concepts")
        self.assertIn("short_answer", profile["quiz_task_types"])

    def test_history_notes_are_not_language_learning(self):
        profile = detect_material_profile(GERMAN_HISTORY)
        self.assertEqual(profile["subject"], "history")
        self.assertNotEqual(profile["learn_content_mode"], "flashcards")

    def test_profile_changes_with_material_not_a_fixed_preset(self):
        english = detect_material_profile(ENGLISH_VOCAB)
        math = detect_material_profile(MATH_NOTES)
        self.assertNotEqual(english["subject"], math["subject"])
        self.assertNotEqual(english["quiz_task_types"], math["quiz_task_types"])
        self.assertIn("MATERIALPROFIL", english["prompt_block"])
        self.assertIn("Vokabel", english["prompt_block"])


if __name__ == "__main__":
    unittest.main()
