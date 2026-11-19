// ChronoDB benchmark harness (scaffolding, T-00). Owner from now on: Hamza (T-29).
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
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

namespace {

const std::uint32_t SEED = 20261120;   // fixed seed: same keys every run, so results repeat
const int BAR_WIDTH = 50;

struct Result {
    long long ops;
    double pathMillis;
    unsigned long long pathNodes;
    unsigned long long copyNodes;   // sum of live keys over versions
    bool implemented;
};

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
    std::string* keys = makeKeys(ops, ops);   // key space = ops: a mix of inserts and updates
    NodePool pool;
    const AVLNode* root = nullptr;
    unsigned long long copyNodes = 0;
    Timer timer;
    for (long long i = 0; i < ops; ++i) {
        // TODO(Hamza, T-29): plug in our tree (needs T-05):
        //   root = pavl::insert(pool, root, keys[i], std::to_string(i), static_cast<int>(i + 1));
        // and add the live-key count after this op to copyNodes (keep a running counter: +1 only for a new key).
        (void)keys[i];
    }
    const double ms = timer.elapsedMillis();
    (void)root;
    delete[] keys;
    return Result{ops, ms, pool.allocated(), copyNodes, false /* TODO(Hamza, T-29): true once wired */};
}

void printTable(const Result* rows, int count) {
    std::cout << '\n'
              << std::right << std::setw(10) << "ops" << std::setw(14) << "time (ms)" << std::setw(16) << "path nodes"
              << std::setw(18) << "copy-all nodes" << std::setw(10) << "ratio" << '\n'
              << std::string(68, '-') << '\n';
    for (int i = 0; i < count; ++i) {
        const Result& r = rows[i];
        std::cout << std::setw(10) << r.ops;
        if (!r.implemented) {
            std::cout << "   (not wired yet - see TODO(T-29) in bench/benchmark.cpp)\n";
            continue;
        }
        const double ratio = r.pathNodes ? static_cast<double>(r.copyNodes) / static_cast<double>(r.pathNodes) : 0.0;
        std::cout << std::setw(14) << std::fixed << std::setprecision(1) << r.pathMillis << std::setw(16) << r.pathNodes
                  << std::setw(18) << r.copyNodes << std::setw(9) << std::setprecision(1) << ratio << "x\n";
    }
}

// ASCII bar chart of nodes allocated, scaled to the largest value (for the report).
void printBars(const Result* rows, int count) {
    unsigned long long biggest = 0;
    for (int i = 0; i < count; ++i) {
        if (rows[i].implemented && rows[i].copyNodes > biggest) biggest = rows[i].copyNodes;
        if (rows[i].implemented && rows[i].pathNodes > biggest) biggest = rows[i].pathNodes;
    }
    if (biggest == 0) return;
    std::cout << "\nnodes allocated (# = path copying, = = copy-everything; scaled to the largest value)\n";
    for (int i = 0; i < count; ++i) {
        if (!rows[i].implemented) continue;
        const int pathLen = static_cast<int>(BAR_WIDTH * static_cast<double>(rows[i].pathNodes) / static_cast<double>(biggest));
        const int copyLen = static_cast<int>(BAR_WIDTH * static_cast<double>(rows[i].copyNodes) / static_cast<double>(biggest));
        std::cout << std::setw(8) << rows[i].ops << " path |" << std::string(static_cast<std::size_t>(pathLen), '#')
                  << ' ' << rows[i].pathNodes << '\n'
                  << std::setw(8) << "" << " copy |" << std::string(static_cast<std::size_t>(copyLen), '=') << ' '
                  << rows[i].copyNodes << '\n';
    }
    // Note: with a linear scale the path-copying bars at small n may be empty; that IS the point. A log-scale
    // chart can be added in the report (uncertain which reads better; try both).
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
