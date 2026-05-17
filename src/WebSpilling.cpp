#include "../include/WebSpilling.h"
#include "../include/ColorGraph.h"
#include "../include/InterferenceGraph.h"
#include <climits>

/**
 * @brief Executes greedy coloring with web spilling (up to maxSpills).
 * 
 * Algorithm flow:
 * 1. Incrementally attempts spills from s = 0 up to maxSpills.
 * 2. In each iteration, attempts graph coloring using ColorGraph::colorGraph.
 * 3. Checks if the number of spilled webs equals s. If so, allocation is feasible.
 * 4. If not feasible and s == maxSpills, aborts and returns infeasible.
 * 5. Otherwise, selects the best candidate to spill based on degree and cost,
 *    marks it as spilled, increments s, and retries coloring.
 * 
 * @complexity O(S * W^2 * N), where S is maxSpills, W is number of webs, and N is registers.
 */
AllocationResult WebSpilling::allocateWithSpilling(std::vector<Web> currentWebs, int numRegisters, int maxSpills)
{
    int s = 0;
    
    InterferenceGraph ig(currentWebs);
    
    while (true)
    {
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

        int bestIdx = -1;
        int bestCost = INT_MAX;
        int bestDegree = -1;
        int bestId = -1;

        for (size_t i = 0; i < currentWebs.size(); ++i)
        {
            const Web &w = currentWebs[i];
            if (w.isSpilled())
                continue;

            int degree = 0;
            for (int nb : ig.getNeighbours(w.id)) {
                if (nb < (int)currentWebs.size() && !currentWebs[nb].isSpilled()) {
                    degree++;
                }
            }

            if (degree >= numRegisters)
            {
                int defs = 0, uses = 0;
                for (const ProgramPoint &pp : w.points)
                {
                    if (pp.marker == '+')
                        defs++;
                    else if (pp.marker == '-')
                        uses++;
                }
                
                int cost = 0;
                if (degree > 0) {
                    cost = (defs + uses) * 1000 / degree;
                } else {
                    cost = INT_MAX;
                }

                bool update = false;
                if (bestIdx == -1)
                    update = true;
                else if (cost < bestCost)
                    update = true;
                else if (cost == bestCost)
                {
                    if (degree > bestDegree)
                        update = true;
                    else if (degree == bestDegree && w.id < bestId)
                        update = true;
                }

                if (update)
                {
                    bestIdx = (int)i;
                    bestCost = cost;
                    bestDegree = degree;
                    bestId = w.id;
                }
            }
        }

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
