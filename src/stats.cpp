#include "stats.h"

#include <algorithm>

void compute_stats(NodePtr root)
{
    if (!root) return;

    // Single iterative walk that visits each node on enter and on exit,
    // using the child/sib/anc links (no stack needed).
    int counter = 1;
    NodePtr cur = root;

    // enter root
    cur->depth  = 0;
    cur->nleft  = counter++;
    cur->weight = 0;

    while (true)
    {
        if (cur->child)
        {
            NodePtr c = cur->child;
            c->depth  = cur->depth + 1;
            c->nleft  = counter++;
            c->weight = 0;
            cur = c;
        }
        else
        {
            // exit cur (a leaf at this point in the walk)
            cur->nright = counter++;
            cur->weight = cur->leaf ? 1 : 0;

            // pop up through parents whose subtrees are now complete
            while (cur != root && cur->sib == nullptr)
            {
                NodePtr parent = cur->anc;
                parent->weight += cur->weight;
                cur = parent;
                cur->nright = counter++;
            }

            if (cur == root) break;

            // step to next sibling; fold finished sib's totals into parent
            NodePtr parent = cur->anc;
            parent->weight += cur->weight;

            NodePtr s = cur->sib;
            s->depth  = parent->depth + 1;
            s->nleft  = counter++;
            s->weight = 0;
            cur = s;
        }
    }
}

void compute_scores(NodePtr root)
{
    if (!root) return;
    NodePtr cur = root;
    while (cur)
    {
        int d = std::max(1, cur->depth);
        cur->score = static_cast<double>(cur->weight) / d;

        if (cur->child)
        {
            cur = cur->child;
        }
        else
        {
            while (cur != root && cur->sib == nullptr) cur = cur->anc;
            if (cur == root) break;
            cur = cur->sib;
        }
    }
}

void write_stats_tsv(std::ostream &os, NodePtr root)
{
    if (!root) return;
    os << "index\tparent\tdepth\tweight\tnleft\tnright\tscore\n";

    NodePtr cur = root;
    while (cur)
    {
        int parent_idx = cur->anc ? cur->anc->index : cur->index;
        os << cur->index << '\t'
           << parent_idx << '\t'
           << cur->depth << '\t'
           << cur->weight << '\t'
           << cur->nleft << '\t'
           << cur->nright << '\t'
           << cur->score << '\n';

        if (cur->child)
        {
            cur = cur->child;
        }
        else
        {
            while (cur != root && cur->sib == nullptr) cur = cur->anc;
            if (cur == root) break;
            cur = cur->sib;
        }
    }
}
