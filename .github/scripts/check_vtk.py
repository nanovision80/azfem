# SPDX-License-Identifier: GPL-3.0-or-later
# Confere que o leitor do VTK, o mesmo do ParaView, abre o .vtkhdf e o .vtu de um resultado e vê
# neles a mesma malha e os mesmos campos (DESIGN, D45).
# Uso: python check_vtk.py <resultado.vtkhdf> <saida.vtu>

import sys

from vtkmodules.vtkIOHDF import vtkHDFReader
from vtkmodules.vtkIOXML import vtkXMLUnstructuredGridReader

TRIANGLE = 5
FIELDS = {"A": ("point", 1), "B": ("cell", 3), "region": ("cell", 1)}


def fail(message):
    print(f"erro: {message}", file=sys.stderr)
    sys.exit(1)


def read(reader_class, path):
    reader = reader_class()
    problems = []
    for event in ("ErrorEvent", "WarningEvent"):
        reader.AddObserver(event, lambda caller, name: problems.append(name))
    reader.SetFileName(path)
    reader.Update()
    if problems:
        fail(f"o leitor {reader_class.__name__} acusou {problems} em {path}")
    grid = reader.GetOutputDataObject(0)
    if grid is None or grid.GetNumberOfPoints() == 0 or grid.GetNumberOfCells() == 0:
        fail(f"o leitor {reader_class.__name__} não leu a malha de {path}")
    return grid


def field(grid, name, path):
    where, components = FIELDS[name]
    data = grid.GetPointData() if where == "point" else grid.GetCellData()
    array = data.GetArray(name)
    if array is None:
        fail(f"falta o campo {name} em {path}")
    if array.GetNumberOfComponents() != components:
        fail(f"o campo {name} de {path} tem {array.GetNumberOfComponents()} componentes")
    return [array.GetTuple(i) for i in range(array.GetNumberOfTuples())]


def main():
    if len(sys.argv) != 3:
        fail("uso: check_vtk.py <resultado.vtkhdf> <saida.vtu>")
    hdf_path, vtu_path = sys.argv[1:]
    hdf = read(vtkHDFReader, hdf_path)
    vtu = read(vtkXMLUnstructuredGridReader, vtu_path)

    if (hdf.GetNumberOfPoints(), hdf.GetNumberOfCells()) != (
        vtu.GetNumberOfPoints(),
        vtu.GetNumberOfCells(),
    ):
        fail("o .vtkhdf e o .vtu têm malhas de tamanhos diferentes")
    for grid, path in ((hdf, hdf_path), (vtu, vtu_path)):
        if any(grid.GetCellType(i) != TRIANGLE for i in range(grid.GetNumberOfCells())):
            fail(f"{path} tem células que não são triângulos")
    points = [hdf.GetPoint(i) for i in range(hdf.GetNumberOfPoints())]
    if points != [vtu.GetPoint(i) for i in range(vtu.GetNumberOfPoints())]:
        fail("os pontos do .vtkhdf e do .vtu diferem")
    for i in range(hdf.GetNumberOfCells()):
        first, second = hdf.GetCell(i).GetPointIds(), vtu.GetCell(i).GetPointIds()
        if [first.GetId(k) for k in range(3)] != [second.GetId(k) for k in range(3)]:
            fail(f"a célula {i} do .vtkhdf e a do .vtu diferem")
    # O VTU guarda 17 algarismos significativos: os valores precisam ser iguais, e não próximos.
    for name in FIELDS:
        if field(hdf, name, hdf_path) != field(vtu, name, vtu_path):
            fail(f"o campo {name} do .vtkhdf e o do .vtu diferem")

    print(
        f"VTK: {hdf.GetNumberOfPoints()} pontos e {hdf.GetNumberOfCells()} triângulos, "
        f"com A, B e region iguais no .vtkhdf e no .vtu"
    )


if __name__ == "__main__":
    main()
