"""Asset validation tests without external modules or a target compiler."""
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
import sprites


class ConverterTest(unittest.TestCase):
    def setUp(self):
        folder = root / 'assets' / 'sprites'
        self.path = folder / 'fixture.png'
        self.spec = json.loads((folder / 'manifest.json').read_text())[self.path.name]

    def test_transparent_and_black(self):
        rows = sprites.read_png(self.path)
        self.assertEqual(rows[0][:4], [0xf800, None, 0, 0x07e0])
        self.assertEqual(rows[1][:4], [None] * 4)

    def test_partial_alpha(self):
        # Three unfiltered 8-pixel rows, one semi-transparent pixel.
        data = bytearray(3 * 33)
        data[4] = 128
        with patch.object(sprites.zlib, 'decompress', return_value=data):
            with self.assertRaisesRegex(ValueError, 'partial alpha'):
                sprites.read_png(self.path)

    def test_invalid_metadata(self):
        for overrides in [{'size': [3, 3]}, {'directions': [-2]}, {'origin': [4, 2]},
                          {'anchors': [[0, -1]]}, {'clips': {'bad': [0, 3, 1, True]}},
                          {'clips': {'bad': [0, 2, 0, False]}}]:
            with self.subTest(overrides=overrides), self.assertRaises(ValueError):
                list(sprites.cut_clips(self.path, {**self.spec, **overrides},
                                       sprites.read_png(self.path)))


if __name__ == '__main__':
    unittest.main()
