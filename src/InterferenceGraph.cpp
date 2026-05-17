#include "../include/InterferenceGraph.h"
#include <iostream>
#include <algorithm>
#include <iterator>

using namespace std;

/**
 * @brief Builds the interference graph in two passes.
 * 
 * Iterates through all webs to add vertices, and checks every pair
 * for interference to add bidirectional edges.
 * 
 * @complexity O(W^2 * P log P), where W is webs and P is points per web.
 */
InterferenceGraph::InterferenceGraph(const vector<Web>& webs) {
    
    // vertices
    for (const auto& w : webs) {
        graph_.addVertex(w.id);
    }

    // edges
    for (size_t i = 0; i < webs.size(); ++i) {
        for (size_t j = i + 1; j < webs.size(); ++j) {
            if (interferes(webs[i], webs[j])) {
                graph_.addBidirectionalEdge(webs[i].id, webs[j].id, 1.0);
            }
        }
    }
}


/**
 * @brief Checks if two webs interfere.
 * 
 * Computes shared lines and evaluates the presence of overlapping
 * definitions and last-uses to determine simultaneous liveness.
 * 
 * @complexity O(P log P), where P is max points per web.
 */
bool InterferenceGraph::interferes(const Web& a, const Web& b) {
    
    // disjoint line sets -> cannot interfere
    vector<int> shared;
    set_intersection(
        a.lineSet.begin(), a.lineSet.end(),
        b.lineSet.begin(), b.lineSet.end(),
        back_inserter(shared)
    );

    if (shared.empty()) return false;

    for (int L : shared) {
        // Determine each web's "profile" at line L
        // A web has only a def at L if (+) present and (-) and (\0) absent
        // See the specific case for optimization of registers (a is defined and b is last use)
        bool aOnlyDef     =  a.points.count({L, '+'})
                          && !a.points.count({L, '\0'})
                          && !a.points.count({L, '-'});

        bool bOnlyLastUse =  b.points.count({L, '-'})
                          && !b.points.count({L, '\0'})
                          && !b.points.count({L, '+'});

        bool bOnlyDef     =  b.points.count({L, '+'})
                          && !b.points.count({L, '\0'})
                          && !b.points.count({L, '-'});

        bool aOnlyLastUse =  a.points.count({L, '-'})
                          && !a.points.count({L, '\0'})
                          && !a.points.count({L, '+'});

        // The only non-interfering case at a shared line:
        //   one web is born (def) exactly where the other dies (last-use)
        if (aOnlyDef && bOnlyLastUse) continue;
        if (bOnlyDef && aOnlyLastUse) continue;

        // Any other overlap means both are live simultaneously
        return true;
    }

    return false;
}



/**
 * @brief Returns the number of neighbours of a vertex.
 * 
 * @param webId The ID of the web vertex.
 * @return The degree of the vertex, or -1 if it does not exist.
 * 
 * @complexity O(1) assuming fast vertex lookup.
 */
int InterferenceGraph::getDegree(int webId) const {
    const Vertex<int>* v = graph_.findVertex(webId);
    if (v == nullptr) return -1;
    return static_cast<int>(v->getAdj().size());
}

/**
 * @brief Returns the IDs of all interfering webs.
 * 
 * @param webId The ID of the web vertex.
 * @return A vector of neighbor IDs.
 * 
 * @complexity O(degree) where degree is the number of neighbours.
 */
vector<int> InterferenceGraph::getNeighbours(int webId) const {
    vector<int> result;
    const Vertex<int>* v = graph_.findVertex(webId);
    if (v == nullptr) return result;
    for (const Edge<int>* e : v->getAdj()) {
        result.push_back(e->getDest()->getInfo());
    }
    return result;
}

/**
 * @brief Prints the graph's vertices and edges.
 * 
 * Avoids duplicate edge output from the internal bidirectional representation.
 */
void InterferenceGraph::print() const {
    const auto& vset = graph_.getVertexSet();

    cout << "\n  -- Interference Graph --\n";
    cout << "  Vertices (" << vset.size() << "): ";
    for (const Vertex<int>* v : vset) {
        cout << "web" << v->getInfo() << " ";
    }
    cout << "\n";

    cout << "  Edges: ";
    bool anyEdge = false;

    // print each undirected edge once
    for (const Vertex<int>* v : vset) {
        for (const Edge<int>* e : v->getAdj()) {
            int u = v->getInfo();
            int w = e->getDest()->getInfo();
            if (u < w) { 
                cout << "(web" << u << ",web" << w << ") ";
                anyEdge = true;
            }
        }
    }
    if (!anyEdge) cout << "none";
    cout << "\n";
}
