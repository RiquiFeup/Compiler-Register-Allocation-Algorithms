#include "../include/Allocator.h"
#include <algorithm>
#include <iostream>
#include <stack>
#include <climits>
#include <set>

using namespace std;

AllocationResult Allocator::runBasic(const ParseResult& data) const {
    int N = data.config.registers;

    vector<WebNode> webs = buildWebs(data.liveRanges);
    auto adj             = buildInterference(webs);

    bool ok = greedyColour(webs, adj, N);

    if (!ok) {
        for (auto& w : webs) {
            w.reg     = -1;
            w.spilled = true;
        }
        cerr << " Basic allocation infeasible with "
             << N << " register(s).\n";
        return toResult(webs, 0, false);
    }

    set<int> used;
    for (const auto& w : webs)
        if (!w.spilled && w.reg >= 0) used.insert(w.reg);

    return toResult(webs, (int)used.size(), true);
}

AllocationResult Allocator::runSpilling(const ParseResult& data) const {
    int N        = data.config.registers;
    int maxSpill = data.config.algorithmParam;

    vector<WebNode> webs = buildWebs(data.liveRanges);
    auto adj             = buildInterference(webs);

    int spillsUsed = 0;

    while (true) {
        for (auto& w : webs)
            if (!w.spilled) { w.reg = -1; w.active = true; }

        bool ok = greedyColour(webs, adj, N);
        if (ok) break;

        if (spillsUsed >= maxSpill) {
            cerr << "Spilling allocation infeasible: "
                 << "could not colour graph after " << maxSpill
                 << " spill(s).\n";
            for (auto& w : webs)
                if (w.reg < 0) { w.spilled = true; w.active = false; }
            for (auto& w : webs) { w.reg = -1; w.spilled = true; }
            return toResult(webs, 0, false);
        }

        int best = -1;
        int bestDeg    =  -1;
        int bestPoints = INT_MAX;

        for (int i = 0; i < (int)webs.size(); ++i) {
            if (!webs[i].active || webs[i].spilled) continue;
            int deg    = activeDegree(i, webs, adj);
            int npts   = (int)webs[i].points.size();

            bool better = false;
            if (deg > bestDeg)                        better = true;
            else if (deg == bestDeg && npts < bestPoints) better = true;

            if (better) {
                best       = i;
                bestDeg    = deg;
                bestPoints = npts;
            }
        }

        if (best == -1) break;

        webs[best].spilled = true;
        webs[best].active  = false;
        webs[best].reg     = -1;
        ++spillsUsed;

        cerr << "Spilling web" << webs[best].id
             << " (var=" << webs[best].variable
             << ", degree=" << bestDeg
             << ", points=" << bestPoints << ")\n";
    }

    set<int> used;
    for (const auto& w : webs)
        if (!w.spilled && w.reg >= 0) used.insert(w.reg);

    if (spillsUsed > 0)
        cerr << "Spilling allocation succeeded after "
             << spillsUsed << " spill(s).\n";

    return toResult(webs, (int)used.size(), true);
}

AllocationResult Allocator::runSplitting(const ParseResult& data) const {
    int N        = data.config.registers;
    int maxSplit = data.config.algorithmParam;

    vector<WebNode> webs = buildWebs(data.liveRanges);
    auto adj             = buildInterference(webs);

    int splitsUsed = 0;

    while (true) {
        for (auto& w : webs)
            if (!w.spilled) { w.reg = -1; w.active = true; }

        bool ok = greedyColour(webs, adj, N);
        if (ok) break;

        if (splitsUsed >= maxSplit) {
            cerr << "Splitting allocation infeasible: "
                 << "could not colour graph after " << maxSplit
                 << " split(s).\n";
            for (auto& w : webs)
                if (w.reg < 0) { w.spilled = true; w.active = false; }
            for (auto& w : webs) { w.reg = -1; w.spilled = true; }
            return toResult(webs, 0, false);
        }

        int best = -1;
        int bestDeg    = -1;
        int bestPoints = -1;

        for (int i = 0; i < (int)webs.size(); ++i) {
            if (!webs[i].active || webs[i].spilled) continue;
            int deg    = activeDegree(i, webs, adj);
            int npts   = (int)webs[i].points.size();

            bool better = false;
            if (deg > bestDeg)                         better = true;
            else if (deg == bestDeg && npts > bestPoints) better = true;

            if (better) {
                best       = i;
                bestDeg    = deg;
                bestPoints = npts;
            }
        }

        if (best == -1) break;

        vector<WebNode> splitParts = splitWeb(webs[best]);
        
        cerr << "Splitting web" << webs[best].id
             << " (var=" << webs[best].variable
             << ", degree=" << bestDeg
             << ", points=" << bestPoints << ")\n"
             << "       into web" << splitParts[0].id
             << " (points=" << splitParts[0].points.size() << ")"
             << " and web" << splitParts[1].id
             << " (points=" << splitParts[1].points.size() << ")\n";

        webs.erase(webs.begin() + best);
        for (auto& w : webs) {
            if (w.id > splitParts[0].id) {
                w.id -= 1;
            }
        }
        splitParts[0].id = (int)webs.size();
        splitParts[1].id = (int)webs.size() + 1;
        webs.push_back(splitParts[0]);
        webs.push_back(splitParts[1]);

        adj = buildInterference(webs);
        ++splitsUsed;
    }

    set<int> used;
    for (const auto& w : webs)
        if (!w.spilled && w.reg >= 0) used.insert(w.reg);

    if (splitsUsed > 0)
        cerr << "Splitting allocation succeeded after "
             << splitsUsed << " split(s).\n";

    return toResult(webs, (int)used.size(), true);
}

