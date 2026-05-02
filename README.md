# Compiler Register Allocation Algorithms

Este projeto é uma ferramenta de linha de comandos que permite a alocação de registos de um compilador.

## Como compilar e executar o projeto

Podes compilar e executar o projeto utilizando um compilador C++ (como o `g++`). Abre o teu terminal na diretoria raiz do projeto e segue estes passos:

1. **Compilar os ficheiros fonte:**

```bash
g++ -o main src/*.cpp
```

2. **Executar a aplicação:**

No Linux/macOS:
```bash
./main
```

No Windows:
```cmd
main.exe
```

Depois de executado, o programa apresenta um menu interativo onde podes carregar os teus ficheiros de *live-ranges* e de configurações e escolher os algoritmos a executar.
