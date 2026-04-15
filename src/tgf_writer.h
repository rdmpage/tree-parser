#ifndef TREE_PARSER_TGF_WRITER_H
#define TREE_PARSER_TGF_WRITER_H

#include "node.h"
#include <ostream>

// Writes the tree in Trivial Graph Format:
//   <id> [label]      -- one line per node
//   #
//   <parent> <child>  -- one line per edge
// Node::label is included if non-empty.
void write_tgf(std::ostream &os, NodePtr root);

#endif