vector<Allocator::WebNode>
Allocator::splitWeb(const WebNode& w) const {
    vector<WebNode> result;

    vector<ProgramPoint> sorted = w.points;
    sort(sorted.begin(), sorted.end());

    size_t mid = sorted.size() / 2;

    WebNode w1;
    w1.variable = w.variable;
    w1.points.assign(sorted.begin(), sorted.begin() + mid);
    w1.reg      = -1;
    w1.spilled  = false;
    w1.active   = true;

    WebNode w2;
    w2.variable = w.variable;
    w2.points.assign(sorted.begin() + mid, sorted.end());
    w2.reg      = -1;
    w2.spilled  = false;
    w2.active   = true;

    result.push_back(w1);
    result.push_back(w2);

    return result;
}

vector<Allocator::WebNode>
Allocator::buildWebs(const vector<LiveRange>& ranges) const {

    map<string, vector<LiveRange>> byVar;
    for (const auto& lr : ranges)
        byVar[lr.variable].push_back(lr);

    vector<WebNode> webs;
    int nextId = 0;

    for (auto& [varName, lrList] : byVar) {
        vector<LiveRange> groups = lrList;

        bool merged = true;
        while (merged) {
            merged = false;
            for (int i = 0; i < (int)groups.size() && !merged; ++i) {
                for (int j = i + 1; j < (int)groups.size() && !merged; ++j) {
                    if (rangesOverlap(groups[i], groups[j])) {
                        for (const auto& pp : groups[j].points)
                            groups[i].points.push_back(pp);
                        groups.erase(groups.begin() + j);
                        merged = true;
                    }
                }
            }
        }

        for (const auto& g : groups) {
            WebNode w;
            w.id       = nextId++;
            w.variable = varName;
            w.points   = g.points;
            webs.push_back(w);
        }
    }

    return webs;
}

bool Allocator::rangesOverlap(const LiveRange& a, const LiveRange& b) const {
    for (const auto& pa : a.points) {
        for (const auto& pb : b.points) {
            if (pa.line == pb.line) {
                return true;
            }
        }
    }
    return false;
}

vector<vector<bool>>
Allocator::buildInterference(const vector<WebNode>& webs) const {
    int W = (int)webs.size();
    vector<vector<bool>> adj(W, vector<bool>(W, false));

    for (int i = 0; i < W; ++i) {
        for (int j = i + 1; j < W; ++j) {
            if (websInterfere(webs[i], webs[j])) {
                adj[i][j] = true;
                adj[j][i] = true;
            }
        }
    }
    return adj;
}

bool Allocator::websInterfere(const WebNode& a, const WebNode& b) const {
    for (const auto& pa : a.points) {
        for (const auto& pb : b.points) {
            if (pa.line != pb.line) continue;

            bool aIsLastUse = (pa.marker == '-');
            bool bIsDef     = (pb.marker == '+');
            bool bIsLastUse = (pb.marker == '-');
            bool aIsDef     = (pa.marker == '+');

            if ((aIsLastUse && bIsDef) || (bIsLastUse && aIsDef))
                continue;

            return true;
        }
    }
    return false;
}

bool Allocator::greedyColour(vector<WebNode>& webs,
                             const vector<vector<bool>>& adj,
                             int N) const {
    int W = (int)webs.size();

    for (auto& w : webs)
        if (!w.spilled) { w.reg = -1; w.active = true; }

    stack<int> S;

    bool progress = true;
    while (progress) {
        progress = false;

        int activeCount = 0;
        for (const auto& w : webs)
            if (w.active && !w.spilled) ++activeCount;
        if (activeCount == 0) break;

        for (int i = 0; i < W; ++i) {
            if (!webs[i].active || webs[i].spilled) continue;
            if (activeDegree(i, webs, adj) < N) {
                webs[i].active = false;
                S.push(i);
                progress = true;
            }
        }

        if (!progress) {
            return false;
        }
    }

    while (!S.empty()) {
        int i = S.top(); S.pop();
        webs[i].active = true;

        set<int> usedColors;
        for (int j = 0; j < W; ++j) {
            if (j == i) continue;
            if (!adj[i][j]) continue;
            if (webs[j].reg >= 0) usedColors.insert(webs[j].reg);
        }

        int color = 0;
        while (usedColors.count(color)) ++color;

        if (color >= N) return false;

        webs[i].reg = color;
    }

    return true;
}

int Allocator::activeDegree(int i,
                             const vector<WebNode>& webs,
                             const vector<vector<bool>>& adj) const {
    int deg = 0;
    for (int j = 0; j < (int)webs.size(); ++j) {
        if (j == i) continue;
        if (adj[i][j] && webs[j].active && !webs[j].spilled)
            ++deg;
    }
    return deg;
}

AllocationResult Allocator::toResult(const vector<WebNode>& webs,
                                     int registersUsed,
                                     bool feasible) const {
    AllocationResult res;
    res.registersUsed = registersUsed;
    res.feasible      = feasible;

    for (const auto& wn : webs) {
        Web w;
        w.id      = wn.id;
        w.reg     = wn.reg;
        w.points  = wn.points;

        sort(w.points.begin(), w.points.end());

        res.webs.push_back(w);
    }

    return res;
}