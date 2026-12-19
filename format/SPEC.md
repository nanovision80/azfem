# Formato de entrada para problemas de campo eletromagnético 2D

- **Versão do formato:** 1.0.0, em rascunho até a primeira publicação. Até lá, a 1.0.0 ainda pode receber campos novos.
- **Licença:** MIT ([LICENSE](LICENSE)). Esta pasta pode ser copiada e usada sozinha.
- **Arquivos:** este texto, o esquema [`problem.v1.schema.json`](problem.v1.schema.json) (JSON Schema draft 2020-12) e exemplos válidos em [`examples/`](examples/).

O esquema é a fonte da verdade sobre a estrutura. Este texto explica o formato e lista as regras que um esquema não consegue expressar.

## 1. Por que JSON puro

JSON (RFC 8259) é lido nativamente por navegadores, Android, iOS e Python. JSON5 e JSONC aceitam comentários, mas exigem biblioteca em cada plataforma. Para anotações existe o campo `metadata`.

Do esquema saem a validação da estrutura, o autocompletar dos editores e, se necessário, tipos para outras linguagens.

## 2. Visão geral

O exemplo [`examples/conductor_in_steel_box.json`](examples/conductor_in_steel_box.json) descreve uma barra de cobre com corrente dentro de uma caixa de aço, com potencial nulo no contorno externo.

| Bloco | Obrigatório | Conteúdo |
|---|---|---|
| `format_version` | sim | Versão do formato, na forma `maior.menor.correção` |
| `metadata` | não | `title` e `description`, textos |
| `physics` | sim | Tipo de problema e profundidade |
| `geometry` | sim | Unidade de comprimento, pontos e curvas |
| `materials` | sim, ao menos 1 | Propriedades de cada material |
| `regions` | sim, ao menos 1 | Laços, material e fonte de cada região |
| `boundaries` | sim, ao menos 1 | Condições de contorno |
| `mesh` | sim | Tamanho típico dos elementos |
| `solver` | não | Técnica de solução; todo campo tem valor padrão |

## 3. Convenções

- **Objetos por identificador**, não por posição, para que as diferenças entre versões de um arquivo fiquem legíveis.
- **Variantes por `type`**: material, curva, fonte e condição. Acrescentar um tipo não altera os existentes.
- **Regiões por laços explícitos** (`outer` e `holes`). Quem lê o arquivo não adivinha regiões; uma interface ou um importador de desenho faz isso.
- **Um problema e uma técnica de solução por arquivo.** Para comparar técnicas, usam-se dois arquivos.
- **Sem expressões nem parâmetros.** Geometria paramétrica é gerada por quem escreve o JSON.
- **Nenhuma convenção oculta.** Nenhum número, nome ou sinal tem significado especial.

## 4. Identificadores

Pontos, curvas, materiais e regiões são chaves de objetos e seguem `^[A-Za-z][A-Za-z0-9_-]*$`: uma letra seguida de letras, algarismos, `_` ou `-`.

Cada coleção tem seus próprios nomes: um ponto e uma curva podem se chamar igual.

## 5. Problema físico

Na versão 1.0, `physics` só aceita `"type": "magnetic"`, `"regime": "static"` e `"symmetry": "planar"`: magnetostática em um plano, com o potencial vetor A na direção z como incógnita.

`depth` é a profundidade na direção z, maior que zero, usada para passar de grandezas por metro para grandezas da peça inteira.

## 6. Geometria

- `length_unit` é a unidade das coordenadas.
- `points` associa cada identificador a `[x, y]`.
- `curves` associa cada identificador a uma curva. Na versão 1.0 só existe `segment`, um segmento de reta entre `start` e `end`, que são pontos diferentes.

Um **laço** é uma lista de curvas em sequência: cada curva compartilha um ponto com a seguinte, e a última compartilha um ponto com a primeira. Cada curva pode ser percorrida em qualquer sentido e aparece uma única vez no laço.

Duas curvas só podem se tocar num ponto de extremidade em comum, isto é, no mesmo identificador de ponto. Curvas que se cruzam, se sobrepõem ou encostam uma na outra fora desses pontos são erro.

## 7. Materiais

Cada material tem o bloco `magnetic`, com uma das variantes:

| `type` | Campos | Regras |
|---|---|---|
| `linear` | `mu_r`, número puro | `mu_r` > 0 |
| `bh_curve` | `b` em T e `h` em A/m, cada um com `values` e `unit` | Ver abaixo |
| `magnet` | `remanence` em T, com `value` e `unit`; `mu_r`, número puro | remanência > 0 e `mu_r` > 0 |

A curva B-H:

- tem pelo menos 2 pontos, e `b` e `h` têm o mesmo número de valores;
- começa em (0, 0), escrito no arquivo;
- tem `b` e `h` estritamente crescentes.

Entre os pontos, a interpolação preserva a monotonicidade. Acima do último ponto, H cresce com a inclinação do vácuo, dH/dB = 1/μ₀.

O ímã tem permeabilidade de recuo constante: H = ν (B − B_r), com ν = 1/(μ₀ μ_r) e |B_r| igual à remanência. A direção de B_r fica na região (seção 8), de modo que um só material serve a todos os polos.

## 8. Regiões, fontes e condições de contorno

Cada região tem:

