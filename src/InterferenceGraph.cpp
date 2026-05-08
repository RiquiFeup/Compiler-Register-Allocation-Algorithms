#include "../include/InterferenceGraph.h"
#include <iostream>
#include <algorithm>
#include <iterator>

using namespace std;

// ─────────────────────────────────────────────────────────────────────────────
// Constructor
// ─────────────────────────────────────────────────────────────────────────────

/**
 * Builds the interference graph in two passes:
 *   1. Add one vertex per web (keyed by id).
 *   2. Check every ordered pair (i < j) for interference and add a
 *      bidirectional edge if they interfere.
 *
 * We iterate the vector with two indices so we visit each pair exactly once.
 * The edge weight is set to 1.0 (required by Graph<T>::addBidirectionalEdge
 * but semantically irrelevant for interference graphs).
 */
InterferenceGraph::InterferenceGraph(const vector<Web>& webs) {
    // Pass 1 — vertices
    for (const auto& w : webs) {
        graph_.addVertex(w.id);
    }

    // Pass 2 — edges
    for (size_t i = 0; i < webs.size(); ++i) {
        for (size_t j = i + 1; j < webs.size(); ++j) {
            if (interferes(webs[i], webs[j])) {
                graph_.addBidirectionalEdge(webs[i].id, webs[j].id, 1.0);
            }
        }
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Interference check (static)
// ─────────────────────────────────────────────────────────────────────────────

/**
 * Algorithm (§2.5):
 *  1. Compute the set of lines shared by both webs using set_intersection on
 *     their lineSet members (already set<int>, so intersection is O(P)).
 *  2. For each shared line L:
 *       - If one web's ONLY presence at L is a definition (+) and the other's
 *         ONLY presence is a last-use (-), skip — the dying value is consumed
 *         before the new one is born (non-interfering).
 *       - Otherwise, both webs are simultaneously live at L → interfere.
 *  3. If no shared line triggers interference, return false.
 *
 * Note: set<ProgramPoint>::count({L, marker}) is correct here because
 * set uses ProgramPoint::operator< which orders by (line, marker), so count
 * finds elements via the same equivalence relation. No ambiguity.
 */
bool InterferenceGraph::interferes(const Web& a, const Web& b) {
    // Fast path: disjoint line sets → cannot interfere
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

// ─────────────────────────────────────────────────────────────────────────────
// Topology queries
// ─────────────────────────────────────────────────────────────────────────────

int InterferenceGraph::getDegree(int webId) const {
    const Vertex<int>* v = graph_.findVertex(webId);
    if (v == nullptr) return -1;
    return static_cast<int>(v->getAdj().size());
}

vector<int> InterferenceGraph::getNeighbours(int webId) const {
    vector<int> result;
    const Vertex<int>* v = graph_.findVertex(webId);
    if (v == nullptr) return result;
    for (const Edge<int>* e : v->getAdj()) {
        result.push_back(e->getDest()->getInfo());
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
// Debug print
// ─────────────────────────────────────────────────────────────────────────────

/**
 * Prints vertices and edges by id only.
 * Edges are printed once per pair (u < v) to avoid duplicate output from the
 * bidirectional representation.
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
    for (const Vertex<int>* v : vset) {
        for (const Edge<int>* e : v->getAdj()) {
            int u = v->getInfo();
            int w = e->getDest()->getInfo();
            if (u < w) { // print each undirected edge once
                cout << "(web" << u << ",web" << w << ") ";
                anyEdge = true;
            }
        }
    }
    if (!anyEdge) cout << "none";
    cout << "\n";
}
