// ChronoDB benchmark harness (scaffolding, T-00). Owner from now on: Farhan (T-14).
// Goals G-2 and G-3 (PRD §6), complexity table TRD §6.
//
// WHAT WE MEASURE
//   Path copying (our design): each SET makes a new root by copying only the root-to-key path,
//   so it allocates about H = O(log n) new nodes. All versions stay alive (the NodePool owns them),
//   so NodePool::allocated() after N operations is the total memory cost of keeping N versions.
//
//   Copy-everything (naive baseline): each SET copies the whole database, so operation i allocates
//   about n_i nodes (n_i = live keys after op i). Total = sum of n_i = O(N * n), i.e. O(N^2) when keys
//   are mostly new. Doing this for real at N = 100,000 means billions of node copies, so either:
//     (a) run it for real only for small N (e.g. 1,000 / 2,000 / 5,000) and show the trend, and/or
//     (b) estimate it for large N as the sum of live-key counts (plan T-14 allows this; the report
//         must say which method was used).
//
// HOW TO RUN (always Release for numbers in the report):
//   cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
//   cmake --build build-release
//   ./build-release/chronodb_bench            (default 100000 operations)
//   ./build-release/chronodb_bench 20000      (custom operation count)

#include <chrono>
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

const std::uint32_t SEED = 20261120;   // fixed seed: every run uses the same keys, so results repeat

struct Result {
    std::string method;
    long long ops;
    double millis;
    unsigned long long nodes;   // tree nodes allocated in total
    bool implemented;
};

// Simple wall-clock timer.
class Timer {
public:
    Timer() : start(std::chrono::steady_clock::now()) {}
    double elapsedMillis() const {
        const auto d = std::chrono::steady_clock::now() - start;
        return std::chrono::duration<double, std::milli>(d).count();
    }
private:
    std::chrono::steady_clock::time_point start;
};

// Fixed-seed random keys "k0000000".."k9999999" drawn from [0, keySpace).
// Generated BEFORE timing so string building is not counted in either method.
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

Result runPathCopying(const std::string* keys, long long ops) {
    NodePool pool;
    const AVLNode* root = nullptr;
    Timer timer;
    for (long long i = 0; i < ops; ++i) {
        // TODO(Farhan, T-14): plug in our tree once T-04 is done:
        //   root = pavl::insert(pool, root, keys[i], std::to_string(i));
        // (Every root stays reachable from its version in the real program; here the pool keeps all nodes alive.)
        (void)keys[i];
    }
    const double ms = timer.elapsedMillis();
    (void)root;
    return Result{"path copying", ops, ms, pool.allocated(), false /* TODO(Farhan, T-14): true once wired */};
}

Result runCopyEverything(const std::string* keys, long long ops) {
    Timer timer;
    unsigned long long nodes = 0;
    for (long long i = 0; i < ops; ++i) {
        // TODO(Farhan, T-14): baseline. Either
        //   (a) really copy the whole current tree into a new one each op (small N only), counting nodes, or
        //   (b) add the number of live keys after op i to `nodes` (estimate; say so in the report).
        (void)keys[i];
    }
    const double ms = timer.elapsedMillis();
    return Result{"copy-everything", ops, ms, nodes, false /* TODO(Farhan, T-14): true once wired */};
}

void printTable(const Result* rows, int count) {
    std::cout << '\n'
              << std::left << std::setw(18) << "method" << std::right << std::setw(10) << "ops"
              << std::setw(14) << "time (ms)" << std::setw(18) << "nodes allocated" << std::setw(12)
              << "nodes/op" << '\n'
              << std::string(72, '-') << '\n';
    for (int i = 0; i < count; ++i) {
        const Result& r = rows[i];
        std::cout << std::left << std::setw(18) << r.method << std::right << std::setw(10) << r.ops;
        if (!r.implemented) {
            std::cout << "   (not wired yet - see TODO(T-14) in bench/benchmark.cpp)\n";
            continue;
        }
        const double perOp = r.ops > 0 ? static_cast<double>(r.nodes) / static_cast<double>(r.ops) : 0.0;
        std::cout << std::setw(14) << std::fixed << std::setprecision(1) << r.millis << std::setw(18) << r.nodes
                  << std::setw(12) << std::setprecision(2) << perOp << '\n';
    }
    std::cout << "\nsizeof(AVLNode) = " << sizeof(AVLNode)
              << " bytes (plus heap storage of long key/value strings; uncertain, depends on the library's SSO)\n";
}

}  // namespace

int main(int argc, char** argv) {
    long long ops = 100000;
    if (argc > 1) {
        try {
            ops = std::stoll(argv[1]);
        } catch (...) {
            ops = 0;
        }
        if (ops <= 0) {
            std::cerr << "usage: chronodb_bench [operations > 0]\n";
            return 1;
        }
    }
    const long long keySpace = ops;   // about 63% distinct keys; change to study update-heavy vs insert-heavy loads

    std::cout << "ChronoDB benchmark: " << ops << " SET operations, key space " << keySpace << ", seed " << SEED
#ifdef NDEBUG
              << ", Release build\n";
#else
              << ", DEBUG build (use Release for report numbers)\n";
#endif

    std::string* keys = makeKeys(ops, keySpace);
    Result rows[2] = {runPathCopying(keys, ops), runCopyEverything(keys, ops)};
    delete[] keys;

    printTable(rows, 2);
    return 0;
}
