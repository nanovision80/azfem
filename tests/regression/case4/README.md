# Referência do caso 4

A energia do exemplo do formato (`format/examples/conductor_in_steel_box.json`, a 5 A/mm²), calculada pelo GetDP na mesma malha e com a mesma curva B-H do AZFEM (DESIGN, D34 e D35). O teste `tests/regression/case4_test.cpp` compara a energia do AZFEM com ela.

| Item | Valor |
|---|---|
| Programa | GetDP 4.0.0, binário oficial para Windows 64 bits (`getdp-4.0.0-Windows64r.zip`, de 16/11/2026), GPL-2.0-or-later |
| Malha | 1154 nós e 2186 triângulos, gerada pelo Gmsh 4.15.2 do projeto com o tamanho de 2 mm do exemplo |
| Curva B-H | a interpolação de Fritsch e Carlson (D33), em tabela com passo de 1 mT até 2,5 T |
| Método | Newton com passo cheio, até a correção relativa de 1e-12: 21 iterações |
| Energia | 0,4169124474613831 J |
| Data | 19/12/2026 |

## Arquivos

- `case4.pro`: a formulação, escrita à mão.
- `case4.msh` e `case4_data.pro`: gerados por `case4_export`. Não edite.

## Como refazer

Compile o projeto e rode, num shell POSIX (o `>` do PowerShell grava em UTF-16):

```bash
build/dev/tests/regression/case4_export mesh > tests/regression/case4/case4.msh
build/dev/tests/regression/case4_export data > tests/regression/case4/case4_data.pro
cd tests/regression/case4
getdp case4.pro -msh case4.msh -solve newton -pos energy
```

O GetDP grava a energia em `energy.txt` (a segunda coluna, em J) e os resultados em `case4.pre` e `case4.res`, que não entram no repositório. Se a malha mudar, por exemplo com outra versão do Gmsh, gere os arquivos de novo, rode o GetDP e atualize a referência, o número de nós e de triângulos e a data no teste e nesta página.
