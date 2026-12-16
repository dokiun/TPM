#!/usr/bin/env python3
"""Compress inline VTK XML arrays without changing mesh or field values."""
import base64
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import struct
import xml.etree.ElementTree as ET
import zlib

BLOCK = 32768


def compress(path):
    tree = ET.parse(str(path))
    root = tree.getroot()
    piece = root.find('./UnstructuredGrid/Piece')
    if piece is None or int(piece.get('NumberOfCells', '0')) != 149760:
        raise ValueError('Unexpected mesh in {}'.format(path))
    cell_data = piece.find('CellData')
    names = {array.get('Name') for array in cell_data.findall('DataArray')} if cell_data is not None else set()
    if not {'T', 'DT', 'gradTx', 'gradTy', 'gradTz'}.issubset(names):
        raise ValueError('Missing fields in {}: {}'.format(path, names))
    if root.get('compressor'):
        raise ValueError('File is already compressed: {}'.format(path))
    if root.get('header_type') != 'UInt64' or root.get('byte_order') != 'LittleEndian':
        raise ValueError('Unexpected VTK format: {}'.format(path))
    root.set('compressor', 'vtkZLibDataCompressor')
    for array in root.iter('DataArray'):
        if array.get('format') != 'binary':
            continue
        raw = base64.b64decode(''.join((array.text or '').split()))
        length = struct.unpack('<Q', raw[:8])[0]
        data = raw[8:]
        if len(data) != length:
            raise ValueError('Incorrect array size in {}'.format(path))
        blocks = [zlib.compress(data[i:i + BLOCK], 6) for i in range(0, len(data), BLOCK)]
        header = struct.pack('<' + 'Q' * (3 + len(blocks)), len(blocks), BLOCK,
                             len(data) % BLOCK or (BLOCK if data else 0),
                             *[len(block) for block in blocks])
        array.text = '\n' + base64.b64encode(header).decode('ascii') + base64.b64encode(b''.join(blocks)).decode('ascii') + '\n'
    tmp = path.with_suffix('.tmp')
    tree.write(str(tmp), encoding='utf-8', xml_declaration=True)
    tmp.replace(path)


if __name__ == '__main__':
    paths = sorted(Path('VTK').glob('*/internal.vtu'))
    if len(paths) != 151:
        raise SystemExit('Se esperaban 151 volúmenes VTK; encontrados {}'.format(len(paths)))
    with ThreadPoolExecutor(max_workers=3) as pool:
        list(pool.map(compress, paths))
    print('Volumenes comprimidos:', len(paths))
