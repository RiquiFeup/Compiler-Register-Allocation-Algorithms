#include "../include/WebSpilling.h"
#include "../include/ColorGraph.h"
#include "../include/InterferenceGraph.h"
#include <climits>

/**
 * @brief Executes greedy coloring with web spilling (T2.2).
 * 
 * Incrementally attempts to spill webs up to maxSpills. If coloring fails,
 * heuristically selects the active web with the lowest cost-to-degree ratio
 * and virtually deletes it from the graph.
 * 
 * @complexity O(S * W^2 * N), where S is maxSpills, W is webs, and N is registers.
 */
AllocationResult WebSpilling::allocateWithSpilling(std::vector<Web> currentWebs, int numRegisters, int maxSpills)
{
    int s = 0;
    
    InterferenceGraph ig(currentWebs);
    
    while (true)
    {
        // Attempt coloring with the current state
        AllocationResult result = ColorGraph::colorGraph(currentWebs, ig, numRegisters);

        int spillCount = 0;
        for (const auto& w : result.webs)
        {
            if (w.isSpilled())
                spillCount++;
        }

        if (spillCount == s)
        {
            result.feasible = true;
            return result;
        }

        if (s == maxSpills)
        {
            result.feasible = false;
            return result;
        }

        int bestIdx = findBestSpillCandidate(currentWebs, ig, numRegisters);

        if (bestIdx != -1)
        {
            currentWebs[bestIdx].reg = -2;
            s++;
        }
        else
        {
            result.feasible = false;
            return result;
        }
    }
}

/**
 * @brief Selects the best web to spill.
 * 
 * Picks the active web with the lowest cost-to-degree ratio. Ties broken
 * by highest degree, then lowest web id.
 * 
 * @complexity O(W * degree_max)
 */
int WebSpilling::findBestSpillCandidate(const std::vector<Web>& currentWebs,
                                        const InterferenceGraph& ig,
                                        int numRegisters)
{
    int bestIdx    = -1;
    int bestCost   = INT_MAX;
    int bestDegree = -1;
    int bestId     = -1;

    for (size_t i = 0; i < currentWebs.size(); ++i)
    {
        const Web& w = currentWebs[i];
        if (w.isSpilled())
            continue;

        int degree = 0;
        for (int nb : ig.getNeighbours(w.id)) {
            if (nb < (int)currentWebs.size() && !currentWebs[nb].isSpilled())
                degree++;
        }

        if (degree >= numRegisters)
        {
            int defs = 0, uses = 0;
            for (const ProgramPoint& pp : w.points)
            {
                if (pp.marker == '+') defs++;
                else if (pp.marker == '-') uses++;
            }

            int cost = (degree > 0) ? (defs + uses) * 1000 / degree : INT_MAX;

            bool update = (bestIdx == -1)
                       || (cost < bestCost)
                       || (cost == bestCost && degree > bestDegree)
                       || (cost == bestCost && degree == bestDegree && w.id < bestId);

            if (update)
            {
                bestIdx    = (int)i;
                bestCost   = cost;
                bestDegree = degree;
                bestId     = w.id;
            }
        }
    }

    return bestIdx;
}
