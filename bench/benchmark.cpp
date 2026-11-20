// ChronoDB benchmark (harness T-00, measurements T-29).
// Goals G-2, G-3 and NFR-05 (PRD §6/§8), complexity table TRD §6.
//
// WHAT WE MEASURE (at n = 1,000 / 10,000 / 100,000 SET operations)
//   Path copying (our design): each SET copies only the root-to-key path, so it allocates about
//   H = O(log n) new nodes. The NodePool keeps every version alive, so NodePool::allocated() after N
//   operations is the total memory cost of keeping all N versions.
//
//   Copy-everything (naive baseline): each SET copies the whole database, so version v costs liveKeys(v)
//   nodes. Total = sum over versions of liveKeys(v) — exactly the STATS formula (FR-14, AC-26).
//   Building those copies for real at 100,000 ops means billions of node copies, so:
//     (a) count it with the formula (sum of live keys after each op), and/or
//     (b) really copy for small n only (e.g. 1,000) to show the formula matches reality.
//   The report must say which method produced each number.
//
// HOW TO RUN (Release, no TAMPER backdoor, TRACE and colour off):
//   cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCHRONODB_DEMO_TOOLS=OFF
//   cmake --build build-release
//   ./build-release/chronodb_bench             (1k, 10k, 100k)
//   ./build-release/chronodb_bench 20000       (one custom size)

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

#include "chronodb/AVLNode.h"
#include "chronodb/HashTable.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {

const std::uint32_t SEED = 20261120;   // fixed seed: same keys every run, so results repeat
const int BAR_WIDTH = 50;

struct Result {
    long long ops;
    double pathMillis;
    unsigned long long pathNodes;
    unsigned long long copyNodes;   // sum of live keys over versions (the STATS formula)
    double copyMillis;              // measured only when the real copy was run (small n), else -1
    unsigned long long copyMeasured;// nodes the real copy built (should equal copyNodes), 0 if not run
};

const long long REAL_COPY_LIMIT = 1000;   // really copying the whole tree per op is O(n^2): only for small n

// Copies a whole tree node by node into another pool: exactly what copy-everything does on every update. O(n).
const AVLNode* copyTree(NodePool& pool, const AVLNode* n) {
    if (n == nullptr) return nullptr;
    const AVLNode* l = copyTree(pool, n->left);
    const AVLNode* r = copyTree(pool, n->right);
    return pool.make(n->key, n->value, n->deleted, l, r, n->bornIn);
}

class Timer {
public:
    Timer() : start(std::chrono::steady_clock::now()) {}
    double elapsedMillis() const {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }
private:
    std::chrono::steady_clock::time_point start;
};

// Fixed-seed random keys "k0000000".. drawn from [0, keySpace). Built BEFORE timing.
std::string* makeKeys(long long ops, long long keySpace) {
    std::mt19937 rng(SEED);
    std::uniform_int_distribution<long long> pick(0, keySpace - 1);
    std::string* keys = new std::string[static_cast<std::size_t>(ops)];
    for (long long i = 0; i < ops; ++i) {
        std::ostringstream os;
        os << 'k' << std::setw(7) << std::setfill('0') << pick(rng);
        keys[i] = os.str();
    }
    return keys;
}

Result measure(long long ops) {
    std::string* keys = makeKeys(ops, ops);   // key space = ops: a mix of inserts (~63%) and updates
    NodePool pool;
    const AVLNode* root = nullptr;

    // 1. Path copying (timed): every SET keeps the old version alive, as ChronoDB does.
    Timer timer;
    for (long long i = 0; i < ops; ++i) root = pavl::insert(pool, root, keys[i], "v", static_cast<int>(i + 1));
    const double pathMs = timer.elapsedMillis();

    // 2. Copy-everything by formula (not timed): version i would copy all live keys after op i.
    HashTable seen;
    unsigned long long live = 0, copyNodes = 0;
    std::string ignored;
    for (long long i = 0; i < ops; ++i) {
        if (!seen.get(keys[i], ignored)) {
            seen.put(keys[i], "");
            ++live;
        }
        copyNodes += live;
    }

    // 3. Copy-everything for real (small n only): after each SET, copy the whole current tree.
    double copyMs = -1.0;
    unsigned long long copyMeasured = 0;
    if (ops <= REAL_COPY_LIMIT) {
        NodePool copies;
        NodePool scratch;
        const AVLNode* current = nullptr;
        Timer copyTimer;
        for (long long i = 0; i < ops; ++i) {
            current = pavl::insert(scratch, current, keys[i], "v", static_cast<int>(i + 1));
            copyTree(copies, current);
        }
        copyMs = copyTimer.elapsedMillis();
        copyMeasured = copies.allocated();
    }
    delete[] keys;
    return Result{ops, pathMs, pool.allocated(), copyNodes, copyMs, copyMeasured};
}

