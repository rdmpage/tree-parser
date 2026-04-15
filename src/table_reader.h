#ifndef TREE_PARSER_TABLE_READER_H
#define TREE_PARSER_TABLE_READER_H

#include "node.h"
#include <string>

// Reads a table whose first two columns are (node, ancestor) integer ids.
// Tokenises by reading the first two integers on each line, so any
// delimiter works (tab, comma, pipe, space, NCBI '\t|\t' dump format, ...).
// Trailing columns on the line are ignored.
// Root is either a row where node == ancestor, or the single node that
// never appears in the first column.
// Returns the root, or nullptr on error. Caller owns the returned tree.
NodePtr read_table(const std::string &filename);

// Recursively deletes a tree built by read_table.
void free_tree(NodePtr root);

#endif
