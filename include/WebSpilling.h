#ifndef WEBSPILLING_H
#define WEBSPILLING_H

#include "DataTypes.h"
#include "InterferenceGraph.h"
#include <vector>

/**
 * @brief Register allocation algorithm with Web Spilling (T2.2).
 */
class WebSpilling
{
public:
    /**
     * @brief Executes greedy coloring with web spilling.
     *
     * @param currentWebs   Vector of webs.
     * @param numRegisters  Number of physical registers available.
     * @param maxSpills     Maximum number of spills allowed.
     * @return              The final allocation outcome.
     *
     * @complexity O(S * W^2 * N), where S is maxSpills, W is webs, and N is registers.
     */
    static AllocationResult allocateWithSpilling(std::vector<Web> currentWebs, int numRegisters, int maxSpills);

private:
    /**
     * @brief Selects the best web index to spill from currentWebs.
     *
     * @param currentWebs   Current web set.
     * @param ig            The interference graph.
     * @param numRegisters  Number of available registers.
     * @return Index into currentWebs of the best spill candidate, or -1 if none found.
     *
     * @complexity O(W * degree_max)
     */
    static int findBestSpillCandidate(const std::vector<Web>& currentWebs,
                                      const InterferenceGraph& ig,
                                      int numRegisters);
};

#endif // WEBSPILLING_H
