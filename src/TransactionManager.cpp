#include "chronodb/TransactionManager.h"

#include <cassert>

// Task T-11 (FR-08, D-06). The manager only STAGES operations; it never touches the tree, the hash table or the
// version table. That is what makes ABORT trivially atomic: dropping the stack leaves everything else untouched.
// COMMIT (in ChronoDB) takes the ops and applies them as ONE new version.

bool TransactionManager::begin() {
    if (open) return false;      // no nested transactions (D-06)
    open = true;
    return true;
}

bool TransactionManager::isOpen() const {
    return open;
}

std::size_t TransactionManager::staged() const {
    return ops.size();
}

void TransactionManager::stage(const StagedOp& op) {
    assert(open && "stage() without an open transaction");
    ops.push(op);
}

void TransactionManager::takeAll(DynamicArray<StagedOp>& outInOrder) {
    // The stack returns the NEWEST op first. Popping into a temporary array reverses the order once; reading that
    // array backwards reverses it again, giving staging order. Order matters: SET a 1; SET a 2 must end with a = 2.
    DynamicArray<StagedOp> newestFirst;
    while (!ops.empty()) {
        newestFirst.push_back(ops.top());
        ops.pop();
    }
    for (std::size_t i = newestFirst.size(); i > 0; --i) outInOrder.push_back(newestFirst[i - 1]);
    open = false;
}

void TransactionManager::abort() {
    ops.clear();
    open = false;
}