- `outer`: o laço externo;
- `holes`: opcional, a lista de laços dos furos, cada um dentro do laço externo;
- `material`: o identificador de um material;
- `source`: opcional. Na versão 1.0 só existe `current_density`, a densidade de corrente uniforme na direção z.
- `magnetization_direction`: obrigatório em região de material `magnet` e proibido nas demais. É o ângulo de B_r, medido a partir de +x no sentido anti-horário. Uma região tem uma só direção.

Regiões não se sobrepõem. Um furo sem região dentro dele fica fora do domínio.

`boundaries` é uma lista de condições, cada uma com as curvas (`curves`) e a condição (`condition`). Na versão 1.0 só existe `dirichlet`, que fixa o potencial vetor A em Wb/m. Cada curva tem no máximo uma condição.

No contorno do domínio, uma curva sem condição segue a condição natural da formulação: ν ∂A/∂n = 0, isto é, as linhas de campo cruzam o contorno perpendicularmente.

## 9. Unidades

Toda grandeza com dimensão traz o número e a unidade juntos. Há três formas:

| Caso | Forma | Exemplo |
|---|---|---|
| Um valor | `value` + `unit` | `{ "value": 80, "unit": "mm" }` |
| Uma curva | `values` + `unit` | `{ "values": [0, 0.8, 1.2], "unit": "T" }` |
| Fonte ou condição, que já é um objeto com `type` | As mesmas chaves, ao lado de `type` | `{ "type": "current_density", "value": 5, "unit": "A/mm2" }` |

- **Única exceção:** as coordenadas dos pontos usam a unidade de `geometry.length_unit`. Repetir a unidade em cada coordenada multiplicaria o tamanho do arquivo.
- **Números sem dimensão** são escritos puros: `mu_r`, `tolerance` e `max_iterations`.
- **`unit` é sempre obrigatória.** Não existe unidade padrão.
- A lista de unidades é fechada por grandeza:

| Grandeza | Unidades aceitas na versão 1.0 |
|---|---|
| Comprimento | `m`, `mm` |
| Densidade de corrente | `A/m2`, `A/mm2` |
| Indução magnética | `T` |
| Campo magnético | `A/m` |
| Potencial vetor | `Wb/m` |
| Ângulo | `deg`, `rad` |

Unidade nova é acréscimo compatível: exige versão menor do formato.

## 10. Técnica de solução

O bloco `solver` é opcional. Cada campo ausente assume o valor padrão, que também está no esquema (`default`).

| Campo | Valores | Padrão |
|---|---|---|
| `nonlinear_method` | `newton` ou `fixed_point` | `newton` |
| `tolerance` | Número > 0. O cálculo para quando ‖r‖/‖r₀‖ fica abaixo dele, com r₀ o resíduo para A = 0. | `1e-8` |
| `max_iterations` | Inteiro ≥ 1 | `200` |

## 11. Validação

Um arquivo é válido quando passa por quatro etapas, em ordem:

1. **Sintaxe:** é JSON conforme a RFC 8259, sem chave repetida no mesmo objeto. A RFC não define o que fazer com chaves repetidas, e leitores diferentes ficariam com valores diferentes.
2. **Versão:** `format_version` é uma versão que o leitor conhece. Esta especificação descreve a `1.0.x`. Conferir a versão antes do esquema dá a um arquivo mais novo uma mensagem clara, e não uma lista de campos desconhecidos.
3. **Estrutura:** o arquivo segue o esquema (tipos, campos obrigatórios, unidades e valores aceitos).
4. **Significado:** o arquivo segue as regras que o esquema não expressa:
   1. Toda referência existe: os pontos das curvas, as curvas dos laços e das condições e o material das regiões.
   2. Todo laço é uma sequência fechada, sem curva repetida (seção 6).
   3. O início e o fim de cada segmento são pontos diferentes, a uma distância maior que a tolerância.
   4. Duas curvas só se tocam num ponto de extremidade em comum (seção 6).
   5. Cada furo fica dentro do laço externo da sua região.
   6. As regiões não se sobrepõem.
   7. Em cada curva B-H, `b` e `h` têm o mesmo tamanho e são estritamente crescentes.
   8. Cada curva tem no máximo uma condição de contorno.
   9. Região de material `magnet` tem `magnetization_direction`, e só ela tem.

As regras 4 a 6 usam uma **tolerância geométrica** de 1e-9 vezes a diagonal da caixa que envolve todos os pontos: duas posições mais próximas que isso são consideradas a mesma.

O potencial fica fixado em ao menos um ponto porque o esquema exige ao menos uma condição de Dirichlet.

Um validador deve relatar de uma vez todos os erros da primeira etapa que falhar, cada um com o caminho do campo em JSON Pointer (RFC 6901), como `/regions/bar/material`.

## 12. Evolução

1. `format_version` segue o versionamento semântico, independente da versão de qualquer programa.
2. Versão menor só acrescenta campos opcionais. Remover um campo ou mudar seu significado exige versão maior.
3. Campo desconhecido é **erro**, nunca ignorado. Em cálculo científico, ignorar em silêncio produz resultado errado.
4. Arquivo mais novo que o leitor é recusado com mensagem clara.
5. A migração entre versões maiores é uma cadeia de funções puras, de uma versão para a seguinte. O arquivo original só muda por pedido explícito de quem o usa.
6. O exemplo de cada versão publicada é mantido como teste para sempre.
