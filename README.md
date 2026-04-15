# tree-parser

Parse and convert large rooted-tree files between simple interchange formats,
and compute per-node statistics useful for storing trees in a database.

Built around the classic first-child / next-sibling node representation, which
handles arbitrary multifurcations (polytomies) cleanly and keeps memory simple.

## Formats

| format  | read | write | notes                                                                                  |
| ------- | :--: | :---: | -------------------------------------------------------------------------------------- |
| table   |  ✓   |       | two columns `(node_id, ancestor_id)`; any delimiter (tab, comma, pipe, space, NCBI `\t\|\t`) |
| newick  |      |   ✓   | standard Newick with auto-quoted labels                                                |
| tgf     |  ✓   |   ✓   | [Trivial Graph Format](https://en.wikipedia.org/wiki/Trivial_Graph_Format); edges are `parent child` |
| stats   |      |   ✓   | TSV of per-node statistics                                                             |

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

  in-fmt  : table (default) | tgf
  out-fmt : newick (default) | tgf | stats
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
```

### stats columns

`index parent depth weight nleft nright score`

| column | meaning |
| ------ | ------- |
| `index`  | node id |
| `parent` | parent's id (root's parent is its own id) |
| `depth`  | distance from root (root is 0) |
| `weight` | number of leaf descendants (leaf = 1) |
| `nleft`, `nright` | modified preorder / nested-set values |
| `score`  | `weight / max(1, depth)` (default scoring) |

`(nleft, nright)` pairs support O(1) subtree retrieval in SQL:

```sql
-- all descendants (internal + leaf) of node X
SELECT * FROM nodes WHERE nleft BETWEEN :x_left AND :x_right;
```

## Source layout

```
src/
  node.h            Node: child / sib / anc pointers plus computed fields
  nodeiterator.h    post-order iterator (templated)
  tree_builder.*    shared reader helper: builds the tree, validates it
  table_reader.*    two-column table input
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
