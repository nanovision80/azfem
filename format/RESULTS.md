# Formato de resultados para problemas de campo eletromagnético 2D

- **Versão do formato:** 1.0.0, em rascunho até a primeira publicação. Até lá, a 1.0.0 ainda pode receber campos novos.
- **Licença:** MIT ([LICENSE](LICENSE)). Esta pasta pode ser copiada e usada sozinha.
- **Relação com a entrada:** cada resultado guarda o arquivo de entrada que o produziu, no formato de [`SPEC.md`](SPEC.md).

## 1. Por que VTKHDF

O arquivo é HDF5, lido por Python (h5py), MATLAB, Julia, C e C++. Dentro dele, o grupo `/VTKHDF` segue a norma [VTKHDF](https://docs.vtk.org/en/latest/vtk_file_formats/vtkhdf_file_format/) do VTK, e o ParaView abre o arquivo diretamente. O grupo `/run` guarda o que a norma não cobre: a entrada, o histórico de convergência e a identificação da execução. Pela norma, grupos fora de `/VTKHDF` ficam fora do escopo dela.

## 2. Visão geral

Um arquivo `.vtkhdf` por execução, com N nós, M triângulos e R regiões:

```
/VTKHDF                     @Version = [1, 0]   @Type = "UnstructuredGrid"
  NumberOfPoints            inteiro [1]         N
  NumberOfCells             inteiro [1]         M
  NumberOfConnectivityIds   inteiro [1]         3M
  Points                    real [N, 3]         @unit = "m"
  Connectivity              inteiro [3M]
  Offsets                   inteiro [M + 1]
  Types                     inteiro [M]
  PointData/
    A                       real [N]            @unit = "Wb/m"
  CellData/
    B                       real [M, 3]         @unit = "T"
    region                  inteiro [M]
/run                        @format_version   @software   @status
  input                     texto
  effective_input           texto
  residuals                 real [k]
  region_names              texto [R]
```

## 3. Convenções

- **Tudo em SI.** Cada conjunto de dados com dimensão leva o atributo `unit`, com o valor exato desta especificação.
- **Tipos:** inteiros de 64 bits com sinal, menos `Types`, que é de 8 bits sem sinal; reais de 64 bits. Textos são cadeias de tamanho fixo, completadas com nulos, em UTF-8 nos conjuntos de dados e em ASCII nos atributos.
- **Índices a partir de 0.**
- **Plano xy:** z = 0 em `Points`, e a terceira componente de `B` é 0.
- **Nenhuma convenção oculta.** Nenhum número, nome ou sinal tem significado especial.

## 4. Malha

- Uma só partição: `NumberOfPoints`, `NumberOfCells` e `NumberOfConnectivityIds` têm um elemento cada.
- Triângulos lineares, com os vértices no sentido anti-horário. `Connectivity` lista os três nós de cada triângulo, `Offsets` vale 0, 3, 6, …, 3M, e `Types` vale 5 (o triângulo do VTK) em todos.
- `Version` [1, 0]: tudo o que o arquivo usa existe desde a versão 1.0 da norma.

## 5. Campos

| Campo | Grupo | Unidade | Significado |
|---|---|---|---|
| `A` | `PointData` | Wb/m | Componente z do potencial vetor em cada nó, linear em cada triângulo |
| `B` | `CellData` | T | Densidade de fluxo (B_x, B_y, 0), B = rot A, constante em cada triângulo |
| `region` | `CellData` | – | Índice da região do triângulo em `/run/region_names` |

## 6. Execução

| Membro | Tipo | Conteúdo |
|---|---|---|
| `input` | texto | O arquivo de entrada, byte a byte |
| `effective_input` | texto | A entrada com todos os valores padrão preenchidos, em SI. Reproduz a execução mesmo se um padrão mudar |
| `residuals` | real [k] | ‖r‖/‖r₀‖ antes da primeira iteração, que vale 1, e depois de cada uma: k − 1 iterações |
| `region_names` | texto [R] | Os nomes das regiões, na ordem dos índices de `region` |
| `@format_version` | texto | A versão deste formato, `maior.menor.correção` |
| `@software` | texto | O programa e a versão que gravaram o arquivo, como `"nome 1.2.3"` |
| `@status` | texto | `"converged"` ou `"not_converged"` |

Não convergir é um estado da execução, e não um erro: o arquivo é gravado do mesmo modo, com `@status` igual a `"not_converged"` e o histórico completo.

## 7. Resultado desatualizado

Um resultado está atualizado em relação a um arquivo de entrada quando o arquivo é igual, byte a byte, a `/run/input`. Qualquer diferença, mesmo só de formatação, torna o resultado desatualizado.

## 8. Exportação para VTU

Um programa pode exportar o resultado para VTU, o XML `UnstructuredGrid` do VTK, com a mesma malha e os campos `A`, `B` e `region`. O VTU não leva o grupo `/run`.

## 9. Leitura

Um leitor recusa o arquivo, com mensagem clara, quando:

1. falta um membro ou um atributo descrito aqui, ou há um que não está descrito;
2. a classe de um tipo (inteiro, real ou texto) ou uma dimensão difere da descrita;
3. `@Type` não é `"UnstructuredGrid"`, ou um atributo `unit` difere do valor descrito;
4. `Types` tem um valor diferente de 5, `Offsets` não é 0, 3, …, 3M, ou um índice de `Connectivity` ou de `region` está fora do intervalo;
5. `@status` não é `"converged"` nem `"not_converged"`;
6. `residuals` está vazio;
7. `@format_version` é mais novo que o suportado (seção 10).

## 10. Evolução

As regras são as da entrada ([`SPEC.md`](SPEC.md), seção 12), aplicadas a `@format_version`, que é independente da versão da entrada e da de qualquer programa:

1. `@format_version` segue o versionamento semântico.
2. Versão menor só acrescenta membros opcionais. Remover um membro ou mudar seu significado exige versão maior.
3. Membro desconhecido é erro, nunca ignorado.
4. Arquivo mais novo que o leitor é recusado com mensagem clara.
