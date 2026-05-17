#include "../include/Free.h"
#include "../include/WebSpilling.h"
#include "../include/WebSplitting.h"
#include "../include/WebBuilder.h"
#include "../include/ColorGraph.h"
#include <iostream>

using namespace std;

/**
 * @brief Runs the Free allocation algorithm using a brute-force parameter search.
 * 
 * To respect the "try split before memory" heuristic, it first sweeps maxSplits
 * from 0 to W. If unsuccessful, it sweeps maxSpills from 0 to W.
 */
AllocationResult Free::runFree(const ParseResult& data)
{
    vector<Web> webs = WebBuilder::buildWebs(data.liveRanges);
    int numRegisters = data.config.registers;

    int maxBound = (int)webs.size();
    
    AllocationResult splitResult = WebSplitting::allocateWithSplitting(webs, numRegisters, maxBound);
    if (splitResult.feasible) {
        return splitResult;
    }

    AllocationResult spillResult = WebSpilling::allocateWithSpilling(webs, numRegisters, maxBound);
    if (spillResult.feasible) {
        return spillResult;
    }

    AllocationResult finalResult;
    finalResult.feasible = false;
    finalResult.webs = {};
    finalResult.registersUsed = 0;
    cerr << "Warning: register allocation not feasible with provided number of registers (" << numRegisters << ")" << endl;
    return finalResult;
}