#include "../include/WebSplitting.h"
#include "../include/ColorGraph.h"
#include <climits>
#include <iostream>
#include <algorithm>
#include <iterator>

using namespace std;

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

bool WebSplitting::isGapCut(const Web& w, int cutLine) {
    auto it = w.lineSet.find(cutLine);
    if (it == w.lineSet.end()) return false;
    
    auto nextIt = std::next(it);
    if (nextIt == w.lineSet.end()) return false;
    
    return (*nextIt - *it) > 1; // True se houver um salto > 1
}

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
 * @brief Run greedy coloring with splitting on currentWebs.
 * 
 * Algorithm flow:
 * 1. Incrementally attempts splits from s = 0 up to maxSplits.
 * 2. In each iteration, attempts graph coloring using ColorGraph::colorGraph.
 * 3. If feasible, returns immediately.
 * 4. If not feasible and s == maxSplits, aborts and returns infeasible.
 * 5. Otherwise, finds the best web to split based on score (removed interferences),
 *    gap properties, degree, and tiebreakers.
 * 6. Executes the split, updating the webs list, increments s, and retries coloring.
 * 
 * @complexity O(S * W * E), where S is maxSplits, W is number of webs, and E is edges.
 */
AllocationResult WebSplitting::allocateWithSplitting(std::vector<Web> currentWebs, int numRegisters, int maxSplits)
{
    AllocationResult finalResult;
    std::vector<SplitEvent> splitsRecord;

    for (int s = 0; s <= maxSplits; ++s)
    {

        // Attempt coloring 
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
