#include "table_reader.h"
#include "tree_builder.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

bool read_next_int(const std::string &line, std::size_t &i, int &out)
{
    const std::size_t n = line.size();
    while (i < n)
    {
        char c = line[i];
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) break;
        ++i;
    }
    if (i >= n) return false;

    const char *start = line.c_str() + i;
    char *end = nullptr;
    long v = std::strtol(start, &end, 10);
    if (end == start) return false;
    i += static_cast<std::size_t>(end - start);
    out = static_cast<int>(v);
    return true;
}

bool parse_row(const std::string &line, int &a, int &b)
{
    std::size_t i = 0;
    return read_next_int(line, i, a) && read_next_int(line, i, b);
}

} // namespace

NodePtr read_table(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (!f)
    {
        std::cerr << "tree-parser: cannot open " << filename << std::endl;
        return nullptr;
    }

    TreeBuilder tb(filename);
    std::size_t row = 0;
    std::string line;

    while (std::getline(f, line))
    {
        ++row;
        if (!line.empty() && line[line.size() - 1] == '\r') line.resize(line.size() - 1);
        if (line.empty()) continue;

        int node_id, anc_id;
        if (!parse_row(line, node_id, anc_id))
        {
            tb.fail(row, "malformed row: " + line);
            continue;
        }

        if (node_id == anc_id)
            tb.mark_root(node_id, row);
        else
            tb.add_edge(anc_id, node_id, row);
    }

    return tb.finalize();
}

void free_tree(NodePtr root)
{
    if (!root) return;
    std::vector<NodePtr> stk;
    stk.push_back(root);
    std::vector<NodePtr> order;
    while (!stk.empty())
    {
        NodePtr n = stk.back();
        stk.pop_back();
        order.push_back(n);
        for (NodePtr c = n->child; c; c = c->sib) stk.push_back(c);
    }
    for (std::vector<NodePtr>::reverse_iterator it = order.rbegin(); it != order.rend(); ++it)
        delete *it;
}
