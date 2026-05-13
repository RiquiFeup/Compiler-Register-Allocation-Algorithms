#include <iostream>
#include <fstream>
#include <string>

using namespace std;
#include "../include/Menu.h"
#include "../include/DataTypes.h"
#include "../src/Parser.h"
#include "../include/WebBuilder.h"
#include "../include/InterferenceGraph.h"
#include "../include/ColorGraph.h"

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
 *
 * Usage:  myProg -b ranges.txt registers.txt [allocation.txt]
 */
int main(int argc, char* argv[])
{

    // Batch mode
    if (argc >= 4 && string(argv[1]) == "-b") {

        const string rangesFile = argv[2];
        const string configFile = argv[3];
        const string outputFile = (argc >= 5) ? argv[4] : "allocation.txt";

        Parser      parser;
        ParseResult data = parser.parse(rangesFile, configFile);
        data.config.outputFile = outputFile;

        if (!data.success) {
            cerr << "[ERRO] Falha ao processar os ficheiros de entrada.\n";
            return 1;
        }

        vector<Web> webs = WebBuilder::buildWebs(data.liveRanges);

        cerr << "[INFO] " << data.liveRanges.size()
                  << " live-range(s) carregado(s).\n";
        cerr << "[INFO] " << webs.size() << " webs construidos.\n";
        cerr << "[INFO] Registos disponiveis : " << data.config.registers << "\n";

        // Algorithm dispatch
        switch (data.config.algorithm) {
            case AlgorithmType::BASIC:
                {
                    InterferenceGraph ig(webs);
                    ig.print();
                    AllocationResult result =
                        ColorGraph::colorGraph(webs, ig, data.config.registers);
                    Menu menu;
                    menu.writeOutput(result, outputFile);
                    if (!result.feasible)
                        cerr << "[AVISO] Register allocation was not feasible with "
                             << data.config.registers
                             << " register(s). Some webs assigned to memory.\n";
                    else
                        cerr << "[INFO] Allocation successful. "
                             << result.registersUsed << " register(s) used.\n";
                }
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
        //   Menu menu;
        //   AllocationResult result = menu.runBatch(data);
        //   menu.writeOutput(result, outputFile);

        return 0;
    }

    // Argument-count guard for -b without enough arguments
    if (argc >= 2 && string(argv[1]) == "-b") {
        cerr << "Usage: " << argv[0]
                  << " -b <ranges.txt> <registers.txt> [allocation.txt]\n";
        return 1;
    }

    // Interactive mode
    Menu menu;
    menu.run();
    return 0;
}
