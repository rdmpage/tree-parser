#include "newick_reader.h"
#include "tree_builder.h"  // free_tree

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

enum TokenType { TOK_EOF, TOK_LPAR, TOK_RPAR, TOK_COMMA, TOK_COLON, TOK_SEMI, TOK_NAME, TOK_BAD };

class Tokeniser
{
public:
    Tokeniser(std::istream &in, const std::string &source)
        : in_(in), src_(source), line_(1), col_(0),
          tok_line_(1), tok_col_(0), eof_(false) {}

    TokenType next();
    const std::string &text() const { return text_; }
    const std::string &source() const { return src_; }
    long line() const { return tok_line_; }
    long col()  const { return tok_col_; }

private:
    char get();
    void unget(char c);
    bool is_ws(char c) const { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
    bool is_term(char c) const
    {
        return c == '(' || c == ')' || c == ',' || c == ':' || c == ';' ||
               c == '[' || c == ']' || c == '\'';
    }
    bool parse_quoted();
    bool parse_unquoted(char first);
    void skip_comment();

    std::istream &in_;
    std::string   src_;
    std::string   text_;
    long          line_;
    long          col_;
    long          tok_line_;
    long          tok_col_;
    bool          eof_;
};

char Tokeniser::get()
{
    int c = in_.get();
    if (c == EOF) { eof_ = true; return '\0'; }
    if (c == '\n') { ++line_; col_ = 0; }
    else           { ++col_; }
    return static_cast<char>(c);
}

void Tokeniser::unget(char c)
{
    if (c == '\0') return;
    in_.putback(c);
    eof_ = false;
    // is_ws chars are never putback, so no need to handle newline decrement.
    if (col_ > 0) --col_;
}

void Tokeniser::skip_comment()
{
    while (!eof_)
    {
        char c = get();
        if (eof_) break;
        if (c == ']') return;
    }
}

bool Tokeniser::parse_quoted()
{
    text_.clear();
    while (!eof_)
    {
        char c = get();
        if (eof_) return false;  // unterminated
        if (c == '\'')
        {
            char n = get();
            if (eof_) return true;
            if (n == '\'') { text_ += '\''; continue; }  // doubled quote
            unget(n);
            return true;
        }
        text_ += c;
    }
    return false;
}

bool Tokeniser::parse_unquoted(char first)
{
    text_.clear();
    text_ += (first == '_') ? ' ' : first;
    while (!eof_)
    {
        char c = get();
        if (eof_) break;
        if (is_ws(c)) break;            // whitespace terminates, consumed
        if (is_term(c)) { unget(c); break; }
        text_ += (c == '_') ? ' ' : c;
    }
    return !text_.empty();
}

TokenType Tokeniser::next()
{
    text_.clear();
    while (!eof_)
    {
        char c = get();
        if (eof_) break;
        if (is_ws(c)) continue;
        if (c == '[') { skip_comment(); continue; }

        tok_line_ = line_;
        tok_col_  = col_;

        switch (c)
        {
            case '(': text_ = "("; return TOK_LPAR;
            case ')': text_ = ")"; return TOK_RPAR;
            case ',': text_ = ","; return TOK_COMMA;
            case ':': text_ = ":"; return TOK_COLON;
            case ';': text_ = ";"; return TOK_SEMI;
            case '\'':
                return parse_quoted() ? TOK_NAME : TOK_BAD;
            default:
                return parse_unquoted(c) ? TOK_NAME : TOK_BAD;
        }
    }
    return TOK_EOF;
}

void report(const Tokeniser &tk, const std::string &msg)
{
    std::cerr << tk.source() << ":" << tk.line() << ":" << tk.col()
              << ": " << msg << std::endl;
}

// Parses a branch-length string (which the tokeniser saw as a NAME).
bool parse_length(const std::string &s, double &out)
{
    if (s.empty()) return false;
    const char *p = s.c_str();
    char *end = nullptr;
    out = std::strtod(p, &end);
    return end != p && *end == '\0';
}

// Adds `n` as the next child of `parent` (O(1) via last_child cache).
void link_child(NodePtr parent, NodePtr n,
                std::map<NodePtr, NodePtr> &last_child)
{
    n->anc = parent;
    parent->leaf = false;
    std::map<NodePtr, NodePtr>::iterator it = last_child.find(parent);
    if (it == last_child.end()) parent->child = n;
    else it->second->sib = n;
    last_child[parent] = n;
}

} // namespace

