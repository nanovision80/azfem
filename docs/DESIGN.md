# AZFEM: documento de projeto

Software livre de elementos finitos 2D para campos eletromagnéticos em máquinas elétricas.

- **Versão do documento:** 0.10, de 19/12/2026
- **Estado:** M0, M1, M2 e M3 encerrados em 19/12/2026. Próximo marco: M4.
- **Nome:** AZFEM (D1).

Este arquivo é a única fonte das decisões de projeto. O `CLAUDE.md` aponta para cá e não as repete.

---

## 1. Objetivo e limites

O software reimagina a função do EFCAD v8.0 (manual de 2008) com formato, solver, visualização e código novos. O EFCAD é referência funcional: nome e código dele não são usados.

**Forma de trabalho:** começar pequeno, com um solver padrão que funciona, e acrescentar uma funcionalidade por vez.

**Fora do escopo:** 3D, acoplamento estrutural, otimização automática, computação distribuída e edição colaborativa.

### 1.1 Requisitos já definidos

| # | Requisito |
|---|---|
| R1 | Projeto não comercial, em repositório público no GitHub: programa sob GPL, formato de arquivo sob licença permissiva |
| R2 | Entrada em JSON, preparada para evoluir, comum às versões web, móvel e desktop |
| R3 | Núcleo em C++20 ou posterior |
| R4 | SOLID, DRY, KISS e YAGNI aplicados com rigor |
| R5 | Solver padrão, em que o usuário escolhe a técnica de resolução numérica entre opções prontas, como nos programas da área |
| R6 | Malha e resultados em HDF5, com exportação VTU para o ParaView |
| R7 | Desenvolvimento por marcos, com decisões consultadas antes de implementar |

### 1.2 Começar pequeno

1. O solver roda sem nenhuma configuração. Toda opção tem valor padrão.
2. O usuário escolhe entre técnicas **já implementadas e testadas**, por uma lista fechada. Não há sistema de plugins, registro de técnicas nem interface para terceiros.
3. O código usa tipos concretos e funções. Uma abstração só nasce quando a segunda implementação real existir e a duplicação incomodar.
4. Funcionalidade nova entra por um marco, com decisão registrada. Pensar nela antes não autoriza deixar "ganchos" no código.

---

## 2. Decisões

Item "pendente" não pode ser resolvido durante a implementação. A coluna "Trava" mostra o primeiro marco que depende da resposta.

| # | Decisão | Escolha ou recomendação | Trava | Estado |
|---|---|---|---|---|
| D1 | Nome | AZFEM | M0 | **decidido** |
| D2 | Licenças | GPL-3.0-or-later no programa; MIT no formato | M0 | **decidido** |
| D3 | Escopo da v0.1 | magnetostática não linear, sem rotação | M0 | **decidido** |
| D4 | Dependências e como obtê-las | lista da seção 3.4, via vcpkg em modo manifesto | M0 | **decidido** |
| D5 | Tratamento de erros | exceções tipadas | M0 | **decidido** |
| D6 | Unidades no JSON | objeto `value` + `unit` | M1 | **decidido** |
| D7 | Malhador | Gmsh 4.15.2 por porta própria do vcpkg, só a biblioteca com o módulo de malha | M2 | **decidido** |
| D8 | Técnicas oferecidas na v0.1 | só o método não linear: Newton (padrão) ou ponto fixo | M2 | **decidido** |
| D9 | Layout do HDF5 | VTKHDF 1.0 em `/VTKHDF` e grupo próprio `/run` | M4 | **decidido** |
| D10 | Interface gráfica | recomendado: uma base web para os três alvos | após v0.1 | pendente |
| D11 | Nome definitivo | resolvida junto com D1 | – | **encerrada** |
| D12 | SDK de leitura | depois da v0.1; linguagem e conteúdo a definir | após v0.1 | **adiado** |
| D13 | Ímãs no formato de entrada | remanência e recuo no material, direção na região | M3 | **decidido** |
| D14 | Ferramentas de compilação | só código aberto: GCC e Clang, MinGW-w64 no Windows, CMake ≥ 3.28, Ninja | M0 | **decidido** |
| D15 | Integração contínua | GitHub Actions: ubuntu-26.04 e windows-2025 | M0 | **decidido** |
| D16 | Avisos, estilo e análise estática | avisos como erro, clang-format e clang-tidy 22, SPDX conferido na CI | M0 | **decidido** |
| D17 | Titular dos direitos autorais | Ericson Norberto | M0 | **decidido** |
| D18 | Texto do formato sob MIT | seção 5 e exemplo passam para `format/` | M1 | **decidido** |
| D19 | Campos do formato 1.0 | obrigatoriedade, limites, identificadores e curva B-H | M1 | **decidido** |
| D20 | Versão do formato | aceita 1.0.x; 1.0.0 congelada só na v0.1 | M1 | **decidido** |
| D21 | Regras geométricas | laços em sequência, curvas só se tocam nas extremidades, tolerância 1e-9 | M1 | **decidido** |
| D22 | Erros de entrada | uma exceção com todos os erros da primeira etapa que falhar | M1 | **decidido** |
| D23 | Ida e volta | `Problem` e escrita em SI; texto idêntico na segunda volta | M1 | **decidido** |
| D24 | Comando `validate` | `azfem validate <arquivo>`, saídas 0, 1 e 2 | M1 | **decidido** |
| D25 | Validador externo na CI | `jsonschema` do Python, 4.26.0 | M1 | **decidido** |
| D26 | Chaves repetidas no JSON | erro de sintaxe | M1 | **decidido** |
| D27 | Verificação do M2 | malhas estruturadas nos testes, um caso ponta a ponta pelo Gmsh, critérios de ordem | M2 | **decidido** |
| D28 | Arcos no formato | adiados até uma geometria precisar | M2 | **decidido** |
| D29 | Valor de μ₀ | CODATA 2022 | M2 | **decidido** |
| D30 | Solver linear do M2 | recusa curva B-H; recebe `Problem` e `Mesh` | M2 | **decidido** |
| D31 | WebAssembly | adiado até a versão web | M2 | **decidido** |
| D32 | Nó com condições de contorno diferentes | aceito se os potenciais forem iguais; erro se diferirem | M2 | **decidido** |
| D33 | Interpolação da curva B-H | cúbica monótona de Fritsch e Carlson | M3 | **decidido** |
| D34 | Programa de referência | GetDP 4.0.0 no lugar do FEMM, na mesma malha | M3 | **decidido** |
| D35 | Geometria dos casos 4 e 4.4 | o exemplo do formato, com 5 e 1000 A/mm²; ponto fixo com até 2000 iterações | M3 | **decidido** |
| D36 | Verificação do M3 | coaxial com aço não linear e ímã cilíndrico, com ordem | M3 | **decidido** |
| D37 | Conferência da tangente | diferenças centrais, passo e tolerância de 10⁻⁶ | M3 | **decidido** |
| D38 | Energia com curva B-H | ∫ w(B) dA exata para a curva interpolada; recusada com ímãs | M3 | **decidido** |
| D39 | Especificação dos resultados | `format/RESULTS.md`, sob MIT, com versão própria | M4 | **decidido** |
| D40 | Resultado desatualizado | `azfem status` compara a entrada com `/run/input`, byte a byte | M4 | **decidido** |
| D41 | Comandos `run`, `export` e `status` | caminhos explícitos; `run` sai com 3 sem convergência | M4 | **decidido** |
| D42 | Versão do programa no resultado | a de `project()`, sem o commit do Git | M4 | **decidido** |
| D43 | HDF5 | 2.3.0, só a API C, sem compressão, em memória | M4 | **decidido** |
| D44 | Exportação VTU | XML em texto, por código próprio | M4 | **decidido** |
| D45 | Conferência com o ParaView | VTK 9.7.2 do PyPI na CI e conferência manual | M4 | **decidido** |
| D46 | Dependências só em release | triplets próprios com `VCPKG_BUILD_TYPE=release` | M4 | **decidido** |
| D47 | Avisos de licença nos binários | no pedido de publicação da v0.1 | release da v0.1 | **decidido** |

