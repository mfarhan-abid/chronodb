// EXPORT tests — owner: Hamza (T-18). AC-17 (05_Testing §2). Files go to exports/ (git-ignored).
#include <fstream>

#include "TestFramework.h"
#include "chronodb/Exporter.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"

// Example test (pattern only) — the .html file is written.
TEST(html_written) {
    SKIP("enable when T-05 and T-18 are done");
    NodePool pool;
    const AVLNode* a = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* b = pavl::insert(pool, a, "b", "2", 2);
    CHECK(exporter::toHtml("exports/test_export.html", a, 1, b, 2));
    std::ifstream in("exports/test_export.html");
    CHECK(in.good());
}

// TODO(Hamza, T-18): write these yourself:
//   dot_node_and_root_count (unique nodes of A and B + 2 root lines) / shared_nodes_once / unwritable_path_false
