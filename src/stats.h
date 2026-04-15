#ifndef TREE_PARSER_STATS_H
#define TREE_PARSER_STATS_H

#include "node.h"
#include <ostream>

// Walks the tree once, filling Node::depth, weight, nleft, nright.
// Weight = number of leaf descendants (a leaf has weight 1).
// Single pass, iterative (no recursion, safe on deep trees).
void compute_stats(NodePtr root);

// Default scoring method: score = weight / max(1, depth).
// Must be called after compute_stats() so weight and depth are populated.
void compute_scores(NodePtr root);

// Writes one TSV row per node (the "nodes" table):
//   id  parent  depth  weight  nleft  nright  score
// Parent of the root is written as its own id.
void write_stats_tsv(std::ostream &os, NodePtr root);

#endif
