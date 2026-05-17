#ifndef WEBSPLITTING_H
#define WEBSPLITTING_H

#include "DataTypes.h"
#include "InterferenceGraph.h"
#include <vector>

/**
 * @brief Splitting algorithm 
 */
class WebSplitting
{
public:
    /**
     * @brief Runs greedy coloring with web splitting.
     *
     * @param currentWebs   Vector of webs.
     * @param numRegisters  Number of available physical registers.
     * @param maxSplits     Maximum number of web splits allowed.
     * @return              The final allocation outcome.
     *
     * @complexity O(S * W * E), where S is maxSplits, W is webs, and E is edges.
     */
    static AllocationResult allocateWithSplitting(std::vector<Web> currentWebs, int numRegisters, int maxSplits);

private:
    /** @brief Identifies valid lines where a web can be split. */
    static std::vector<int> findSplitBoundaries(const Web &w);

    /** @brief Checks if a cut line occurs inside an empty gap between uses. */
    static bool isGapCut(const Web &w, int cutLine);

    /** @brief Simulates a split to calculate the net reduction in interferences. */
    static int simulateSplitScore(const Web &w, int cutLine, const InterferenceGraph &ig, const std::vector<Web> &currentWebs);

    /** @brief Splits a web into two sub-webs at the given cut line. */
    static void executeSplit(std::vector<Web> &currentWebs, int webIdx, int cutLine, std::vector<SplitEvent> &splitsRecord);
};

#endif // WEBSPLITTING_H
