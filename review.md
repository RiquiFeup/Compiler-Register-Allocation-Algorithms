# Review: Splitting Algorithm (T2.3) — Fluxo Completo

## Onde vai o ficheiro de output?

| Modo | Caminho do ficheiro |
|------|---------------------|
| **Interativo** (menu) | `allocation.txt` na pasta atual (definido por defeito em `Config::outputFile` em `DataTypes.h`) |
| **Batch** (`-b`) | 4.º argumento do CLI, ou `allocation.txt` por defeito |

O campo `outputFile` do `Config` nunca é lido do ficheiro de registos/config — é sempre o valor por defeito (`allocation.txt`) em modo interativo, ou o argumento passado ao executável em modo batch.

---

## Funções Envolvidas (Call Graph)

```
main() / menu.handleSplittingAllocation()
  └─ WebSplitting::allocateWithSplitting(webs, N, K)
        ├─ [loop s=0..K]
        │    ├─ InterferenceGraph(currentWebs)          ← constrói grafo de interferência
        │    ├─ ColorGraph::colorGraph(currentWebs, ig, N) ← tenta colorir
        │    │    ├─ simplification phase (empilha nós grau < N)
        │    │    └─ coloring phase (atribui registos do stack)
        │    │
        │    ├─ [se feasible] → devolve resultado ✓
        │    ├─ [se s==K]     → devolve infeasible ✗
        │    │
        │    └─ [senão: procura melhor split]
        │         ├─ findSplitBoundaries(w)    ← todas as linhas exceto a última
        │         ├─ isGapCut(w, cutLine)      ← é um corte num gap natural?
        │         ├─ simulateSplitScore(w, cutLine, ig, webs)
        │         │    └─ leftOnly + rightOnly - 2*both
        │         └─ executeSplit(webs, bestIdx, bestCut, splitsRecord)
        │              ├─ Web orig = webs[bestIdx]  (CÓPIA — não referência!)
        │              ├─ cria w1 (pontos ≤ cutLine) e w2 (pontos > cutLine)
        │              ├─ erase + push_back
        │              └─ reatribui IDs: webs[i].id = i
        │
        └─ devolve finalResult (com splits acumulados)

menu.writeOutput(finalResult, outputFile)
  └─ escreve "webs:" + "registers:" para o ficheiro (formato do enunciado)
```

---

## Exemplo Real: `ranges_c5.txt` com 1 registo, K=2

### Input

```
v1: 1+,2-
v2: 2+,3-
v3: 3+,4-
v4: 4+,5-
v5: 1,5+,6-
```
Config: `registers: 1`, `algorithm: splitting, 2`

---

### Fase 0 — Construção dos Webs (WebBuilder)

Cada live range → 1 web (não há overlapping aqui):

| Web  | Variável | lineSet   |
|------|----------|-----------|
| web0 | v1       | {1, 2}    |
| web1 | v2       | {2, 3}    |
| web2 | v3       | {3, 4}    |
| web3 | v4       | {4, 5}    |
| web4 | v5       | {1, 5, 6} |

---

### Fase 1 — Grafo de Interferência (InterferenceGraph)

Dois webs interferem se os seus `lineSet` têm pelo menos uma linha em comum (com a optimização def/last-use da Fig. 6):

```
web0 ── web1    (linha 2 em comum)
web0 ── web4    (linha 1 em comum)
web1 ── web2    (linha 3 em comum)
web2 ── web3    (linha 4 em comum)
web3 ── web4    (linha 5 em comum)
```

Graus: web0=2, web1=2, web2=2, web3=2, web4=2

---

### Iteração s=0 — Tentativa de Coloração (ColorGraph)

`ColorGraph::colorGraph` com N=1:
- **Simplification**: empilha nós com grau < 1 → nenhum tem grau 0 → todos são spill candidates
- **Coloring**: tenta atribuir registos. Todos com grau ≥ 1 → nenhum consegue registo → todos ficam com `reg=-2` (spilled)
- **Resultado**: `feasible = false`

Como `s(0) < K(2)`, o algoritmo procura o melhor split.

#### Cálculo de simulateSplitScore para cada candidato

`findSplitBoundaries` devolve todos os pontos do `lineSet` exceto o último:

| Web  | boundaries   |
|------|-------------|
| web0 | {1}         |
| web1 | {2}         |
| web2 | {3}         |
| web3 | {4}         |
| web4 | {1, 5}      |

`simulateSplitScore(w, cutLine)` = `leftOnly + rightOnly - 2*both`:

| Web  | cutLine | leftOnly | rightOnly | both | Score |
|------|---------|----------|-----------|------|-------|
| web0 | 1       | 1 (web4) | 1 (web1)  | 0    | **2** |
| web1 | 2       | 1 (web0) | 1 (web2)  | 0    | **2** |
| web2 | 3       | 1 (web1) | 1 (web3)  | 0    | **2** |
| web3 | 4       | 1 (web2) | 1 (web4)  | 0    | **2** |
| web4 | 1       | 1 (web0) | 1 (web3)  | 0    | **2** |
| web4 | 5       | 1 (web0) + 1(web3) | 0 | 0 | **2** |

Todos empatados em score=2! Aplica-se o **tie-breaking de 4 níveis**:

1. **Score**: todos iguais (2)
2. **Gap cut** (`isGapCut`): web4, cutLine=1 → `lineSet={1,5,6}`, próximo de 1 é 5, diff=4 > 1 → **GAP** ✓ (todos os outros têm diff=1)
3. web4/cutLine=1 é o único gap → **VENCEDOR**

