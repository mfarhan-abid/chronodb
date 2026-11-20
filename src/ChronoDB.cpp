#include "chronodb/ChronoDB.h"

#include "chronodb/Merkle.h"
#include "chronodb/PointerSet.h"

// Task T-14: the facade. One method per command; it owns every module and keeps two invariants:
//   H-1  the hash table always equals the head version's tree (every change updates both);
//   S-1  every version is sealed when it is committed (VersionTable::commit).
// Also: T-12 (ROLLBACK keeps H-1 via D-05) and T-25 (UNDO/REDO).
//
// Decisions made here (recorded in TRD §11):
//   D-05  After ROLLBACK / UNDO / REDO / COMMIT, the hash table and the ChangeLog are updated by applying
//         Diff(old head, new head): O(d log n) when few keys differ, O(n) worst case. One mechanism feeds both.
//   D-06  GET inside a transaction reads the committed head, not the staged values (no read-your-writes).
//   COMMIT is all-or-nothing: if a staged DEL names a missing key, nothing is applied and the transaction closes.

namespace {

Status notImplemented(const char* task) {
    return Status{false, std::string("not implemented yet (") + task + ")"};
}

std::string lower(const std::string& s) {
    std::string r = s;
    for (char& c : r) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return r;
}

// "v12" / "V12": true and n = 12. At most 9 digits, so no overflow.
bool parseVersionNumber(const std::string& r, int& n) {
    if (r.size() < 2 || r.size() > 10 || (r[0] != 'v' && r[0] != 'V')) return false;
    int v = 0;
    for (std::size_t i = 1; i < r.size(); ++i) {
        if (r[i] < '0' || r[i] > '9') return false;
        v = v * 10 + (r[i] - '0');
    }
    n = v;
    return true;
}

Status ok(const std::string& message) {
    return Status{true, message};
}

Status fail(const std::string& message) {
    return Status{false, message};
}

const char* const BUSY = "finish the transaction first";

}  // namespace

// ---------------------------------------------------------------- helpers

const AVLNode* ChronoDB::headRoot() const {
    return versionTable.rootOf(versionTable.head());
}

int ChronoDB::commitVersion(const AVLNode* root, const std::string& msg, std::size_t newNodes) {
    const std::size_t live = latest.size();      // the hash table holds exactly the live keys at head (H-1)
    copyEverything += live;                      // what copy-everything would have allocated for this version
    // Times must never decrease (binary search, D-13). CLOCK refuses to go back; this also covers CLOCK REAL after
    // a simulated future time.
    long long time = clk.now();
    const long long headTime = versionTable.info(versionTable.head()).time;
    if (time < headTime) time = headTime;
    return versionTable.commit(root, author, msg, time, live, newNodes);
}

void ChronoDB::applyHeadChange(const AVLNode* oldRoot, const AVLNode* newRoot, int version, const char* cause) {
    DynamicArray<Change> changed;
    DiffStats stats{0, 0, 0, 0, 0};
    ::diff(oldRoot, newRoot, changed, stats);
    for (std::size_t i = 0; i < changed.size(); ++i) {
        const Change& c = changed[i];
        if (c.kind == Change::REMOVED) {
            latest.erase(c.key);
            changes.record(c.key, ChangeEvent{version, "", true, cause});
        } else {
            latest.put(c.key, c.newValue);
            changes.record(c.key, ChangeEvent{version, c.newValue, false, cause});
        }
    }
}

int ChronoDB::moveHeadTo(int target, const std::string& msg, const char* cause) {
    const AVLNode* targetRoot = versionTable.rootOf(target);
    const int version = versionTable.head() + 1;
    applyHeadChange(headRoot(), targetRoot, version, cause);
    return commitVersion(targetRoot, msg, 0);   // 0 new nodes: the new version reuses target's root (O(1))
}

// ---------------------------------------------------------------- version references

