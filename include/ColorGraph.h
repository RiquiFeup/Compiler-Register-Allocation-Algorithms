#ifndef COLOR_GRAPH_H
#define COLOR_GRAPH_H

#include "DataTypes.h"
#include "InterferenceGraph.h"
#include <vector>

/**
 * @brief Greedy graph-coloring register allocator (§3.2 / T2.1).
 *
 * Implements the two-phase algorithm from Figure 9 of the project spec:
 *
 *   Phase 1 – Simplification
 *     Repeatedly push nodes whose effective degree is < N onto a stack.
 *     If no such node exists but active nodes remain, spill the
 *     highest-degree node (marks the result as infeasible).
 *
 *   Phase 2 – Coloring
 *     Pop nodes from the stack and assign the lowest color (register
 *     index) not already used by any of their (re-activated) neighbours.
 *     Because a node was pushed only when its degree was < N, a free
 *     colour always exists — no re-spilling occurs in this phase.
 *
 * The class is stateless: all logic lives in the single static method
 * `colorGraph`, making it trivial for T2.2 (web spilling) to call it on
 * a pre-filtered web list.
 *
 * @note Time complexity: O(W² · N) where W = number of webs and N = number
 *       of registers.  Acceptable for realistic compiler inputs.
 */
class ColorGraph {
public:
    /**
     * @brief Run greedy coloring on @p webs with @p numRegisters colours.
     *
     * @param webs          Webs built by WebBuilder::buildWebs().
     *                      Passed **by value** — the caller's vector is not
     *                      modified; register assignments live only inside
     *                      the returned AllocationResult.
     * @param ig            Interference graph built from the same webs.
     *                      Only topology (adjacency) is read.
     * @param numRegisters  K — number of physical registers available
     *                      (colours to use: r0 … r_{K-1}).
     * @return AllocationResult where:
     *   - Each web's @p reg field is set to a register index (≥ 0) or
     *     @p -2 if the web was spilled to memory.
     *   - @p registersUsed holds the number of distinct colours assigned.
     *   - @p feasible is @p false if any web had to be spilled.
     *
     * @complexity O(W² · N)
     */
    static AllocationResult colorGraph(
        std::vector<Web>         webs,
        const InterferenceGraph& ig,
        int                      numRegisters
    );

private:
    /**
     * @brief Returns the effective degree of @p webId among the active
     *        subset of nodes (those not yet pushed/spilled).
     *
     * @param webId   Id of the web whose degree is requested.
     * @param ig      Interference graph (full topology).
     * @param active  Boolean mask — active[i] is true iff web i is still
     *                "in" the graph for simplification purposes.
     * @return Number of active neighbours of @p webId.
     *
     * @complexity O(degree(webId))
     */
    static int effectiveDegree(
        int                    webId,
        const InterferenceGraph& ig,
        const std::vector<bool>& active
    );

    /**
     * @brief Selects the best web to spill when all active nodes have
     *        effective degree ≥ N.
     *
     * Heuristic: choose the active node with the **highest effective
     * degree** (ties broken by ascending web id for determinism).
     * Removing the most-connected node is most likely to unblock the
     * remaining nodes so coloring can continue.
     *
     * @param active       Boolean mask of active nodes.
     * @param webs         Full web list (ids == indices).
     * @param ig           Interference graph.
     * @return Web id of the chosen spill candidate, or -1 if none active.
     *
     * @complexity O(W · degree_max)
     */
    static int pickHighestDegreeNode(
        const std::vector<bool>& active,
        const std::vector<Web>&  webs,
        const InterferenceGraph& ig
    );
};

#endif // COLOR_GRAPH_H
