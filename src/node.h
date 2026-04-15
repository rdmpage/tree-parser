#ifndef TREE_PARSER_NODE_H
#define TREE_PARSER_NODE_H

#include <string>

class Node
{
public:
    Node()
        : child(nullptr), sib(nullptr), anc(nullptr),
          index(0), leaf(false),
          length(0.0), has_length(false),
          depth(0), weight(0), nleft(0), nright(0), score(0.0) {}
    virtual ~Node() {}

    Node *child;
    Node *sib;
    Node *anc;

    int index;
    std::string label;
    bool leaf;

    double length;    // branch length on edge from parent (meaningful only if has_length)
    bool   has_length;

    // Computed tree statistics (populated by compute_stats()).
    int depth;    // distance from root (root = 0)
    int weight;   // number of leaves in this subtree (internal nodes don't count themselves)
    int nleft;    // modified preorder left / nested-set lower bound
    int nright;   // modified preorder right / nested-set upper bound
    double score; // populated by compute_scores()
};

typedef Node *NodePtr;

#endif
