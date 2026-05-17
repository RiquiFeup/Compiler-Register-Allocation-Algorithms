#include "../include/WebSplitting.h"
#include "../include/ColorGraph.h"
#include <climits>
#include <iostream>
#include <algorithm>
#include <iterator>

using namespace std;

/**
 * @brief Collects all valid cut points for a web.
 * 
 * Returns all lines except the last, as a cut after the last line
 * produces an empty right-hand sub-web.
 * 
 * @param w The web to analyse.
 * @return Sorted vector of candidate cut lines.
 * 
 * @complexity O(L) where L is the number of lines in the web.
 */
std::vector<int> WebSplitting::findSplitBoundaries(const Web &w)
{
    std::vector<int> boundaries;
    if (w.lineSet.size() <= 1) return boundaries;
    
    auto it = w.lineSet.begin();
    auto end = std::prev(w.lineSet.end()); // Ignoramos o último ponto  
    for (; it != end; ++it) {
        boundaries.push_back(*it);
    }
    return boundaries;
}

/**
 * @brief Checks whether a cut falls in a gap (no consecutive lines).
 * 
 * A gap cut is preferred heuristically as it introduces no live-range
 * overlap at the boundary.
 * 
 * @param w       The web being cut.
 * @param cutLine The candidate cut line.
 * @return True if the successor line is non-consecutive.
 * 
 * @complexity O(log L) where L is the number of lines in the web.
 */
bool WebSplitting::isGapCut(const Web& w, int cutLine) {
    auto it = w.lineSet.find(cutLine);
    if (it == w.lineSet.end()) return false;
    
    auto nextIt = std::next(it);
    if (nextIt == w.lineSet.end()) return false;
    
    return (*nextIt - *it) > 1; // True se houver um salto > 1
}

/**
 * @brief Simulates the interference reduction of splitting w at cutLine.
 * 
 * Counts neighbours that overlap only the left half, only the right half,
 * or both. Score = leftOnly + rightOnly - 2*both (higher is better).
 * 
 * @param w           The web to split.
 * @param cutLine     The candidate cut line.
 * @param ig          The interference graph.
 * @param currentWebs The current web set.
 * @return The split score (higher = more interference removed).
 * 
 * @complexity O(degree * L log L) where L is max lines per web.
 */
int WebSplitting::simulateSplitScore(const Web &w,
                                     int cutLine,
                                     const InterferenceGraph &ig,
                                     const std::vector<Web> &currentWebs)
{
    
    // Partition this web's lines at the cut point
    std::set<int> leftLines, rightLines; 
    for (int line : w.lineSet)
    {
        if (line <= cutLine)
            leftLines.insert(line);
        else
            rightLines.insert(line);
    }

    int leftOnly = 0, rightOnly = 0, both = 0;
    std::vector<int> sharedLeft, sharedRight;  

    for (int nbId : ig.getNeighbours(w.id))
    {
        // neighbour must still exist in currentWebs
        if (nbId >= (int)currentWebs.size())
            continue;
        const std::set<int> &nbLines = currentWebs[nbId].lineSet;

        sharedLeft.clear();
        sharedRight.clear();

        // Use set_intersection
        std::set_intersection(nbLines.begin(), nbLines.end(),
                              leftLines.begin(), leftLines.end(),
                              std::back_inserter(sharedLeft));
        std::set_intersection(nbLines.begin(), nbLines.end(),
                              rightLines.begin(), rightLines.end(),
                              std::back_inserter(sharedRight));

        bool hitsLeft = !sharedLeft.empty();
        bool hitsRight = !sharedRight.empty();

        if (hitsLeft && hitsRight)
            both++;
        else if (hitsLeft)
            leftOnly++;
        else if (hitsRight)
            rightOnly++;
    }

    return leftOnly + rightOnly - 2 * both;
}

/**
 * @brief Applies a split to the web at webIdx, cutting at cutLine.
 * 
 * Replaces the original web with two sub-webs (_A and _B), records the
 * split event, and reassigns sequential IDs to the whole web vector.
 * 
 * @param currentWebs  The current web set (modified in place).
 * @param webIdx       Index of the web to split.
 * @param cutLine      The line at which to cut.
 * @param splitsRecord Accumulator for split events.
 * 
 * @complexity O(P + W) where P is points in the web and W is total webs.
 */
