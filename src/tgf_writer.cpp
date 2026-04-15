#include "tgf_writer.h"

namespace {

// Iterative preorder using child/sib/anc links. Advances `cur`.
NodePtr next_preorder(NodePtr cur, NodePtr root)
{
    if (cur->child) return cur->child;
    while (cur != root && cur->sib == nullptr) cur = cur->anc;
    if (cur == root) return nullptr;
    return cur->sib;
}

} // namespace

void write_tgf(std::ostream &os, NodePtr root)
{
    if (!root) return;

    // Nodes.
    NodePtr cur = root;
    while (cur)
    {
        os << cur->index;
        if (!cur->label.empty()) os << ' ' << cur->label;
        os << '\n';
        cur = next_preorder(cur, root);
    }

    os << "#\n";

    // Edges (parent -> child). Skip root since it has no incoming edge.
    cur = root;
    while (cur)
    {
        if (cur->anc) os << cur->anc->index << ' ' << cur->index << '\n';
        cur = next_preorder(cur, root);
    }
}
