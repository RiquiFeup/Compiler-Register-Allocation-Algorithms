#include <iostream>
#include <fstream>
#include <string>

#include "../include/Menu.h"
#include "../include/DataTypes.h"
#include "../include/Parser.h"
#include "../include/WebBuilder.h"
#include "../include/InterferenceGraph.h"
#include "../include/ColorGraph.h"
#include "../include/WebSplitting.h"
#include "../include/WebSpilling.h"
#include "../include/Free.h"

using namespace std;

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
int main(int argc, char *argv[])
{

    // Batch mode
    if (argc >= 4 && string(argv[1]) == "-b")
    {

        const string rangesFile = argv[2];
        const string configFile = argv[3];
        const string outputFile = (argc >= 5) ? argv[4] : "allocation.txt";

        Parser parser;
        ParseResult data = parser.parse(rangesFile, configFile);
        data.config.outputFile = outputFile;

        if (!data.success)
        {
            cerr << "Error: Failed to process the input files.\n";
            return 1;
        }

        vector<Web> webs = WebBuilder::buildWebs(data.liveRanges);

        cerr << "[INFO] " << data.liveRanges.size()
             << " live-range(s) loaded.\n";
        cerr << "[INFO] " << webs.size() << " webs constructed.\n";
        cerr << "[INFO] Available registers: " << data.config.registers << "\n";

        // Algorithm dispatch
        switch (data.config.algorithm)
        {
        case AlgorithmType::BASIC:
        {
            cerr << "[INFO] Basic allocation (T2.1)\n";
            InterferenceGraph ig(webs);
            AllocationResult result = ColorGraph::colorGraph(webs, ig, data.config.registers);
            Menu::writeOutput(result, outputFile);
            if (!result.feasible)
                cerr << "Warning: Register allocation was not feasible with "
                     << data.config.registers
                     << " register(s). Some webs assigned to memory.\n";
            else
                cerr << "[INFO] Allocation successful. "
                     << result.registersUsed << " register(s) used.\n";
        }
        break;
        case AlgorithmType::SPILLING:
        {
            cerr << "[INFO] Spilling allocation (T2.2), K=" << data.config.algorithmParam << "\n";
            AllocationResult result = WebSpilling::allocateWithSpilling(
                webs, data.config.registers, data.config.algorithmParam);
            Menu::writeOutput(result, outputFile);
            if (!result.feasible)
                cerr << "Warning: Register allocation was not feasible with " 
                     << data.config.registers << " register(s) after " 
                     << data.config.algorithmParam << " spill(s). Some webs assigned to memory.\n";
            else
                cerr << "[INFO] Allocation successful. "
                     << result.registersUsed << " register(s) used.\n";
        }
        break;
        case AlgorithmType::SPLITTING:
        {
            cerr << "[INFO] Splitting allocation (T2.3), K=" << data.config.algorithmParam << "\n";
            AllocationResult result = WebSplitting::allocateWithSplitting(
                webs, data.config.registers, data.config.algorithmParam);
            if (!result.splits.empty()) {
                cerr << "[INFO] Splits performed:\n";
                for (const auto &e : result.splits)
                    cerr << "  Split web" << e.originalId << " (" << e.originalVariable
                         << ") at line " << e.cutLine << " -> "
                         << e.originalVariable << "_A, " << e.originalVariable << "_B\n";
            }
            Menu::writeOutput(result, outputFile);
            if (!result.feasible)
                cerr << "Warning: Register allocation was not feasible with " 
                     << data.config.registers << " register(s) after " 
                     << data.config.algorithmParam << " split(s). Some webs assigned to memory.\n";
            else
                cerr << "[INFO] Allocation successful. "
                     << result.registersUsed << " register(s) used.\n";
        }
        break;
        case AlgorithmType::FREE:
        {
            cerr << "[INFO] Free allocation (T2.4)\n";
            AllocationResult result = Free::runFree(data);
            Menu::writeOutput(result, outputFile);
            if (!result.feasible)
                cerr << "Warning: Register allocation was not feasible with " 
                     << data.config.registers << " register(s) using Free algorithm.\n";
            else
                cerr << "[INFO] Allocation successful. "
                     << result.registersUsed << " register(s) used.\n";
        }
        break;
        }

        // Once algorithms are implemented, replace the block above with:
        //
        //   Menu menu;
        //   AllocationResult result = menu.runBatch(data);
        //   menu.writeOutput(result, outputFile);

        return 0;
    }

    if (argc >= 2 && string(argv[1]) == "-b")
    {
        cerr << "Usage: " << argv[0]
             << " -b <ranges.txt> <registers.txt> [allocation.txt]\n";
        return 1;
    }

    // Interactive mode
    Menu menu;
    menu.run();
    return 0;
}