NodePtr read_newick(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (!f)
    {
        std::cerr << "tree-parser: cannot open " << filename << std::endl;
        return nullptr;
    }

    Tokeniser tk(f, filename);

    NodePtr root = new Node();
    int next_id = 1;
    root->index = next_id++;
    root->leaf  = true;

    NodePtr cur = root;
    std::map<NodePtr, NodePtr> last_child;
    std::vector<NodePtr> stk;

    enum State { GETNAME, GETINTERNODE, NEXTMOVE, FINISHCHILDREN, ACCEPTED, QUIT };
    State state = GETNAME;
    TokenType t = tk.next();
    bool ok = true;

    while (state != ACCEPTED && state != QUIT)
    {
        switch (state)
        {
            case GETNAME:
                if (t == TOK_NAME)
                {
                    cur->label = tk.text();
                    t = tk.next();
                    state = GETINTERNODE;
                }
                else if (t == TOK_LPAR)
                {
                    state = NEXTMOVE;  // NEXTMOVE will consume LPAR
                }
                else
                {
                    report(tk, "expected leaf name or '(' at start of subtree (got '" + tk.text() + "')");
                    ok = false;
                    state = QUIT;
                }
                break;

            case GETINTERNODE:
                if (t == TOK_COLON || t == TOK_COMMA || t == TOK_RPAR || t == TOK_SEMI)
                {
                    state = NEXTMOVE;
                }
                else
                {
                    report(tk, "expected ':', ',', ')', or ';' after name");
                    ok = false;
                    state = QUIT;
                }
                break;

            case NEXTMOVE:
                if (t == TOK_COLON)
                {
                    t = tk.next();
                    if (t != TOK_NAME) { report(tk, "expected branch length after ':'"); ok = false; state = QUIT; break; }
                    double v;
                    if (!parse_length(tk.text(), v)) { report(tk, "invalid branch length '" + tk.text() + "'"); ok = false; state = QUIT; break; }
                    cur->length = v;
                    cur->has_length = true;
                    t = tk.next();
                }
                else if (t == TOK_COMMA)
                {
                    if (stk.empty()) { report(tk, "',' outside '()' grouping"); ok = false; state = QUIT; break; }
                    NodePtr sib = new Node();
                    sib->index = next_id++;
                    sib->leaf  = true;
                    link_child(stk.back(), sib, last_child);
                    cur = sib;
                    t = tk.next();
                    state = GETNAME;
                }
                else if (t == TOK_LPAR)
                {
                    stk.push_back(cur);
                    NodePtr ch = new Node();
                    ch->index = next_id++;
                    ch->leaf  = true;
                    link_child(cur, ch, last_child);
                    cur = ch;
                    t = tk.next();
                    state = GETNAME;
                }
                else if (t == TOK_RPAR)
                {
                    if (stk.empty()) { report(tk, "extra ')'"); ok = false; state = QUIT; break; }
                    cur = stk.back();
                    stk.pop_back();
                    t = tk.next();
                    state = FINISHCHILDREN;
                }
                else if (t == TOK_SEMI)
                {
                    if (!stk.empty()) { report(tk, "';' before closing all '('"); ok = false; state = QUIT; break; }
                    state = ACCEPTED;
                }
                else
                {
                    report(tk, "expected one of ':,();'");
                    ok = false;
                    state = QUIT;
                }
                break;

            case FINISHCHILDREN:
                if (t == TOK_NAME)
                {
                    cur->label = tk.text();
                    t = tk.next();
                }
                else if (t == TOK_COLON)
                {
                    t = tk.next();
                    if (t != TOK_NAME) { report(tk, "expected branch length after ':'"); ok = false; state = QUIT; break; }
                    double v;
                    if (!parse_length(tk.text(), v)) { report(tk, "invalid branch length '" + tk.text() + "'"); ok = false; state = QUIT; break; }
                    cur->length = v;
                    cur->has_length = true;
                    t = tk.next();
                }
                else if (t == TOK_RPAR)
                {
                    if (stk.empty()) { report(tk, "extra ')'"); ok = false; state = QUIT; break; }
                    cur = stk.back();
                    stk.pop_back();
                    t = tk.next();
                }
                else if (t == TOK_COMMA)
                {
                    if (stk.empty()) { report(tk, "',' outside '()' grouping"); ok = false; state = QUIT; break; }
                    NodePtr sib = new Node();
                    sib->index = next_id++;
                    sib->leaf  = true;
                    link_child(stk.back(), sib, last_child);
                    cur = sib;
                    t = tk.next();
                    state = GETNAME;
                }
                else if (t == TOK_SEMI)
                {
                    state = NEXTMOVE;  // routed through NEXTMOVE's SEMI handler
                }
                else
                {
                    report(tk, "expected ':', ',', ')', ';', or internal label");
                    ok = false;
                    state = QUIT;
                }
                break;

            default:
                state = QUIT;
        }
    }

    if (!ok)
    {
        free_tree(root);
        return nullptr;
    }

    return root;
}
