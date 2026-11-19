#include "chronodb/Exporter.h"

namespace exporter {

bool toDot(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb) {
    // TODO(Hamza, T-18): walk both trees with a PointerSet so each node is written once; one line per unique node,
    // edges from every parent, two root labels "vA"/"vB" (AC-17). Return false if the file cannot be opened.
    (void)path; (void)a; (void)va; (void)b; (void)vb;
    return false;
}

bool toHtml(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb) {
    // TODO(Hamza, T-18): same graph as toDot, laid out with x = in-order position, y = depth, drawn as inline SVG
    // inside a self-contained HTML page (no internet, no libraries). The page boilerplate is non-core.
    (void)path; (void)a; (void)va; (void)b; (void)vb;
    return false;
}

}  // namespace exporter
