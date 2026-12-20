<p align="center">
  <img src="docs/logo.svg" alt="Logo do AZFEM: malha de elementos finitos e linhas de campo em um domínio circular" width="128" height="128">
</p>

<h1 align="center">AZFEM</h1>

<p align="center">
  Software livre de elementos finitos 2D para campos eletromagnéticos em máquinas elétricas.
</p>

<p align="center">
  <a href="https://github.com/nanovision80/azfem/actions/workflows/ci.yml"><img src="https://github.com/nanovision80/azfem/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/programa-GPL--3.0--or--later-blue" alt="Programa: GPL-3.0-or-later"></a>
  <a href="format/LICENSE"><img src="https://img.shields.io/badge/formato-MIT-green" alt="Formato: MIT"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white" alt="C++20">
  <a href="#como-compilar"><img src="https://img.shields.io/badge/plataformas-Linux%20%7C%20Windows-lightgrey" alt="Plataformas: Linux e Windows"></a>
  <a href="#estado-atual"><img src="https://img.shields.io/badge/marco%20atual-M4%20%E2%80%94%20resultados%20%28v0.1%29-orange" alt="Marco atual: M4, resultados (v0.1)"></a>
</p>

---

## O que é

O AZFEM calcula, pelo método dos elementos finitos, o potencial vetor magnético **A<sub>z</sub>** na seção transversal de máquinas elétricas e de outros dispositivos eletromagnéticos. O nome vem daí: elementos finitos (FEM) em A<sub>z</sub>, a incógnita do problema 2D.

- **Núcleo em C++20**, sem acesso a arquivos, terminal ou relógio, para servir no futuro a versões web, desktop e móvel.
- **Entrada em JSON**, descrita por um esquema público. Toda grandeza leva a unidade junto, como em `{ "value": 80, "unit": "mm" }`, e campo desconhecido é erro, nunca ignorado.
- **Solver que roda sem configuração.** O usuário escolhe a técnica numérica entre opções prontas e testadas: Newton (padrão) ou ponto fixo, sempre com busca linear.
- **Resultados em HDF5**, com exportação VTU para o ParaView.
- **Verificação contra soluções analíticas**, com conferência da ordem de convergência e da matriz tangente por diferenças finitas.

## Estado atual

Em desenvolvimento e **ainda sem versão utilizável**. O trabalho segue por marcos, e cada um só começa depois de o anterior ser aceito.

| Marco | Conteúdo | Estado |
|---|---|---|
| **M0**, fundação | Repositório, licenças, CMake, vcpkg, Catch2, formatação, análise estática e CI | concluído |
| **M1**, formato de entrada | Esquema JSON, especificação, validação em duas etapas e comando `validate` | concluído |
| **M2**, magnetostática linear | Malha pelo Gmsh, elemento P1, montagem e solver direto | concluído |
| **M3**, magnetostática não linear | Curva B-H, ímãs, Newton e ponto fixo com busca linear | concluído |
| **M4**, resultados (v0.1) | HDF5, VTU e comandos `run` e `export` | próximo |

A v0.1 resolve magnetostática não linear 2D, sem rotação. Depois dela, entram uma funcionalidade por vez, em ordem ainda a decidir: periodicidade, rotação e torque, interface web, regimes harmônico e transitório, circuitos elétricos, perdas no ferro e análise térmica.

Ainda não há capturas de tela. Elas entram aqui quando o programa produzir os primeiros resultados.

## Uso

Um problema é descrito em um arquivo JSON. O programa de linha de comando `azfem` resolve o problema, grava o resultado e o exporta para o ParaView:

```console
$ azfem run format/examples/conductor_in_steel_box.json resultado.vtkhdf
convergiu em 11 iterações
$ azfem export resultado.vtkhdf resultado.vtu
$ azfem status format/examples/conductor_in_steel_box.json resultado.vtkhdf
atualizado
```

| Comando | O que faz |
|---|---|
| `azfem validate <arquivo>` | Confere se o arquivo de problema é válido |
| `azfem run <problema.json> <resultado.vtkhdf>` | Resolve o problema e grava o resultado. Sem convergir, grava o resultado mesmo assim, com o histórico |
| `azfem export <resultado.vtkhdf> <saida.vtu>` | Exporta o resultado para VTU |
| `azfem status <problema.json> <resultado.vtkhdf>` | Diz se o resultado ainda corresponde ao arquivo de problema |

O `.vtkhdf` abre direto no ParaView. Ele guarda a malha, o potencial A nos nós, a densidade de fluxo B e a região de cada triângulo, e também o arquivo de entrada, a entrada com os valores padrão preenchidos e o histórico de convergência. O formato está em [`format/RESULTS.md`](format/RESULTS.md).

