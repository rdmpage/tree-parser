#ifndef TREE_PARSER_TREE_BUILDER_H
#define TREE_PARSER_TREE_BUILDER_H

#include "node.h"
#include <cstddef>
#include <map>
#include <string>

// Incrementally builds a tree from edges. Shared by all reader formats so
// validation (single root, no multi-parent, no cycles, connectivity) is
// uniform. Error messages are prefixed with `source`:`row`:.
class TreeBuilder
{
public:
    explicit TreeBuilder(const std::string &source);
    ~TreeBuilder();

    // Returns (creating if needed) the Node with this integer id.
    // If `label` is non-empty and the node has no label yet, it is stored.
    NodePtr node(int id, const std::string &label = "");

    // Mark `id` as the explicit root (i.e., a self-loop row `id id`).
    void mark_root(int id, std::size_t row);

    // Add a parent -> child edge. Duplicate edges warn; multi-parent errors.
    void add_edge(int parent_id, int child_id, std::size_t row);

    // Signal an irrecoverable parse error at `row`. finalize() will return null.
    void fail(std::size_t row, const std::string &msg);

    // Validate and return the root. On any error, frees all nodes and
    // returns nullptr. On success the builder relinquishes ownership of
    // every node, so the caller must free via free_tree().
    NodePtr finalize();

    bool ok() const { return ok_; }

private:
    void abandon();

    std::string source_;
    std::map<int, NodePtr> nodes_;
    std::map<NodePtr, NodePtr> last_child_;
    NodePtr explicit_root_;
    bool ok_;
};

// Recursively frees every node reachable from `root` (iteratively, so deep
// trees are safe). Works on any tree regardless of how it was built.
void free_tree(NodePtr root);

#endif