### D1. Nome

**Decidido:** AZFEM, em definitivo. Substitui o provisório AZFEMM e encerra D11.

- **Significado:** elementos finitos (FEM) em A_z, a componente z do potencial vetor magnético, que é a incógnita do problema 2D.
- **Motivo da troca:** AZFEMM sugeria um parentesco inexistente com o programa FEMM.
- **Disponibilidade:** em 18/12/2026 não havia projeto com esse nome no GitHub, no PyPI nem no npm. Marcas no INPI não foram consultadas.

| Uso | Forma |
|---|---|
| Documentação e interface | AZFEM |
| Projeto CMake, namespace, executável e repositório | `azfem` |

O formato de arquivo **não contém o nome do programa**, nem no JSON, nem nos grupos do HDF5. Ele é aberto a outros programas (D2) e não deve parecer exclusivo deste.

### D2. Licenças

**Decidido:** modelo híbrido.

| Parte | Pasta | Licença |
|---|---|---|
| Núcleo, leitores, malhador, linha de comando e futuras interfaces | todo o repositório, salvo `format/` | GPL-3.0-or-later |
| Especificação, esquema JSON e exemplos | `format/` | MIT |
| SDK de leitura, quando existir (D12) | a definir | MIT |

- **Por que MIT, e não Apache 2.0:** o objetivo é que qualquer programa leia e escreva os arquivos. A Apache 2.0 é incompatível com a GPLv2, e a MIT é compatível com todas as versões.
- **Fronteira:** nada em `format/` pode ser copiado do código GPL nem depender dele. O caminho inverso é livre.
- Os leitores em C++ (`io_json` e `io_hdf5`) são GPL, porque fazem parte do programa.
- A GPL não impede uso comercial por terceiros. Ela obriga a distribuir o código-fonte junto.
- A FSF considera os termos da App Store da Apple incompatíveis com a GPL. Isso pesa em D10.

### D3. Escopo da v0.1

**Decidido:** magnetostática não linear, sem rotação.

| Opção | A favor | Contra |
|---|---|---|
| **Magnetostática não linear, sem rotação** | Prova formato e solver com pouco risco | Ainda não calcula torque em função da posição |
| Incluir rotação e torque | Mais próximo de máquinas reais | Exige banda móvel e periodicidade antes de o solver estar validado |

### D4. Dependências e como obtê-las

**Decidido:** lista da seção 3.4, via vcpkg em modo manifesto. O Gmsh só entra no M2, depois de D7.

- Cada dependência entra no `vcpkg.json` no marco que a usa. No M0, só o Catch2.
- O vcpkg fica fora do repositório, em um clone próprio apontado pela variável `VCPKG_ROOT`, e não como submódulo.
- `builtin-baseline`: commit `27c5bb0a5135fc82649f2634cf0488342fd3b058` do vcpkg, de 18/12/2026, que traz o Catch2 3.16.1.

| Opção | A favor | Contra |
|---|---|---|
| **vcpkg (manifesto)** | Versões fixadas em um arquivo; tem Eigen, jsoncons, HDF5, Gmsh e Catch2 | Primeira compilação demorada |
| CMake FetchContent | Nada a instalar | HDF5 e Gmsh são pesados para compilar dessa forma |
| Pacotes do sistema | Rápido no Linux | Versões diferentes em cada máquina |

### D5. Tratamento de erros

**Decidido:** exceções tipadas.

| Opção | A favor | Contra |
|---|---|---|
| **Exceções tipadas** | Simples, já em C++20 | Precisam ser convertidas na fronteira com a web |
| `std::expected` | Erro explícito na assinatura | Exige C++23 |

Nas duas opções, **não convergir não é erro**: é um estado do resultado, com histórico preservado.

### D6. Unidades

**Decidido:** objeto com `value` e `unit`. As regras completas estão em `format/SPEC.md`.

| Opção | A favor | Contra |
|---|---|---|
| **`{ "value": 80, "unit": "mm" }`** | O esquema rejeita unidade errada; nada a interpretar | Mais verboso |
| `"80 mm"` | Agradável de ler | Cada consumidor precisa interpretar texto |
| Sempre SI, sem unidade | Mínimo | Erros silenciosos por fator de 1000 ou 10⁶ |

### D7. Malhador

**Decidido:** Gmsh 4.15.2, obtido por uma porta própria do vcpkg em `ports/gmsh/`, que compila só a biblioteca estática com o módulo de malha.

A porta oficial do vcpkg não serve, por dois motivos conferidos em 19/12/2026:

- compila o Gmsh com `ENABLE_MESH=OFF`, isto é, sem gerar malha;
- deixa ligado o `contrib/untangle`, que traz o HLBFGS ("para fins não comerciais") e o ICFS ("para uso interno em pesquisa"), códigos não livres e incompatíveis com a GPL.

A porta própria é escrita do zero, porque a oficial é MIT e o projeto não copia código de outros programas. Ela desliga todo módulo opcional, menos o Mesh, o Eigen (o malhador 2D inverte matrizes) e o tinyobjloader (MIT, que o Gmsh 4.15.2 inclui sempre). O Gmsh usa o mesmo Eigen 5.0.1 do `core`, para não haver duas versões do Eigen no mesmo executável.

- **Licença:** GPL-2.0-or-later, com exceção para Netgen, METIS, OpenCASCADE e ParaView, conferida no `LICENSE.txt` do código-fonte. É compatível com o GPL-3.0-or-later do programa.
- **Teste de viabilidade:** compilou no MinGW em 3,2 minutos e gerou a malha do exemplo e a de um disco feito de arcos.
- **CI:** continua sem cache (D15). Se a compilação do Gmsh levar uma tarefa da CI além de 20 minutos, a questão volta a Ericson.

| Opção | A favor | Contra |
|---|---|---|
| **Gmsh 4.15.2, porta própria** | Maduro, gera camadas estruturadas para o entreferro, GPL-2.0-or-later | Dependência grande; a porta é mantida pelo projeto |
| CGAL 6.2.1 (malhador 2D GPL-3.0-or-later, no vcpkg) | Já está no vcpkg | Só segmentos retos; puxa cerca de 30 pacotes do Boost, GMP e MPFR |
| Gmsh 5.0.0 | API JavaScript oficial, malha 2D mais rápida | Lançado em 18/12/2026; os binários oficiais são AGPLv3 |
| Triangle | Pequeno e rápido | A licença restringe distribuição comercial, o que conflita com a GPL |
| Malhador próprio | Sem dependência | Meses de trabalho fora do objetivo |

O Gmsh 5 só fica sob AGPL quando compilado com certos componentes opcionais. Compilado sem eles, continua GPL-2.0-or-later. Reavaliar a versão 5 quando a interface web começar.

### D8. Técnicas oferecidas na v0.1

**Decidido:** só o método não linear, com Newton como padrão.

"Técnica de resolução" reúne três escolhas independentes.

| Escolha | Opções usuais | Na v0.1 |
|---|---|---|
| Método não linear | Newton, ponto fixo | **as duas**, com Newton como padrão |
| Solver do sistema linear | direto, iterativo | só direto, sem opção no arquivo |
| Ordem do elemento | P1 (linear), P2 (quadrático) | só P1, sem opção no arquivo |

| Opção | A favor | Contra |
|---|---|---|
| **Só o método não linear** | Mínimo que atende a R5; em 2D o solver direto basta; P1 dá matrizes em forma fechada | P1 exige malha mais fina para a mesma precisão |
| Incluir solver iterativo | Comum nos programas da área | Ganho pequeno em 2D, mais um caminho para testar |
| Incluir P2 | Precisão bem maior por nó | Integração numérica, elementos curvos e o dobro dos testes |

