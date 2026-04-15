#ifndef TREE_PARSER_NEWICK_READER_H
#define TREE_PARSER_NEWICK_READER_H

#include "node.h"
#include <string>

// Reads a single Newick tree from `filename`. Grammar:
//   tree      = subtree ";"
//   subtree   = name [":" length] | "(" subtree {"," subtree} ")" [name] [":" length]
// Labels may be single-quoted (use '' to embed a literal quote); in unquoted
// labels '_' becomes ' '. NEXUS-style [ ... ] comments are stripped.
//
// Nodes are assigned sequential integer ids as they are created, preserving
// the order they appear in the file (so root = 1, etc.). Only the first tree
// in the file is read.
//
// Returns the root, or nullptr on error. Caller owns the returned tree
// (use free_tree() from tree_builder.h).
NodePtr read_newick(const std::string &filename);

#endif
