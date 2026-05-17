#include "../include/Free.h"
#include "../include/WebSpilling.h"
#include "../include/WebSplitting.h"
#include "../include/WebBuilder.h"
#include "../include/ColorGraph.h"
#include <iostream>

using namespace std;

AllocationResult Free::runFree(const ParseResult& data) const
{
    vector<Web> webs = WebBuilder::buildWebs(data.liveRanges);
    int numRegisters = data.config.registers;

    for (int maxSpills = 0; maxSpills < (int)webs.size(); maxSpills++) {
        AllocationResult result = WebSpilling::allocateWithSpilling(webs, numRegisters, maxSpills);
        if (result.feasible) {
            return result;
        }
    }

    for (int maxSplits = 0; maxSplits < (int)webs.size(); maxSplits++) {
        AllocationResult result = WebSplitting::allocateWithSplitting(webs, numRegisters, maxSplits);
        if (result.feasible) {
            return result;
        }
    }

    AllocationResult finalResult;
    finalResult.feasible = false;
    finalResult.webs = {};
    finalResult.registersUsed = 0;
    cout << "Warning: register allocation not feasible with provided number of registers (" << numRegisters << ")" << endl;
    return finalResult;
}