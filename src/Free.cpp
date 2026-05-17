#include "../include/Free.h"
#include "../include/WebSpilling.h"
#include "../include/WebSplitting.h"
#include <iostream>

using namespace std;

/**
 * @brief Runs the Free allocation algorithm (T2.4).
 * 
 * To respect the "try split before memory" heuristic, it executes
 * WebSplitting with maximum bounds. If unsuccessful, it falls back
 * to WebSpilling.
 * 
 * @complexity O(W^2 * (V^2 + E)), bounded by the underlying heuristics.
 */
AllocationResult Free::runFree(vector<Web> webs, int numRegisters)
{
    int maxBound = (int)webs.size();
    
    AllocationResult splitResult = WebSplitting::allocateWithSplitting(webs, numRegisters, maxBound);
    if (splitResult.feasible) {
        return splitResult;
    }

    AllocationResult spillResult = WebSpilling::allocateWithSpilling(webs, numRegisters, maxBound);
    if (spillResult.feasible) {
        return spillResult;
    }

    cerr << "Warning: register allocation not feasible with provided number of registers (" << numRegisters << ")" << endl;
    spillResult.feasible = false;
    spillResult.registersUsed = 0;
    return spillResult;
}