As outras entram depois como campos opcionais, sem quebrar arquivos antigos.

### D9. Layout do HDF5

**Decidido:** VTKHDF no grupo `/VTKHDF`, com `Version` [1, 0] e `Type` "UnstructuredGrid", e o grupo próprio `/run`, que a norma deixa fora do seu escopo. A especificação completa fica em `format/RESULTS.md` (D39).

- `Version` [1, 0]: a malha não estruturada sem tempo não mudou desde a versão 1.0, e os leitores da 2.x leem a 1.0. Séries temporais vão exigir a 2.0.
- `/VTKHDF`: `Points` (m, com z = 0), `Connectivity`, `Offsets`, `Types` (5, o triângulo), `PointData/A` (Wb/m), `CellData/B` com três componentes (T, com B_z = 0) e `CellData/region`, o índice em `/run/region_names`.
- `/run`: `input` (a entrada, byte a byte), `effective_input` (a entrada com todos os padrões, em SI, escrita por `write_problem`), `residuals` (‖r‖/‖r₀‖ antes da primeira iteração e depois de cada uma) e `region_names`. Atributos: `format_version` ("1.0.0"), `software` (D42) e `status` ("converged" ou "not_converged").
- Cada campo com dimensão leva o atributo `unit`.
- Em relação ao rascunho da seção 6, saem `@input_sha256` (D40) e `@git_commit` (D42).

| Opção | A favor | Contra |
|---|---|---|
| **VTKHDF + grupo próprio `/run`** | O ParaView abre direto; serve a séries temporais | Segue a evolução de uma norma externa |
| Layout próprio | Liberdade total | Todo leitor precisa de conversor |

Com VTKHDF, a exportação VTU (R6) continua existindo, mas deixa de ser o único caminho para o ParaView.

### D10. Interface gráfica

| Opção | A favor | Contra |
|---|---|---|
| **Base web (TypeScript + WebAssembly)**, instalável como PWA e empacotável para desktop | Um código para três alvos (DRY) | Memória limitada pelo navegador |
| Qt para todos | Desempenho nativo | Web por Qt é pesada; móvel exige muito ajuste |
| Uma interface nativa por plataforma | Melhor integração | Três bases de código para um único desenvolvedor |

A PWA também evita depender da App Store.

### D13. Ímãs no formato de entrada

**Decidido:** remanência e permeabilidade de recuo no material, direção de magnetização na região.

```json
"materials": { "ndfeb": { "magnetic": { "type": "magnet", "remanence": { "value": 1.2, "unit": "T" }, "mu_r": 1.05 } } },
"regions": { "pole": { "outer": ["..."], "material": "ndfeb", "magnetization_direction": { "value": 90, "unit": "deg" } } }
```

- O ângulo é medido a partir de +x, no sentido anti-horário. As unidades de ângulo aceitas são `deg` e `rad`.
- A direção é obrigatória em região de material ímã e proibida nas demais.
- Uma só direção por região. A magnetização radial fica para quando uma máquina precisar dela.

| Opção | A favor | Contra |
|---|---|---|
| **Remanência no material, direção na região** | Um só material serve a todos os polos | A informação fica em dois lugares |
| Tudo no material | Descrição em um lugar só | Um material repetido por polo, como no EFCAD |

Entra como campo novo, portanto não trava o M1.

### D14. Ferramentas de compilação

**Decidido:** só ferramentas de código aberto.

| Uso | Ferramenta |
|---|---|
| Compiladores | GCC e Clang; no Windows, GCC do MinGW-w64 pelo MSYS2 |
| Configuração e compilação | CMake ≥ 3.28, com presets versão 8, e Ninja |
| Dependências | vcpkg (D4) |
| Formatação e análise estática | clang-format e clang-tidy 22 (D16) |

| Opção | A favor | Contra |
|---|---|---|
| **Só código aberto** | Qualquer pessoa reproduz o ambiente sem licença paga; coerente com a GPL | As triplets MinGW do vcpkg são mantidas pela comunidade, não pela Microsoft |
| Incluir o MSVC | Cobre o compilador mais usado no Windows | Ferramenta proprietária |

- No Windows, o vcpkg usa a triplet `x64-mingw-static`, para as bibliotecas e para as ferramentas de compilação.
- HDF5 e Gmsh nessa triplet são conferidos no marco que os trouxer.

### D15. Integração contínua

**Decidido:** GitHub Actions.

| Tarefa | Runner | O que faz |
|---|---|---|
| Linux | `ubuntu-26.04` | Compila e testa com GCC e com Clang |
| Windows | `windows-2025` | Compila e testa com o GCC do MinGW-w64, pelo MSYS2 do runner |
| Análise | `ubuntu-26.04` | clang-format, clang-tidy e identificadores SPDX |

- Os runners têm versão fixada no rótulo, nunca `latest`.
- Nenhuma action além de `actions/checkout`.
- O vcpkg é obtido no commit do `builtin-baseline` (D4), sem cache.

### D16. Avisos, estilo e análise estática

**Decidido:**

| Item | Regra |
|---|---|
| Avisos | `-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow`, tratados como erro por `CMAKE_COMPILE_WARNING_AS_ERROR` |
| Linguagem | C++20 sem extensões de compilador (`CMAKE_CXX_EXTENSIONS OFF`) |
| Formatação | clang-format 22, base LLVM, recuo de 4, linhas de até 100 colunas, `PointerAlignment: Left` |
| Análise estática | clang-tidy 22, rodando sobre a compilação do preset `tidy` com o compilador do ambiente, com os grupos `bugprone`, `cppcoreguidelines`, `misc`, `modernize`, `performance` e `readability`, exceto tipo de retorno no fim e números mágicos; nomes conforme o `CLAUDE.md`, com enumeradores em `snake_case` |
| SPDX | Em `.cpp`, `.hpp`, arquivos do CMake, YAML, scripts de shell e arquivos de configuração; conferido na CI |
| Arquivos | Extensões `.hpp` e `.cpp`; fim de linha LF em todo o repositório |

O preset `tidy` não fixa o Clang como compilador. No Windows, o Clang do MinGW não liga com as bibliotecas estáticas que o vcpkg compila com o GCC (Catch2 e jsoncons instanciam os mesmos templates de `std::regex`). O clang-tidy analisa do mesmo jeito sobre a compilação com GCC, e o Clang continua conferido na CI do Linux.

### D17. Titular dos direitos autorais

**Decidido:** Ericson Norberto, na linha de copyright de `format/LICENSE` (MIT). Os arquivos-fonte levam só o identificador SPDX.

### D18. Texto do formato sob MIT

**Decidido:** o texto da seção 5 deste documento e o exemplo da 5.2 passam para `format/SPEC.md` e `format/examples/`, sob MIT, com autorização de Ericson, único autor. A especificação é escrita em português e não cita o programa (D1).

### D19. Campos do formato 1.0

**Decidido:** obrigatoriedade e limites de cada campo como em `format/SPEC.md`. Em resumo:

- `metadata` é opcional e só aceita `title` e `description`, textos.
- `physics`, `depth` e `mesh.size` são obrigatórios; `holes` e `source` são opcionais.
- Na versão 1.0, `physics` só aceita `magnetic`, `static` e `planar`; curvas só `segment`; fontes só `current_density`; condições só `dirichlet`.
- Identificadores seguem `^[A-Za-z][A-Za-z0-9_-]*$`, porque servem depois como nomes na malha e no HDF5 e deixam os caminhos dos erros legíveis.
- Curva B-H: `b` e `h` com o mesmo tamanho, pelo menos 2 pontos, o primeiro em (0, 0) escrito no arquivo, os dois estritamente crescentes. Um (0, 0) implícito seria convenção oculta.
- `solver` é opcional; `tolerance` > 0 e `max_iterations` ≥ 1.

### D20. Versão do formato

