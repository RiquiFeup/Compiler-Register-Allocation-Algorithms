#ifndef FREE_H
#define FREE_H

#include "DataTypes.h"

/**
 * @brief Custom Register Allocation Algorithm (T2.4)
 *
 * Implements a hybrid strategy that iterates up to the number of webs.
 * It strictly attempts to use Splitting first, falling back to Spilling 
 * only when necessary, minimizing overall memory overhead.
 */
class Free {
public:
    /**
     * @brief Executes the custom Free algorithm on the parsed data.
     *
     * @param data Parsed input containing live ranges and available registers.
     * @return     The result of the register allocation.
     * 
     * @complexity O(W^2 * (V^2 + E)), where W is the number of max splits/spills, 
     *             V is the number of webs, and E is the number of edges.
     */
    static AllocationResult runFree(const ParseResult& data);
};

#endif // FREE_H