#ifndef FREE_H
#define FREE_H

#include "DataTypes.h"

class Free {
public:
    static AllocationResult runFree(const ParseResult& data);
};

#endif // FREE_H