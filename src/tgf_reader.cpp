#include "tgf_reader.h"
#include "tree_builder.h"

#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string::size_type skip_ws(const std::string &s, std::string::size_type i = 0)
{
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return i;
}

// Trim leading and trailing whitespace.
std::string trim(const std::string &s)
{
    std::string::size_type a = skip_ws(s);
    if (a == s.size()) return "";
    std::string::size_type b = s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

} // namespace

NodePtr read_tgf(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (!f)
    {
        std::cerr << "tree-parser: cannot open " << filename << std::endl;
        return nullptr;
    }

    TreeBuilder tb(filename);
    bool in_edges = false;
    std::size_t row = 0;
    std::string line;

    while (std::getline(f, line))
    {
        ++row;
        if (!line.empty() && line[line.size() - 1] == '\r') line.resize(line.size() - 1);

        std::string::size_type i = skip_ws(line);
        if (i == line.size()) continue;       // blank

        if (!in_edges && line[i] == '#')
        {
            in_edges = true;
            continue;
        }

        std::istringstream ss(line);

        if (!in_edges)
        {
            int id;
            if (!(ss >> id))
            {
                tb.fail(row, "malformed node line: " + line);
                continue;
            }
            std::string rest;
            std::getline(ss, rest);
            tb.node(id, trim(rest));
        }
        else
        {
            int src, tgt;
            if (!(ss >> src >> tgt))
            {
                tb.fail(row, "malformed edge line: " + line);
                continue;
            }
            // Note: any trailing edge label is ignored.
            tb.add_edge(src, tgt, row);
        }
    }

    return tb.finalize();
}