**Decidido:** o programa aceita `1.0.x`. A versão é conferida antes do esquema, para que um arquivo mais novo receba uma mensagem clara, e não uma lista de campos desconhecidos.

A 1.0.0 só fica congelada na publicação da v0.1. Até lá, os marcos M2 a M4 podem acrescentar campos a ela sem mudar a versão, como arcos para o caso 2 da seção 7 e ímãs (D13).

### D21. Regras geométricas

**Decidido:** regras que tornam simples e confiável conferir que as regiões não se sobrepõem:

1. As curvas de um laço vêm em sequência, cada uma em qualquer sentido, sem repetição, e o laço fecha.
2. Duas curvas só se tocam num ponto de extremidade em comum, pelo identificador.
3. Cada furo fica dentro do laço externo da sua região.
4. O início e o fim de um segmento são pontos diferentes.
5. Cada curva tem no máximo uma condição de contorno.

Com a regra 2, toda face do desenho encosta em algum segmento. Por isso basta testar dois pontos por segmento, um pouco à esquerda e um pouco à direita do meio: cada um deles pode estar dentro de no máximo uma região.

**Tolerância geométrica:** 1e-9 vezes a diagonal da caixa que envolve todos os pontos. Fica cerca de 10⁶ vezes acima do erro de arredondamento das contas em `double` e muito abaixo de qualquer detalhe real: 1 nm numa máquina de 1 m.

### D22. Erros de entrada

**Decidido:** um único tipo de exceção, `InvalidInput`, que carrega a lista de pares {caminho, mensagem}. A leitura passa por quatro etapas, em ordem: sintaxe JSON, versão, esquema e significado. Relatam-se todos os erros da primeira etapa que falhar, porque a etapa de significado precisa de uma estrutura válida.

- As mensagens produzidas pelo jsoncons, ou seja, os erros de esquema e o detalhe dos erros de sintaxe, ficam em inglês, por escolha de Ericson. As demais ficam em português.
- Dentro da etapa de significado, as regras geométricas só rodam quando referências e laços estão corretos, para evitar erros em cascata.

### D23. Ida e volta

**Decidido:** o `Problem` fica em SI, e o escritor grava em SI, na ordem do esquema, com identificadores em ordem alfabética e o bloco `solver` sempre presente.

"Regravado sem perda" significa que a segunda ida e volta produz texto idêntico, o que evita comparar ponto flutuante com `==`. Os valores convertidos conferem com o esperado dentro da tolerância relativa de 1e-15: uma conversão é uma multiplicação ou divisão, com erro de no máximo 1 ulp, cerca de 1,1e-16.

### D24. Comando `validate`

**Decidido:** `azfem validate <arquivo>`, sem biblioteca de argumentos.

| Situação | Saída | Código |
|---|---|---|
| Arquivo válido | `válido`, na saída padrão | 0 |
| Arquivo inválido | um erro por linha, `caminho: mensagem`, na saída de erro | 1 |
| Uso errado ou arquivo ilegível | mensagem na saída de erro | 2 |

Os testes do executável ficam em `tests/cli/`, porque leem arquivos.

### D25. Validador externo na CI

**Decidido:** o pacote Python `jsonschema` 4.26.0, MIT, conferido no repositório oficial. Um passo da CI copia só `format/` para outra pasta e valida os exemplos pelo draft 2020-12. É dependência só da CI.

### D26. Chaves repetidas no JSON

**Decidido:** uma chave repetida no mesmo objeto é erro na etapa de sintaxe, com o caminho do objeto e a linha.

A RFC 8259 não define o que fazer nesse caso. O jsoncons fica com o primeiro valor e o Python com o último, sem aviso: um ponto repetido sumiria, e dois leitores entenderiam o mesmo arquivo de jeitos diferentes. A regra está na especificação, para que todo leitor recuse do mesmo modo.


### D27. Verificação do M2

**Decidido:**

- Os casos 1 e 2 da seção 7 usam malhas estruturadas geradas nos próprios testes, com refino exato (h, h/2, h/4 e h/8). No caso 2, os nós ficam exatamente sobre os círculos.
- Um teste ponta a ponta resolve o caso 1 a partir de um arquivo no formato, passando pelo Gmsh.
- As normas usam a quadratura de Dunavant de grau 5, com 7 pontos.
- A solução do caso 1 é somada como série simples, truncada com erro pelo menos 100 vezes menor que o da malha mais fina.

| Caso | Critério |
|---|---|
| 1, malhas estruturadas | Ordem em L2 de A ≥ 1,9 |
| 1, ponta a ponta pelo Gmsh | Ordem em L2 de A ≥ 1,8, com `mesh.size` = a/10, a/20 e a/40. A malha não estruturada oscila; o valor é medido antes de ser fixado e, se ficar abaixo, volta a Ericson. |
| 2, malhas estruturadas | Ordem ≥ 1,9 para A em L2, ≥ 0,9 para B em L2 e ≥ 1,9 para o erro relativo da energia |

### D28. Arcos no formato

**Decidido:** adiados até que uma geometria precise deles. O caso 2 usa malha estruturada (D27), e nada no M2 exige arcos no arquivo de entrada.

### D29. Valor de μ₀

**Decidido:** μ₀ = 1,25663706127 × 10⁻⁶ N/A², valor recomendado pelo CODATA 2022 (NIST). Desde a revisão do SI de 2019, μ₀ é medido; o valor difere de 4π × 10⁻⁷, usado pelo FEMM, em 5,5 × 10⁻¹⁰. Fica em um único cabeçalho de constantes do `core`.

### D30. Solver linear do M2

**Decidido:**

- `solve_magnetostatic` recebe só `Problem` e `Mesh`, porque as opções de solução já estão em `Problem` desde o M1 (seção 4.3).
- No M2, um material com curva B-H é recusado com exceção tipada. O M3 tira a restrição. Usar só a inclinação inicial da curva seria convenção oculta.

### D31. WebAssembly

**Decidido:** a compilação do `core` em WebAssembly sai do M2 e volta quando a versão web for necessária (D10). As restrições do `core` na seção 3.2 continuam valendo, para que esse caminho siga aberto.


### D32. Nó com condições de contorno diferentes

**Decidido:** quando duas entradas de `boundaries` fixam o mesmo nó, como no canto entre duas curvas, o solver aceita se os potenciais forem iguais e lança `SolveError` se diferirem.

- Iguais significa diferença de no máximo 10⁻¹² do maior valor absoluto. Os valores vêm do arquivo, e a conversão de unidade erra no máximo 1 ulp (cerca de 10⁻¹⁶); 10⁻¹² absorve isso e recusa qualquer diferença com sentido físico.
- Potenciais diferentes no mesmo canto exigiriam uma regra no formato e ficam para quando um caso real precisar.


### D33. Interpolação da curva B-H

**Decidido:** H(B) é interpolado pela cúbica monótona de Fritsch e Carlson (F. N. Fritsch e R. E. Carlson, "Monotone piecewise cubic interpolation", SIAM J. Numer. Anal. 17 (1980) 238–246). A derivada é contínua, o que preserva a convergência quadrática do Newton. Acima do último ponto, H cresce com a inclinação do vácuo, ν₀ (seção 4.2).

| Opção | A favor | Contra |
|---|---|---|
| **Fritsch e Carlson** | Monótona e com derivada contínua | Um pouco mais de código |
| Linear por partes | Simples | Derivada descontínua: o Newton oscila perto dos pontos da curva |

### D34. Programa de referência

**Decidido:** GetDP 4.0.0 (GPL-2.0-or-later, licença conferida no código-fonte, 16/11/2026), dos mesmos autores do Gmsh, no lugar do FEMM.

O FEMM 4.2 não serve: sua licença, a Aladdin Free Public License, não é livre; ele só roda no Windows; e embute o Triangle, que o projeto não pode usar.

