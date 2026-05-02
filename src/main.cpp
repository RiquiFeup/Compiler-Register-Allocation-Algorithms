#include <iostream>
#include <fstream>
#include <string>

using namespace std;
#include "../include/Menu.h"
#include "../include/DataTypes.h"

/**
 * @brief Program entry point.
 *
 * Two execution modes are supported:
 *
 * **Interactive mode** (no arguments):
 *
 * Launches the full interactive command-line menu.
 *
 * **Batch mode** (`-b` flag, T1.1):
 *
 * Parses both input files, runs the algorithm specified in the config file,
 * and writes the result to `allocation.txt`. 
 *
 * All error output is directed to stderr so it can be separated from normal
 * output when running through scripts.
 */
int main(int argc, char* argv[])
{

    // ── Batch mode ────────────────────────────────────────────────────────
    if (argc >= 4 && string(argv[1]) == "-b") {

        const string rangesFile = argv[2];
        const string configFile = argv[3];
        const string outputFile = (argc >= 5) ? argv[4] : "allocation.txt";

        ifstream inRanges(rangesFile);
        ifstream inConfig(configFile);

        if (!inRanges.is_open() || !inConfig.is_open()) {
            cerr << "[ERRO] Falha ao processar os ficheiros de entrada (nao foi possivel abrir os ficheiros).\n";
            return 1;
        }

        // Override output path from command line
        // --- TEMPORARY MOCK FOR TESTING ---
        /*
        Parser      parser;
        ParseResult data = parser.parse(rangesFile, configFile);
        */
        ParseResult data;
        data.success = true;
        data.config.registers = 4;
        data.config.algorithm = AlgorithmType::BASIC;
        data.liveRanges.push_back({"mock_var", {{1, '+'}, {2, '\0'}, {3, '-'}}});

        data.config.outputFile = outputFile;

        if (!data.success) {
            cerr << "[ERRO] Falha ao processar os ficheiros de entrada.\n";
            return 1;
        }

        cerr << "[INFO] " << data.liveRanges.size()
                  << " live-range(s) carregado(s).\n";
        cerr << "[INFO] Registos disponiveis : " << data.config.registers << "\n";

        // ── Algorithm dispatch ─────────────────────────────────────────
        // Placeholder — prints a warning so batch scripts do not hang silently.
        switch (data.config.algorithm) {
            case AlgorithmType::BASIC:
                cerr << "[TODO] Basic allocation (T2.1) not yet implemented.\n";
                break;
            case AlgorithmType::SPILLING:
                cerr << "[TODO] Spilling allocation (T2.2) not yet implemented."
                          << "  K=" << data.config.algorithmParam << "\n";
                break;
            case AlgorithmType::SPLITTING:
                cerr << "[TODO] Splitting allocation (T2.3) not yet implemented."
                          << "  K=" << data.config.algorithmParam << "\n";
                break;
            case AlgorithmType::FREE:
                cerr << "[TODO] Free allocation (T2.4) not yet implemented.\n";
                break;
        }

        // Once algorithms are implemented, replace the block above with:
        //
        //   AllocationResult result = runAllocation(data);   // your function
        //   writeOutput(result, outputFile);

        return 0;
    }

    // ── Argument-count guard for -b without enough arguments ─────────────
    if (argc >= 2 && string(argv[1]) == "-b") {
        cerr << "Usage: " << argv[0]
                  << " -b <ranges.txt> <registers.txt> [allocation.txt]\n";
        return 1;
    }

    // ── Interactive mode ──────────────────────────────────────────────────
    Menu menu;
    menu.run();
    return 0;
}
