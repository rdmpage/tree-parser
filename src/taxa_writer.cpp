#include "taxa_writer.h"

#include <cctype>
#include <string>

namespace {

// Detect an unnamed-internal-node id of the form `mrcaott<digits>ott<digits>`
// that occupies the entire string. These appear on internal nodes in the
// OpenTree taxonomy.
bool is_mrcaott(const std::string &s)
{
    static const std::string prefix = "mrcaott";
    if (s.size() < prefix.size() + 1 + 3 + 1) return false;
    if (s.compare(0, prefix.size(), prefix) != 0) return false;

    std::string::size_type i = prefix.size();
    if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;

    if (i + 3 > s.size()) return false;
    if (s[i] != 'o' || s[i + 1] != 't' || s[i + 2] != 't') return false;
    i += 3;

    if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) ++i;

    return i == s.size();
}

// Detect the trailing `ott<digits>` OpenTree id. `_` is accepted as a
// separator for safety even though the Newick reader converts it to space.
//
// Returns true on match; writes the trimmed prefix to `label_out` and the
// full `ottN` to `ext_id_out`.
bool split_ott(const std::string &s, std::string &label_out, std::string &ext_id_out)
{
    const std::string::size_type n = s.size();
    if (n < 4) return false;                    // need at least `ott` + 1 digit

    std::string::size_type i = n;
    while (i > 0 && std::isdigit(static_cast<unsigned char>(s[i - 1]))) --i;
    if (i == n) return false;                   // no trailing digits
    if (n - i == 0) return false;
    if (i < 3) return false;
    if (s[i - 3] != 'o' || s[i - 2] != 't' || s[i - 1] != 't') return false;

    const std::string::size_type ott_start = i - 3;

    if (ott_start > 0)
    {
        char sep = s[ott_start - 1];
        if (sep != ' ' && sep != '_' && sep != '\t') return false;
    }

    // Trim trailing separators from the prefix.
    std::string::size_type prefix_end = ott_start;
    while (prefix_end > 0 &&
           (s[prefix_end - 1] == ' ' || s[prefix_end - 1] == '_' || s[prefix_end - 1] == '\t'))
        --prefix_end;

    label_out.assign(s, 0, prefix_end);
    ext_id_out.assign(s, ott_start, n - ott_start);
    return true;
}

NodePtr next_preorder(NodePtr cur, NodePtr root)
{
    if (cur->child) return cur->child;
    while (cur != root && cur->sib == nullptr) cur = cur->anc;
    if (cur == root) return nullptr;
    return cur->sib;
}

} // namespace

void write_taxa_tsv(std::ostream &os, NodePtr root)
{
    if (!root) return;
    os << "id\texternal_id\tlabel\n";

    NodePtr cur = root;
    while (cur)
    {
        std::string label, ext_id;
        if (is_mrcaott(cur->label))
        {
            label = cur->label;
            ext_id = cur->label;
        }
        else if (!split_ott(cur->label, label, ext_id))
        {
            label = cur->label;
            ext_id.clear();
        }
        os << cur->index << '\t' << ext_id << '\t' << label << '\n';
        cur = next_preorder(cur, root);
    }
}