void WebSplitting::executeSplit(std::vector<Web> &currentWebs, int webIdx, int cutLine, std::vector<SplitEvent> &splitsRecord)
{
    Web orig = currentWebs[webIdx];

    // Output record for processing
    splitsRecord.push_back({orig.variable, orig.id, cutLine});

    Web w1, w2;
    w1.variable = orig.variable + "_A";
    w2.variable = orig.variable + "_B";

    for (const ProgramPoint &pp : orig.points)
    {
        if (pp.line <= cutLine)
        {
            w1.points.insert(pp);
            w1.lineSet.insert(pp.line);
        }
        else
        {
            w2.points.insert(pp);
            w2.lineSet.insert(pp.line);
        }
    }

    // Replace original with the two sub-webs
    currentWebs.erase(currentWebs.begin() + webIdx);
    currentWebs.push_back(w1);
    currentWebs.push_back(w2);

    // Rebuild ids so that webs[i].id == i
    for (int i = 0; i < (int)currentWebs.size(); ++i)
        currentWebs[i].id = i;
}

/**
 * @brief Runs greedy coloring with web splitting.
 * 
 * Incrementally attempts to split congested webs up to maxSplits. If coloring fails,
 * heuristically finds the optimal split boundary (maximizing removed interferences,
 * preferring empty gaps) and breaks the web in two.
 * 
 * @complexity O(S * W * E), where S is maxSplits, W is webs, and E is edges.
 */
AllocationResult WebSplitting::allocateWithSplitting(std::vector<Web> currentWebs, int numRegisters, int maxSplits)
{
    AllocationResult finalResult;
    std::vector<SplitEvent> splitsRecord;

    for (int s = 0; s <= maxSplits; ++s)
    {
        // Attempt coloring with the current state
        InterferenceGraph ig(currentWebs);
        AllocationResult result = ColorGraph::colorGraph(currentWebs, ig, numRegisters);
        result.splits = splitsRecord; // keep accumulated splits

        if (result.feasible)
        {
            finalResult = result;
            break;
        }

        if (s == maxSplits)
        {
            // No splits left - declare infeasible
            finalResult = result;
            break;
        }

        // Find the best (web, cutLine) 
        int bestWebId = -1;
        int bestCutLine = -1;

        int bestScore = INT_MIN;
        bool bestIsGap = false;
        int bestDegree = -1;

        // Evaluate all possible splits to find the best candidate
        for (const Web &w : currentWebs)
        {
            int wDegree = ig.getDegree(w.id);
            if (wDegree < numRegisters)
                continue; // not a problem node

            std::vector<int> boundaries = findSplitBoundaries(w);
            if (boundaries.empty())
                continue; // cannot be split

            for (int cutLine : boundaries)
            {
                int sc = simulateSplitScore(w, cutLine, ig, currentWebs); // score -> corte natural -> maior grau -> menor web id
                bool gap = isGapCut(w, cutLine);

                bool isBetter = false;
                
                if (sc > bestScore) {
                    isBetter = true;
                } 
                else if (sc == bestScore) {
                    if (gap && !bestIsGap) {
                        isBetter = true;
                    } 
                    else if (gap == bestIsGap) {
                        if (wDegree > bestDegree) {
                            isBetter = true;
                        }
                        else if (wDegree == bestDegree && w.id < bestWebId) {
                            isBetter = true;
                        }
                    }
                }

                if (isBetter)
                {
                    bestScore = sc;
                    bestIsGap = gap;
                    bestDegree = wDegree;
                    bestWebId = w.id;
                    bestCutLine = cutLine;
                }
            }
        }

        if (bestWebId == -1)
        {
            // Every high-degree web is contiguous 
            finalResult = result;
            break;
        }

        executeSplit(currentWebs, bestWebId, bestCutLine, splitsRecord);
    }

    return finalResult;
}
