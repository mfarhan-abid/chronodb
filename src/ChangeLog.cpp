#include "chronodb/ChangeLog.h"

ChangeLog::ChangeLog() {
    // TODO(Shivam, T-13): initialise your key -> events storage (D-09).
}

ChangeLog::~ChangeLog() {
    // TODO(Shivam, T-13): free every event list (AC-12).
}

void ChangeLog::record(const std::string& key, const ChangeEvent& ev) {
    // TODO(Shivam, T-13): append ev to key's list (FR-09; ROLLBACK/UNDO/REDO events come from Diff, TRD §5.6).
    (void)key; (void)ev;
}

void ChangeLog::history(const std::string& key, DynamicArray<ChangeEvent>& out) const {
    // TODO(Shivam, T-13): append key's events oldest first; nothing if never changed.
    (void)key; (void)out;
}

bool ChangeLog::last(const std::string& key, ChangeEvent& out) const {
    // TODO(Shivam, T-13): latest event of key (BLAME, FR-10); false if none.
    (void)key; (void)out;
    return false;
}
