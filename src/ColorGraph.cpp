#include "../include/ColorGraph.h"

#include <algorithm>
#include <set>
#include <stack>
#include <iostream>
#include <stdexcept>

using namespace std;


/**
 * Counts neighbours of @p webId that are still active (i.e. not yet pushed
 * onto the coloring stack or spilled in Phase 1).
 *
 * We iterate the neighbour list from the interference graph (O(degree)) and
 * count only those whose active flag is set.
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
 * Selects the active node with the highest effective degree.
 * Ties are broken by lowest web id (deterministic behaviour across runs).
 *
 * Called only when no node has effective degree < N, so we must spill
 * something to make progress.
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
 * Two-phase greedy graph-coloring register allocator (spec §3.2, Fig. 9).
 *
 * ── Phase 1: Simplification ──────────────────────────────────────────────────
 *
 * We maintain a boolean "active" mask instead of physically removing vertices
 * from the graph (spec §3.2 implementation note).  Each iteration:
 *
 *   a. Scan all active nodes.  If any has effective_degree < N, push it onto
 *      a stack and mark it inactive.  Restart the scan (a single pass may
 *      miss cascading opportunities once a node is removed).
 *
 *   b. If no node with degree < N was found but active nodes remain, we are
 *      stuck: every remaining node has degree ≥ N.  We spill the
 *      highest-degree active node (heuristic — see pickHighestDegreeNode), mark
 *      it inactive and set its reg = -2 (memory).  The loop restarts; the
 *      spill reduces the effective degrees of its neighbours so eventually a
 *      node will have degree < N.
 *
 *   The loop terminates because each iteration makes exactly one node
 *   inactive (either pushed or spilled).  After W iterations the graph
 *   is empty.
 *
 * ── Phase 2: Coloring ────────────────────────────────────────────────────────
 *
 *   Pop nodes from the stack in reverse push order.
 *   For each popped node, collect the colours already assigned to its
 *   neighbours in the *original* full graph (not the reduced one).
 *   Assign the smallest non-negative colour index not in that set.
 *
 *   Invariant: when the node was pushed its effective degree was < N,
 *   so at most N-1 distinct neighbour colours can block it.  A free slot
 *   in [0, N-1] is always available.
 *
 * ── Result assembly ──────────────────────────────────────────────────────────
 *
 *   After Phase 2, iterate the (modified) webs vector:
 *   - reg >= 0  → assigned register
 *   - reg == -2 → spilled (memory)
 *   Count distinct non-negative register values for registersUsed.
 *   feasible = true  -> coloring succeeded for all non-pre-spilled webs
 *   feasible = false -> coloring required spills beyond the available budget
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
            int victim = pickHighestDegreeNode(active, webs, ig);
            if (victim == -1) break; 
            reg[victim]    = -2; // spill marker
            active[victim] = false;
            --remaining;
        }
    }

    while (!colorStack.empty()) {
        int id = colorStack.top();
        colorStack.pop();

        set<int> usedColors;
        for (int nb : ig.getNeighbours(id)) {
            if (nb < W && reg[nb] >= 0) {
                usedColors.insert(reg[nb]);
            }
        }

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
