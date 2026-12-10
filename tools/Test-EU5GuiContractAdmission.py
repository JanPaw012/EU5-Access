"""Focused exact-hash offline admission check; no game process or native code."""
import argparse
import json
import pathlib
import unittest

from eu5_gui_contracts import INSTALLATION_PROFILES, Refusal, installation_profile, sha


class Admission(unittest.TestCase):
    def test_known_profiles_and_unknown_executable(self):
        expected = {
            'c0db888da5e132cd6ab50c2c531c7cae419488bea0054cf8ac348616332683ef':
                ('c0db-24187685', '24187685'),
            'db67accac67ad607add20861e416c174f07192645831182f6dd96b2f46fbcb33':
                ('db67-26377361', '26377361'),
        }
        self.assertEqual(set(INSTALLATION_PROFILES), set(expected))
        for digest, (profile_id, build_id) in expected.items():
            with self.subTest(exe=digest[:4]):
                profile = installation_profile(digest)
                self.assertEqual(profile['id'], profile_id)
                self.assertEqual(profile['expected_steam_build_id'], build_id)
                self.assertEqual(profile['scope'], 'offline_gui_files_only')
        with self.subTest(exe='unknown'):
            with self.assertRaisesRegex(Refusal, '^unsupported_executable$'):
                installation_profile('0' * 64)

    def test_explicit_pin_is_exact_and_offline_only(self):
        unknown = 'a' * 64
        profile = installation_profile(unknown, unknown.upper())
        self.assertEqual(profile['scope'], 'offline_gui_files_only')
        self.assertEqual(profile['pin'], 'caller_supplied_sha256')
        self.assertIsNone(profile['expected_steam_build_id'])
        with self.assertRaisesRegex(Refusal, '^expected_executable_hash_mismatch$'):
            installation_profile(unknown, 'b' * 64)
        with self.assertRaisesRegex(Refusal, '^invalid_expected_executable_hash$'):
            installation_profile(unknown, unknown[:12])
        known = next(iter(INSTALLATION_PROFILES))
        with self.assertRaisesRegex(Refusal, '^expected_executable_hash_mismatch$'):
            installation_profile(known, unknown)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=pathlib.Path)
    args = parser.parse_args()
    result = unittest.TextTestRunner(verbosity=2).run(
        unittest.defaultTestLoader.loadTestsFromTestCase(Admission))
    files = [pathlib.Path(__file__), pathlib.Path(__file__).with_name('eu5_gui_contracts.py'),
             pathlib.Path(__file__).with_name('Inspect-EU5GuiContract.py')]
    report = dict(kind='EU5GuiContractOfflineAdmissionTests',
                  tests=result.testsRun, admission_cases=7,
                  failures=len(result.failures), errors=len(result.errors),
                  success=result.wasSuccessful(),
                  tool_sha256={p.name: sha(p) for p in files},
                  process_reads=0, game_start=0, dll_changes=0)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    return 0 if result.wasSuccessful() else 1


if __name__ == '__main__':
    raise SystemExit(main())
