// SPDX-License-Identifier: AGPL-3.0-only
// Copyright (C) 2026 Kerem Kilic (Ellic Studio)
// The Set Overview (shell/set_overview.h).
#include "melodee/shell/set_overview.h"
#include "melodee/engine/engine_host.h"
#include "melodee/shell/context.h"
#include <algorithm>

namespace melodee {

namespace {
ProjectStore::View view_of(const Context& c) {
    ProjectStore::View v;
    if (c.store) c.store->view(v);
    return v;
}
int picked(const Context& c) { return c.ui.overview_pick; }
unsigned page_first(const Context& c) { return unsigned(c.ui.overview_page) * overview_pads; }
std::string folder_of(const std::string& relative, const std::string& name) { return relative.empty() ? name : relative + "/" + name; }
} // namespace

const ProjectEntry* overview_entry(const ProjectStore::View& v, int pad) {
    if (pad < 0) return nullptr;
    for (const auto& e : v.entries) if (e.pad == pad) return &e;
    return nullptr;
}

void overview_open(Context& c) {
    if (c.store) c.store->list(c.project_folder);
    const auto v = view_of(c);
    c.ui.overview_asks = -1;
    c.ui.overview_pick = -1;
    for (const auto& e : v.entries)
        if (e.kind == ProjectEntry::Kind::Project && e.path == c.project_path) c.ui.overview_pick = int16_t(e.pad);
    if (c.ui.overview_pick >= 0) c.ui.overview_page = uint16_t(unsigned(c.ui.overview_pick) / overview_pads);
    if (c.ui.page != PageId::Overview) c.open(PageId::Overview);
}

void overview_pick(Context& c, unsigned pad) {
    c.ui.overview_pick = int16_t(page_first(c) + pad % overview_pads);
    c.ui.overview_asks = -1;
    c.ui.overview_play = false;
    const auto v = view_of(c);
    const auto* e = overview_entry(v, c.ui.overview_pick);
    c.notice(e ? e->name : "Empty: Back makes a project here");
}

void overview_wheel(Context& c, int delta) {
    const auto v = view_of(c);
    std::vector<int> pads;
    for (const auto& e : v.entries) if (e.pad >= 0) pads.push_back(e.pad);
    if (pads.empty()) return;
    std::sort(pads.begin(), pads.end());
    const int at = picked(c);
    int next = -1;
    if (delta > 0) { for (int p : pads) if (p > at) { next = p; break; } }
    else for (auto p = pads.rbegin(); p != pads.rend(); ++p) if (*p < at || at < 0) { next = *p; break; }
    if (next < 0) next = delta > 0 ? pads.back() : pads.front();
    c.ui.overview_pick = int16_t(next);
    c.ui.overview_page = uint16_t(unsigned(next) / overview_pads);
    c.ui.overview_asks = -1;
    if (const auto* e = overview_entry(v, next)) c.notice(e->name);
}

void overview_page_step(Context& c, int way) {
    const auto v = view_of(c);
    int last = 0;
    for (const auto& e : v.entries) last = std::max(last, e.pad);
    const int pages = last / int(overview_pads) + 2; // a page past the last for new ones
    c.ui.overview_page = uint16_t(std::clamp(int(c.ui.overview_page) + way, 0, pages - 1));
    c.ui.overview_asks = -1;
    c.notice("Pads " + std::to_string(page_first(c) + 1) + "-" + std::to_string(page_first(c) + overview_pads));
}

void overview_enter(Context& c) {
    const auto v = view_of(c);
    const auto* e = overview_entry(v, picked(c));
    c.ui.overview_asks = -1;
    if (e && e->kind == ProjectEntry::Kind::Folder) { // in, as the Project list goes in
        c.project_folder = folder_of(v.folder, e->name);
        c.ui.overview_page = 0;
        overview_open(c);
        return;
    }
    if (e) {
        if (e->path != c.project_path && c.store) { if (e->mpc()) c.notice("Opening " + e->name); c.store->load(e->path); }
        c.open(PageId::Stage);
        return;
    }
    if (picked(c) < 0) { c.open(PageId::Stage); return; } // nothing picked: Back, as from any page
    const int16_t pad = c.ui.overview_pick; // an empty pad: a new project, on that pad from its first save
    c.start_new_project();
    c.ui.overview_new = pad;
    c.open(PageId::Stage);
}

void overview_options(Context& c) {
    const auto v = view_of(c);
    const auto* e = overview_entry(v, picked(c));
    if (!e) { c.notice("An empty pad: Back makes a project here"); return; }
    if (e->kind == ProjectEntry::Kind::Folder) { overview_enter(c); return; }
    unsigned index = 0;
    while (index < v.entries.size() && &v.entries[index] != e) ++index;
    c.open(PageId::Project);
    c.ui.project_sort = 0; // the store's own order: the rows as the sheet counts them
    c.ui.project_list = true;
    c.ui.project_cursor = uint16_t(1 + index); // row 0 is SD card access
    c.ui.sheet_open = true;
    c.ui.sheet_row = 0;
    c.ui.delete_armed = false;
}

void overview_copy(Context& c, unsigned from, unsigned to) {
    const auto v = view_of(c);
    const int a = int(page_first(c) + from % overview_pads), b = int(page_first(c) + to % overview_pads);
    const auto* e = overview_entry(v, a);
    if (!e || e->kind != ProjectEntry::Kind::Project || !c.store) { c.notice("Copy: no project there"); return; }
    if (overview_entry(v, b)) { c.notice("Copy: that pad holds one"); return; }
    c.store->duplicate(e->path, b);
    c.store->list(c.project_folder);
    c.notice("Copied " + e->name);
}

void overview_delete(Context& c, unsigned pad) {
    const auto v = view_of(c);
    const int at = int(page_first(c) + pad % overview_pads);
    const auto* e = overview_entry(v, at);
    if (!e || e->kind != ProjectEntry::Kind::Project) { c.notice("Delete: no project there"); return; }
    if (c.ui.overview_asks != at) { c.ui.overview_asks = int16_t(at); c.notice("Delete " + e->name + "? Again"); return; }
    if (!c.store) return;
    c.store->remove(e->path);
    if (e->path == c.project_path) c.project_path.clear(); // still open, but no longer on the card
    c.ui.overview_asks = -1;
    c.store->list(c.project_folder);
    c.notice("Deleted " + e->name);
}

void overview_confirm(Context& c) {
    if (c.ui.overview_asks < 0) { overview_options(c); return; }
    const int at = c.ui.overview_asks;
    c.ui.overview_page = uint16_t(unsigned(at) / overview_pads);
    overview_delete(c, unsigned(at) % overview_pads);
}

void overview_volume(Context& c, int delta) {
    for (unsigned t = 0; t < track_count; ++t) {
        auto& track = c.project.tracks[t];
        if (!track.used()) continue;
        track.mix.level = uint8_t(std::clamp(int(track.mix.level) + delta, 0, 127));
        c.send(Command {Command::Type::Level, uint8_t(t), 0, 0, int16_t(track.mix.level)});
    }
    c.dirty = true;
}

void overview_preview(Context& c) {
    const auto v = view_of(c);
    const auto* e = overview_entry(v, picked(c));
    if (!e || e->kind != ProjectEntry::Kind::Project || e->path == c.project_path || !c.store) { // the open one: Play, Stop
        if (c.host.playing()) c.stop(); else c.play();
        return;
    }
    c.store->load(e->path);
    c.ui.overview_play = true;
}

void overview_tick(Context& c) {
    if (!c.ui.overview_play || c.ui.loading) return;
    const auto v = view_of(c);
    const auto* e = overview_entry(v, picked(c));
    if (!e || e->path != c.project_path) return; // still on its way
    c.ui.overview_play = false;
    if (!c.host.playing()) c.play();
}

} // namespace melodee
