#ifndef INTERFERENCE_GRAPH_H
#define INTERFERENCE_GRAPH_H

// Original Graph.h by Gonçalo Leão — do not modify.
#include "Graph.h"
#include "DataTypes.h"
#include <vector>

/**
 * @brief Web interference graph for register allocation (§2.5).
 *
 * Each vertex holds a web id (int).  An undirected edge between two vertices
 * means the corresponding webs interfere, i.e. they are simultaneously live
 * at some program point and therefore cannot share a physical register.
 *
 * Design: topology only — no copy of Web objects is stored here.
 * The caller (Allocator / Menu) retains the authoritative vector<Web>.
 */
class InterferenceGraph {
public:
    /**
     * @brief Builds the interference graph from a vector of webs.
     *
     * Adds one vertex per web (keyed by web.id) then checks every pair
     * in O(W²·P log P) — acceptable since W (number of webs) is small
     * for real programs.
     *
     * @param webs  Webs produced by WebBuilder::buildWebs().
     *              IDs must be 0-based and contiguous.
     */
    explicit InterferenceGraph(const std::vector<Web>& webs);

    /**
     * @brief Returns true iff webs @p a and @p b interfere.
     *
     * Two webs interfere if there is at least one program point where both
     * are simultaneously live.  The spec subtlety (§2.5) is respected:
     * a def (+) of one web at the same line as the last-use (-) of the other
     * does NOT constitute interference because the dying value is consumed
     * before the new one is born.
     *
     * @complexity O(P log P) where P = max points per web.
     */
    static bool interferes(const Web& a, const Web& b);

    /** @brief Exposes the underlying graph for algorithm traversal. */
    const Graph<int>& getGraph() const { return graph_; }

    /**
     * @brief Returns the number of neighbours of vertex @p webId.
     * @return -1 if the vertex does not exist.
     */
    int getDegree(int webId) const;

    /**
     * @brief Returns the ids of all webs that interfere with @p webId.
     * @return Empty vector if the vertex does not exist.
     */
    std::vector<int> getNeighbours(int webId) const;

    /**
     * @brief Prints all vertices and edges (by id) to stdout.
     *
     * Output format:
     *   Vertices: 0 1 2 ...
     *   Edges:    (0,1) (0,2) ...
     *
     * No Web data is needed — ids are sufficient for debugging.
     */
    void print() const;

private:
    Graph<int> graph_; ///< Sole data member — topology only.
};

#endif // INTERFERENCE_GRAPH_H
