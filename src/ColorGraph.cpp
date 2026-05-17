#include "../include/ColorGraph.h"

#include <algorithm>
#include <set>
#include <stack>
#include <iostream>
#include <stdexcept>

using namespace std;


/**
 * @brief Counts neighbours of @p webId that are still active.
 * 
 * @complexity O(degree)
 */
int ColorGraph::effectiveDegree(int webId,
                                 const InterferenceGraph& ig,
                                 const vector<bool>& active)
{
    int deg = 0;
    for (int nb : ig.getNeighbours(webId)) {
        if (nb < static_cast<int>(active.size()) && active[nb])
            ++deg;
    }
    return deg;
}

/**
 * @brief Selects the active node with the highest effective degree for spilling.
 *
 * Ties are broken by lowest web id to maintain determinism.
 * 
 * @complexity O(W * degree_max)
 */
int ColorGraph::pickHighestDegreeNode(const vector<bool>&  active,
                                    const vector<Web>&   webs,
                                    const InterferenceGraph& ig)
{
    int bestId  = -1;
    int bestDeg = -1;

    for (const auto& w : webs) {
        if (!active[w.id]) continue;

        int d = effectiveDegree(w.id, ig, active);
        if (d > bestDeg || (d == bestDeg && (bestId == -1 || w.id < bestId))) {
            bestDeg = d;
            bestId  = w.id;
        }
    }
    return bestId;
}


/**
 * @brief Two-phase greedy graph-coloring register allocator (T2.1).
 *
 * Implements simplification (Phase 1) using virtual deletion via an `active` mask,
 * and coloring (Phase 2) by popping nodes from a stack. Spills are determined heuristically.
 * 
 * @complexity O(W^2 * N), where W is the number of webs and N is the number of registers.
 */
AllocationResult ColorGraph::colorGraph(vector<Web>         webs,
                                         const InterferenceGraph& ig,
                                         int                 numRegisters)
{
    const int W = static_cast<int>(webs.size());
    const int N = numRegisters;

    vector<bool> active(W, true);

    vector<int> reg(W, -1);

    for (int i = 0; i < W; ++i) {
        if (webs[i].isSpilled()) {
            active[i] = false;
            reg[i]    = -2;
        }
    }

    stack<int> colorStack; // holds web ids in push order

    int remaining = 0;
    for (int i = 0; i < W; ++i) if (active[i]) ++remaining;

    // Simplification
    while (remaining > 0) {

        // Try to find nodes with effective degree < N
        bool pushedAny = false;
        for (int i = 0; i < W; ++i) {
            if (!active[i]) continue;
            // evaluate effective degree taking into account newly pushed nodes in this pass
            if (effectiveDegree(i, ig, active) < N) {
                colorStack.push(i);
                active[i] = false;
                --remaining;
                pushedAny = true;
            }
        }

        if (!pushedAny && remaining > 0) {
            // Force a spill heuristically
            int victim = pickHighestDegreeNode(active, webs, ig);
            if (victim == -1) break; 
            reg[victim]    = -2; // spill marker
            active[victim] = false;
            --remaining;
        }
    }

    // Coloring
    while (!colorStack.empty()) {
        int id = colorStack.top();
        colorStack.pop();

        set<int> usedColors;
        for (int nb : ig.getNeighbours(id)) {
            if (nb < W && reg[nb] >= 0) {
                usedColors.insert(reg[nb]);
            }
        }

        // Assign the lowest available color
        int chosen = -1;
        for (int c = 0; c < N; ++c) {
            if (usedColors.find(c) == usedColors.end()) {
                chosen = c;
                break;
            }
        }

        if (chosen == -1) {
            throw logic_error("ColorGraph invariant failed: no color available in Phase 2");
        }
        reg[id] = chosen;
    }

    // Assemble final result
    AllocationResult result;
    result.feasible = true;

    set<int> distinctRegs;
    for (int i = 0; i < W; ++i) {
        webs[i].reg = reg[i];
        if (reg[i] == -2) {
            result.feasible = false;
        } else if (reg[i] >= 0) {
            distinctRegs.insert(reg[i]);
        }
    }

    result.registersUsed = static_cast<int>(distinctRegs.size());
 
    for (const auto& w : webs) {
        result.webs.insert(w);
    }

    return result;
}
