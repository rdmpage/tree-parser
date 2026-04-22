#ifndef TREE_PARSER_TAXA_WRITER_H
#define TREE_PARSER_TAXA_WRITER_H

#include "node.h"
#include <ostream>

// Writes one TSV row per node (the "taxa" table):
//   id  external_id  label
// For labels that end with ' ottN' (after the Newick reader's '_' -> ' '
// conversion), the 'ottN' portion is extracted as external_id and the
// trimmed prefix becomes the label. Labels that match `mrcaottNottM`
// (unnamed internal nodes in the OpenTree taxonomy) are kept verbatim in
// both external_id and label. Otherwise external_id is empty and label
// is Node::label verbatim.
void write_taxa_tsv(std::ostream &os, NodePtr root);

#endif
