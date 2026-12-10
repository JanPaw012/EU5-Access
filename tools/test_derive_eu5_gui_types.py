"""Boundary fixtures for the static GUI type candidate generator; no game or reference scripts."""
from copy import deepcopy
import hashlib
from pathlib import Path
import unittest

from derive_eu5_gui_types import Snapshot, derive

ROLES = {'button': '.?AVExampleButton@@', 'text': '.?AVExampleText@@'}


def snap(data=b'own fixture', identity=(1, 2, 11, 3, 4)):
    return Snapshot(data, hashlib.sha256(data).hexdigest().upper(), identity)


def located(name):
    return {'descriptors': [{'type_descriptor_rva': '100', 'tables': [{
        'object_offset': 0, 'constructor_displacement_offset': 0,
        'vtable_rva': '200', 'col_rva': '180', 'hierarchy_rva': '160',
        'hierarchy': {'bases': [{'name': name}]},
    }]}]}


class FakePE:
    image_size = 4096
    def __init__(self, data):
        self.data = data
    def locate_type(self, name):
        return located(name)


class DeriveTypesTests(unittest.TestCase):
    def run_case(self, factory=FakePE, snapshots=None):
        reads = iter(snapshots or (snap(), snap()))
        return derive(Path('own-fixture.exe'), roles=ROLES,
                      snapshot_reader=lambda _: next(reads), pe_factory=factory)

    def test_complete_set_is_candidate_only(self):
        result = self.run_case()
        self.assertEqual(result['status'], 'candidate_only')
        self.assertEqual(len(result['types']), 2)
        self.assertTrue(result['snapshot_stable'])
        self.assertFalse(result['dll_admission'])
        self.assertEqual(result['field_offsets']['status'], 'unresolved')
        self.assertEqual(result['native_abi']['status'], 'unresolved')

    def test_missing_required_type_publishes_no_partial_addresses(self):
        class Missing(FakePE):
            def locate_type(self, name):
                return {'descriptors': []} if name == ROLES['text'] else located(name)
        result = self.run_case(Missing)
        self.assertEqual(result['status'], 'refused')
        self.assertEqual(result['types'], [])
        self.assertFalse(result['type_addresses_derived'])
        self.assertEqual(result['refusals'][0]['reason'], 'missing_type')

    def test_duplicate_primary_table_refuses(self):
        class Duplicate(FakePE):
            def locate_type(self, name):
                result = located(name)
                duplicate = deepcopy(result['descriptors'][0]['tables'][0])
                duplicate['vtable_rva'] = '300'
                result['descriptors'][0]['tables'].append(duplicate)
                return result
        result = self.run_case(Duplicate)
        self.assertEqual(result['status'], 'refused')
        self.assertEqual(result['types'], [])
        self.assertTrue(all(r['reason'] == 'ambiguous_type' for r in result['refusals']))

    def test_changed_hash_refuses_even_when_file_metadata_matches(self):
        result = self.run_case(snapshots=(snap(b'first image'), snap(b'other image')))
        self.assertEqual(result['status'], 'refused')
        self.assertFalse(result['snapshot_stable'])
        self.assertEqual(result['types'], [])
        self.assertIn({'reason': 'image_changed_during_derivation'}, result['refusals'])


if __name__ == '__main__':
    unittest.main()