| Código de saída | `validate` | `run` | `export` | `status` |
|---|---|---|---|---|
| 0 | válido | convergiu | exportado | atualizado |
| 1 | inválido | entrada inválida | não é um resultado | desatualizado |
| 2 | uso errado ou arquivo ilegível | uso errado, arquivo ilegível ou não gravável | uso errado, arquivo ilegível ou não gravável | uso errado, arquivo ilegível ou resultado inválido |
| 3 | – | não convergiu | – | – |

Se o arquivo de problema tiver erros, todos os da mesma etapa aparecem juntos, cada um com o caminho do campo:

```console
$ azfem validate problema.json
/regions/bar/material: o material "gold" não existe
/materials/steel/magnetic/b/values/2: deve ser maior que o valor anterior
/boundaries/1/curves/0: a curva "c2" já tem condição de contorno em /boundaries/0
```

Os erros de estrutura vêm do validador de esquema, em inglês; os demais, em português.

Veja um trecho de um arquivo de problema:

```json
{
  "format_version": "1.0.0",
  "physics": {
    "type": "magnetic",
    "regime": "static",
    "symmetry": "planar",
    "depth": { "value": 80, "unit": "mm" }
  },
  "materials": {
    "steel": {
      "magnetic": {
        "type": "bh_curve",
        "b": { "values": [0, 0.8, 1.2, 1.5, 1.8], "unit": "T" },
        "h": { "values": [0, 120, 350, 1500, 11000], "unit": "A/m" }
      }
    }
  },
  "solver": { "nonlinear_method": "newton" }
}
```

O exemplo completo, com geometria, regiões, fontes e condições de contorno, está em [`format/examples/`](format/examples/conductor_in_steel_box.json), e a especificação do formato, em [`format/SPEC.md`](format/SPEC.md). O bloco `solver` é opcional: sem ele, valem os padrões.

## Como compilar

Só são usadas ferramentas livres:

| Ferramenta | Versão |
|---|---|
| GCC ou Clang com suporte a C++20 | testados GCC 15 e Clang 22 |
| CMake | 3.28 ou mais recente |
| Ninja | qualquer versão recente |
| Git e [vcpkg](https://github.com/microsoft/vcpkg) | o vcpkg baixa e compila as dependências |

Na primeira configuração, o vcpkg compila as dependências, o que leva alguns minutos.

### Linux (Ubuntu 26.04)

```bash
sudo apt install build-essential cmake ninja-build git curl zip unzip tar pkg-config
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT=~/vcpkg          # ponha no ~/.bashrc para não repetir

git clone https://github.com/nanovision80/azfem
cd azfem
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Para compilar com o Clang, apague `build/dev` e configure com `CXX=clang++ cmake --preset dev`.

### Windows (MSYS2)

O MSVC não é usado. No Windows, o compilador é o GCC do [MinGW-w64](https://www.mingw-w64.org), instalado pelo [MSYS2](https://www.msys2.org).

1. Instale o MSYS2 e abra o terminal **MSYS2 MINGW64**.
2. Rode:

```bash
pacman -S --needed git mingw-w64-x86_64-gcc mingw-w64-x86_64-cmake mingw-w64-x86_64-ninja
git clone https://github.com/microsoft/vcpkg ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh -disableMetrics
export VCPKG_ROOT=$(cygpath -m ~/vcpkg)   # ponha no ~/.bashrc para não repetir

git clone https://github.com/nanovision80/azfem
cd azfem
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

Nos dois sistemas, o executável `azfem` fica em `build/dev/apps/cli/`.

### Formatação e análise estática

As duas exigem as ferramentas do LLVM 22: `clang-format` e `clang-tidy`. No Ubuntu, vêm dos pacotes `clang-22`, `clang-format-22` e `clang-tidy-22`, com `/usr/lib/llvm-22/bin` no `PATH`. No MSYS2, vêm dos pacotes `mingw-w64-x86_64-clang` e `mingw-w64-x86_64-clang-tools-extra`.

```bash
git ls-files '*.cpp' '*.hpp' | xargs clang-format --dry-run --Werror   # formatação
cmake --preset tidy && cmake --build --preset tidy                     # clang-tidy
```

## Licenças

| Parte | Licença |
|---|---|
| Programa: tudo, exceto a pasta `format/` | [GPL-3.0-or-later](LICENSE) |
| Formato de arquivo: especificação, esquema JSON e exemplos em `format/` | [MIT](format/LICENSE) |

O programa é e continuará livre. O formato usa uma licença permissiva para que qualquer outro software, livre ou não, possa ler e escrever os mesmos arquivos. Cada arquivo-fonte traz o identificador SPDX da sua licença.

## Documentação

O [documento de projeto](docs/DESIGN.md) reúne requisitos, decisões, arquitetura, formulação do solver, formato de entrada e de resultados, plano de verificação e marcos.

## Autor

Ericson Norberto.
