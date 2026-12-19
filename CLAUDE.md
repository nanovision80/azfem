# CLAUDE.md

AZFEM: software livre de elementos finitos 2D para campos eletromagnéticos em máquinas elétricas. Núcleo em C++20, entrada em JSON, resultados em HDF5. Alvos futuros: web, móvel e desktop.

- **Estado atual:** M0 e M1 encerrados em 19/12/2026. Próximo marco: **M2**, travado por D7 (malhador), ainda pendente.
- **Projeto completo:** `docs/DESIGN.md`. Leia a seção pertinente antes de qualquer tarefa. Se este arquivo e o DESIGN divergirem, pare e aponte a divergência.
- O nome é **AZFEM** em textos e `azfem` no projeto CMake, no namespace, no executável e no repositório. Não o coloque no formato de arquivo, que é aberto a outros programas.

## Regra 0: nenhuma decisão sem consulta

Ao encontrar uma lacuna, ambiguidade ou escolha não coberta pelo DESIGN:
1. Pare.
2. Nomeie a lacuna.
3. Apresente alternativas com vantagens e desvantagens, e a sua recomendação.
4. Espere a resposta de Ericson.

Exigem consulta sempre:
- qualquer item "pendente" na seção 2 do DESIGN;
- dependência nova ou troca de versão maior;
- qualquer interface abstrata, sistema de registro ou plugin;
- mudança no formato de entrada ou de resultados;
- mudança de tolerância ou de valor de referência em teste;
- trabalho fora do marco atual.

Não exigem consulta: nomes locais, organização interna de uma função e correção de erro com causa clara.

Depois da resposta, registre a decisão nas seções 2 e 10 do DESIGN antes de programar.

## Fluxo de trabalho

1. Confirme o marco atual e se as decisões que o travam estão resolvidas (DESIGN, seções 2 e 8).
2. Apresente um plano curto: arquivos, testes e critérios de aceite atendidos. Espere aprovação.
3. Escreva primeiro o teste que falha, depois o código mínimo que o faz passar.
4. Rode a verificação completa.
5. Mostre os critérios de aceite com a evidência de cada um e pare. Só Ericson encerra um marco.

Ao encerrar um marco, atualize a linha "Estado atual" deste arquivo.

## Comandos

Exigem `VCPKG_ROOT` (aqui, `D:\Develop\vcpkg`). No Windows, só MinGW-w64 do MSYS2: rode no terminal MSYS2 MINGW64 ou ponha `C:\msys64\mingw64\bin` no início do PATH. O MSVC instalado não é usado.

```bash
cmake --preset dev            # configura
cmake --build --preset dev    # compila
ctest --preset dev            # todos os testes
ctest --preset dev -R <nome>  # um teste
cmake --preset tidy && cmake --build --preset tidy          # clang-tidy sobre a compilação
git ls-files '*.cpp' '*.hpp' | xargs clang-format --dry-run --Werror
```

Verificação completa: compilar sem avisos, passar em todos os testes, `clang-format` e `clang-tidy` limpos.

## Arquitetura

```
problema.json ─► Problem ─► Mesh ─► Solution ─► resultado.vtkhdf
              io_json  mesher_gmsh  core      io_hdf5
```

- Tudo depende de `core`. `core` depende só de Eigen.
- `core` não acessa arquivos, terminal, relógio, variáveis de ambiente nem threads, e não tem estado global mutável.
- `io_json` e `io_hdf5` trabalham com bytes em memória. Só `apps/cli` abre arquivos.
- A fronteira entre módulos são os valores `Problem`, `Mesh` e `Solution`. Não crie interface abstrata para malhador, leitor ou escritor.

## Princípios, em termos verificáveis