```
→ executeSplit(webs, webIdx=4, cutLine=1)
```

#### executeSplit — web4 (v5) cortado na linha 1

```cpp
Web orig = currentWebs[4];  // CÓPIA (não referência — protege contra realloc)

// w1: pontos com linha ≤ 1
w1.variable = "v5_A"
w1.points   = {1}         // ponto sem marcador (linha intermédia)
w1.lineSet  = {1}

// w2: pontos com linha > 1
w2.variable = "v5_B"
w2.points   = {5+, 6-}
w2.lineSet  = {5, 6}

currentWebs.erase(webIdx=4)  // remove v5
currentWebs.push_back(w1)    // adiciona v5_A
currentWebs.push_back(w2)    // adiciona v5_B

// Reindexa TODOS os IDs para manter invariante webs[i].id == i
```

Regista o evento: `SplitEvent { "v5", originalId=4, cutLine=1 }`

---

### Iteração s=1 — Nova Tentativa de Coloração

Novos webs (6 total, reindexados):

| Web  | Variável | lineSet   |
|------|----------|-----------|
| web0 | v1       | {1, 2}    |
| web1 | v2       | {2, 3}    |
| web2 | v3       | {3, 4}    |
| web3 | v4       | {4, 5}    |
| web4 | v5_A     | {1}       |
| web5 | v5_B     | {5, 6}    |

Novo grafo:
```
web0 ── web1  (linha 2)
web0 ── web4  (linha 1)   ← v5_A tem só a linha 1
web1 ── web2  (linha 3)
web2 ── web3  (linha 4)
web3 ── web5  (linha 5)   ← v5_B tem linhas 5,6
```

Graus: web0=2, web1=2, web2=2, web3=2, web4=1, web5=1

**ColorGraph** com N=1: nenhum tem grau 0, todos spill → ainda **INFEASIBLE**.

Como `s(1) < K(2)`, procura novo split.

#### Cálculo do melhor split (iteração s=1)

| Web  | boundaries | Score | isGap? |
|------|-----------|-------|--------|
| web0 | {1}       | 2     | não    |
| web1 | {2}       | 2     | não    |
| web2 | {3}       | 2     | não    |
| web3 | {4}       | 2     | não    |
| web4 | {}        | —     | (não pode ser dividido — só 1 linha) |
| web5 | {5}       | 1     | não    |

Todos empatados em score=2, sem gaps. Tie-break nível 3 — **grau**:
todos têm grau 2 exceto web4/web5. Nível 4 — **menor ID**: web0 (ID=0) vem primeiro no loop.

```
→ executeSplit(webs, webIdx=0, cutLine=1)
```

#### executeSplit — web0 (v1) cortado na linha 1

```
w1: v1_A → pontos {1+}, lineSet {1}
w2: v1_B → pontos {2-}, lineSet {2}
```

Regista: `SplitEvent { "v1", originalId=0, cutLine=1 }`

---

### Iteração s=2 — Última Tentativa (s == K == 2)

7 webs no total: v1_A, v1_B, v2, v3, v4, v5_A, v5_B

ColorGraph → ainda INFEASIBLE (com N=1 e 7 webs interligados em cadeia).

Como `s == maxSplits` → **break**, devolve resultado infeasible.

---

### Output Final (ficheiro `allocation.txt`)

```
# Total number of webs followed by...
webs: 7
web0: 2+,3-
web1: 3+,4-
web2: 4+,5-
web3: 1
web4: 5+,6-
web5: 1+
web6: 2-
# Total number of registers used...
registers: 0
M: web0
M: web1
M: web2
M: web3
M: web4
M: web5
M: web6
```

> **Nota**: `registers: 0` e todos `M:` é o formato correto para infeasible (Figura 12 do enunciado). A secção `splits:` **não aparece** no ficheiro — fica apenas no terminal (stderr em batch, stdout no menu interativo).

---

### Output no Terminal (modo interativo)

```
  -- Allocation with Web Splitting (T2.3) --

  -- Splits performed --
  Split web4 (v5) at line 1 -> v5_A, v5_B
  Split web0 (v1) at line 1 -> v1_A, v1_B

  -- Allocation Result --
  ...
  [!] Allocation INFEASIBLE after 2 split(s).
```

---

## Rationale do simulateSplitScore

A fórmula `score = leftOnly + rightOnly - 2*both` mede o **ganho de arestas removidas do grafo** se cortarmos o web naquele ponto:

- **leftOnly**: vizinhos que só interferem com a metade esquerda → a aresta desaparece do web_direito ✓
- **rightOnly**: vizinhos que só interferem com a metade direita → a aresta desaparece do web_esquerdo ✓
- **both**: vizinhos que interferem com ambas as metades → **criamos 2 novas arestas** em vez de 1 (penalização de -2)

O objectivo é **maximizar** este score — escolher o corte que mais reduz o grau de interferência global.

---

## Tie-Breaking (4 Níveis)

Quando vários candidatos têm o mesmo score:

| Nível | Critério | Justificação |
|-------|----------|-------------|
| 1 | Maior `score` | Mais arestas eliminadas |
| 2 | Gap cut (`isGapCut`) | Corte "grátis" — o web já não usa aquela região de código, sem custo de spill adicional |
| 3 | Maior grau (`ig.getDegree`) | Prioriza o nó mais problemático do grafo |
| 4 | Menor `web.id` | Determinismo entre runs |