- A referência é calculada uma vez e guardada em `tests/regression`, com programa, versão, malha e data. Os arquivos de entrada do GetDP ficam no repositório.
- O GetDP não entra na CI.
- Para comparar o solver, e não a escolha de interpolação, o GetDP recebe a curva B-H já interpolada pela D33, numa tabela densa.
- Pelo mesmo motivo, o GetDP resolve na malha do exemplo gerada pelo nosso malhador e exportada no formato MSH 2.2. Com malhas diferentes, a comparação mediria a discretização: no caso 4, a energia converge com ordem perto de 1, por causa dos cantos reentrantes do aço, e na malha de 2 mm o erro de discretização é de cerca de 3%. A referência guarda o número de nós e de triângulos, e o teste confere que a malha é a mesma.
- A malha e a tabela saem de um programa em `tests/regression`, compilado com o projeto e rodado à mão, que escreve só na saída padrão.

### D35. Geometria dos casos 4 e 4.4

**Decidido:** os dois usam o exemplo do formato (`format/examples/conductor_in_steel_box.json`): o caso 4 com os 5 A/mm² do exemplo, que saturam o aço, e o caso de saturação extrema da seção 4.4 com 1000 A/mm².

No teste de concordância entre os métodos, o ponto fixo roda com `max_iterations` de 2000, o mesmo limite da seção 4.4. O exemplo e o padrão de 200 não mudam. No caso 4, o ponto fixo precisa de 571 iterações e Newton de 11; a 1000 A/mm², 73 e 8. A lentidão vem do joelho da curva, onde ν diferencial chega a cerca de 25 vezes ν secante. Com os valores padrão, o ponto fixo termina o caso 4 como "não convergiu", com o histórico no resultado.

### D36. Verificação do M3

**Decidido:** dois casos novos na seção 7, com as ordens da D27 (≥ 1,9 para A em L2 e ≥ 0,9 para B em L2):

- **Caso 6:** o caso 2 com aço não linear no anel entre os condutores. Pela lei de Ampère, H não depende do material; B sai da curva, e A de uma integral em uma dimensão. Roda com os dois métodos.
- **Caso 7:** ímã cilíndrico com magnetização transversal e A = 0 na borda externa, com solução analítica da forma (C r + D/r) sin θ em cada camada.

### D37. Conferência da tangente

**Decidido:** a matriz tangente é comparada com diferenças centrais do resíduo, com passo de 10⁻⁶ relativo e tolerância relativa de 10⁻⁶. O erro esperado fica em torno de 10⁻¹⁰ (truncamento da ordem de 10⁻¹² e cancelamento da ordem de 10⁻¹⁰); um termo errado dá 10⁻² ou mais.

### D38. Energia com curva B-H

**Decidido:** W = profundidade × ∫ w(B) dA, com w(B) = ∫₀ᴮ H db calculada exatamente para a curva interpolada. Com ímãs, a energia é recusada no M3: a definição adequada, a coenergia, fica para quando houver torque.

### D39. Especificação dos resultados

**Decidido:** `format/RESULTS.md`, sob MIT, como a entrada em `format/SPEC.md` (D18). O formato de resultados tem versão própria, em `/run@format_version`, independente da versão da entrada, e segue as mesmas regras de evolução. A seção 6 passa a apontar para lá.

### D40. Resultado desatualizado

**Decidido:** `azfem status <problema.json> <resultado.vtkhdf>` compara o arquivo de entrada com `/run/input`, byte a byte, e responde "atualizado" ou "desatualizado".

- A entrada já está guardada inteira no resultado. Um hash repetiria a informação e exigiria uma implementação de SHA-256.
- Uma mudança só de formatação também conta como desatualização, o que é conservador.

### D41. Comandos `run`, `export` e `status`

**Decidido:** caminhos explícitos, sem nomes derivados e sem biblioteca de argumentos, como na D24.

| Comando | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| `azfem run <problema.json> <resultado.vtkhdf>` | convergiu | entrada inválida | uso errado, arquivo ilegível ou não gravável | não convergiu |
| `azfem export <resultado.vtkhdf> <saida.vtu>` | exportado | não é um resultado válido | uso errado, arquivo ilegível ou não gravável | – |
| `azfem status <problema.json> <resultado.vtkhdf>` | atualizado | desatualizado | uso errado, arquivo ilegível ou resultado inválido | – |

- Sem convergência, o `run` grava o resultado mesmo assim, com o estado e o histórico (D5).
- Um problema que o solver recusa, como uma parte do domínio sem potencial imposto (D32), também é entrada inválida.
- O `run` informa na saída padrão quantas iterações fez.

### D42. Versão do programa no resultado

**Decidido:** a versão de `project(azfem VERSION ...)`, 0.1.0 na v0.1, gravada em `/run@software` como "azfem 0.1.0". Sem o commit do Git: lido na configuração do CMake, ele fica desatualizado entre compilações; lido a cada compilação, exige um passo a mais no build.

### D43. HDF5

**Decidido:** HDF5 2.3.0 do baseline (D4), sem os recursos padrão `zlib` e `szip`, porque a v0.1 não comprime, e só com a API C, sem `cpp` nem `hl`.

- Licença BSD-3-Clause, conferida no `LICENSE` da tag 2.3.0 do repositório oficial em 19/12/2026.
- Compilou no MinGW em 3,5 min, nas duas configurações.
- O `io_hdf5` grava e lê pelo driver `core`, sem arquivo de apoio, com `H5Fget_file_image` e `H5Pset_file_image`. Assim, recebe e devolve bytes (seção 3.2).
- O HDF5 imprime os próprios erros na saída de erro. O `io_hdf5` desliga essa impressão durante cada chamada e devolve os erros como exceção.

### D44. Exportação VTU

**Decidido:** XML `UnstructuredGrid` em texto, gerado por código próprio, sem dependência, com 17 algarismos significativos. Leva a malha, A, B e o índice da região.

### D45. Conferência com o ParaView

**Decidido:** na tarefa Linux g++ da CI, o `run` resolve o exemplo, o `export` gera o VTU, e um script com o VTK 9.7.2 do PyPI (BSD-3, o mesmo leitor do ParaView) abre os dois arquivos e confere contagens e campos. Ericson abre os dois no ParaView uma vez, e a captura entra no README.

### D46. Dependências só em release

**Decidido:** triplets próprios em `triplets/`, com as mesmas variáveis dos triplets do vcpkg e mais `VCPKG_BUILD_TYPE=release`. O vcpkg compila só a versão release das dependências, e o nosso código continua em Debug; com o GCC e o Clang, misturar as duas não muda a ABI.

- Motivo: a tarefa do Windows levou de 12,8 a 16,6 min no M3. Com o HDF5, que na CI do Windows deve levar uns 8 min, ela passaria do limite de 20 min da D7.
- Corta pela metade a compilação do Gmsh e do HDF5 e mantém a D15: sem cache e só com `actions/checkout`.

### D47. Avisos de licença nos binários

**Decidido:** a BSD-3 do HDF5, com o aviso do LLNL, exige reproduzir os avisos nos binários distribuídos. O M4 não publica binários sem pedido de Ericson, então o arquivo de avisos de terceiros entra junto com o pedido de publicação da v0.1.

---

## 3. Arquitetura

### 3.1 Fluxo

```
problema.json ──► Problem ──► Mesh ──► Solution ──► resultado.vtkhdf
               io_json   mesher_gmsh   core        io_hdf5 ──► .vtu
```

Cada etapa é uma função que recebe um valor e devolve outro. Os tipos `Problem`, `Mesh` e `Solution` são a fronteira entre módulos. Por isso, malhador e leitores **não precisam de interface abstrata**: trocar o malhador é escrever outra função que devolva `Mesh`.

### 3.2 Módulos

