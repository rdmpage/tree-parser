#include "newick_writer.h"

#include <sstream>

namespace {

// Newick reserves these characters; quote labels that contain them.
bool needs_quoting(const std::string &s)
{
    for (std::string::size_type i = 0; i < s.size(); ++i)
    {
        char c = s[i];
        if (c == '(' || c == ')' || c == ',' || c == ':' || c == ';' ||
            c == '\'' || c == '[' || c == ']' || c == ' ' || c == '\t')
            return true;
    }
    return false;
}

void emit_label(std::ostream &os, NodePtr n)
{
    std::string label = n->label;
    if (label.empty())
    {
        std::ostringstream ss;
        ss << n->index;
        label = ss.str();
    }
    if (needs_quoting(label))
    {
        os << '\'';
        for (std::string::size_type i = 0; i < label.size(); ++i)
        {
            if (label[i] == '\'') os << '\'';   // escape ' as ''
            os << label[i];
        }
        os << '\'';
    }
    else
    {
        os << label;
    }
}

} // namespace

void write_newick(std::ostream &os, NodePtr root)
{
    if (!root) return;

    NodePtr cur = root;
    while (cur->child) { os << '('; cur = cur->child; }
    emit_label(os, cur);

    while (cur != root)
    {
        if (cur->sib)
        {
            os << ',';
            cur = cur->sib;
            while (cur->child) { os << '('; cur = cur->child; }
            emit_label(os, cur);
        }
        else
        {
            cur = cur->anc;
            os << ')';
            emit_label(os, cur);
        }
    }
    os << ";\n";
}