Status ChronoDB::resolve(const std::string& ref, int& version) const {
    std::string r = (!ref.empty() && ref[0] == '@') ? ref.substr(1) : ref;
    if (r.empty()) return fail("empty version reference");
    const int head = versionTable.head();

    if (lower(r) == "head") {
        version = head;
        return ok("");
    }
    if (r[0] == '"') {                                            // @"YYYY-MM-DD HH:MM" (T-23)
        if (r.size() < 2 || r[r.size() - 1] != '"') return fail("malformed time reference '" + ref + "'");
        const std::string text = r.substr(1, r.size() - 2);
        long long t = 0;
        if (!Clock::parse(text, t)) return fail("malformed time '" + text + "' (use \"YYYY-MM-DD HH:MM\")");
        const int v = versionTable.atOrBefore(t);
        if (v < 0) {
            if (head == 0) return fail("no version at or before " + text + " (there are no versions yet)");
            return fail("no version at or before " + text + " (v1 is " + Clock::format(versionTable.info(1).time) + ")");
        }
        version = v;
        return ok("");
    }
    int n = 0;
    if (parseVersionNumber(r, n)) {                               // vN / @vN
        if (!versionTable.exists(n)) {
            return fail("version v" + std::to_string(n) + " does not exist (head is v" + std::to_string(head) + "). Try LOG.");
        }
        version = n;
        return ok("");
    }
    std::string stored;                                           // @tag (T-24)
    if (tagTable.get(r, stored)) {
        version = std::stoi(stored);
        return ok("");
    }
    return fail("no tag '" + r + "'. Try TAGS.");
}

// ---------------------------------------------------------------- core commands

Status ChronoDB::set(const std::string& k, const std::string& v) {
    if (txn.isOpen()) {
        txn.stage(StagedOp{StagedOp::SET, k, v});
        return ok("staged (" + std::to_string(txn.staged()) + " in this transaction)");
    }
    const int previous = versionTable.head();
    const int version = previous + 1;
    const std::size_t before = pool.allocated();
    const AVLNode* root = pavl::insert(pool, headRoot(), k, v, version, trace);
    latest.put(k, v);
    changes.record(k, ChangeEvent{version, v, false, "SET"});
    commitVersion(root, "SET " + k, pool.allocated() - before);
    undoRedo.recordChange(previous);
    return ok("v" + std::to_string(version) + " created");
}

Status ChronoDB::del(const std::string& k) {
    if (txn.isOpen()) {
        txn.stage(StagedOp{StagedOp::DEL, k, ""});
        return ok("staged (" + std::to_string(txn.staged()) + " in this transaction)");
    }
    const int previous = versionTable.head();
    const int version = previous + 1;
    const std::size_t before = pool.allocated();
    bool found = false;
    const AVLNode* root = pavl::markDeleted(pool, headRoot(), k, version, found, trace);
    if (!found) return fail("key not found");                    // no new version (PRD §14)
    latest.erase(k);
    changes.record(k, ChangeEvent{version, "", true, "DEL"});
    commitVersion(root, "DEL " + k, pool.allocated() - before);
    undoRedo.recordChange(previous);
    return ok("v" + std::to_string(version) + " created");
}

bool ChronoDB::get(const std::string& k, std::string& out) const {
    return latest.get(k, out);                                    // O(1) average fast path (D-06: committed head)
}

Status ChronoDB::getAt(const std::string& k, const std::string& ref, std::string& out, bool& found) const {
    int v = 0;
    const Status st = resolve(ref, v);
    if (!st.ok) return st;
    found = pavl::get(versionTable.rootOf(v), k, out);
    return ok("");
}

Status ChronoDB::range(const std::string& lo, const std::string& hi, const std::string& ref, DynamicArray<KeyValue>& out) const {
    int v = 0;
    const Status st = resolve(ref, v);
    if (!st.ok) return st;
    pavl::range(versionTable.rootOf(v), lo, hi, out);
    return ok("");
}

Status ChronoDB::keys(const std::string& prefix, DynamicArray<KeyValue>& out) const {
    pavl::prefix(headRoot(), prefix, out);
    return ok("");
}

Status ChronoDB::diff(const std::string& refA, const std::string& refB, DynamicArray<Change>& out, DiffStats& st) const {
    int a = 0, b = 0;
    Status s = resolve(refA, a);
    if (!s.ok) return s;
    s = resolve(refB, b);
    if (!s.ok) return s;
    ::diff(versionTable.rootOf(a), versionTable.rootOf(b), out, st);
    return ok("");
}

Status ChronoDB::rollback(const std::string& ref) {
    if (txn.isOpen()) return fail(BUSY);
    int target = 0;
    const Status st = resolve(ref, target);
    if (!st.ok) return st;
    const int previous = versionTable.head();
    const int version = moveHeadTo(target, "rollback to v" + std::to_string(target), "ROLLBACK");
    undoRedo.recordChange(previous);                              // ROLLBACK counts as a normal change (D-15)
    return ok("v" + std::to_string(version) + " created = state of v" + std::to_string(target) + " (0 new nodes)");
}

