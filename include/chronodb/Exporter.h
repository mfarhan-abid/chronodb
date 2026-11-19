#pragma once
// EXPORT — writes one or two versions as a Graphviz .dot graph or a self-contained .html/SVG page (FR-17).
// Owner: Hamza (T-18). Contract: TRD §5.9. Read-only (NFR-08).

#include <string>

#include "chronodb/AVLNode.h"

namespace exporter {

/// Writes a DOT graph: both roots, shared nodes once (a DAG). b may be nullptr (vb ignored). false if the file cannot be written.
/// O(n_A + n_B) expected.
bool toDot(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb);

/// Writes an offline HTML page drawing the same picture with inline SVG (x = in-order position, y = depth).
/// O(n_A + n_B) expected.
bool toHtml(const std::string& path, const AVLNode* a, int va, const AVLNode* b, int vb);

}  // namespace exporter
