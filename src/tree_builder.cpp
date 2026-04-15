#include "tree_builder.h"

#include <iostream>
#include <vector>

TreeBuilder::TreeBuilder(const std::string &source)
    : source_(source), explicit_root_(nullptr), ok_(true) {}

TreeBuilder::~TreeBuilder()
{
    abandon();
}

NodePtr TreeBuilder::node(int id, const std::string &label)
{
    std::map<int, NodePtr>::iterator it = nodes_.find(id);
    if (it != nodes_.end())
    {
        if (!label.empty() && it->second->label.empty())
            it->second->label = label;
        return it->second;
    }
    NodePtr n = new Node();
    n->index = id;
    n->label = label;
    n->leaf = true;
    nodes_[id] = n;
    return n;
}

void TreeBuilder::mark_root(int id, std::size_t row)
{
    NodePtr n = node(id);
    if (explicit_root_ && explicit_root_ != n)
    {
        std::cerr << source_ << ":" << row
                  << ": multiple root markers ("
                  << explicit_root_->index << " and " << id << ")" << std::endl;
        ok_ = false;
    }
    explicit_root_ = n;
}

void TreeBuilder::add_edge(int parent_id, int child_id, std::size_t row)
{
    NodePtr child  = node(child_id);
    NodePtr parent = node(parent_id);

    if (child->anc)
    {
        if (child->anc == parent)
        {
            std::cerr << source_ << ":" << row
                      << ": duplicate edge " << parent_id << " -> " << child_id << std::endl;
        }
        else
        {
            std::cerr << source_ << ":" << row
                      << ": node " << child_id << " has multiple parents ("
                      << child->anc->index << " and " << parent_id << ")" << std::endl;
            ok_ = false;
        }
        return;
    }

    child->anc = parent;
    parent->leaf = false;

    std::map<NodePtr, NodePtr>::iterator it = last_child_.find(parent);
    if (it == last_child_.end())
    {
        parent->child = child;
    }
    else
    {
        it->second->sib = child;
    }
    last_child_[parent] = child;
}

void TreeBuilder::fail(std::size_t row, const std::string &msg)
{
    std::cerr << source_ << ":" << row << ": " << msg << std::endl;
    ok_ = false;
}

NodePtr TreeBuilder::finalize()
{
    if (!ok_) { abandon(); return nullptr; }
    if (nodes_.empty())
    {
        std::cerr << source_ << ": no nodes" << std::endl;
        return nullptr;
    }

    NodePtr root = explicit_root_;
    std::vector<NodePtr> roots;
    for (std::map<int, NodePtr>::iterator it = nodes_.begin(); it != nodes_.end(); ++it)
        if (it->second->anc == nullptr) roots.push_back(it->second);

    if (!root)
    {
        if (roots.empty())
        {
            std::cerr << source_ << ": no root found (cycle?)" << std::endl;
            abandon();
            return nullptr;
        }
        if (roots.size() > 1)
        {
            std::cerr << source_ << ": input is a forest (" << roots.size() << " roots:";
            for (std::size_t i = 0; i < roots.size() && i < 5; ++i)
                std::cerr << ' ' << roots[i]->index;
            if (roots.size() > 5) std::cerr << " ...";
            std::cerr << ")" << std::endl;
            abandon();
            return nullptr;
        }
        root = roots[0];
    }
    else
    {
        std::size_t extra = 0;
        for (std::size_t i = 0; i < roots.size(); ++i)
            if (roots[i] != root) ++extra;
        if (extra > 0)
        {
            std::cerr << source_ << ": input is a forest (root " << root->index
                      << " plus " << extra << " unparented node(s))" << std::endl;
            abandon();
            return nullptr;
        }
    }

    // Reachability / cycle check.
    std::vector<NodePtr> stk;
    std::map<NodePtr, bool> seen;
    std::size_t reachable = 0;
    stk.push_back(root);
    while (!stk.empty())
    {
        NodePtr n = stk.back();
        stk.pop_back();
        if (seen[n])
        {
            std::cerr << source_ << ": cycle detected" << std::endl;
            abandon();
            return nullptr;
        }
        seen[n] = true;
        ++reachable;
        for (NodePtr c = n->child; c; c = c->sib) stk.push_back(c);
    }
    if (reachable != nodes_.size())
    {
        std::cerr << source_ << ": " << (nodes_.size() - reachable)
                  << " node(s) not reachable from root " << root->index << std::endl;
        abandon();
        return nullptr;
    }

    // Success: relinquish ownership so destructor doesn't free anything.
    nodes_.clear();
    last_child_.clear();
    return root;
}

void TreeBuilder::abandon()
{
    for (std::map<int, NodePtr>::iterator it = nodes_.begin(); it != nodes_.end(); ++it)
        delete it->second;
    nodes_.clear();
    last_child_.clear();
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