| Alvo CMake | Responsabilidade | Depende de |
|---|---|---|
| `core` | Modelo, elemento, montagem, solver, pós-cálculo | Eigen |
| `io_json` | JSON ↔ `Problem`, validação, migração | `core`, jsoncons |
| `mesher_gmsh` | `Problem` → `Mesh` | `core`, Gmsh |
| `io_hdf5` | `Solution` → VTKHDF e VTU | `core`, HDF5 |
| `cli` | Linha de comando; única camada que acessa arquivos e terminal | todos |

**Regra de dependência:** tudo aponta para `core`; `core` não conhece ninguém.

Para servir a web, móvel e desktop, o `core`:
- não lê arquivos, não escreve no terminal e não lê o relógio nem variáveis de ambiente;
- não guarda estado global mutável;
- não cria threads por conta própria.

`io_json` e `io_hdf5` trabalham com bytes em memória. Só a `cli` abre arquivos.

### 3.3 Estrutura do repositório

```
CLAUDE.md
LICENSE                      GPL-3.0-or-later
README.md
CMakeLists.txt  CMakePresets.json  vcpkg.json  vcpkg-configuration.json
.clang-format  .clang-tidy  .gitignore  .gitattributes
.github/workflows/ci.yml     CI (D15)
.github/scripts/             scripts da CI
docs/DESIGN.md  docs/logo.svg
ports/gmsh/                  porta própria do Gmsh (D7)
triplets/                    triplets do vcpkg só em release (D46)
format/                      tudo aqui sob MIT
  LICENSE
  SPEC.md
  problem.v1.schema.json
  examples/
src/core/{model,fem,solve,post}/
src/io_json/  src/mesher_gmsh/  src/io_hdf5/
apps/cli/
tests/{common,unit,cli,verification,regression}/
```

- Cada pasta só é criada no marco que precisar dela.
- Arquivos-fonte levam `SPDX-License-Identifier: GPL-3.0-or-later`. Os de `format/` usam `MIT` quando o tipo de arquivo aceita comentário; JSON não aceita e fica coberto por `format/LICENSE`.

### 3.4 Dependências

| Biblioteca | Uso | Licença | Versão no vcpkg em 18/12/2026 |
|---|---|---|---|
| Eigen | Álgebra linear esparsa | MPL-2.0 | 5.0.1 |
| jsoncons | JSON e JSON Schema 2020-12 | BSL-1.0 | 1.9.0 |
| HDF5 | Resultados, só a API C e sem compressão (D43) | BSD-3-Clause | 2.3.0 |
| Gmsh | Malha | GPL-2.0-or-later, com exceção para Netgen, METIS, OpenCASCADE e ParaView | 4.15.2, por porta própria (D7) |
| Catch2 | Testes | BSL-1.0; os scripts CMake de descoberta de testes são BSD-3-Clause | 3.16.1 |
| jsonschema (Python) | Validador externo de `format/`, só na CI (D25) | MIT | 4.26.0, no PyPI |

A escolha foi jsoncons, e não nlohmann/json, porque o validador usual deste para no draft 7 do JSON Schema.

---

## 4. Solver

### 4.1 Uma equação para todas as físicas

As formulações do manual (equações 9, 11, 13, 17, 19, 22 e 27) são casos de uma só:

$$-\nabla\cdot(\kappa\,\nabla u) + c\,\frac{\partial u}{\partial t} = f$$

| Física | u | κ | c | f |
|---|---|---|---|---|
| Magnética, potencial vetor | A | ν(B²) | σ | J |
| Eletrostática | V | ε | – | – |
| Condução elétrica | V | σ | – | – |
| Térmica | T | λ(T) | capacidade térmica volumétrica | q |

A v0.1 implementa apenas a primeira linha, estática. A tabela orienta os nomes e a organização do código, mas **não autoriza** implementar as outras antes do marco delas.

### 4.2 Formulação magnetostática

Com B = (∂A/∂y, −∂A/∂x) e H = ν(B²)(B − B_r), o resíduo do nó *i* é:

$$r_i = \int J N_i + \int \nu\left(B_{rx}\frac{\partial N_i}{\partial y} - B_{ry}\frac{\partial N_i}{\partial x}\right) - \int \nu\,\nabla A\cdot\nabla N_i$$

Os dois métodos resolvem **K d = r** e atualizam **A ← A + α d**. Só muda a matriz K. Em meios sem ímã:

- **Secante** (ponto fixo): $K_{ij} = \int \nu\,\nabla N_i\cdot\nabla N_j$
- **Tangente** (Newton): secante $+\ 2\int \frac{d\nu}{d(B^2)}(\nabla A\cdot\nabla N_i)(\nabla A\cdot\nabla N_j)$

Ímãs entram com permeabilidade de recuo constante, de modo que a tangente coincide com a secante neles.

**Busca linear:** com φ′(α) = −d·r(A + αd), começa em α = 1 e divide por dois enquanto φ′(α) > ½|φ′(0)|, com no máximo 12 divisões. Vale para os dois métodos e é interna: não aparece no arquivo de entrada.

**Convergência:** ‖r‖/‖r₀‖ < tolerância, com r₀ calculado para A = 0. O EFCAD usa outro critério, o erro relativo nodal abaixo de 0,001, portanto as tolerâncias não são equivalentes.

**Curva B-H:** interpolação monótona de H(B). Além do último ponto, inclinação ν₀. Uma curva não monótona é rejeitada na validação, porque quebra a garantia de solução única.

**Elemento:** triângulo P1. O gradiente é constante em cada elemento, portanto B e ν também são, e as integrais têm forma fechada, sem integração numérica.

### 4.3 Organização do código

Um único laço atende aos dois métodos:

```cpp
enum class NonlinearMethod { newton, fixed_point };

struct SolverOptions {
    NonlinearMethod nonlinear_method = NonlinearMethod::newton;
    double tolerance = 1e-8;
    int max_iterations = 200;
};

[[nodiscard]] Solution solve_magnetostatic(const Problem& problem, const Mesh& mesh);
```

As opções vêm de `problem.solver` (D30).

- O método escolhe entre a matriz tangente e a secante na montagem. O resto do laço é comum.
- Sem classe abstrata, sem registro e sem template. Um terceiro método significa mais um valor no `enum` e mais um ramo onde a matriz é montada. Se surgir um método que não caiba nesse laço, a estrutura será rediscutida.
- Os valores padrão pertencem ao esquema JSON. Um teste confere que os de `SolverOptions` são iguais.

### 4.4 Evidência do teste preliminar

Um rascunho descartável em C++20 exercitou essa organização. O caso é sintético: moldura de aço com bobina, 800 triângulos P1, tolerância 1e-8. Os números são iterações até convergir.

| J (A/mm²) | Newton + busca linear | Ponto fixo + busca linear | Newton, passo cheio | Ponto fixo, passo cheio |
|---|---|---|---|---|
| 40 | 3 | 6 | 3 | 6 |
| 100 | 10 | 47 | 10 | falhou |
| 300 | 10 | 98 | 35 | falhou |
| 1000 | 9 | 43 | falhou | falhou |

- "Falhou" significa não atingir a tolerância em 60 iterações (Newton) ou 2000 (ponto fixo).
- A busca linear é o que garante a convergência aqui. Por isso ela é interna e sempre ativa.
- As correntes altas são irreais de propósito, para forçar a saturação.
- Os dois métodos chegaram à mesma solução, com diferença relativa de até 9e-7.
- A matriz tangente conferiu com diferenças finitas (erro relativo de 3e-10).
- No caso linear com solução conhecida, a ordem de convergência em L2 foi 2,00, como prevê a teoria.

É um caso só. O marco M3 repete a comparação em casos realistas.

---

## 5. Formato de entrada

Transferida para `format/` no M1 (D18). A especificação está em [`format/SPEC.md`](../format/SPEC.md), a estrutura em [`format/problem.v1.schema.json`](../format/problem.v1.schema.json) e o exemplo em [`format/examples/`](../format/examples/). As decisões que a moldaram são D6 e D18 a D24.

