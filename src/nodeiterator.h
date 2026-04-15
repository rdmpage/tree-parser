#ifndef TREE_PARSER_NODEITERATOR_H
#define TREE_PARSER_NODEITERATOR_H

#include <stack>
#include <vector>

// Post-order iterator over a first-child / next-sibling tree.
// Templated so it works with any Node subclass exposing child/sib.
template <class N>
class NodeIterator
{
public:
    NodeIterator(N *r) : root(r), cur(nullptr) {}
    virtual ~NodeIterator() {}

    virtual N *begin();
    virtual N *next();

protected:
    N *root;
    N *cur;
    std::stack<N *, std::vector<N *> > stk;
};

template <class N>
N *NodeIterator<N>::begin()
{
    cur = root;
    while (cur->child)
    {
        stk.push(cur);
        cur = (N *)(cur->child);
    }
    return cur;
}

template <class N>
N *NodeIterator<N>::next()
{
    if (stk.empty())
    {
        cur = nullptr;
    }
    else
    {
        if (cur->sib)
        {
            N *p = (N *)(cur->sib);
            while (p->child)
            {
                stk.push(p);
                p = (N *)(p->child);
            }
            cur = p;
        }
        else
        {
            cur = stk.top();
            stk.pop();
        }
    }
    return cur;
}

#endif
