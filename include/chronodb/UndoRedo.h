#pragma once
// UndoRedo — two stacks of version ids (D-15, FR-22).
// Task T-25. Contract: TRD §5.8.

#include "chronodb/Stack.h"

class UndoRedo {
public:
    /// A normal change happened: push previousHead on undo, clear redo. Amortised O(1) (+ O(r) to clear redo).
    void recordChange(int previousHead);

    /// True if there is something to undo. O(1).
    bool canUndo() const;

    /// True if there is something to redo. O(1).
    bool canRedo() const;

    /// Returns the version to restore and pushes currentHead on redo (precondition: canUndo()). O(1).
    int undo(int currentHead);

    /// Returns the version to restore and pushes currentHead on undo (precondition: canRedo()). O(1).
    int redo(int currentHead);

private:
    Stack<int> undoStack;   // heads to go back to, most recent on top
    Stack<int> redoStack;   // heads undone, most recent on top
};
