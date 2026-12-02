// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Split_Tree.H>

#include <FLTKRetro/fltkr_metrics.H>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cmath>

namespace FLTKRetro {

Split_Tree::Split_Tree(const Split_Tree &other) : root_(clone(other.root_.get(), nullptr)) {}

Split_Tree &Split_Tree::operator=(const Split_Tree &other)
{
    if (this != &other) {
        root_ = clone(other.root_.get(), nullptr);
    }
    return *this;
}

std::unique_ptr<Split_Tree::Node> Split_Tree::clone(const Node *n, Node *parent)
{
    if (!n) {
        return nullptr;
    }
    auto c = std::make_unique<Node>();
    c->pane = n->pane;
    c->dir = n->dir;
    c->ratio = n->ratio;
    c->parent = parent;
    c->a = clone(n->a.get(), c.get());
    c->b = clone(n->b.get(), c.get());
    return c;
}

// ---- Queries ---------------------------------------------------------------

namespace {
template <class Node, class Fn> void each_leaf(const Node *n, Fn fn)
{
    if (!n) {
        return;
    }
    if (n->leaf()) {
        fn(n);
        return;
    }
    each_leaf(n->a.get(), fn);
    each_leaf(n->b.get(), fn);
}

template <class Node, class Fn> void each_split(Node *n, Fn fn)
{
    if (!n || n->leaf()) {
        return;
    }
    fn(n);
    each_split(n->a.get(), fn);
    each_split(n->b.get(), fn);
}
} // namespace

int Split_Tree::count() const { return static_cast<int>(panes().size()); }
bool Split_Tree::contains(const int pane) const { return find(pane) != nullptr; }

std::vector<int> Split_Tree::panes() const
{
    std::vector<int> out;
    each_leaf(root_.get(), [&](const Node *n) { out.push_back(n->pane); });
    return out;
}

Split_Tree::Node *Split_Tree::find(const int pane) const
{
    Node *found = nullptr;
    each_leaf(root_.get(), [&](const Node *n) {
        if (n->pane == pane) {
            found = const_cast<Node *>(n);
        }
    });
    return found;
}

int Split_Tree::splits() const
{
    int n = 0;
    each_split(root_.get(), [&](Node *) { ++n; });
    return n;
}

Split_Tree::Node *Split_Tree::split_at(const int index) const
{
    Node *found = nullptr;
    int i = 0;
    each_split(root_.get(), [&](Node *n) {
        if (i++ == index) {
            found = n;
        }
    });
    return found;
}

int Split_Tree::next(const int pane, const int step) const
{
    const std::vector<int> all = panes();
    if (all.empty()) {
        return 0;
    }
    const auto it = std::ranges::find(all, pane);
    const int n = static_cast<int>(all.size());
    const int at = it == all.end() ? 0 : static_cast<int>(it - all.begin());
    return all[((at + step) % n + n) % n];
}

double Split_Tree::ratio(const int split) const
{
    const Node *n = split_at(split);
    return n ? n->ratio : -1;
}

// ---- Changes ---------------------------------------------------------------

void Split_Tree::clear() { root_.reset(); }

void Split_Tree::reset(const int pane)
{
    root_ = std::make_unique<Node>();
    root_->pane = pane;
}

void Split_Tree::replace_node(const Node *old, std::unique_ptr<Node> with)
{
    Node *parent = old->parent;
    with->parent = parent;
    if (!parent) {
        root_ = std::move(with);
    }
    else if (parent->a.get() == old) {
        parent->a = std::move(with);
    }
    else {
        parent->b = std::move(with);
    }
}

bool Split_Tree::split(const int pane, const Split_Dir dir, const int new_pane, const double ratio)
{
    const Node *leaf = find(pane);

    if (!leaf || new_pane == 0 || contains(new_pane)) {
        return false;
    }

    auto node = std::make_unique<Node>();
    node->dir = dir;
    node->ratio = std::clamp(ratio, 0.05, 0.95);
    node->a = std::make_unique<Node>();
    node->a->pane = pane;
    node->a->parent = node.get();
    node->b = std::make_unique<Node>();
    node->b->pane = new_pane;
    node->b->parent = node.get();

    replace_node(leaf, std::move(node));   // frees the old leaf
    return true;
}

bool Split_Tree::close(const int pane)
{
    const Node *leaf = find(pane);
    if (!leaf) {
        return false;
    }

    Node *parent = leaf->parent;
    if (!parent) {
        root_.reset();
        return true;
    }

    std::unique_ptr<Node> sibling = std::move(parent->a.get() == leaf ? parent->b : parent->a);
    replace_node(parent, std::move(sibling));   // frees parent and leaf
    return true;
}

bool Split_Tree::swap(const int a, const int b) const
{
    Node *na = find(a), *nb = find(b);
    if (!na || !nb) {
        return false;
    }
    std::swap(na->pane, nb->pane);
    return true;
}

bool Split_Tree::rotate(const int pane) const
{
    const Node *leaf = find(pane);
    if (!leaf || !leaf->parent) {
        return false;
    }
    Node *p = leaf->parent;
    p->dir = p->dir == Split_Dir::Columns ? Split_Dir::Rows : Split_Dir::Columns;
    return true;
}

bool Split_Tree::replace(const int pane, const int new_pane) const
{
    Node *leaf = find(pane);
    if (!leaf || (new_pane != pane && contains(new_pane))) {
        return false;
    }
    leaf->pane = new_pane;
    return true;
}

void Split_Tree::equalize() const
{
    each_split(root_.get(), [](Node *n) { n->ratio = 0.5; });
}

bool Split_Tree::set_ratio(const int split, const double ratio) const
{
    Node *n = split_at(split);
    if (!n) {
        return false;
    }
    n->ratio = std::clamp(ratio, 0.05, 0.95);
    return true;
}

// ---- Layout -----------------------------------------------------------------

// Panes side by side add up their widths and take the larger height; stacked
// panes the other way round.
Size Split_Tree::min_of(const Node *n, const MinSize &min)
{
    if (n->leaf()) {
        return min(n->pane);
    }
    const Size a = min_of(n->a.get(), min), b = min_of(n->b.get(), min);

    if (n->dir == Split_Dir::Columns) {
        return {.w = a.w + b.w, .h = std::max(a.h, b.h)};
    }
    return {.w = std::max(a.w, b.w), .h = a.h + b.h};
}

Size Split_Tree::min_size(const MinSize &min) const
{
    return root_ ? min_of(root_.get(), min) : Size{};
}

void Split_Tree::layout(const Rect area, const int min_w, const int min_h,
                        std::vector<Placement> &out, std::vector<Divider> *dividers) const
{
    layout(area, [=](int) { return Size{.w = min_w, .h = min_h}; }, out, dividers);
}

void Split_Tree::layout(const Rect area, const MinSize &min, std::vector<Placement> &out,
                        std::vector<Divider> *dividers) const
{
    out.clear();

    if (dividers) {
        dividers->clear();
    }

    if (!root_) {
        return;
    }

    int split_index = 0;
    std::function<void(const Node *, Rect)> place = [&](const Node *n, const Rect r) {
        if (n->leaf()) {
            out.push_back({.pane = n->pane, .rect = r});
            return;
        }
        const int index = split_index++;
        const bool cols = n->dir == Split_Dir::Columns;
        const int size = cols ? r.w : r.h;
        const Size min_a = min_of(n->a.get(), min), min_b = min_of(n->b.get(), min);
        const int lo = cols ? min_a.w : min_a.h;
        const int hi = size - (cols ? min_b.w : min_b.h);
        int first = static_cast<int>(std::lround(size * n->ratio));
        if (lo <= hi) {
            first = std::clamp(first, lo, hi);
        }
        first = std::clamp(first, 0, size);

        Rect ra = r, rb = r;
        if (cols) {
            ra.w = first;
            rb.x = r.x + first;
            rb.w = r.w - first;
        }
        else {
            ra.h = first;
            rb.y = r.y + first;
            rb.h = r.h - first;
        }

        if (dividers) {
            const int g = metrics::grip();
            const Rect grip = cols ? Rect{.x = rb.x - g, .y = r.y, .w = 2 * g, .h = r.h}
                                   : Rect{.x = r.x, .y = rb.y - g, .w = r.w, .h = 2 * g};
            dividers->push_back({.split = index, .dir = n->dir, .grip = grip, .area = r});
        }

        place(n->a.get(), ra);
        place(n->b.get(), rb);
    };

    place(root_.get(), area);
}

// ---- Text form --------------------------------------------------------------

std::string Split_Tree::to_string(const std::function<std::string(int)> &name) const
{
    std::function<std::string(const Node *)> write = [&](const Node *n) -> std::string {
        if (n->leaf()) {
            return name(n->pane);
        }
        char ratio[32];
        std::snprintf(ratio, sizeof ratio, "%.3g", n->ratio);
        return std::string(n->dir == Split_Dir::Columns ? "cols(" : "rows(") + write(n->a.get()) +
               ", " + write(n->b.get()) + (n->ratio == 0.5 ? "" : std::string(", ") + ratio) + ")";
    };
    return root_ ? write(root_.get()) : std::string();
}

namespace {
// A small recursive-descent parser over the spec string.
struct Parser {
    const std::string &s;
    size_t i = 0;
    std::string error;

