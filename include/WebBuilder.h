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
     * @return A vector of constructed Web objects with sequentially assigned IDs (0-based).
     *         Webs are ordered by id, enabling O(1) access via webs[id].
     */
    static std::vector<Web> buildWebs(const std::vector<LiveRange>& liveRanges);
};

#endif // WEBBUILDER_H