Status ChronoDB::undo() {
    if (txn.isOpen()) return fail(BUSY);
    if (!undoRedo.canUndo()) return fail("nothing to undo");
    const int target = undoRedo.undo(versionTable.head());
    const int version = moveHeadTo(target, "undo (state of v" + std::to_string(target) + ")", "UNDO");
    return ok("v" + std::to_string(version) + " created = state of v" + std::to_string(target) + " (0 new nodes)");
}

Status ChronoDB::redo() {
    if (txn.isOpen()) return fail(BUSY);
    if (!undoRedo.canRedo()) return fail("nothing to redo");
    const int target = undoRedo.redo(versionTable.head());
    const int version = moveHeadTo(target, "redo (state of v" + std::to_string(target) + ")", "REDO");
    return ok("v" + std::to_string(version) + " created = state of v" + std::to_string(target) + " (0 new nodes)");
}

Status ChronoDB::begin() {
    if (!txn.begin()) return fail("nested transactions are not supported");
    return ok("transaction started");
}

Status ChronoDB::commit(const std::string& msg) {
    if (!txn.isOpen()) return fail("no open transaction");
    DynamicArray<StagedOp> ops;
    txn.takeAll(ops);                                             // also closes the transaction
    if (ops.empty()) return ok("nothing to commit");

    const int previous = versionTable.head();
    const int version = previous + 1;
    const std::size_t before = pool.allocated();
    const AVLNode* oldRoot = headRoot();
    const AVLNode* root = oldRoot;
    for (std::size_t i = 0; i < ops.size(); ++i) {               // apply in staging order
        const StagedOp& op = ops[i];
        if (op.kind == StagedOp::SET) {
            root = pavl::insert(pool, root, op.key, op.value, version, trace);
        } else {
            bool found = false;
            root = pavl::markDeleted(pool, root, op.key, version, found, trace);
            if (!found) return fail("key not found: " + op.key + " (transaction cancelled, nothing changed)");
        }
    }
    applyHeadChange(oldRoot, root, version, "COMMIT");            // hash table + ChangeLog in one pass (D-05)
    const std::string message = msg.empty() ? "transaction (" + std::to_string(ops.size()) + " changes)" : msg;
    commitVersion(root, message, pool.allocated() - before);
    undoRedo.recordChange(previous);
    return ok("v" + std::to_string(version) + " created (" + std::to_string(ops.size()) + " changes in one version)");
}

Status ChronoDB::abort() {
    if (!txn.isOpen()) return fail("no open transaction");
    const std::size_t dropped = txn.staged();
    txn.abort();
    return ok("transaction aborted: " + std::to_string(dropped) + " staged changes dropped, nothing changed");
}

Status ChronoDB::history(const std::string& k, DynamicArray<ChangeEvent>& out) const {
    changes.history(k, out);
    return ok("");
}

Status ChronoDB::blame(const std::string& k, ChangeEvent& ev, VersionInfo& info) const {
    if (!changes.last(k, ev)) return fail("no history");
    info = versionTable.info(ev.version);
    return ok("");
}

Status ChronoDB::tag(const std::string& ref, const std::string& name, bool force) {
    if (txn.isOpen()) return fail(BUSY);
    int ignored = 0;
    if (name.empty() || name[0] == '@' || name[0] == '"' || lower(name) == "head" || lower(name) == "all" ||
        parseVersionNumber(name, ignored)) {
        return fail("'" + name + "' cannot be a tag name (it looks like a version reference)");
    }
    int v = 0;
    const Status st = resolve(ref, v);
    if (!st.ok) return st;
    std::string existing;
    if (tagTable.get(name, existing) && !force) return fail("tag exists (use --force)");
    tagTable.put(name, std::to_string(v));
    return ok("tag " + name + " -> v" + std::to_string(v));
}