---

## 6. Formato de resultados

Esta seção é o rascunho. No M4 ela é transferida para `format/`, como a seção 5 foi no M1.

Um arquivo `.vtkhdf` por execução.

```
/VTKHDF              malha e campos, conforme a norma VTKHDF
  Points, Connectivity, Offsets, Types
  PointData/A
  CellData/B, CellData/region
/run                 grupo próprio, ignorado pelo ParaView
  input              JSON original, byte a byte
  effective_input    JSON com todos os padrões preenchidos
  residuals          histórico de convergência
  @input_sha256  @software_version  @git_commit  @status
```

- O hash acusa resultado desatualizado em relação à entrada.
- `effective_input` garante reprodução mesmo se um valor padrão mudar no futuro.
- Em P1, B é constante em cada elemento, portanto guardá-lo por célula não perde nada.

Testei arquivos com esse arranjo no leitor do VTK 9.7.2, com o grupo extra presente. Ele abriu A e B e exportou VTU. O mesmo leitor também aceitou uma série de três passos de tempo, útil para o futuro.

---

## 7. Verificação e validação

| Nível | Pergunta | Como |
|---|---|---|
| Unidade | A peça funciona? | Catch2, sem arquivos nem rede |
| Verificação | Resolvemos certo a equação? | Soluções analíticas e ordem de convergência |
| Validação | O resultado bate com outro programa? | GetDP (D34), com arquivos de referência guardados |
| Regressão | Algo mudou sem querer? | Grandezas globais de casos fixos |

**Casos previstos**
1. Barra quadrada com J uniforme e A = 0 no contorno, com solução em série: ordem em L2 ≥ 1,9.
2. Condutor cilíndrico com retorno coaxial: A, B e energia analíticos.
3. Núcleo com entreferro: comparação com circuito magnético, só como ordem de grandeza.
4. Núcleo saturado: comparação da energia com o GetDP na mesma malha e com a mesma curva B-H (D34, D35).
5. Para rotação e correntes induzidas, no futuro: problema 30 do TEAM Workshop, motor de indução com solução analítica.
6. Caso 2 com aço não linear no anel entre os condutores: A e B analíticos (D36).
7. Ímã cilíndrico com magnetização transversal: A e B analíticos (D36).

Todo número de referência registra origem, versão do programa e data. Nunca se ajusta uma tolerância para um teste passar sem consulta.

### Cuidados com o manual do EFCAD
- A constante de Stefan-Boltzmann está impressa como 5,669×10⁸; o correto é 10⁻⁸ (p. 72).
- Falta o fator `c` no último termo da equação térmica discretizada (p. 73).
- Coeficientes de perdas aparecem em W/kg (p. 39) e J/kg (p. 53), e a densidade de perdas em W/m³ (p. 74). É preciso deduzir as unidades antes de usar.

---

## 8. Marcos

Um marco só começa com o anterior aceito por Ericson. Antes de começar, as decisões que ele trava precisam estar fechadas.

### M0. Fundação
Repositório, licenças, CMake com presets, vcpkg, Catch2, formatação, análise estática e CI.
- [x] Compila sem avisos com GCC e Clang no Linux e com GCC (MinGW-w64) no Windows
- [x] Um teste trivial roda na CI
- [x] README explica como compilar em uma máquina limpa e o modelo de licenças
- [x] `LICENSE` (GPL) e `format/LICENSE` (MIT) presentes; arquivos-fonte com SPDX

### M1. Formato de entrada
Esquema, especificação em `format/SPEC.md`, leitura, validação em duas etapas e comando `validate`.
- [x] O exemplo de `format/examples/` é lido e regravado sem perda
- [x] Cada regra de unidades, evolução e validação de `format/SPEC.md` tem teste positivo e negativo, exceto a migração, que só existe quando houver uma segunda versão maior
- [x] Todos os erros de um arquivo são relatados juntos, com caminho
- [x] `format/` pode ser copiada sozinha e usada por um validador externo

### M2. Magnetostática linear
Malha pelo Gmsh, elemento P1, montagem e solver direto.
- [x] Casos 1 e 2 da seção 7 aprovados, com os critérios da D27

### M3. Magnetostática não linear
Curva B-H, ímãs, Newton e ponto fixo com busca linear.
- [x] Os dois métodos chegam à mesma solução, com diferença relativa abaixo de 1e-5 e tolerância 1e-8
- [x] A matriz tangente confere com diferenças finitas do resíduo
- [x] O caso de saturação extrema da seção 4.4 (1000 A/mm²) converge com os dois métodos
- [x] Caso 4 com diferença de energia abaixo de 1% em relação ao GetDP (D34)
- [x] Casos 6 e 7 da seção 7 com as ordens da D36

### M4. Resultados: v0.1
HDF5, VTU e comandos `run` e `export`.
- [ ] Um arquivo sem o bloco `solver` roda e produz resultado
- [ ] O ParaView abre o `.vtkhdf` e o `.vtu`
- [ ] Resultado desatualizado é detectado
- [ ] O histórico de convergência está no resultado

### Depois da v0.1
Uma funcionalidade por vez, em ordem a decidir no fim do M4: SDK de leitura; elemento P2; solver linear iterativo; relatório de comparação entre métodos; periodicidade, rotação e torque; bindings Python; interface web; regime harmônico e transitório; circuito elétrico; gaiola; perdas no ferro; térmica.

---

## 9. Riscos

| Risco | Resposta |
|---|---|
| Abstração antes da hora | Regras da seção 1.2; interface abstrata nova só com consulta |
| Escopo grande para um desenvolvedor | v0.1 pequena, útil e publicada antes do resto |
| HDF5 ou Gmsh difíceis de levar à web | Ficam fora do `core`, que segue as restrições da seção 3.2; a compilação em WebAssembly volta à CI com a versão web (D31) |
| Código GPL vazar para `format/` | Fronteira definida em D2, conferida em cada mudança na pasta |
| Contaminação de licença | Nenhum código copiado de EFCAD, FEMM ou outros; toda dependência nova passa por consulta |

---

## 10. Registro de decisões

Ao decidir um item da seção 2, mudar o estado dele para "decidido" e acrescentar uma linha aqui.

