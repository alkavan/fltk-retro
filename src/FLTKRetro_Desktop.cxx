// SPDX-FileCopyrightText: 2026 Igal Alkon
// SPDX-License-Identifier: BSD-2-Clause

#include <FLTKRetro/FLTKRetro_Desktop.H>

#include <FLTKRetro/fltkr_metrics.H>

#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/fl_draw.H>

#include <algorithm>
#include <ranges>

namespace FLTKRetro {

struct Desktop::Quiet {
    Desktop *d;
    explicit Quiet(Desktop *desk) : d(desk) { d->quiet_ = true; }
    ~Quiet() { d->quiet_ = false; }
    Quiet(const Quiet &) = delete;
    Quiet &operator=(const Quiet &) = delete;
};

Desktop::Desktop(const int x, const int y, const int w, const int h)
    : Fl_Group(x, y, w, h)
{
    end();
    box(SHADE_BOX());
    clip_children(1);
}

Desktop::~Desktop()
{
    // Drop application callbacks first: they must not run into a dying owner.
    on_change = {};
    on_relayout = {};
    on_message = {};
    quiet_ = true;
    // Delete children now, while panes_ and tree_ still exist. ~Fl_Group()
    // would call the non-virtual Fl_Group::clear(); on_remove() must not run
    // after those members are gone. Immediate delete (not Fl::delete_widget):
    // a deferred delete would outlive this desktop.
    std::vector<Pane *> panes;
    for (auto *p : panes_ | std::views::values) {
        panes.push_back(p);
    }
    for (Pane *p : panes) {
        remove(p);
        delete p;
    }
    panes_.clear();
    tree_.clear();
    active_ = 0;
    zoomed_ = false;
    dragging_ = -1;
}

void Desktop::add_kind(const std::string &kind, const std::string &menu_label, Factory make)
{
    if (!factories_.contains(kind)) {
        kinds_.push_back(kind);
    }
    factories_[kind] = {.label = menu_label, .make = std::move(make)};
}

std::string Desktop::kind_label(const std::string &kind) const
{
    const auto it = factories_.find(kind);
    return it == factories_.end() ? kind : it->second.label;
}

// ---- Panes -----------------------------------------------------------------

Pane *Desktop::create(const std::string &kind, int id)
{
    const auto it = factories_.find(kind);
    if (it == factories_.end()) {
        return nullptr;
    }

    if (id == 0) {   // the lowest free window number
        id = 1;
        while (panes_.contains(id)) {
            ++id;
        }
    }

    const View v = it->second.make(kind);
    if (!v.widget) {
        return nullptr;
    }
    begin();
    auto *p = new Pane(x(), y(), 200, 100, v.title.c_str(), v.surface);
    end();
    p->kind = kind;
    p->content(v.widget);
    p->content_min(v.min);
    p->number(id);

    p->on_close = [this](const Pane *pane) {
        activate_pane(pane->number());
        close_active();
    };

    p->on_zoom = [this](const Pane *pane) {
        activate_pane(pane->number());
        zoom();
    };

    style(p, p->surface());
    panes_[id] = p;
    return p;
}

Pane *Desktop::pane(const int id) const
{
    const auto it = panes_.find(id);
    return it == panes_.end() ? nullptr : it->second;
}

Pane *Desktop::active_pane() const { return pane(active_); }

std::vector<Pane *> Desktop::panes() const
{
    std::vector<Pane *> out;
    for (const int id : tree_.panes()) {
        out.push_back(pane(id));
    }
    return out;
}

void Desktop::activate_pane(const int id)
{
    if (!pane(id)) {
        return;
    }

    active_ = id;
    for (auto &[fst_, snd_] : panes_) {
        snd_->selected(fst_ == id);
    }

    if (zoomed_) {
        relayout();
    }

    if (Fl_Widget *c = active_pane()->content();
        c && !(Fl::focus() && Fl::focus()->inside(active_pane()))) {
        c->take_focus();
    }

    notify_changed();
}

Split_Tree::MinSize Desktop::pane_min() const
{
    return [this](const int id) {
        const Pane *p = pane(id);
        return p ? p->min_size() : Size{
            .w = metrics::pane_min_w(),
            .h = metrics::pane_min_h()
        };
    };
}

Size Desktop::min_size() const
{
    if (tree_.empty()) {
        return {.w = metrics::pane_min_w(), .h = metrics::pane_min_h()};
    }
    return tree_.min_size(pane_min());
}

bool Desktop::fits(const Split_Tree &t) const
{
    const auto [w_, h_] = t.min_size(pane_min());
    return w_ <= w() && h_ <= h();
}

void Desktop::refuse(const std::string &why) const
{
    if (on_message) {
        on_message(why);
    }
}

void Desktop::destroy(Pane *p)
{
    remove(p);
    Fl::delete_widget(p);
}

Pane *Desktop::open(const std::string &kind, const Split_Dir dir, const double ratio)
{
    Pane *p = create(kind);
    if (!p) {
        return nullptr;
    }

    Split_Tree t = tree_;
    if (t.empty() || !active_pane()) {
        t.reset(p->number());
    }
    else {
        t.split(active_, dir, p->number(), ratio);
    }

    if (!fits(t) && !tree_.empty()) {
        panes_.erase(p->number());
        destroy(p);
        refuse("Not enough room for another window here");
        return nullptr;
    }

    tree_ = t;
    zoomed_ = false;
    relayout();
    activate_pane(p->number());

    return p;
}

Pane *Desktop::split(const Split_Dir dir)
{
    const Pane *a = active_pane();
    return a ? open(a->kind, dir) : nullptr;
}

bool Desktop::close_active()
{
    Pane *p = active_pane();
    if (!p) {
        return false;
    }

    if (!p->closable()) {
        refuse("This window cannot be closed");
        return false;
    }

    const int id = active_;
    const int next_id = tree_.count() > 1 ? tree_.next(id, -1) : 0;
    tree_.close(id);
    panes_.erase(id);
    destroy(p);
    active_ = 0;
    zoomed_ = zoomed_ && next_id;
    relayout();
    if (next_id) {
        activate_pane(next_id);
    }
    else {
        notify_changed();
    }
    redraw();
    return true;
}

void Desktop::zoom()
{
    if (!active_pane()) {
        return;
    }
    zoomed_ = !zoomed_;
    relayout();
    notify_changed();
}

void Desktop::next(const int step)
{
    if (const int id = tree_.next(active_, step)) {
        activate_pane(id);
    }
}

bool Desktop::activate_number(const int n)
{
    if (!pane(n)) {
        return false;
    }
    activate_pane(n);
    return true;
}

bool Desktop::swap_step(const int step)
{
    const int other = tree_.next(active_, step);
    if (!other || other == active_) {
        return false;
    }

    if (tree_.swap(active_, other)) {   // the active pane moves; it stays active
        relayout();
        notify_changed();
    }

    return true;
}

bool Desktop::swap_next() { return swap_step(1); }

bool Desktop::swap_previous() { return swap_step(-1); }

bool Desktop::rotate()
{
    if (!tree_.rotate(active_)) {
        return false;
    }
    relayout();
    notify_changed();
    return true;
}

void Desktop::equalize()
{
    tree_.equalize();
    relayout();
    notify_changed();
}

bool Desktop::change_kind(const std::string &kind)
{
    Pane *old = active_pane();
    if (!old || old->kind == kind || !factories_.contains(kind)) {
        return false;
    }
    // A new pane with the same number takes the old one's place in the tree.
    const int id = active_;
    panes_.erase(id);
    Pane *p = create(kind, id);

    if (!p) {
        panes_[id] = old;
        return false;
    }

    if (!fits(tree_)) {
        panes_[id] = old;
        destroy(p);
        refuse("Not enough room for that view here");
        return false;
    }

    p->closable(old->closable());
    destroy(old);
    relayout();
    activate_pane(id);

    return true;
}

void Desktop::rebuild()
{
    // The same ids in the same tree, each with a fresh view of its kind.
    for (int id : tree_.panes()) {
        Pane *old = pane(id);
        panes_.erase(id);
        if (!old || !create(old->kind, id)) {
            panes_[id] = old;
            continue;
        }
        pane(id)->closable(old->closable());
        if (auto *t = dynamic_cast<Themed *>(pane(id)->content())) {
            t->take_over(old->content());
        }
        destroy(old);
    }

    if (Pane *a = active_pane()) {
        a->selected(true);
    }
    relayout();

    if (const Pane *a = active_pane()) {
        if (a->content()) {
            a->content()->take_focus();
        }
    }
}

void Desktop::forget(const Pane *p)
{
    if (!p) {
        return;
    }
    const int id = p->number();
    const auto it = panes_.find(id);
    if (it == panes_.end() || it->second != p) {
        return;
    }
    panes_.erase(it);
    if (tree_.contains(id)) {
        if (active_ == id) {
            active_ = tree_.count() > 1 ? tree_.next(id, -1) : 0;
        }
        tree_.close(id);
    }
    else if (active_ == id) {
        active_ = tree_.count() ? tree_.panes().front() : 0;
    }
    if (tree_.empty()) {
        zoomed_ = false;
        dragging_ = -1;
    }
}

void Desktop::on_remove(const int index)
{
    // The child is still at index; Fl_Group removes or deletes it afterwards.
    forget(dynamic_cast<Pane *>(child(index)));
    Fl_Group::on_remove(index);
    if (!quiet_) {
        relayout();
        if (active_) {
            activate_pane(active_);
        }
        else {
            notify_changed();
        }
    }
}

void Desktop::close_all()
{
    std::vector<Pane *> doomed;
    for (auto *p : panes_ | std::views::values) {
        if (p->closable()) {
            doomed.push_back(p);
        }
    }

    if (doomed.size() == panes_.size()) {
        clear_panes();
        return;
    }

    // Some panes stay: close the others, then settle on a survivor.
    {
        const Quiet quiet(this);
        for (Pane *p : doomed) {
            tree_.close(p->number());
            panes_.erase(p->number());
            destroy(p);
        }
        if (!pane(active_)) {
            active_ = tree_.panes().front();
        }
        dragging_ = -1;
        relayout();
    }
    activate_pane(active_);
}

void Desktop::clear_panes()
{
    const Quiet quiet(this);
    std::vector<Pane *> panes;
    for (auto *p : panes_ | std::views::values) {
        panes.push_back(p);
    }
    for (Pane *p : panes) {
        destroy(p);
    }

    panes_.clear();
    tree_.clear();
    active_ = 0;
    zoomed_ = false;
    dragging_ = -1;

    relayout();
    notify_changed();
}

// ---- Layout ----------------------------------------------------------------

std::string Desktop::layout() const
{
    return tree_.to_string([this](const int id) {
        Pane *p = pane(id);
        return p ? p->kind : std::string("?");
    });
}

bool Desktop::layout(const std::string &spec, std::string *error)
{
    // Parse first with placeholder ids, so a bad spec creates no views.
    std::vector<std::string> wanted;
    Split_Tree t;
    const bool ok = t.parse(spec, [&](const std::string &kind) {
        if (!factories_.contains(kind)) {
            return 0;
        }
        wanted.push_back(kind);
        return static_cast<int>(wanted.size());
    }, error);

    if (!ok) {
        return false;
    }

    clear_panes();
    std::vector<int> ids;
    for (const std::string &kind : wanted) {
        const Pane *p = create(kind);
        ids.push_back(p ? p->number() : 0);
    }

    // Placeholder i+1 became window number ids[i]; ids are 1..n here as well.
    for (int i = 0; i < static_cast<int>(ids.size()); ++i) {
        if (ids[i] != i + 1) {
            if (error) {
                *error = "could not create a view";
            }
            clear_panes();
            return false;
        }
    }
    tree_ = t;
    relayout();

    if (!ids.empty()) {
        activate_pane(tree_.panes().front());
    }

    return true;
}

void Desktop::relayout()
{
    std::vector<Split_Tree::Placement> places;
    tree_.layout({.x = x(), .y = y(), .w = w(), .h = h()}, pane_min(), places, &dividers_);
    for (const auto &val: panes_ | std::views::values) {
        val->hide();
    }

    if (zoomed_ && active_pane()) {
        dividers_.clear();
        active_pane()->resize(x(), y(), w(), h());
        active_pane()->show();
        active_pane()->zoomed(true);
    }
    else {
        for (const auto &[pane_, rect_] : places) {
            if (Pane *p = pane(pane_)) {
                p->resize(rect_.x, rect_.y, rect_.w, rect_.h);
                p->zoomed(false);
                p->show();
            }
        }
    }
    redraw();
    if (on_relayout) {
        on_relayout();
    }
}

void Desktop::set_cursor(const Fl_Cursor c)
{
    if (c == cursor_) {
        return;
    }
    cursor_ = c;
    if (Fl_Window *win = window()) {
        win->cursor(c);
    }
}

void Desktop::notify_changed() const
{
    if (on_change) {
        on_change();
    }
}

void Desktop::resize(const int nx, const int ny, const int nw, const int nh)
{
    Fl_Group::resize(nx, ny, nw, nh);
    relayout();
}

const Split_Tree::Divider *Desktop::divider_at(const int ex, const int ey) const
{
    // Inner splits come later in the list and are smaller: prefer them.
    for (const auto & divider : std::views::reverse(dividers_)) {
        if (divider.grip.contains(ex, ey)) {
            return &divider;
        }
    }
    return nullptr;
}

int Desktop::handle(const int event)
{
    const int ex = Fl::event_x(), ey = Fl::event_y();
    switch (event) {
    case FL_MOVE:
    case FL_ENTER: {
        const Split_Tree::Divider *d = divider_at(ex, ey);
        if (d) {
            set_cursor(d->dir == Split_Dir::Columns ? FL_CURSOR_WE : FL_CURSOR_NS);
            return 1;
        }
        set_cursor(FL_CURSOR_DEFAULT);
        break;
    }
    case FL_LEAVE:
        set_cursor(FL_CURSOR_DEFAULT);
        break;
    case FL_PUSH:
        if (const Split_Tree::Divider *d = divider_at(ex, ey)) {
            dragging_ = static_cast<int>(d - dividers_.data());
            return 1;
        }
        // Clicking a pane makes it active, then the click goes on to the view.
        for (auto &[fst_, snd_] : panes_) {
            if (const Pane *p = snd_; p->visible()
                && Fl::event_inside(p) && fst_ != active_) {
                activate_pane(fst_);
                break;
            }
        }
        break;
    case FL_DRAG:
        if (dragging_ >= 0) {
            const Split_Tree::Divider d = dividers_[dragging_];
            const bool cols = d.dir == Split_Dir::Columns;
            const double size = cols ? d.area.w : d.area.h;
            const double off = cols ? ex - d.area.x : ey - d.area.y;
            if (size > 0) {
                tree_.set_ratio(d.split, off / size);
            }
            relayout();
            // relayout() rebuilt the list; the split keeps its pre-order index.
            // The layout may have stopped the divider at a pane's minimum size:
            // keep the ratio where it really is, so it does not jump later.
            for (size_t i = 0; i < dividers_.size(); ++i) {
                if (dividers_[i].split == d.split) {
                    dragging_ = static_cast<int>(i);
                    const Split_Tree::Divider &now = dividers_[i];
                    const int at = cols ? now.grip.x + now.grip.w / 2 - now.area.x
                                        : now.grip.y + now.grip.h / 2 - now.area.y;
                    if (size > 0) {
                        tree_.set_ratio(d.split, at / size);
                    }
                }
            }
            return 1;
        }
        break;
    case FL_RELEASE:
        if (dragging_ >= 0) {
            dragging_ = -1;
            notify_changed();
            return 1;
        }
        break;
    default:
        break;
    }
    return Fl_Group::handle(event);
}

void Desktop::draw()
{
    if (damage() & ~FL_DAMAGE_CHILD) {
        color(fl(Role::Desktop));
        draw_box();
    }
    draw_children();
}

} // namespace FLTKRetro
