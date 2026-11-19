#include "chronodb/PointerSet.h"

PointerSet::PointerSet() {
    // TODO(Hamza, T-15): allocate a power-of-two slot array, all empty (TRD §5.4).
}

PointerSet::~PointerSet() {
    // TODO(Hamza, T-15): free the slot array.
}

bool PointerSet::insert(const void* p) {
    // TODO(Hamza, T-15): mix the address bits, probe linearly to p or an empty slot; grow before the load gets high.
    (void)p;
    return false;
}

bool PointerSet::contains(const void* p) const {
    // TODO(Hamza, T-15): probe from the hashed slot until p or an empty slot.
    (void)p;
    return false;
}

std::size_t PointerSet::size() const {
    // TODO(Hamza, T-15): number of stored pointers.
    return 0;
}

void PointerSet::clear() {
    // TODO(Hamza, T-15): mark every slot empty.
}
