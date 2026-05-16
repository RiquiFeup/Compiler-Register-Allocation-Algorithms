#include "../include/ColorGraph.h"

#include <algorithm>
#include <set>
#include <stack>
#include <iostream>

using namespace std;

// ─────────────────────────────────────────────────────────────────────────────
// Private helpers
// ─────────────────────────────────────────────────────────────────────────────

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
int ColorGraph::pickSpillCandidate(const vector<bool>&  active,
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

// ─────────────────────────────────────────────────────────────────────────────
// Main algorithm
// ─────────────────────────────────────────────────────────────────────────────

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
 *      highest-degree active node (heuristic — see pickSpillCandidate), mark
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
 *   feasible = (no web was spilled).
 */
AllocationResult ColorGraph::colorGraph(vector<Web>         webs,
                                         const InterferenceGraph& ig,
                                         int                 numRegisters)
{
    const int W = static_cast<int>(webs.size());
    const int N = numRegisters;

    // Build an id→index map: since WebBuilder guarantees ids are 0-based and
    // contiguous (id == position in the vector), we can index directly.
    // active[i] == true iff web with id==i is still "in" the graph.
    vector<bool> active(W, true);

    // reg[i] will track the colour assigned during Phase 2 (or -2 if spilled)
    // We'll write back to webs[i].reg at the end.
    vector<int> reg(W, -1);

    // Mark webs that were pre-spilled by the caller (reg == -2 already set)
    // so we don't process them.  In T2.1 all webs start uncoloured (-1).
    for (int i = 0; i < W; ++i) {
        if (webs[i].isSpilled()) {
            active[i] = false;
            reg[i]    = -2;
        }
    }

    // ── Phase 1: Simplification ───────────────────────────────────────────────
    stack<int> colorStack; // holds web ids in push order

    int remaining = 0;
    for (int i = 0; i < W; ++i) if (active[i]) ++remaining;

    while (remaining > 0) {

        // Try to find a node with effective degree < N
        bool pushed = false;
        for (int i = 0; i < W && !pushed; ++i) {
            if (!active[i]) continue;
            if (effectiveDegree(i, ig, active) < N) {
                colorStack.push(i);
                active[i] = false;
                --remaining;
                pushed = true;
                // Restart scan — neighbours' degrees just dropped.
                // The outer while-loop handles this naturally:
                // we break the for-loop and re-enter it.
                i = -1; // will be incremented to 0
            }
        }

        if (!pushed && remaining > 0) {
            // Stuck: all active nodes have degree >= N → must spill one
            int victim = pickSpillCandidate(active, webs, ig);
            if (victim == -1) break; // safety — should never happen
            reg[victim]    = -2; // spill marker
            active[victim] = false;
            --remaining;
            // Do NOT push victim onto the stack — it gets no colour
        }
    }

    // ── Phase 2: Coloring ─────────────────────────────────────────────────────
    while (!colorStack.empty()) {
        int id = colorStack.top();
        colorStack.pop();

        // Collect colours used by neighbours (in the full original graph)
        set<int> usedColors;
        for (int nb : ig.getNeighbours(id)) {
            if (nb < W && reg[nb] >= 0) {
                usedColors.insert(reg[nb]);
            }
        }

        // Assign the lowest free colour in [0, N-1]
        int chosen = -1;
        for (int c = 0; c < N; ++c) {
            if (usedColors.find(c) == usedColors.end()) {
                chosen = c;
                break;
            }
        }

        // chosen should always be found given the Phase 1 invariant.
        // If N==0 or the invariant is broken, we defensively spill.
        if (chosen == -1) {
            reg[id] = -2;
        } else {
            reg[id] = chosen;
        }
    }

    // ── Assemble AllocationResult ─────────────────────────────────────────────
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

    // If infeasible the spec says registers: 0 and all webs → M.
    // The webs set still carries the actual assignments for transparency,
    // but registersUsed is forced to 0 per spec Fig. 12.
    if (!result.feasible) {
        result.registersUsed = 0;
        for (auto& w : webs) {
            w.reg = -2; // override any partial colours
        }
    }

    for (const auto& w : webs) {
        result.webs.insert(w);
    }

    return result;
}
