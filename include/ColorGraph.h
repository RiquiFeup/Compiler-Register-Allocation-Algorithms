#ifndef COLOR_GRAPH_H
#define COLOR_GRAPH_H

#include "DataTypes.h"
#include "InterferenceGraph.h"
#include <vector>

/**
 * @brief Greedy graph-coloring register allocator
 *
 * Implements the two-phase algorithm: simplification (Phase 1) and coloring (Phase 2).
 *
 * @complexity O(W^2 * N), where W is the number of webs and N is the number of registers.
 */
class ColorGraph {
public:
    /**
     * @brief Run greedy coloring on webs with available registers.
     *
     * @param webs          Vector of webs built by WebBuilder::buildWebs().
     * @param ig            Interference graph built from the same webs.
     * @param numRegisters  Number of physical registers available (K).
     * @return AllocationResult containing assigned registers and feasibility.
     *
     * @complexity O(W^2 * N)
     */
    static AllocationResult colorGraph(
        std::vector<Web>         webs,
        const InterferenceGraph& ig,
        int                      numRegisters
    );

private:
    /**
     * @brief Returns the effective degree of a web among the active subset of nodes.
     *
     * @param webId   Id of the web whose degree is requested.
     * @param ig      Interference graph 
     * @param active  Boolean mask for active webs.
     * @return Number of active neighbours.
     *
     * @complexity O(degree)
     */
    static int effectiveDegree(
        int                    webId,
        const InterferenceGraph& ig,
        const std::vector<bool>& active
    );

    /**
     * @brief Selects the best web to spill heuristically.
     *
     * @param active       Boolean mask of active nodes.
     * @param webs         Full web list.
     * @param ig           Interference graph.
     * @return Web id of the chosen spill candidate, or -1 if none active.
     *
     * @complexity O(W * degree_max)
     */
    static int pickHighestDegreeNode(
        const std::vector<bool>& active,
        const std::vector<Web>&  webs,
        const InterferenceGraph& ig
    );
};

#endif // COLOR_GRAPH_H
