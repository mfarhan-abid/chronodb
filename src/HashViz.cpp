#include "chronodb/HashViz.h"

void hashViz(std::ostream& out, const HashTable& table, const Ansi& ansi) {
    // TODO(Shivam, T-20): one row per non-empty bucket ("[ 3] k1 -> k2"), then a histogram of chain lengths;
    // big tables: summary + the 10 longest chains. Chain lengths must add up to table.size() (AC-19).
    (void)table;
    out << ansi.grey("(HASHVIZ not implemented yet: T-20)") << '\n';
}
