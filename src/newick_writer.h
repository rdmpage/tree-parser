#ifndef TREE_PARSER_NEWICK_WRITER_H
#define TREE_PARSER_NEWICK_WRITER_H

#include "node.h"
#include <ostream>

// Writes the tree rooted at `root` to `os` in Newick format, terminated with
// a semicolon and newline. Uses Node::label if set, else Node::index.
void write_newick(std::ostream &os, NodePtr root);

#endif
