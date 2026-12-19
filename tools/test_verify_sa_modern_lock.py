import configparser
import tempfile
import unittest
from pathlib import Path

from verify_sa_modern_lock import DEFAULT_LOCK, EXPECTED, load_lock


class SaModernLockTests(unittest.TestCase):
    def test_repository_lock_contains_all_exact_pins(self):
        upstream, pins = load_lock(DEFAULT_LOCK)
        self.assertEqual(len(upstream), 40)
        self.assertEqual(set(pins), set(EXPECTED))
        for path, expected_url in EXPECTED.items():
            self.assertEqual(pins[path][0], expected_url)
            self.assertEqual(len(pins[path][1]), 40)

    def test_rejects_invalid_upstream_commit(self):
        source = DEFAULT_LOCK.read_text(encoding="utf-8").replace(
            "31319d32a8189b4870c819669834ed42b75c428a", "not-a-commit"
        )
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "bad.lock"
            path.write_text(source, encoding="utf-8")
            with self.assertRaisesRegex(ValueError, "upstream_commit"):
                load_lock(path)

    def test_rejects_missing_submodule_pin(self):
        parser = configparser.ConfigParser(interpolation=None)
        parser.read(DEFAULT_LOCK, encoding="utf-8")
        parser.remove_section("submodule.scm/compiler")
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "missing.lock"
            with path.open("w", encoding="utf-8") as output:
                parser.write(output)
            with self.assertRaisesRegex(ValueError, "scm/compiler"):
                load_lock(path)


if __name__ == "__main__":
    unittest.main()
