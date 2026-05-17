#ifndef WEBSPLITTING_H
#define WEBSPLITTING_H

#include "DataTypes.h"
#include "InterferenceGraph.h"
#include <vector>

/**
 * @brief Splitting algorithm T2.3 functionality.
 */
class WebSplitting
{
public:
    /**
     * @brief Run greedy coloring with splitting on @p webs.
     *
     * @param webs          Vector of webs built by WebBuilder::buildWebs().
     *                      Passed **by value** — the caller's vector is not modified.
     * @param numRegisters  Number of available physical registers.
     * @param maxSplits     Maximum number of web splits allowed.
     * @return              The final allocation outcome.
     *
     * @complexity O(S * W * E), where S is maxSplits, W is number of webs, and E is edges.
     */
    static AllocationResult allocateWithSplitting(std::vector<Web> webs, int numRegisters, int maxSplits);

private:
    static std::vector<int> findSplitBoundaries(const Web &w);

    static bool isGapCut(const Web &w, int cutLine);

    static int simulateSplitScore(const Web &w, int cutLine, const InterferenceGraph &ig, const std::vector<Web> &currentWebs);

    static void executeSplit(std::vector<Web> &currentWebs, int webIdx, int cutLine, std::vector<SplitEvent> &splitsRecord);
};

#endif // WEBSPLITTING_H