    void skip()
    {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) {
            ++i;
        }
    }

    bool eat(const char c)
    {
        skip();
        if (i < s.size() && s[i] == c) {
            ++i;
            return true;
        }
        return false;
    }

    std::string word()
    {
        skip();
        const size_t start = i;
        while (i < s.size() && (std::isalnum(static_cast<unsigned char>(s[i]))
            || s[i] == '_' || s[i] == '-' || s[i] == '.')) {
            ++i;
        }
        return s.substr(start, i - start);
    }
    bool fail(const std::string &what)
    {
        if (error.empty()) {
            error = what + " at position " + std::to_string(i + 1);
        }
        return false;
    }
};
} // namespace

bool Split_Tree::parse(const std::string &spec, const std::function<int(const std::string &)> &make,
                       std::string *error)
{
    Parser p{.s = spec, .i = 0, .error = {}};
    std::function<std::unique_ptr<Node>(Node *)> node = [&](Node *parent) -> std::unique_ptr<Node> {
        const std::string w = p.word();
        if (w.empty()) {
            p.fail("expected a view name, cols( or rows(");
            return nullptr;
        }
        auto n = std::make_unique<Node>();
        n->parent = parent;
        if ((w == "cols" || w == "rows") && p.eat('(')) {
            n->dir = w == "cols" ? Split_Dir::Columns : Split_Dir::Rows;

            n->a = node(n.get());
            if (!n->a) {
                return nullptr;
            }

            if (!p.eat(',')) {
                p.fail("expected ','");
                return nullptr;
            }

            n->b = node(n.get());
            if (!n->b) {
                return nullptr;
            }

            if (p.eat(',')) {
                const std::string num = p.word();
                char *end = nullptr;
                const double r = std::strtod(num.c_str(), &end);
                if (num.empty() || *end || r <= 0 || r >= 1) {
                    p.fail("expected a ratio between 0 and 1");
                    return nullptr;
                }
                n->ratio = r;
            }

            if (!p.eat(')')) {
                p.fail("expected ')'");
                return nullptr;
            }

            return n;
        }
        n->pane = make(w);
        if (n->pane == 0) {
            p.fail("unknown view '" + w + "'");
            return nullptr;
        }
        return n;
    };

    std::unique_ptr<Node> root = node(nullptr);
    p.skip();

    if (root && p.i != spec.size()) {
        p.fail("unexpected text");
    }

    if (!p.error.empty()) {
        if (error) {
            *error = p.error;
        }
        return false;
    }

    root_ = std::move(root);
    return true;
}

} // namespace FLTKRetro
