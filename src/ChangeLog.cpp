#include "chronodb/ChangeLog.h"

ChangeLog::ChangeLog() {
    // TODO(Shivam, T-12): initialise your key -> events storage (decide D-09 first).
}

ChangeLog::~ChangeLog() {
    // TODO(Shivam, T-12): free every event list (AC-12).
}

void ChangeLog::record(const std::string& key, int version, const std::string& value, bool deleted) {
    // TODO(Shivam, T-12): append {version, value, deleted} to key's list (FR-09, TRD §5.5).
    (void)key; (void)version; (void)value; (void)deleted;
}

void ChangeLog::history(const std::string& key, DynamicArray<ChangeEvent>& out) const {
    // TODO(Shivam, T-12): append key's events oldest first; nothing if the key was never changed.
    (void)key; (void)out;
}

bool ChangeLog::last(const std::string& key, ChangeEvent& out) const {
    // TODO(Shivam, T-12): latest event of key for BLAME (FR-10); false if none.
    (void)key; (void)out;
    return false;
}
