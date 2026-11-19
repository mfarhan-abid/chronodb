#include "chronodb/ChronoDB.h"

// Every method below is a stub. Farhan (T-13) wires each one to its module once that module's task is done.
// Error texts must match PRD §14 exactly, e.g. "ERR version v9 does not exist (head is v6)".

namespace {
Status notImplemented(const char* task) {
    return Status{false, std::string("ERR not implemented yet (") + task + ")"};
}
}  // namespace

Status ChronoDB::set(const std::string& k, const std::string& v) {
    // TODO(Farhan, T-13): if txn open -> stage; else pavl::insert, versions.commit, latest.put, changes.record (needs T-04, T-07, T-08).
    (void)k; (void)v;
    return notImplemented("T-04");
}

Status ChronoDB::del(const std::string& k) {
    // TODO(Farhan, T-13): if txn open -> stage; else pavl::markDeleted; "ERR key not found" with no new version if absent (needs T-05).
    (void)k;
    return notImplemented("T-05");
}

bool ChronoDB::get(const std::string& k, std::string& out) const {
    // TODO(Farhan, T-13): latest.get (hash fast path, needs T-08). Decide D-06: should GET see staged values?
    (void)k; (void)out;
    return false;
}

Status ChronoDB::getAt(const std::string& k, int version, std::string& out, bool& found) const {
    // TODO(Farhan, T-13): check versions.exists(version) -> PRD §14 error; else pavl::get on rootOf(version) (needs T-04, T-07).
    (void)k; (void)version; (void)out;
    found = false;
    return notImplemented("T-07");
}

Status ChronoDB::range(const std::string& lo, const std::string& hi, int version, DynamicArray<KeyValue>& out) const {
    // TODO(Farhan, T-13): version -1 = head; validate version; pavl::range (needs T-06).
    (void)lo; (void)hi; (void)version; (void)out;
    return notImplemented("T-06");
}

Status ChronoDB::diff(int a, int b, DynamicArray<Change>& out) const {
    // TODO(Farhan, T-13): validate both versions; ::diff(rootOf(a), rootOf(b), out) (needs T-10).
    (void)a; (void)b; (void)out;
    return notImplemented("T-10");
}

Status ChronoDB::rollback(int v) {
    // TODO(Farhan, T-13): "ERR finish the transaction first" if txn open; commit(rootOf(v), author, "rollback to vN");
    // update the hash table per D-05 and record ChangeLog events (needs T-11).
    (void)v;
    return notImplemented("T-11");
}

Status ChronoDB::begin() {
    // TODO(Farhan, T-13): txn.begin(); "ERR nested transactions are not supported" if already open (needs T-09).
    (void)txn;   // placeholder use (silences -Wunused-private-field); delete when wired
    return notImplemented("T-09");
}

Status ChronoDB::commit(const std::string& msg) {
    // TODO(Farhan, T-13): "ERR no open transaction"; "nothing to commit" if empty; else apply ops in order -> ONE version (needs T-09).
    (void)msg;
    return notImplemented("T-09");
}

Status ChronoDB::abort() {
    // TODO(Farhan, T-13): "ERR no open transaction"; else txn.abort() (needs T-09).
    return notImplemented("T-09");
}

Status ChronoDB::history(const std::string& k, DynamicArray<ChangeEvent>& out) const {
    // TODO(Farhan, T-13): changes.history(k, out) (needs T-12).
    (void)k; (void)out;
    return notImplemented("T-12");
}

Status ChronoDB::blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const {
    // TODO(Farhan, T-13): changes.last(k, ev) -> "no history" if none; info = versions.info(ev.version) (needs T-12).
    (void)k; (void)ev; (void)info;
    return notImplemented("T-12");
}

void ChronoDB::setAuthor(const std::string& a) {
    // TODO(Farhan, T-13): store a; used on every following version (FR-11).
    (void)a;
}

int ChronoDB::head() const {
    // TODO(Farhan, T-13): versions.head() (needs T-07).
    return 0;
}

std::size_t ChronoDB::nodeCount() const {
    // TODO(Farhan, T-13): pool.allocated() (needs T-03).
    return 0;
}

const VersionInfo& ChronoDB::versionInfo(int v) const {
    // TODO(Farhan, T-13): versions.info(v) (needs T-07). Remove the placeholder.
    (void)v;
    static const VersionInfo placeholder{nullptr, "", "", 0};
    return placeholder;
}

std::size_t ChronoDB::keyCount() const {
    // TODO(Farhan, T-13): latest.size() (needs T-08).
    return 0;
}
