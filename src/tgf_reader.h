#ifndef TREE_PARSER_TGF_READER_H
#define TREE_PARSER_TGF_READER_H

#include "node.h"
#include <string>

// Reads Trivial Graph Format (https://en.wikipedia.org/wiki/Trivial_Graph_Format).
// Structure:
//   <id> [label]           -- node section
//   ...
//   #                      -- single separator line
//   <src> <tgt> [label]    -- edge section, src = parent, tgt = child
//   ...
// Edge labels are ignored. Edge direction is parent -> child; the tree root
// is the single node with no incoming edge.
NodePtr read_tgf(const std::string &filename);

#endif
