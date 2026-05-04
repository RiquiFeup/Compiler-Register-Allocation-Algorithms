#ifndef WEBBUILDER_H
#define WEBBUILDER_H

#include "../include/DataTypes.h"
#include <vector>

/**
 * @brief Constructs webs from raw parsed live ranges.
 */
class WebBuilder {
public:
    /**
     * @brief Converts parsed LiveRanges into Webs by merging those that intersect.
     * @param liveRanges The raw live ranges parsed from the input file.
     * @return A set of constructed Web objects with assigned IDs.
     */
    static std::set<Web> buildWebs(const std::vector<LiveRange>& liveRanges);
};

#endif // WEBBUILDER_H
