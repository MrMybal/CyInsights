#include "cyui/modules/Hierarchy.h"
#include "ModuleInternal.h"
#include <unordered_map>
namespace cyui {
namespace {
// Items matching the query, not counting their ancestors. Empty without a query.
std::vector<char> matchingItems(ArrayView<HierarchyItem> items, const std::string &query) {
    std::vector<char> result;
    if (query.empty())
        return result;
    result.reserve(items.count);
    for (std::size_t i = 0; i < items.count; ++i)
        result.push_back(detail::matchesPair(items[i].label, items[i].kind, query));
    return result;
}
std::vector<HierarchyRow> buildRows(ArrayView<HierarchyItem> items, std::vector<char> matching,
                                    const std::unordered_set<ItemId> &collapsed) {
    constexpr auto none = std::size_t(-1);
    const bool filtered = !matching.empty();
    std::unordered_map<ItemId, std::size_t> index;
    index.reserve(items.count);
    for (std::size_t i = 0; i < items.count; ++i)
        if (items[i].id)
            index.emplace(items[i].id, i);
    // Children are linked lists in item order: parent -> first child -> next sibling.
    std::vector<std::size_t> parent(items.count, none), child(items.count, none), sibling(items.count, none);
    std::size_t root = none;
    const auto unique = [&](std::size_t i) { return items[i].id && index.find(items[i].id)->second == i; };
    for (auto i = items.count; i-- > 0;) {
        if (!unique(i))
            continue;
        const auto found = index.find(items[i].parent);
        if (found != index.end())
            parent[i] = found->second;
        auto &first = found != index.end() ? child[found->second] : root;
        sibling[i] = first;
        first = i;
    }
    // A match reveals its ancestors. An ancestor already revealed has revealed its own.
    if (filtered) {
        const auto direct = matching;
        matching.assign(items.count, 0);
        for (std::size_t i = 0; i < items.count; ++i)
            if (direct[i] && items[i].id)
                for (auto at = index.find(items[i].id)->second; at != none && !matching[at]; at = parent[at])
                    matching[at] = 1;
    }
    std::vector<HierarchyRow> result;
    std::vector<char> seen(items.count);
    std::vector<std::pair<std::size_t, int>> stack;
    const auto walk = [&](std::size_t start) {
        stack.push_back({start, 0});
        while (!stack.empty()) {
            const auto [i, depth] = stack.back();
            stack.pop_back();
            if (seen[i])
                continue;
            seen[i] = 1;
            if (filtered && !matching[i])
                continue;
            const bool has = child[i] != none;
            result.push_back({i, depth, has});
            if (has && (filtered || !collapsed.count(items[i].id))) {
                const auto first = std::ptrdiff_t(stack.size());
                for (auto next = child[i]; next != none; next = sibling[next])
                    stack.push_back({next, depth + 1});
                std::reverse(stack.begin() + first, stack.end());
            }
        }
    };
    for (auto i = root; i != none; i = sibling[i])
        walk(i);
    // Reach cycles without resurrecting descendants of deliberately collapsed roots.
    enum : char { unknown, rooted, cyclic, visiting };
    std::vector<char> kind(items.count, unknown);
    std::vector<std::size_t> path;
    for (std::size_t i = 0; i < items.count; ++i) {
        if (seen[i] || !unique(i))
            continue;
        path.clear();
        auto at = i;
        for (; at != none && kind[at] == unknown; at = parent[at]) {
            kind[at] = visiting;
            path.push_back(at);
        }
        const char found = at == none || kind[at] == rooted ? rooted : cyclic;
        for (auto item : path)
            kind[item] = found;
        if (kind[i] == cyclic)
            walk(i);
    }
    return result;
}
// Building the rows of a large tree is slow; comparing its structure with the previous frame is not.
const std::vector<HierarchyRow> &cachedRows(ArrayView<HierarchyItem> items, HierarchyState &state) {
    auto &cache = state.cache;
    auto matches = matchingItems(items, detail::folded(state.query));
    bool same =
        cache.links.size() == items.count && cache.matches == matches && cache.collapsed == state.collapsed;
    for (std::size_t i = 0; same && i < items.count; ++i)
        same = cache.links[i].first == items[i].id && cache.links[i].second == items[i].parent;
    if (same)
        return cache.rows;
    cache.links.clear();
    for (std::size_t i = 0; i < items.count; ++i)
        cache.links.push_back({items[i].id, items[i].parent});
    cache.rows = buildRows(items, matches, state.collapsed);
    cache.matches = std::move(matches);
    cache.collapsed = state.collapsed;
    return cache.rows;
}
void selectRows(HierarchyState &state, ArrayView<HierarchyItem> items, const std::vector<HierarchyRow> &rows,
                std::size_t from, std::size_t to, bool additive) {
    if (!additive)
        state.selection.clear();
    const std::unordered_set<ItemId> kept(state.selection.begin(), state.selection.end());
    for (auto n = std::min(from, to); n <= std::max(from, to); ++n)
        if (!kept.count(items[rows[n].index].id))
            state.selection.push_back(items[rows[n].index].id);
}
// Moving an item moves its subtree: selected descendants stay attached to their selected ancestor.
std::vector<ItemId> topLevel(ArrayView<HierarchyItem> items, ArrayView<ItemId> ids) {
    const std::unordered_set<ItemId> moved(ids.data, ids.data + ids.count);
    std::unordered_map<ItemId, ItemId> parents;
    parents.reserve(items.count);
    for (std::size_t i = 0; i < items.count; ++i)
        parents.emplace(items[i].id, items[i].parent);
    std::vector<ItemId> result;
    for (std::size_t i = 0; i < ids.count; ++i) {
        std::unordered_set<ItemId> seen{ids[i]};
        auto at = parents.find(ids[i]);
        while (at != parents.end() && at->second && !moved.count(at->second) &&
               seen.insert(at->second).second)
            at = parents.find(at->second);
        if (at == parents.end() || !at->second || !moved.count(at->second))
            result.push_back(ids[i]);
    }
    return result;
}
} // namespace
std::vector<HierarchyRow> hierarchyRows(ArrayView<HierarchyItem> items, const HierarchyState &state) {
    return buildRows(items, matchingItems(items, detail::folded(state.query)), state.collapsed);
}
bool canReparentHierarchy(ArrayView<HierarchyItem> items, ArrayView<ItemId> moved, ItemId parent) {
    if (!moved.count)
        return false;
    std::unordered_map<ItemId, const HierarchyItem *> index;
    for (std::size_t i = 0; i < items.count; ++i)
        if (items[i].id && !index.emplace(items[i].id, &items[i]).second)
            return false;
    if (parent && !index.count(parent))
        return false;
    if (parent && index[parent]->locked)
        return false;
    std::unordered_set<ItemId> selected;
    for (std::size_t i = 0; i < moved.count; ++i) {
        auto p = index.find(moved[i]);
        if (p == index.end() || p->second->locked)
            return false;
        selected.insert(moved[i]);
    }
    std::unordered_set<ItemId> seen;
    while (parent) {
        if (selected.count(parent) || !seen.insert(parent).second)
            return false;
        auto p = index.find(parent);
        if (p == index.end())
            break;
        parent = p->second->parent;
    }
    return true;
}
void navigateHierarchy(ArrayView<HierarchyItem> items, HierarchyState &s, HierarchyNavigation key,
                       bool extend, bool additive, std::size_t page) {
    const auto &rows = cachedRows(items, s);
    if (rows.empty()) {
        s.focused = 0;
        return;
    }
    if (key == HierarchyNavigation::selectAll) {
        s.selection.clear();
        for (const auto &row : rows)
            s.selection.push_back(items[row.index].id);
        s.focused = s.selection.front();
        s.anchor = s.focused;
        s.scrollToFocus = true;
        return;
    }
    const auto previous = s.focused ? s.focused : (s.selection.empty() ? 0 : s.selection.back());
    auto found = std::find_if(rows.begin(), rows.end(),
                              [&](const auto &row) { return items[row.index].id == previous; });
    std::size_t at = found == rows.end() ? 0 : std::size_t(found - rows.begin());
    const auto old = at;
    const auto id = items[rows[at].index].id;
    if (key == HierarchyNavigation::toggle) {
        selectItem(s.selection, id, true);
        s.focused = id;
        s.anchor = id;
        return;
    }
    if (key == HierarchyNavigation::up)
        at = at ? at - 1 : 0;
    else if (key == HierarchyNavigation::down)
        at = found == rows.end() ? 0 : std::min(at + 1, rows.size() - 1);
    else if (key == HierarchyNavigation::home)
        at = 0;
    else if (key == HierarchyNavigation::end)
        at = rows.size() - 1;
    else if (key == HierarchyNavigation::pageUp)
        at = at > page ? at - page : 0;
    else if (key == HierarchyNavigation::pageDown)
        at = std::min(at + page, rows.size() - 1);
    else if (key == HierarchyNavigation::right) {
        if (rows[at].children && s.collapsed.erase(id)) {
            s.focused = id;
            s.scrollToFocus = true;
            return;
        }
        if (at + 1 < rows.size() && rows[at + 1].depth > rows[at].depth)
            ++at;
    } else if (key == HierarchyNavigation::left) {
        if (rows[at].children && !s.collapsed.count(id) && s.query.empty()) {
            s.collapsed.insert(id);
            s.focused = id;
            return;
        }
        while (at && rows[at - 1].depth >= rows[old].depth)
            --at;
        if (at)
            --at;
        else
            at = old;
    }
    s.focused = items[rows[at].index].id;
    s.scrollToFocus = true;
    if (extend) {
        if (!s.anchor)
            s.anchor = items[rows[old].index].id;
        auto anchor = std::find_if(rows.begin(), rows.end(),
                                   [&](const auto &row) { return items[row.index].id == s.anchor; });
        const auto from = anchor == rows.end() ? old : std::size_t(anchor - rows.begin());
        selectRows(s, items, rows, from, at, additive);
    } else if (!additive) {
        s.selection = {s.focused};
        s.anchor = s.focused;
    }
}
std::vector<HierarchyRequest> hierarchy(const char *id, HierarchyState &s, ArrayView<HierarchyItem> items,
                                        ImVec2 size, const HierarchyOptions &o) {
    ScopedID scope(id);
    std::vector<HierarchyRequest> result;
    ImGui::SetNextItemWidth(-1);
    detail::inputText("##search", s.query);
    if (size.y > 0)
        size.y = std::max(dp(1), size.y - ImGui::GetFrameHeightWithSpacing());
    // The tree handles its own keys: ImGui must not move its focus or press buttons with them too.
    ImGui::BeginChild("##tree", size, ImGuiChildFlags_Borders, ImGuiWindowFlags_NoNavInputs);
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && !ImGui::GetIO().WantTextInput &&
        !s.renaming) {
        const std::pair<ImGuiKey, HierarchyNavigation> keys[]{
            {ImGuiKey_UpArrow, HierarchyNavigation::up},
            {ImGuiKey_DownArrow, HierarchyNavigation::down},
            {ImGuiKey_LeftArrow, HierarchyNavigation::left},
            {ImGuiKey_RightArrow, HierarchyNavigation::right},
            {ImGuiKey_Home, HierarchyNavigation::home},
            {ImGuiKey_End, HierarchyNavigation::end},
            {ImGuiKey_PageUp, HierarchyNavigation::pageUp},
            {ImGuiKey_PageDown, HierarchyNavigation::pageDown},
            {ImGuiKey_Space, HierarchyNavigation::toggle}};
        for (const auto &key : keys)
            if (ImGui::IsKeyPressed(key.first))
                navigateHierarchy(items, s, key.second, ImGui::GetIO().KeyShift, ImGui::GetIO().KeyCtrl,
                                  std::size_t(std::max(1.f, ImGui::GetContentRegionAvail().y /
                                                                ImGui::GetFrameHeightWithSpacing())));
        if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A))
            navigateHierarchy(items, s, HierarchyNavigation::selectAll);
    }
    const auto &rows = cachedRows(items, s);
    const float height = ImGui::GetFrameHeightWithSpacing();
    ImGuiListClipper clip;
    clip.Begin(int(rows.size()), height);
    if (s.scrollToFocus || s.renaming) {
        bool renaming = false;
        for (std::size_t n = 0; n < rows.size(); ++n) {
            const auto item = items[rows[n].index].id;
            renaming |= item == s.renaming;
            if ((s.scrollToFocus && item == s.focused) || item == s.renaming)
                clip.IncludeItemByIndex(int(n));
        }
        if (!renaming)
            s.renaming = 0; // filtered out, collapsed or removed
    }
    auto request = [&](HierarchyAction action, const std::vector<ItemId> &ids) {
        HierarchyRequest r;
        r.action = action;
        r.ids = ids;
        result.push_back(std::move(r));
    };
    auto drop = [&](ItemId parent, ItemId before) {
        if (auto payload = ImGui::AcceptDragDropPayload("CYUI_HIERARCHY")) {
            if (payload->DataSize <= 0 || payload->DataSize % sizeof(ItemId))
                return;
            auto ids = topLevel(items, {static_cast<const ItemId *>(payload->Data),
                                        std::size_t(payload->DataSize) / sizeof(ItemId)});
            if (!selected(ids, before) && canReparentHierarchy(items, ids, parent) &&
                (!o.canReparent || o.canReparent(ids, parent))) {
                HierarchyRequest r;
                r.action = HierarchyAction::reparent;
                r.ids = std::move(ids);
                r.parent = parent;
                r.before = before;
                result.push_back(std::move(r));
            }
        }
    };
    while (clip.Step())
        for (int n = clip.DisplayStart; n < clip.DisplayEnd; ++n) {
            const auto &row = rows[std::size_t(n)];
            const auto &item = items[row.index];
            ItemScope key(item.id);
            if (row.depth)
                ImGui::Indent(dp(16) * float(row.depth));
            if (row.children) {
                if (ghostButton(s.collapsed.count(item.id) ? ">" : "v")) {
                    if (!s.collapsed.erase(item.id))
                        s.collapsed.insert(item.id);
                }
            } else
                ImGui::Dummy({ImGui::GetFrameHeight(), ImGui::GetFrameHeight()});
            ImGui::SameLine();
            const float reserved = dp((o.visibility ? 30.f : 0.f) + (o.locking ? 30.f : 0.f));
            if (s.renaming == item.id) {
                if (s.renameFocus) {
                    ImGui::SetKeyboardFocusHere();
                    s.renameFocus = false;
                }
                ImGui::SetNextItemWidth(std::max(dp(40), ImGui::GetContentRegionAvail().x - reserved));
                const bool entered =
                    detail::inputText("##rename", s.renameText, ImGuiInputTextFlags_EnterReturnsTrue);
                const bool left = ImGui::IsItemDeactivated(), escaped = ImGui::IsKeyPressed(ImGuiKey_Escape);
                // Leaving the field keeps a changed name, as Enter does.
                if ((entered || (left && !escaped && s.renameText != item.label)) && !o.readOnly &&
                    !item.locked && !s.renameText.empty()) {
                    request(HierarchyAction::rename, {item.id});
                    result.back().text = s.renameText;
                }
                if (entered || left || escaped || o.readOnly)
                    s.renaming = 0;
            } else {
                // Centre the label instead of following the button before it: every row keeps the height
                // that the clipper expects.
                ImGui::GetCurrentWindow()->DC.CurrLineTextBaseOffset = 0;
                ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0, .5f));
                const bool pressed =
                    ImGui::Selectable(item.label.c_str(), selected(s.selection, item.id), 0,
                                      {std::max(dp(40), ImGui::GetContentRegionAvail().x - reserved),
                                       ImGui::GetFrameHeight()});
                ImGui::PopStyleVar();
                if (pressed) {
                    const auto &io = ImGui::GetIO();
                    if (io.KeyShift && s.anchor) {
                        auto anchor = std::find_if(rows.begin(), rows.end(), [&](const auto &r) {
                            return items[r.index].id == s.anchor;
                        });
                        if (anchor != rows.end())
                            selectRows(s, items, rows, std::size_t(anchor - rows.begin()), std::size_t(n),
                                       io.KeyCtrl);
                    } else {
                        selectItem(s.selection, item.id, io.KeyCtrl);
                        s.anchor = item.id;
                    }
                    s.focused = item.id;
                }
                if (s.scrollToFocus && s.focused == item.id) {
                    ImGui::SetScrollHereY();
                    s.scrollToFocus = false;
                }
                if (!o.readOnly && !item.locked && ImGui::BeginDragDropSource()) {
                    auto ids = selected(s.selection, item.id) ? s.selection : std::vector<ItemId>{item.id};
                    ImGui::SetDragDropPayload("CYUI_HIERARCHY", ids.data(), ids.size() * sizeof(ItemId));
                    ImGui::TextUnformatted(item.label.c_str());
                    ImGui::EndDragDropSource();
                }
                if (!o.readOnly && ImGui::BeginDragDropTarget()) {
                    drop(ImGui::GetIO().KeyShift ? item.parent : item.id,
                         ImGui::GetIO().KeyShift ? item.id : 0);
                    ImGui::EndDragDropTarget();
                }
                if (ImGui::BeginPopupContextItem()) {
                    const auto ids =
                        selected(s.selection, item.id) ? s.selection : std::vector<ItemId>{item.id};
                    if (ImGui::MenuItem(trLabel("Rename").c_str(), "F2", false,
                                        !o.readOnly && !item.locked)) {
                        s.renaming = item.id;
                        s.renameText = item.label;
                        s.renameFocus = true;
                    }
                    if (ImGui::MenuItem(trLabel("Duplicate").c_str(), nullptr, false,
                                        !o.readOnly && !item.locked))
                        request(HierarchyAction::duplicate, ids);
                    if (ImGui::MenuItem(trLabel("Remove").c_str(), "Delete", false,
                                        !o.readOnly && !item.locked))
                        request(HierarchyAction::remove, ids);
                    ImGui::EndPopup();
                }
            }
            if (o.visibility) {
                ImGui::SameLine();
                ScopedDisabled disabled(o.readOnly || item.locked);
                if (ghostButton(item.visible ? "V" : "-")) {
                    request(HierarchyAction::visibility, {item.id});
                    result.back().value = !item.visible;
                }
            }
            if (o.locking) {
                ImGui::SameLine();
                ScopedDisabled disabled(o.readOnly);
                if (ghostButton(item.locked ? "L" : "-")) {
                    request(HierarchyAction::locking, {item.id});
                    result.back().value = !item.locked;
                }
            }
            if (row.depth)
                ImGui::Unindent(dp(16) * float(row.depth));
        }
    if (!o.readOnly) {
        ImGui::Selectable(trLabel("Drop here to move to root").c_str());
        if (ImGui::BeginDragDropTarget()) {
            drop(0, 0);
            ImGui::EndDragDropTarget();
        }
    }
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && !ImGui::GetIO().WantTextInput &&
        !o.readOnly) {
        if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
            std::unordered_set<ItemId> unlocked;
            for (std::size_t i = 0; i < items.count; ++i)
                if (!items[i].locked)
                    unlocked.insert(items[i].id);
            std::vector<ItemId> ids;
            for (auto key : s.selection)
                if (unlocked.count(key))
                    ids.push_back(key);
            if (!ids.empty())
                request(HierarchyAction::remove, ids);
        }
        if ((ImGui::IsKeyPressed(ImGuiKey_F2) || ImGui::IsKeyPressed(ImGuiKey_Enter)) &&
            s.selection.size() == 1)
            for (std::size_t i = 0; i < items.count; ++i)
                if (items[i].id == s.selection[0] && !items[i].locked) {
                    s.renaming = items[i].id;
                    s.renameText = items[i].label;
                    s.renameFocus = true;
                }
    }
    ImGui::EndChild();
    return result;
}
} // namespace cyui
