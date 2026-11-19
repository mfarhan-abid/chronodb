#include "chronodb/UndoRedo.h"

void UndoRedo::recordChange(int previousHead) {
    // TODO(Farhan, T-25): push previousHead on undo; clear redo (any new change kills redo history, D-15).
    (void)previousHead;
}

bool UndoRedo::canUndo() const {
    // TODO(Farhan, T-25): undo stack not empty.
    return false;
}

bool UndoRedo::canRedo() const {
    // TODO(Farhan, T-25): redo stack not empty.
    return false;
}

int UndoRedo::undo(int currentHead) {
    // TODO(Farhan, T-25): pop target from undo, push currentHead on redo, return target.
    (void)currentHead;
    return 0;
}

int UndoRedo::redo(int currentHead) {
    // TODO(Farhan, T-25): pop target from redo, push currentHead on undo, return target.
    (void)currentHead;
    return 0;
}
