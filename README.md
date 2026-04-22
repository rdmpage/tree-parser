# tree-parser

Parse and convert large rooted-tree files between simple interchange formats,
and compute per-node statistics useful for storing trees in a database.

Built around the classic first-child / next-sibling node representation, which
handles arbitrary multifurcations (polytomies) cleanly and keeps memory simple.

## Formats

| format  | read | write | notes                                                                                  |
| ------- | :--: | :---: | -------------------------------------------------------------------------------------- |
| table   |  ✓   |       | two columns `(node_id, ancestor_id)`; any delimiter (tab, comma, pipe, space, NCBI `\t\|\t`) |
| newick  |  ✓   |   ✓   | standard [Newick](https://en.wikipedia.org/wiki/Newick_format); quoted labels, branch lengths, internal labels, `[...]` comments      |
| tgf     |  ✓   |   ✓   | [Trivial Graph Format](https://en.wikipedia.org/wiki/Trivial_Graph_Format); edges are `parent child` |
| stats   |      |   ✓   | nodes TSV: `id parent depth weight nleft nright score`                                 |
| taxa    |      |   ✓   | taxa TSV: `id external_id label`; splits OpenTree `_ottN` ids                          |

Root is detected automatically: either a self-loop row (`node == ancestor`,
as in NCBI `nodes.dmp`) or the unique node with no incoming edge.

## Build

Plain Makefile, GNU toolchain, C++17:

```
make
```

Produces `./tree-parser`. `make clean` removes objects and binary. Header
dependencies are auto-tracked (`-MMD -MP`), so touching a header rebuilds
every dependent `.o`.

## Usage

```
tree-parser [-i <in-fmt>] [-o <out-fmt>] <input-file>

  in-fmt  : table (default) | tgf | newick
  out-fmt : newick (default) | tgf | stats | taxa
```

Stage timings are printed to stderr. The tree itself goes to stdout, so
redirect to a file as needed.

## Examples

```sh
# Read a two-column table and print Newick.
./tree-parser tree.txt > tree.nwk

# Same input, emit TGF instead.
./tree-parser -o tgf tree.txt > tree.tgf

# Round-trip: TGF back to Newick.
./tree-parser -i tgf tree.tgf > tree.nwk

# Dump per-node statistics (for database ingest).
./tree-parser -o stats tree.txt > tree.tsv

# Two-table export for a database (topology + labels, joined on id):
./tree-parser -i newick -o stats tree.nwk > nodes.tsv
./tree-parser -i newick -o taxa  tree.nwk > taxa.tsv
```

### TSV exports

**`stats` — nodes table.** Columns: `id parent depth weight nleft nright score`.

| column | meaning |
| ------ | ------- |
| `id`     | unique integer id (assigned in traversal order) |
| `parent` | parent's id (root's parent is its own id) |
| `depth`  | distance from root (root is 0) |
| `weight` | number of leaf descendants (leaf = 1) |
| `nleft`, `nright` | modified preorder / nested-set values |
| `score`  | `weight / (depth + 1)` (default scoring) |

`(nleft, nright)` pairs support O(1) subtree retrieval in SQL:

```sql
-- all descendants (internal + leaf) of node X
SELECT * FROM nodes WHERE nleft BETWEEN :x_left AND :x_right;
```

**`taxa` — taxa table.** Columns: `id external_id label`.

One row per node, joined to the nodes table on `id`. If the node's label
ends with `_ottN` (after the reader's `_` → ` ` conversion), the `ottN` is
moved to `external_id` and the trimmed prefix becomes `label`. Otherwise
`external_id` is empty and `label` is the verbatim Newick label.

## Source layout

```
src/
  node.h            Node: child / sib / anc pointers plus computed fields
  nodeiterator.h    post-order iterator (templated)
  tree_builder.*    shared reader helper: builds the tree, validates it
  table_reader.*    two-column table input
  newick_reader.*   Newick input (tokeniser + pushdown automaton)
  tgf_reader.*      TGF input
  newick_writer.*   Newick output
  tgf_writer.*      TGF output
  stats.*           compute_stats, compute_scores, TSV writer
  main.cpp          CLI, timings
Makefile
```

## Validation

Every reader builds the tree through `TreeBuilder`, which rejects:

- forests (more than one root)
- multi-parent nodes
- cycles
- disconnected components

Duplicate edges are reported but non-fatal. Errors are prefixed with
`<filename>:<row>:` so they're easy to track down.

## Performance

Indicative numbers on a tree of ~2.5 million nodes, macOS / clang:

| stage          | time    |
| -------------- | ------- |
| parse (table)  | ~3.9 s  |
| compute_stats  | ~85 ms  |
| compute_scores | ~90 ms  |
| write Newick   | ~0.8 s  |
| write TGF      | ~1.5 s  |
