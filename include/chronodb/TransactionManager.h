#pragma once
// TransactionManager — BEGIN / COMMIT / ABORT using our own Stack of staged operations.
// Owner: Farhan (T-11). Contract: TRD §5.8. D-06: one COMMIT = one version; no nesting.

#include <cstddef>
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

    /// Number of staged operations (smart prompt). O(1).
    std::size_t staged() const;

    /// Stages one SET/DEL. Amortised O(1).
    void stage(const StagedOp& op);

    /// Moves all staged ops to outInOrder in staging order, empties the stack, closes the transaction. O(m).
    void takeAll(DynamicArray<StagedOp>& outInOrder);

    /// Discards all staged ops and closes the transaction; touches nothing else (AC-08). O(m).
    void abort();

private:
    // TODO(Farhan, T-11): a Stack<StagedOp> and an "open" flag. The stack gives ops back LIFO:
    // COMMIT must apply them in staging order (SET a 1; SET a 2 must leave a = 2).
};
