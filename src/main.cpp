#include "newick_reader.h"
#include "newick_writer.h"
#include "stats.h"
#include "table_reader.h"
#include "taxa_writer.h"
#include "tgf_reader.h"
#include "tgf_writer.h"
#include "tree_builder.h"

#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

static void usage(std::ostream &os)
{
    os << "usage: tree-parser [-i <fmt>] [-o <fmt>] <input-file>\n"
       << "\n"
       << "  input formats  (-i): table (default), tgf, newick\n"
       << "  output formats (-o): newick (default), tgf, stats, taxa\n"
       << "\n"
       << "  table : two-column (node, ancestor) integer pairs;\n"
       << "          any delimiter works (tab, comma, pipe, space, NCBI dumps).\n"
       << "  tgf   : Trivial Graph Format; edge direction is parent -> child.\n"
       << "  stats : nodes TSV (id parent depth weight nleft nright score).\n"
       << "  taxa  : taxa TSV (id external_id label); splits OpenTree 'ottN' ids.\n"
       << "\n"
       << "  timings per stage are reported on stderr.\n";
}

static double secs_since(std::chrono::steady_clock::time_point t0)
{
    using namespace std::chrono;
    return duration_cast<duration<double> >(steady_clock::now() - t0).count();
}

int main(int argc, char *argv[])
{
    std::string in_fmt  = "table";
    std::string out_fmt = "newick";
    std::string input;

    for (int i = 1; i < argc; ++i)
    {
        std::string a = argv[i];
        if (a == "-h" || a == "--help") { usage(std::cout); return 0; }
        if (a == "-i" || a == "--in")
        {
            if (++i >= argc) { usage(std::cerr); return 1; }
            in_fmt = argv[i];
            continue;
        }
        if (a == "-o" || a == "--out")
        {
            if (++i >= argc) { usage(std::cerr); return 1; }
            out_fmt = argv[i];
            continue;
        }
        if (!input.empty()) { usage(std::cerr); return 1; }
        input = a;
    }
    if (input.empty()) { usage(std::cerr); return 1; }

    if (in_fmt != "table" && in_fmt != "tgf" && in_fmt != "newick")
    {
        std::cerr << "tree-parser: unknown input format '" << in_fmt << "'" << std::endl;
        return 1;
    }
    if (out_fmt != "newick" && out_fmt != "tgf" && out_fmt != "stats" && out_fmt != "taxa")
    {
        std::cerr << "tree-parser: unknown output format '" << out_fmt << "'" << std::endl;
        return 1;
    }

    auto t0 = std::chrono::steady_clock::now();
    NodePtr root =
        (in_fmt == "tgf")    ? read_tgf(input) :
        (in_fmt == "newick") ? read_newick(input) :
                               read_table(input);
    double t_parse = secs_since(t0);
    if (!root) return 1;
    std::cerr << "parse:          " << t_parse << " s" << std::endl;

    auto t1 = std::chrono::steady_clock::now();
    compute_stats(root);
    double t_stats = secs_since(t1);
    std::cerr << "compute_stats:  " << t_stats << " s"
              << " (root weight=" << root->weight
              << " nodes=" << (root->nright - root->nleft + 1) / 2
              << ")" << std::endl;

    auto t2 = std::chrono::steady_clock::now();
    compute_scores(root);
    double t_scores = secs_since(t2);
    std::cerr << "compute_scores: " << t_scores << " s"
              << " (root score=" << root->score << ")" << std::endl;

    auto t3 = std::chrono::steady_clock::now();
    if      (out_fmt == "stats")  write_stats_tsv(std::cout, root);
    else if (out_fmt == "taxa")   write_taxa_tsv(std::cout, root);
    else if (out_fmt == "tgf")    write_tgf(std::cout, root);
    else                          write_newick(std::cout, root);
    double t_write = secs_since(t3);
    std::cerr << "write:          " << t_write << " s" << std::endl;

    free_tree(root);
    return 0;
}
