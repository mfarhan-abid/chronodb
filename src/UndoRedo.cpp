#include "chronodb/UndoRedo.h"

#include <cassert>

// Task T-25 (FR-22, D-15): two stacks of version ids.
//   - A normal change (SET, DEL, COMMIT, ROLLBACK) pushes the head it replaced onto undo and clears redo.
//   - UNDO pops the version to go back to and remembers the current head on redo; REDO is the mirror.
// ChronoDB then creates a NEW version whose root is that version's root: history is never erased, and moving
// is O(1) because a version is just a root pointer.

void UndoRedo::recordChange(int previousHead) {
    undoStack.push(previousHead);
    redoStack.clear();               // a new change makes the old "future" unreachable
}

bool UndoRedo::canUndo() const {
    return !undoStack.empty();
}

bool UndoRedo::canRedo() const {
    return !redoStack.empty();
}

int UndoRedo::undo(int currentHead) {
    assert(canUndo() && "undo with nothing to undo");
    const int target = undoStack.top();
    undoStack.pop();
    redoStack.push(currentHead);
    return target;
}

int UndoRedo::redo(int currentHead) {
    assert(canRedo() && "redo with nothing to redo");
    const int target = redoStack.top();
    redoStack.pop();
    undoStack.push(currentHead);
    return target;
}
