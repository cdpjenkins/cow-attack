"""Asset validation tests without external modules or a target compiler."""
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root / 'tools'))
import reduce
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

    def test_exact_palette(self):
        palette = sprites.exact_palette([[[0x1234, None, 0]]], {'Gold': 0xfe67})
        self.assertEqual(palette, [0, 0x1234, 0xfe67])
        self.assertEqual(sprites.rgb888(0xffff), 0xffffff)
        with self.assertRaisesRegex(ValueError, '257 colours'):
            sprites.exact_palette([[list(range(257))]], {})

    def test_bitplanes(self):
        out = []
        sprites.encode_planes(2, 'dot', {'size': [4, 1]}, [([[1, None, 0, 3]], [0] * 4)], out)
        self.assertIn('{0xb000,0x9000,0x1000}', out[0])
        # Wider artwork is split into strips, each covering every row.
        rows = [[1] + [None] * 15 + [2], [None] * 16 + [3]]
        sprites.encode_planes(2, 'wide', {'size': [17, 2]}, [(rows, [0] * 4)], out)
        self.assertIn('{0x8000,0x8000,0x0,0x0,0x0,0x0,0x8000,0x0,0x8000,0x8000,0x8000,0x8000}', out[1])
        with self.assertRaisesRegex(ValueError, '32 pixels'):
            sprites.encode_planes(2, 'huge', {'size': [33, 1]}, [], out)

    def test_end_masks(self):
        out = []
        rows = [[1] + [None] * 15 + [2], [None] * 16 + [3]]
        entries, size = sprites.encode_end_masks(2, 'wide', {'size': [17, 2]},
                                                 [(rows, [0] * 4)], out)
        # Both masks, then the two planes of each row
        self.assertIn('{0x8000,0x8000,0x0,0x8000,'
                      '0x8000,0x0,0x0,0x8000,0x0,0x8000,0x0,0x8000}', out[0])
        self.assertEqual((entries, size), (['{{0,0,0,0,17,2},wide_rows+0}'], 24))
        with self.assertRaisesRegex(ValueError, '32 by 32'):
            sprites.encode_end_masks(2, 'tall', {'size': [8, 33]}, [], out)

    def test_tiles(self):
        size = sprites.TILE
        left, right = [[1] * size] * size, [[0] * (size - 1) + [2]] * size
        sheet = [a + b for a, b in zip(left, right)]
        tiles = sprites.cut_tiles('two', sheet)
        self.assertEqual(tiles, [left, right])
        self.assertEqual(sprites.encode_tiles(65536, tiles), sum(left + right, []))
        self.assertEqual(sprites.encode_tiles(16, tiles),
                         [0xffff, 0, 0, 0] * size + [0, 1, 0, 0] * size)
        self.assertEqual(sprites.encode_tiles(256, tiles)[:9], [0xffff] + [0] * 7 + [0xffff])
        for bad in [sheet[1:], [row[1:] for row in sheet]]:
            with self.assertRaisesRegex(ValueError, 'one row'):
                sprites.cut_tiles('bad', bad)
        with self.assertRaisesRegex(ValueError, 'transparent'):
            sprites.cut_tiles('hole', [[None] + row[1:] for row in sheet])

    def test_trims_empty_rows(self):
        empty, dot = [None, None], [1, None]
        self.assertEqual(sprites.trim([empty, empty, dot, empty], [0, 3, 1, 2]),
                         ([dot], [0, 1, 1, 0]))
        # A point above the picture must not become negative.
        self.assertEqual(sprites.trim([empty, empty, dot, empty], [0, 1, 1, 2]),
                         ([empty, dot], [0, 0, 1, 1]))
        self.assertEqual(sprites.trim([empty, empty], [0, 0, 0, 0]), ([empty], [0, 0, 0, 0]))

    def test_sixteen_colours(self):
        folder = root / 'assets' / 'sprites'
        palette, inks = sprites.read_palette(folder / '16' / 'palette.json')
        self.assertEqual(list(inks), list(json.loads((folder / 'inks.json').read_text())))
        # Every sheet must stay compatible with the shared manifest.
        for name in [*json.loads((folder / 'manifest.json').read_text()), sprites.TILES]:
            full = sprites.read_png(folder / name)
            small = sprites.read_indexed(folder / '16' / name, palette)
            self.assertEqual((len(full), len(full[0])), (len(small), len(small[0])), name)

    def test_indexed_png(self):
        palette = [0x000000, 0xff0000, 0x00ff00]
        rows = [[0, None, 2], [1, 1, None]]
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'sheet.png'
            reduce.write_png(path, rows, palette)
            self.assertEqual(sprites.read_indexed(path, palette), rows)
            # The order of the palette in the file does not matter.
            self.assertEqual(sprites.read_indexed(path, palette[::-1]),
                             [[2, None, 0], [1, 1, None]])
            with self.assertRaisesRegex(ValueError, 'ff0000 is not in'):
                sprites.read_indexed(path, [0, 0x00ff00])

    def test_packed_indices(self):
        # Paint programs save small palettes with fewer than eight bits per pixel.
        def chunk(tag, data):
            crc = sprites.zlib.crc32(tag + data)
            return len(data).to_bytes(4, 'big') + tag + data + crc.to_bytes(4, 'big')
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / 'packed.png'
            path.write_bytes(b'\x89PNG\r\n\x1a\n'
                             + chunk(b'IHDR', bytes([0, 0, 0, 3, 0, 0, 0, 1, 4, 3, 0, 0, 0]))
                             + chunk(b'PLTE', bytes([0, 0, 0, 255, 0, 0, 0, 255, 0]))
                             + chunk(b'IDAT', sprites.zlib.compress(bytes([0, 0x12, 0x00])))
                             + chunk(b'IEND', b''))
            self.assertEqual(sprites.read_indexed(path, [0, 0xff0000, 0x00ff00]), [[1, 2, 0]])


if __name__ == '__main__':
    unittest.main()