void printTable(const Result* rows, int count) {
    std::cout << '\n'
              << std::right << std::setw(9) << "ops" << std::setw(12) << "path ms" << std::setw(14) << "path nodes"
              << std::setw(11) << "nodes/op" << std::setw(17) << "copy-all nodes" << std::setw(10) << "ratio"
              << "   copy-all method\n"
              << std::string(96, '-') << '\n';
    for (int i = 0; i < count; ++i) {
        const Result& r = rows[i];
        const double perOp = static_cast<double>(r.pathNodes) / static_cast<double>(r.ops);
        const double ratio = static_cast<double>(r.copyNodes) / static_cast<double>(r.pathNodes);
        std::cout << std::setw(9) << r.ops << std::setw(12) << std::fixed << std::setprecision(1) << r.pathMillis
                  << std::setw(14) << r.pathNodes << std::setw(11) << std::setprecision(2) << perOp << std::setw(17)
                  << r.copyNodes << std::setw(9) << std::setprecision(1) << ratio << "x   ";
        if (r.copyMillis >= 0) {
            std::cout << "measured: " << r.copyMeasured << " nodes in " << std::setprecision(1) << r.copyMillis << " ms";
        } else {
            std::cout << "formula: sum of live keys per version";
        }
        std::cout << '\n';
    }
}

// ASCII bar chart for the report: for each n, both methods scaled to that row's larger value, so the gap is visible
// at every size (one shared scale would flatten everything except the largest n).
void printBars(const Result* rows, int count) {
    std::cout << "\nnodes allocated per size (# = path copying, = = copy-everything; each pair scaled to its larger bar)\n";
    for (int i = 0; i < count; ++i) {
        const unsigned long long biggest = rows[i].copyNodes > rows[i].pathNodes ? rows[i].copyNodes : rows[i].pathNodes;
        const int pathLen = static_cast<int>(BAR_WIDTH * static_cast<double>(rows[i].pathNodes) / static_cast<double>(biggest));
        const int copyLen = static_cast<int>(BAR_WIDTH * static_cast<double>(rows[i].copyNodes) / static_cast<double>(biggest));
        std::cout << std::setw(8) << rows[i].ops << " path |" << std::string(static_cast<std::size_t>(pathLen > 0 ? pathLen : 1), '#')
                  << ' ' << rows[i].pathNodes << '\n'
                  << std::setw(8) << "" << " copy |" << std::string(static_cast<std::size_t>(copyLen), '=') << ' '
                  << rows[i].copyNodes << '\n';
    }
}

}  // namespace

int main(int argc, char** argv) {
    long long sizes[3] = {1000, 10000, 100000};
    int count = 3;
    if (argc > 1) {
        long long n = 0;
        try {
            n = std::stoll(argv[1]);
        } catch (...) {
            n = 0;
        }
        if (n <= 0) {
            std::cerr << "usage: chronodb_bench [operations > 0]\n";
            return 1;
        }
        sizes[0] = n;
        count = 1;
    }

    std::cout << "ChronoDB benchmark: path copying vs copy-everything, seed " << SEED
#ifdef NDEBUG
              << ", Release build\n";
#else
              << ", DEBUG build (use Release for report numbers)\n";
#endif
    std::cout << "sizeof(AVLNode) = " << sizeof(AVLNode)
              << " bytes (plus heap storage for long key/value strings; uncertain, depends on the library)\n";

    Result rows[3];
    for (int i = 0; i < count; ++i) rows[i] = measure(sizes[i]);
    printTable(rows, count);
    printBars(rows, count);
    return 0;
}