| Data | # | Decisão | Motivo |
|---|---|---|---|
| 18/12/2026 | R5 | O solver é padrão e o usuário escolhe a técnica numérica entre opções prontas. Deixa de ser "totalmente configurável" e extensível por terceiros | Correção de Ericson: começar pequeno e crescer aos poucos (YAGNI) |
| 18/12/2026 | D1 | AZFEMM, provisório | Destrava o M0; nome definitivo em D11 |
| 18/12/2026 | D2 | GPL-3.0-or-later no programa, MIT em `format/` | Programa sempre livre; formato sem barreira para outros softwares |
| 18/12/2026 | D3 | Magnetostática não linear, sem rotação | Começar pequeno |
| 18/12/2026 | D4 | Eigen, jsoncons, HDF5, Gmsh e Catch2, via vcpkg | Versões fixadas em um arquivo |
| 18/12/2026 | D5 | Exceções tipadas | Simplicidade, sem exigir C++23 |
| 18/12/2026 | D8 | Só o método não linear é opção | Começar pequeno |
| 18/12/2026 | D12 | SDK depois da v0.1 | JSON e HDF5 já são lidos por bibliotecas comuns |
| 18/12/2026 | D1, D11 | AZFEM, nome definitivo | Remete a A_z, a incógnita do solver, e evita confusão com o FEMM |
| 18/12/2026 | D6 | `{ "value": 80, "unit": "mm" }` | O esquema recusa unidade errada e nenhum programa precisa interpretar texto |
| 19/12/2026 | D14 | Só ferramentas de código aberto: GCC e Clang, MinGW-w64 no Windows, CMake ≥ 3.28 com presets v8 e Ninja. O MSVC sai do critério do M0 | Preferência de Ericson por ferramentas livres |
| 19/12/2026 | D15 | CI no GitHub Actions, com ubuntu-26.04 (GCC e Clang) e windows-2025 (MinGW-w64), só `actions/checkout` e sem cache | Os dois sistemas conferidos a cada envio, só com ferramentas livres |
| 19/12/2026 | D16 | Avisos como erro, clang-format e clang-tidy 22, SPDX conferido na CI, LF | Regras verificáveis desde o primeiro arquivo |
| 19/12/2026 | D17 | Ericson Norberto como titular em `format/LICENSE` | Autor único do projeto |
| 19/12/2026 | D4 | vcpkg por `VCPKG_ROOT`, com baseline 27c5bb0; cada dependência entra no marco que a usa | Nada de submódulo pesado; só o que o marco precisa (YAGNI) |
| 19/12/2026 | M0 | Teste trivial `STATIC_REQUIRE(__cplusplus >= 202002L)`. DESIGN.md no primeiro commit do `main`; o resto do M0 no branch `m0` | Teste mínimo que prova compilador, Catch2 e CI |
| 19/12/2026 | 3.2–3.4 | Relógio fora do `core`; arquivos de configuração na estrutura; licença do Catch2 corrigida | Completar as regras do `core` e a estrutura, e alinhar a licença do Catch2 ao repositório oficial |
| 19/12/2026 | Riscos | Sai o risco de titularidade institucional | O projeto é pessoal, sem vínculo com instituição |
| 19/12/2026 | M0 | Encerrado por Ericson, com os quatro critérios cumpridos e a CI verde no `main` | Aceite do marco |
| 19/12/2026 | D18 | Seção 5 e exemplo passam para `format/`, sob MIT | Autorização do único autor; o DESIGN já previa a mudança |
| 19/12/2026 | D19 | Campos, identificadores e curva B-H do formato 1.0 | Nenhuma convenção oculta; nomes reaproveitáveis na malha e no HDF5 |
| 19/12/2026 | D20 | Aceita 1.0.x; 1.0.0 congelada na v0.1 | Mensagem clara para arquivo mais novo; sem versões que ninguém usou |
| 19/12/2026 | D21 | Regras geométricas e tolerância de 1e-9 da diagonal | Conferência de sobreposição simples e confiável |
| 19/12/2026 | D22 | `InvalidInput` com todos os erros da primeira etapa; mensagens do jsoncons em inglês | Escolha de Ericson para as mensagens; sem erros em cascata |
| 19/12/2026 | D23 | Ida e volta em SI, com texto idêntico na segunda volta | Tudo em SI; nada de `==` em ponto flutuante |
| 19/12/2026 | D24 | `azfem validate <arquivo>`, códigos 0, 1 e 2 | Interface mínima, sem dependência |
| 19/12/2026 | D25 | `jsonschema` do Python como validador externo na CI | Prova que `format/` funciona sozinha |
| 19/12/2026 | D26 | Chave repetida no mesmo objeto é erro de sintaxe | Nunca ignorar em silêncio; todos os leitores concordam |
| 19/12/2026 | SPEC | Curva do contorno sem condição segue a condição natural ν ∂A/∂n = 0 | Consequência da formulação da seção 4.2, sem termo de contorno; confirmada por Ericson |
| 19/12/2026 | M1 | Encerrado por Ericson, com os quatro critérios cumpridos e a CI verde no branch `m1` | Aceite do marco |
| 19/12/2026 | D7 | Gmsh 4.15.2 por porta própria, só a biblioteca com o módulo de malha; sem módulos não livres | A porta oficial não gera malha e embute código não livre |
| 19/12/2026 | D15 | A CI segue sem cache com o Gmsh; acima de 20 minutos por tarefa, a questão volta a Ericson | Medir antes de complicar |
| 19/12/2026 | D27 | Casos 1 e 2 com malhas estruturadas nos testes, um ponta a ponta pelo Gmsh e critérios de ordem | Refino exato e geometria exata no caso 2 |
| 19/12/2026 | D28 | Arcos no formato adiados | Nada no M2 precisa deles (YAGNI) |
| 19/12/2026 | D29 | μ₀ do CODATA 2022 | Valor SI vigente |
| 19/12/2026 | D30 | Solver do M2 recusa curva B-H e recebe `Problem` e `Mesh` | Sem convenção oculta; opções em um lugar só |
| 19/12/2026 | D31 | WebAssembly adiado até a versão web; critério sai do M2 | Decisão de Ericson |
| 19/12/2026 | D32 | Nó de condições diferentes aceito com potenciais iguais; erro se diferirem | Cobre o contorno dividido em grupos com o mesmo potencial, sem regra nova no formato |
| 19/12/2026 | M2 | Encerrado por Ericson, com os casos 1 e 2 aprovados e a CI verde (tag `m2`) | Aceite do marco |
| 19/12/2026 | D13 | Remanência e recuo no material, direção na região, ângulo em `deg` ou `rad` | Um material serve a todos os polos |
| 19/12/2026 | D33 | Curva B-H pela cúbica monótona de Fritsch e Carlson | Derivada contínua para o Newton |
| 19/12/2026 | D34 | GetDP 4.0.0 no lugar do FEMM como programa de referência | O FEMM não é livre, só roda no Windows e embute o Triangle |
| 19/12/2026 | D35 | Casos 4 e 4.4 no exemplo do formato | Geometria já validada, sem arquivo novo |
| 19/12/2026 | D36 | Casos 6 e 7 com ordem de convergência | Toda formulação nova contra solução analítica |
| 19/12/2026 | D37 | Tangente contra diferenças centrais, passo e tolerância de 10⁻⁶ | Margem de 10⁴ sobre o erro esperado |
| 19/12/2026 | D38 | Energia exata para a curva interpolada; recusada com ímãs no M3 | Coenergia só quando houver torque |
| 19/12/2026 | D35 | Ponto fixo com até 2000 iterações no teste do caso 4; exemplo e padrão de 200 mantidos | Precisa de 571 iterações; mudar o padrão mudaria o formato |
| 19/12/2026 | D34 | GetDP na malha do exemplo, exportada em MSH 2.2 por um programa em `tests/regression` | Comparar o solver, e não a discretização, que erra 3% em 2 mm |
| 19/12/2026 | M3 | Encerrado por Ericson, com os cinco critérios cumpridos e a CI verde | Aceite do marco |
| 19/12/2026 | D9 | VTKHDF 1.0 em `/VTKHDF` e grupo `/run`, sem hash nem commit | O ParaView abre direto; a malha sem tempo não mudou desde a 1.0 |
| 19/12/2026 | D39 | Especificação dos resultados em `format/RESULTS.md`, sob MIT | Mesmo caminho da entrada (D18) |
| 19/12/2026 | D40 | `azfem status` compara a entrada com `/run/input`, byte a byte | A entrada já está no resultado; dispensa SHA-256 |
| 19/12/2026 | D41 | `run`, `export` e `status` com caminhos explícitos; `run` sai com 3 sem convergência | Sem convenção de nomes; scripts distinguem a não convergência |
| 19/12/2026 | D42 | Versão de `project()` no resultado, sem o commit do Git | O commit lido na configuração fica desatualizado |
| 19/12/2026 | D43 | HDF5 2.3.0, só a API C, sem zlib e szip, em memória | Mínimo para gravar e ler; `io_hdf5` só troca bytes |
| 19/12/2026 | D44 | VTU em XML texto, por código próprio | Sem dependência; legível |
| 19/12/2026 | D45 | Leitores do VTK 9.7.2 na CI e conferência manual no ParaView | Mesmo leitor do ParaView, automático |
| 19/12/2026 | D46 | Dependências só em release, por triplets próprios | Mantém a CI abaixo de 20 min sem cache |
| 19/12/2026 | D47 | Avisos de licença dos binários no pedido de publicação da v0.1 | O M4 não publica binários |