- **YAGNI:** implemente só o que o marco atual pede. Nada de parâmetro, opção, camada ou "gancho" para o futuro. Abstração só depois de existir a segunda implementação real, e com consulta.
- **KISS:** prefira função livre a classe, valor a ponteiro e tipo concreto a template. Hoje o projeto não precisa de nenhuma classe abstrata.
- **DRY:** cada regra tem um dono. A estrutura do JSON pertence ao esquema; os valores padrão, ao esquema; as constantes físicas, a um único cabeçalho. Duas ocorrências parecidas são toleráveis; na terceira, extraia.
- **Responsabilidade única:** se descrever a classe exige "e", divida.
- **Aberto/fechado:** o solver oferece uma lista fechada de técnicas, em um `enum`. Técnica nova é um valor novo e o ramo correspondente, sem alterar o comportamento das existentes.
- **Substituição e segregação:** só se aplicam quando houver interface abstrata. Nesse caso, poucos métodos, e a mesma bateria de testes para todas as implementações.
- **Inversão de dependência:** os módulos trocam valores (`Problem`, `Mesh`, `Solution`), e `core` não conhece os demais. Sem singleton.

Quando dois princípios se chocarem, vence o mais simples. Se a dúvida persistir, aplique a Regra 0.

## Código C++

- C++20. Nada de extensão de compilador nem de módulos.
- Identificadores em inglês. Comentários, documentação, mensagens ao usuário e commits em português do Brasil.
- `PascalCase` para tipos, `snake_case` para funções, variáveis e arquivos, sufixo `_` em membros privados.
- `const` por padrão, `[[nodiscard]]` em funções cujo retorno importa, `enum class`, RAII. Sem `new`/`delete` explícitos e sem conversões implícitas que percam precisão.
- Despacho virtual nunca dentro do laço de elementos ou de pontos de integração.
- Comentário explica o porquê. Toda fórmula cita a equação do DESIGN ou a referência bibliográfica.
- Não convergir é um estado do resultado, com histórico, e não um erro.

## Solver

- Roda sem nenhuma configuração: toda opção tem valor padrão.
- O usuário escolhe entre técnicas prontas e testadas (DESIGN, D8 e 4.3). Não ofereça opção que não passe pelos testes de verificação.
- A busca linear é interna e sempre ativa. Não a exponha no arquivo de entrada.

## Regras numéricas

- Internamente, tudo em SI. Unidades são convertidas uma única vez, em `io_json`.
- Nunca compare ponto flutuante com `==`. Use tolerância relativa e justifique o valor.
- Toda formulação nova vem com teste contra solução analítica ou manufaturada e com verificação da ordem de convergência.
- A matriz tangente é conferida por diferenças finitas do resíduo.
- Teste numérico que falha indica possível erro de formulação. Investigue a causa; não afrouxe a tolerância.
- O manual do EFCAD contém erros conhecidos (DESIGN, seção 7). Deduza antes de usar uma fórmula dele.

## Formato de entrada

- A fonte da verdade é `format/problem.v1.schema.json`. Esquema, leitor, exemplo e teste mudam no mesmo commit.
- Campo desconhecido é erro. Nunca ignore em silêncio.
- Nenhuma convenção oculta: nada de número mágico ou sinal com significado especial.
- Toda grandeza com dimensão leva unidade: `{ "value": 80, "unit": "mm" }`. Não existe unidade padrão. Regras e exceção das coordenadas: `format/SPEC.md`.
- As regras de evolução estão em `format/SPEC.md`.

## Testes

- `tests/unit`: rápidos, sem arquivo e sem rede.
- `tests/verification`: soluções analíticas e ordem de convergência.
- `tests/regression`: casos fixos, com origem, versão e data de cada valor de referência.
- Correção de erro começa por um teste que o reproduz.

## Git e licença

- Um commit por mudança lógica, com mensagem no imperativo, e todos os testes passando.
- Não faça push, tag nem release sem pedido explícito.
- Duas licenças (DESIGN, D2): `format/` é MIT; todo o resto é GPL-3.0-or-later. Todo arquivo-fonte começa com o identificador SPDX correspondente.
- Nada em `format/` pode ser copiado do código GPL nem depender dele. Se precisar, pare e consulte.
- Não copie código do EFCAD, do FEMM ou de outro programa, nem trechos de livros. Implemente a partir da formulação e cite a referência.
- Antes de propor uma dependência, verifique a licença no repositório oficial dela. Os metadados de gerenciadores de pacotes podem estar errados.
- O Triangle não pode ser usado: sua licença conflita com a GPL.
