#include "chronodb/TransactionManager.h"

bool TransactionManager::begin() {
    // TODO(Farhan, T-11): open a transaction; false if one is already open (D-06, no nesting).
    return false;
}

bool TransactionManager::isOpen() const {
    // TODO(Farhan, T-11): return the open flag.
    return false;
}

std::size_t TransactionManager::staged() const {
    // TODO(Farhan, T-11): number of staged ops.
    return 0;
}

void TransactionManager::stage(const StagedOp& op) {
    // TODO(Farhan, T-11): push op on the stack (TRD §5.8).
    (void)op;
}

void TransactionManager::takeAll(DynamicArray<StagedOp>& outInOrder) {
    // TODO(Farhan, T-11): empty the stack into outInOrder in STAGING order (the stack is LIFO), close the txn.
    (void)outInOrder;
}

void TransactionManager::abort() {
    // TODO(Farhan, T-11): drop every staged op and close the txn; touch nothing else (AC-08).
}
