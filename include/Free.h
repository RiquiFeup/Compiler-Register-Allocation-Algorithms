#ifndef FREE_H
#define FREE_H

#include "Allocator.h"

class Free : public Allocator {
public:
    AllocationResult runFree(const ParseResult& data) const;
};

#endif // FREE_H