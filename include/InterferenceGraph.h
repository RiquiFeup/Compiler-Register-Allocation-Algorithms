#ifndef INTERFERENCE_GRAPH_H
#define INTERFERENCE_GRAPH_H

// Original Graph.h by Gonçalo Leão — do not modify.
#include "Graph.h"
#include "DataTypes.h"
#include <vector>

/**
 * @brief Web interference graph for register allocation.
 *
 * Nodes represent web IDs, and edges
 * represent interfering webs.
 */
class InterferenceGraph {
public:
    /**
     * @brief Builds the interference graph.
     *
     * @param webs Vector of webs with 0-based contiguous IDs.
     * 
     * @complexity O(W^2 * P log P) where W is webs and P is points per web.
     */
    explicit InterferenceGraph(const std::vector<Web>& webs);

    /**
     * @brief Returns true if webs interfere.
     *
     * Handles non-interfering overlapping definitions and last uses.
     *
     * @complexity O(P log P) where P is max points per web.
     */
    static bool interferes(const Web& a, const Web& b);

    /** @brief Exposes the underlying graph for algorithm traversal. */
    const Graph<int>& getGraph() const { return graph_; }

    /**
     * @brief Returns the number of neighbours of vertex.
     * @return -1 if the vertex does not exist.
     */
    int getDegree(int webId) const;

    /**
     * @brief Returns the ids of all webs that interfere with webId.
     * @return Empty vector if the vertex does not exist.
     */
    std::vector<int> getNeighbours(int webId) const;

    /**
     * @brief Prints all vertices and edges (by id) to stdout.
     */
    void print() const;

private:
    Graph<int> graph_; 
};

#endif // INTERFERENCE_GRAPH_H
