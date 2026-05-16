#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include "../include/DataTypes.h"
#include <vector>
#include <map>
#include <set>
#include <string>

class Allocator {
public:
    AllocationResult runBasic(const ParseResult& data) const;
    AllocationResult runSplitting(const ParseResult& data) const;
    AllocationResult runSpilling(const ParseResult& data) const;

private:
    struct WebNode {
        int              id;
        std::string      variable;
        std::vector<ProgramPoint> points;
        int              reg   = -1;
        bool             spilled = false;
        bool             active  = true;

        bool isSpilled() const { return spilled; }
        int  degree(const std::vector<std::vector<bool>>& adj) const;
    };

    std::vector<WebNode> splitWeb(const WebNode& w) const;

    std::vector<WebNode> buildWebs(const std::vector<LiveRange>& ranges) const;

    bool rangesOverlap(const LiveRange& a, const LiveRange& b) const;

    std::vector<std::vector<bool>>
    buildInterference(const std::vector<WebNode>& webs) const;

    bool websInterfere(const WebNode& a, const WebNode& b) const;

    bool greedyColour(std::vector<WebNode>& webs,
                      const std::vector<std::vector<bool>>& adj,
                      int N) const;

    int activeDegree(int i,
                     const std::vector<WebNode>& webs,
                     const std::vector<std::vector<bool>>& adj) const;

    AllocationResult toResult(const std::vector<WebNode>& webs,
                              int registersUsed,
                              bool feasible) const;
};

#endif // ALLOCATOR_H