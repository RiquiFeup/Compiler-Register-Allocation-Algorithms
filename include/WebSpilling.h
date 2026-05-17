#ifndef WEBSPILLING_H
#define WEBSPILLING_H

#include "DataTypes.h"
#include <vector>

/**
 * @brief Register allocation algorithm with Web Spilling (T2.2).
 */
class WebSpilling
{
public:
    /**
     * @brief Executes greedy coloring with web spilling (up to maxSpills).
     *
     * @param currentWebs   Vector of webs built by WebBuilder::buildWebs().
     *                      Passed by value so caller's original webs are not modified.
     * @param numRegisters  Number of physical registers available (K).
     * @param maxSpills     Maximum number of spills allowed (s).
     * @return              The final allocation outcome.
     *
     * @complexity O(S * W^2 * N), where S is maxSpills, W is number of webs, and N is registers.
     */
    static AllocationResult allocateWithSpilling(std::vector<Web> currentWebs, int numRegisters, int maxSpills);
};

#endif // WEBSPILLING_H
