#include "../include/WebBuilder.h"
#include <map>
#include <set>
#include <algorithm>
#include <iterator>

using namespace std;

// Helper to check if two webs intersect
static bool websIntersect(const Web& w1, const Web& w2) {
    // Check if there is any common line number
    for (int line : w1.lineSet) {
        if (w2.lineSet.find(line) != w2.lineSet.end()) {
            return true;
        }
    }
    return false;
}

// Helper to merge w2 into w1
static void mergeWebs(Web& w1, const Web& w2) {
    // Merge lineSet
    w1.lineSet.insert(w2.lineSet.begin(), w2.lineSet.end());

    // Merge points
    w1.points.insert(w2.points.begin(), w2.points.end());
}

vector<Web> WebBuilder::buildWebs(const vector<LiveRange>& liveRanges) {
    // 1. Group LiveRanges by variable
    map<string, vector<Web>> varsToWebs;

    for (const auto& lr : liveRanges) {
        Web newWeb;
        newWeb.variable = lr.variable;
        newWeb.points.insert(lr.points.begin(), lr.points.end());
        
        for (const auto& p : lr.points) {
            newWeb.lineSet.insert(p.line);
        }
        
        varsToWebs[lr.variable].push_back(newWeb);
    }

    // 2. Iteratively merge intersecting webs for each variable
    vector<Web> finalWebs;

    for (auto& pair : varsToWebs) {
        vector<Web>& webs = pair.second;
        bool mergedAny = true;

        while (mergedAny) {
            mergedAny = false;
            for (size_t i = 0; i < webs.size(); ++i) {
                for (size_t j = i + 1; j < webs.size(); ++j) {
                    if (websIntersect(webs[i], webs[j])) {
                        // Merge j into i
                        mergeWebs(webs[i], webs[j]);
                        // Remove j
                        webs.erase(webs.begin() + j);
                        mergedAny = true;
                        break; // break the inner loop to restart with new size
                    }
                }
                if (mergedAny) break; // restart outer loop to re-evaluate with merged web
            }
        }

        // Add the fully merged webs for this variable to the final list
        for (const auto& w : webs) {
            finalWebs.push_back(w);
        }
    }

    // 3. Post-processing: keep only one ProgramPoint per line when markers overlap.
    for (auto& w : finalWebs) {
        vector<ProgramPoint> toRemove;
        vector<ProgramPoint> toAdd;
        map<int, set<char>> markersByLine;

        for (const auto& pp : w.points) {
            markersByLine[pp.line].insert(pp.marker);
        }

        for (const auto& entry : markersByLine) {
            int line = entry.first;
            const set<char>& markers = entry.second;
            bool hasNeutral = markers.count('\0') > 0;
            bool hasDef = markers.count('+') > 0;
            bool hasLastUse = markers.count('-') > 0;

            if (hasNeutral && (hasDef || hasLastUse)) {
                toRemove.push_back({line, '+'});
                toRemove.push_back({line, '-'});
            }
            else if (hasDef && hasLastUse) {
                toRemove.push_back({line, '+'});
                toRemove.push_back({line, '-'});
                toAdd.push_back({line, '\0'});
            }
        }

        for (const auto& pp : toRemove) w.points.erase(pp);
        for (const auto& pp : toAdd)    w.points.insert(pp);
        // lineSet remains unchanged
    }

    // 4. Assign sequential IDs (0-based) — enables O(1) access via webs[id]
    int nextId = 0;
    for (auto& w : finalWebs) {
        w.id = nextId++;
    }

    return finalWebs;
}
