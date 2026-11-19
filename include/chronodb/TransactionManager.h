#pragma once
// TransactionManager — BEGIN / COMMIT / ABORT using our own Stack of staged operations.
// Owner: Farhan (T-09). Contract: TRD §5.7. D-06: one COMMIT = one version; no nesting.

#include <string>

#include "chronodb/DynamicArray.h"
#include "chronodb/Stack.h"

struct StagedOp {
    enum Kind { SET, DEL } kind;
    std::string key, value;
};

class TransactionManager {
public:
    /// Opens a transaction; false if one is already open (no nesting). O(1).
    bool begin();

    /// True while a transaction is open. O(1).
    bool isOpen() const;

    /// Stages one SET/DEL for the open transaction. Amortised O(1).
    void stage(const StagedOp& op);

    /// Moves all staged ops to outInOrder in the order they were staged, empties the stack, closes the transaction. O(m).
    void takeAll(DynamicArray<StagedOp>& outInOrder);

    /// Discards all staged ops and closes the transaction; touches nothing else. O(m).
    void abort();

private:
    // TODO(Farhan, T-09): a Stack<StagedOp> and an "open" flag. A stack gives ops back LIFO:
    // think about the order COMMIT must apply them in (SET a 1; SET a 2 must leave a = 2).
};