Status ChronoDB::verify(const std::string& refOrAll, int& firstBroken) const {
    // T-26 (FR-25, MENTOR_BRIEF 3.16). Two checks:
    //   1. Every node's stored hash must equal the hash recomputed from its fields and its children's hashes.
    //   2. Every version's seal must equal seal(previous seal, hash of its CURRENT root, author, message, time).
    // TAMPER passes check 1 (forged nodes are honestly hashed) but fails check 2 (the root changed, the seal did not).
    // Honest limit: FNV-1a is not cryptographic, so this is tamper-EVIDENT, not secure.
    firstBroken = -1;
    if (lower(refOrAll) == "all") {
        // VERIFY ALL: shared nodes are checked once thanks to the PointerSet: O(V + U), U = unique nodes.
        PointerSet checked;
        for (int v = 0; v <= versionTable.head() && firstBroken < 0; ++v) {
            if (!nodesHashCorrectly(versionTable.rootOf(v), checked)) firstBroken = v;
        }
        const int badSeal = versionTable.firstBrokenSeal();
        if (badSeal >= 0 && (firstBroken < 0 || badSeal < firstBroken)) firstBroken = badSeal;
        if (firstBroken >= 0) {
            return fail("version v" + std::to_string(firstBroken) + " forged: its seal no longer matches its contents");
        }
        return ok("all " + std::to_string(versionTable.head() + 1) + " versions intact");
    }
    int v = 0;
    const Status st = resolve(refOrAll, v);
    if (!st.ok) return st;
    PointerSet checked;
    const VersionInfo& info = versionTable.info(v);
    const std::uint64_t prevSeal = v > 0 ? versionTable.info(v - 1).seal : 0;
    const std::uint64_t rootHash = info.root != nullptr ? info.root->hash : 0;
    const bool sealOk = rootHash == info.rootHash &&
                        merkle::seal(prevSeal, rootHash, info.author, info.message, info.time) == info.seal;
    if (!nodesHashCorrectly(info.root, checked) || !sealOk) {
        firstBroken = v;
        return fail("version v" + std::to_string(v) + " forged: its seal no longer matches its contents");
    }
    return ok("v" + std::to_string(v) + " intact");
}

bool ChronoDB::nodesHashCorrectly(const AVLNode* n, PointerSet& checked) {
    if (n == nullptr || !checked.insert(n)) return true;             // empty, or already verified via another version
    const std::uint64_t expected = merkle::nodeHash(n->key, n->value, n->deleted, n->left ? n->left->hash : 0,
                                                    n->right ? n->right->hash : 0);
    return expected == n->hash && nodesHashCorrectly(n->left, checked) && nodesHashCorrectly(n->right, checked);
}

Status ChronoDB::tamper(const std::string& k, const std::string& v, const std::string& ref) {
#ifdef CHRONODB_DEMO_TOOLS
    // D-17 demo backdoor: build a forged tree for an OLD version (new nodes only, nothing existing is modified) and
    // swap that version's root WITHOUT re-sealing, so VERIFY can catch it. The head is refused because that would
    // also break H-1 (the hash table).
    if (txn.isOpen()) return fail(BUSY);
    int target = 0;
    const Status st = resolve(ref, target);
    if (!st.ok) return st;
    if (target == versionTable.head()) return fail("TAMPER only forges past versions, not the head");
    const AVLNode* forged = pavl::insert(pool, versionTable.rootOf(target), k, v, target);
    versionTable.forgeRootForDemo(target, forged);
    return ok("v" + std::to_string(target) + " forged in memory: " + k + " = " + v + " (seals NOT updated, demo backdoor)");
#else
    (void)k; (void)v; (void)ref;
    return fail("TAMPER is only available in demo builds");
#endif
}

// ---------------------------------------------------------------- settings / insight

void ChronoDB::setAuthor(const std::string& a) {
    author = a;
}

void ChronoDB::setTrace(TraceSink* sink) {
    trace = sink;
}

Clock& ChronoDB::clock() {
    return clk;
}

const VersionTable& ChronoDB::versions() const {
    return versionTable;
}

const HashTable& ChronoDB::table() const {
    return latest;
}

const HashTable& ChronoDB::tags() const {
    return tagTable;
}

std::size_t ChronoDB::stagedCount() const {
    return txn.staged();
}

StatsReport ChronoDB::stats() const {
    return StatsReport{versionTable.head() + 1, latest.size(), pool.allocated(), copyEverything,
                       latest.size(), latest.bucketCount(), latest.longestChain(), latest.loadFactor()};
}

// ---------------------------------------------------------------- stretch

Status ChronoDB::branch(const std::string& name, const std::string& ref) {
    // TODO(T-32, stretch): named head in a HashTable; VersionInfo.parent forms the version tree (D-18).
    (void)name; (void)ref;
    return notImplemented("T-32, stretch");
}

Status ChronoDB::checkout(const std::string& name) {
    // TODO(T-32, stretch): switch head to the branch; update latest via Diff (D-05).
    (void)name;
    return notImplemented("T-32, stretch");
}
