"""Check the built visibility map against the disc and validate the spatial index."""

import argparse
import struct
from collections import Counter
from pathlib import Path

from retail import read_dol_regions
from tools.elf import ObjectFile


START = 0x8026ABD0
DESCRIPTOR = 0x80281FAC
END = DESCRIPTOR + 52


def check_map(image: Path, path: Path) -> None:
    retail = read_dol_regions(image, {"visibility": (START, END - START)})["visibility"]
    obj = ObjectFile(path)
    index = next(i for i, section in enumerate(obj.sections) if section.name == ".rodata")
    data = obj.sections[index].data
    assert len(data) == len(retail)
    tables = ("visibilityCells", "visibilityDistances", "visibilityNodes", "visibilityIndices")
    pointers = sorted(obj.relocations[index], key=lambda entry: entry.offset)
    assert len(pointers) == len(tables)
    start = 0
    for i, ref in enumerate(pointers):
        assert ref.offset == DESCRIPTOR - START + 4 * (i + 1)
        assert ref.kind == 1 and ref.addend == 0
        symbol = obj.symbols[ref.symbol]
        assert symbol.name == tables[i] and symbol.section == index
        address, = struct.unpack_from(">I", retail, ref.offset)
        assert START + symbol.value == address
        assert data[start:ref.offset] == retail[start:ref.offset], f"Map differs at or after +{start:#x}"
        assert data[ref.offset:ref.offset + 4] == bytes(4)
        start = ref.offset + 4
    assert data[start:] == retail[start:], "Visibility bounds differ from the disc"
    check_geometry(retail)


def check_geometry(retail: bytes) -> None:
    count, cells_addr, distances_addr, nodes_addr, indices_addr = struct.unpack_from(
        ">5I", retail, DESCRIPTOR - START)
    assert count == 250
    cells = list(struct.iter_unpack(">i12h", retail[cells_addr-START:distances_addr-START]))
    assert Counter(cell[0] for cell in cells) == {3: 82, 4: 168}
    for cell in cells:
        end = 1 + 3 * cell[0]
        assert not any(cell[end:])
        polygon = list(zip(cell[1:end:3], cell[3:end:3]))
        for i, (x, z) in enumerate(polygon):
            ax, az = polygon[i-2]
            bx, bz = polygon[i-1]
            assert (bx-ax)*(z-bz) < (bz-az)*(x-bx), "Cell winding differs"
    matrix = retail[distances_addr-START:nodes_addr-START]
    assert len(matrix) == count * count and not any(matrix[::count+1])
    differences = sum(matrix[i*count+j] != matrix[j*count+i]
                      for i in range(count) for j in range(i))
    assert differences == 5299
    nodes = list(struct.iter_unpack(">8h", retail[nodes_addr-START:indices_addr-START]))
    indices = retail[indices_addr-START:DESCRIPTOR-START]
    min_x, _, min_z, max_x, _, max_z = struct.unpack_from(">6f", retail, DESCRIPTOR-START+20)
    next_node = 1
    next_index = 0
    leaves = 0

    def walk(n: int, lo_x: float, lo_z: float, hi_x: float, hi_z: float, depth: int) -> set[int]:
        nonlocal next_node, next_index, leaves
        center_x, center_z = (lo_x+hi_x)/2, (lo_z+hi_z)/2
        x, z, *children, size, first = nodes[n]
        assert (x, z) == (int(center_x*10), int(center_z*10)), f"Node {n} center"
        if first == -1:
            assert size > 4 and depth < 7
            assert children == list(range(next_node, next_node+4))
            next_node += 4
            ids: set[int] = set()
            for quadrant, child in enumerate(children):
                xl, xh = (center_x, hi_x) if quadrant & 1 else (lo_x, center_x)
                zl, zh = (center_z, hi_z) if quadrant & 2 else (lo_z, center_z)
                ids.update(walk(child, xl, zl, xh, zh, depth+1))
        else:
            leaves += 1
            assert children == [-1] * 4 and first == next_index
            assert 0 < size <= 4 or (depth == 7 and 4 < size <= 8)
            next_index += size
            values = indices[first:next_index]
            ids = set(values)
            assert list(values) == sorted(ids)
        assert size == len(ids)
        return ids

    assert walk(0, min_x, min_z, max_x, max_z, 0) == set(range(count))
    assert (next_node, next_index, leaves) == (len(nodes), 3021, 1063)
    assert indices[next_index:] == bytes(3)
    print(f"Verified {count} cells, {differences} asymmetric pairs, {next_node} nodes, "
          f"{leaves} leaves and {next_index} cell IDs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path, nargs="?", default=Path("orig/GYWEE9/game.iso"))
    parser.add_argument("object", type=Path, nargs="?",
                        default=Path("build/GYWEE9/src/game/VisibilityData.o"))
    args = parser.parse_args()
    check_map(args.image, args.object)
