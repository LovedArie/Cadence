"""Tests for the Python tools.  Run:  python -m unittest discover -s tools"""
import datetime as dt
import tempfile
import unittest
from pathlib import Path

import check_wording
import package_android
import synth_log


class SynthLogTests(unittest.TestCase):
    TODAY = dt.date(2026, 12, 3)

    def build(self, **overrides):
        options = dict(years=3, mean=29.3, sd=2.5, skip=0.0, temps=False, seed=4, today=self.TODAY)
        options.update(overrides)
        return synth_log.build(**options)

    def test_same_seed_same_log(self):
        self.assertEqual(self.build(), self.build())
        self.assertNotEqual(self.build(), self.build(seed=5))

    def test_uses_the_app_format_and_never_logs_the_future(self):
        log = self.build(temps=True)
        self.assertEqual(log["schema"], 1)
        self.assertGreater(len(log["days"]), 300)
        for key, day in log["days"].items():
            self.assertLessEqual(dt.date.fromisoformat(key), self.TODAY)
            self.assertIn(day.get("flow", "med"), {"light", "med", "heavy"})
            if "temp" in day:  # inside the range the log sheet accepts
                self.assertTrue(35.0 <= day["temp"] <= 38.5)

    def test_skipping_removes_periods(self):
        bleeding = lambda log: sum("flow" in d for d in log["days"].values())
        self.assertLess(bleeding(self.build(skip=0.5)), bleeding(self.build()))

    def test_command_line_writes_a_file(self):
        with tempfile.TemporaryDirectory() as folder:
            target = Path(folder) / "log.json"
            self.assertEqual(synth_log.main(["--years", "1", "-o", str(target)]), 0)
            self.assertTrue(target.read_text(encoding="utf-8").startswith("{"))


class WordingTests(unittest.TestCase):
    def hits(self, source: str):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "Sample.qml"
            path.write_text(source, encoding="utf-8")
            return [text for _, text in check_wording.shown_strings(path)
                    if any(p.search(text) for p, _ in check_wording.FORBIDDEN)]

    def test_forbidden_words_in_strings_are_found(self):
        self.assertEqual(len(self.hits('Text { text: "A safe day" }')), 1)
        self.assertEqual(len(self.hits('Text { text: "You can\'t get pregnant today" }')), 1)
        self.assertEqual(len(self.hits('Text { text: "Chance: 0%" }')), 1)

    def test_comments_and_ordinary_words_are_not(self):
        self.assertEqual(self.hits('// never say "safe"\nText { text: "Lower chance" }'), [])
        self.assertEqual(self.hits('/* "abnormal" is banned */ Text { text: "10%" }'), [])
        self.assertEqual(self.hits('Text { text: "safe-area-inset and unsafe are not the word" }'),
                         ['safe-area-inset and unsafe are not the word'])

    def test_the_repository_is_clean(self):
        self.assertEqual(check_wording.scan(), [])


class PackageAndroidTests(unittest.TestCase):
    def test_env_file_parsing(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / ".env"
            path.write_text('# note\nANDROID_KEY_ALIAS = mykey\n'
                            'ANDROID_KEYSTORE_PASSWORD="p=ss word"\nEMPTY=\nnot a line\n',
                            encoding="utf-8")
            values = package_android.read_env_file(path)
        self.assertEqual(values, {"ANDROID_KEY_ALIAS": "mykey",
                                  "ANDROID_KEYSTORE_PASSWORD": "p=ss word", "EMPTY": ""})

    def test_missing_file_and_missing_values(self):
        self.assertEqual(package_android.read_env_file(Path("no-such-file")), {})
        self.assertEqual(package_android.missing({"ANDROID_KEY_ALIAS": "a",
                                                  "ANDROID_KEYSTORE_PASSWORD": ""}),
                         ["ANDROID_KEYSTORE_PATH", "ANDROID_KEYSTORE_PASSWORD"])


if __name__ == "__main__":
    unittest.main()
