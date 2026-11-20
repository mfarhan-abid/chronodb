// EXPORT tests — task T-18. AC-17 (05_Testing §2). Files go to exports/ (git-ignored).
#include <fstream>
#include <sstream>
#include <string>

#include "TestFramework.h"
#include "chronodb/Exporter.h"
#include "chronodb/NodePool.h"
#include "chronodb/PersistentAVL.h"
#include "chronodb/PointerSet.h"

namespace {
std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::ostringstream os;
    os << in.rdbuf();
    return os.str();
}
void addAll(PointerSet& s, const AVLNode* n) {
    if (n == nullptr || !s.insert(n)) return;
    addAll(s, n->left);
    addAll(s, n->right);
}
std::size_t countLinesWith(const std::string& text, const std::string& needle, const std::string& without) {
    std::size_t count = 0, start = 0;
    while (start < text.size()) {
        std::size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        const std::string line = text.substr(start, end - start);
        if (line.find(needle) != std::string::npos && (without.empty() || line.find(without) == std::string::npos)) ++count;
        start = end + 1;
    }
    return count;
}
}  // namespace

TEST(dot_node_and_root_count) {
    NodePool pool;
    const AVLNode* a = nullptr;
    for (int i = 0; i < 20; ++i) a = pavl::insert(pool, a, "k" + std::to_string(10 + i), "v", i + 1);
    const AVLNode* b = pavl::insert(pool, a, "k15", "changed", 21);
    CHECK(exporter::toDot("exports/test_export.dot", a, 20, b, 21));
    const std::string dot = readFile("exports/test_export.dot");
    PointerSet unionSet;
    addAll(unionSet, a);
    addAll(unionSet, b);
    // node lines: "  n0x... [label=" (edges contain "->"); root lines: "  root_".
    CHECK_EQ(countLinesWith(dot, " [label=\"", "->") - countLinesWith(dot, "  root_", "->"), unionSet.size());
    CHECK_EQ(countLinesWith(dot, "  root_", "->"), 2u);
}

TEST(shared_nodes_once) {
    NodePool pool;
    const AVLNode* a = pavl::insert(pool, nullptr, "a", "1", 1);
    a = pavl::insert(pool, a, "b", "1", 2);
    a = pavl::insert(pool, a, "c", "1", 3);
    const AVLNode* b = pavl::insert(pool, a, "c", "2", 4);
    CHECK(exporter::toDot("exports/test_shared.dot", a, 3, b, 4));
    const std::string dot = readFile("exports/test_shared.dot");
    // "a" is shared: exactly one node line for it. "c" changed: two node lines (old and new).
    CHECK_EQ(countLinesWith(dot, "[label=\"a\\n", "->"), 1u);
    CHECK_EQ(countLinesWith(dot, "[label=\"c\\n", "->"), 2u);
}

TEST(html_written) {
    NodePool pool;
    const AVLNode* a = pavl::insert(pool, nullptr, "a", "1", 1);
    const AVLNode* b = pavl::insert(pool, a, "b", "<2>", 2);
    CHECK(exporter::toHtml("exports/test_export.html", a, 1, b, 2));
    const std::string html = readFile("exports/test_export.html");
    CHECK(html.find("<svg") != std::string::npos);
    CHECK(html.find("<script") == std::string::npos);          // offline, self-contained
    CHECK(html.find("&lt;2&gt;") != std::string::npos);        // values are escaped
}

TEST(unwritable_path_false) {
    NodePool pool;
    const AVLNode* a = pavl::insert(pool, nullptr, "a", "1", 1);
    CHECK(!exporter::toDot("no_such_folder/x.dot", a, 1, nullptr, -1));
    CHECK(!exporter::toHtml("no_such_folder/x.html", a, 1, nullptr, -1));
}
