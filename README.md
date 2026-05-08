# Compiler Register Allocation Algorithms

Ferramenta de linha de comandos para alocação de registos de compilador,
implementando grafos de interferência e algoritmos de coloração de grafos.

## Requisitos

- CMake ≥ 3.10
- Compilador C++17 (GCC via MinGW/MSYS2 no Windows, ou `g++` no Linux/macOS)

---

## Como compilar

O projeto usa **CMake**. Todos os comandos são executados na raiz do projeto.

### Primeira vez (configura + compila)

**Windows (PowerShell com MinGW):**
```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

**Linux / macOS / WSL:**
```bash
# Nota: No WSL, recomenda-se usar uma pasta diferente (ex: build-linux) 
# se também estiveres a compilar no Windows para evitar erros de cache.
cmake -S . -B build-linux
cmake --build build-linux
```

### Recompilar após alterações (não precisa reconfigurar)

```powershell
cmake --build build        # Windows
cmake --build build-linux  # WSL/Linux
```

### Limpar e reconfigurar do zero

```powershell
Remove-Item -Recurse -Force build   # Windows PowerShell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
```

---

## Como executar

**Windows:**
```powershell
.\build\main.exe
```

**WSL / Linux / macOS:**
```bash
./build-linux/main
```

Apresenta um menu onde podes carregar os ficheiros de *live-ranges* e de configuração
e escolher o algoritmo de alocação a executar.

### Modo batch (`-b`)

**Windows:**
```powershell
.\build\main.exe -b <ranges.txt> <registers.txt> [allocation.txt]
```

**WSL / Linux / macOS:**
```bash
./build-linux/main -b <ranges.txt> <registers.txt> [allocation.txt]
```

Exemplo com os ficheiros de teste incluídos:

```powershell
.\build\main.exe -b tests\ranges\ranges1.txt tests\registers\registers1.txt
```

O resultado é escrito em `allocation.txt` (ou no ficheiro indicado como 4.º argumento).

---

## Estrutura do projeto

```
├── include/
│   ├── DataTypes.h          # Tipos base: ProgramPoint, LiveRange, Web, Config, …
│   ├── Graph.h              # Grafo genérico (fornecido pelo professor)
│   ├── WebBuilder.h         # Constrói webs a partir de live-ranges
│   ├── InterferenceGraph.h  # Grafo de interferência (wrapper de Graph<int>)
│   └── Menu.h               # Interface interativa
├── src/
│   ├── main.cpp             # Entry point (interativo + batch)
│   ├── Menu.cpp             # Handlers do menu
│   ├── Parser.cpp           # Parser dos ficheiros de entrada
│   ├── WebBuilder.cpp       # Lógica de construção de webs
│   └── InterferenceGraph.cpp# Construção e consulta do grafo de interferência
├── tests/
│   ├── ranges/              # Ficheiros de live-ranges de teste
│   └── registers/           # Ficheiros de configuração de teste
└── CMakeLists.txt
```
