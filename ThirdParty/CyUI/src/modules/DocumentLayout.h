#pragma once
#include "ModuleInternal.h"
#include "cyui/modules/DocumentViews.h"
#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>

namespace cyui {
namespace {
bool hitDocument(Rect r, ImVec2 p) {
    return p.x >= r.min.x && p.y >= r.min.y && p.x < r.max.x && p.y < r.max.y;
}
std::size_t nextDocumentChar(const std::string &s, std::size_t at) {
    if (at < s.size())
        ++at;
    while (at < s.size() && (static_cast<unsigned char>(s[at]) & 0xc0) == 0x80)
        ++at;
    return at;
}
// Whether [first, last) already sits between these delimiters. A "*" may be half of a "**": it is
// emphasis of its own only when their number is odd.
inline bool delimited(const std::string &s, std::size_t first, std::size_t last, const std::string &open,
                      const std::string &close) {
    if (first < open.size() || s.compare(first - open.size(), open.size(), open) != 0 ||
        s.compare(last, close.size(), close) != 0)
        return false;
    std::size_t before = 0, after = 0;
    while (before < first && s[first - before - 1] == '*')
        ++before;
    while (last + after < s.size() && s[last + after] == '*')
        ++after;
    return open != "*" || (before % 2 && after % 2);
}
// What the height of a block depends on, besides the layout.
inline std::uint64_t blockKey(const DocumentBlock &b) {
    const std::hash<std::string_view> hash;
    std::uint64_t key = b.kind == DocumentBlockKind::code ? hash(b.text) : 0;
    const auto add = [&](std::uint64_t value) {
        key = (key ^ value) * 1099511628211ull;
        key ^= key >> 29;
    };
    for (const auto value : {int(b.kind), b.level, b.indent, b.quoteDepth, int(b.number), int(b.task)})
        add(std::uint64_t(value));
    for (const auto &r : b.inlines) {
        add(std::uint64_t(r.kind) << 32 | r.style);
        add(hash(r.text));
    }
    return key;
}
// Forgets the heights that another layout or an edit made wrong.
inline void updateLayout(DocumentLayoutCache &known, const Document &doc, bool breaks) {
    const std::array<float, 6> layout{ImGui::GetContentRegionAvail().x,
                                      ImGui::GetFontSize(),
                                      ImGui::GetFrameHeight(),
                                      ImGui::GetStyle().ItemSpacing.y,
                                      dp(1),
                                      breaks ? 1.f : 0.f};
    const std::array<const ImFont *, 3> fonts{ImGui::GetFont(), boldFont(), monoFont()};
    const bool same = known.layout == layout && known.fonts == fonts;
    if (same && known.revision == doc.revision())
        return;
    const auto &blocks = doc.blocks();
    std::vector<float> heights(blocks.size(), -1.f);
    if (known.revision != doc.revision()) {
        std::vector<std::uint64_t> keys(blocks.size());
        known.interactive = false;
        for (std::size_t n = 0; n < blocks.size(); ++n) {
            const auto &b = blocks[n];
            keys[n] = blockKey(b);
            known.interactive = known.interactive || b.task || b.kind == DocumentBlockKind::code ||
                                std::any_of(b.inlines.begin(), b.inlines.end(), [](const auto &r) {
                                    return !r.target.empty() || (r.style & documentSpoiler);
                                });
        }
        if (same) {
            // The blocks before and after the edit are the same as they were.
            const auto count = blocks.size(), before = known.keys.size(), shared = std::min(count, before);
            std::size_t head = 0;
            for (; head < shared && keys[head] == known.keys[head]; ++head)
                heights[head] = known.heights[head];
            for (std::size_t n = 1; n <= shared - head && keys[count - n] == known.keys[before - n]; ++n)
                heights[count - n] = known.heights[before - n];
        }
        known.keys = std::move(keys);
        known.revision = doc.revision();
    }
    known.heights = std::move(heights);
    known.layout = layout;
    known.fonts = fonts;
}
// Whether a block at `top` with this height can be left out: far enough from what is on screen.
inline bool outOfView(float top, float height) {
    const auto &clip = ImGui::GetCurrentWindow()->ClipRect;
    return height >= 0 && (top > clip.Max.y + dp(8) || top + height < clip.Min.y - dp(8));
}
struct DocumentRenderer {
    DocumentState &s;
    const Document &doc;
    const DocumentOptions &o;
    DocumentResult result;
    bool hovered() const { return ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows); }
    void media(const DocumentInline &r) {
        const auto *services = o.services;
        const auto kind = documentMediaKind(r.target);
        if (kind == DocumentMediaKind::image) {
            const auto image = services && services->image ? services->image(r.target) : ImageData{};
            if (!image.texture || image.width <= 0 || image.height <= 0) {
                callout(Tone::info, tr("Image unavailable").c_str());
                textDim("%s", r.text.empty() ? r.target.c_str() : r.text.c_str());
                return;
            }
            const ItemId imageId = ImGui::GetID(r.target.c_str());
            float w = std::min(ImGui::GetContentRegionAvail().x, s.resizingImage == imageId ? s.resizingWidth
                                                                 : r.width > 0              ? dp(r.width)
                                                                               : float(image.width)),
                  h = w * float(image.height) / float(image.width);
            const float limit = r.height > 0 ? dp(r.height) : dp(o.imageHeight);
            if (h > limit) {
                w *= limit / h;
                h = limit;
            }
            w = std::max(dp(1), w);
            h = std::max(dp(1), h);
            const auto p = ImGui::GetCursorScreenPos();
            const bool activated = ImGui::InvisibleButton("##image", {w, h}, ImGuiButtonFlags_EnableNav);
            ImGui::GetWindowDrawList()->AddImage(image.texture, p, {p.x + w, p.y + h}, image.uvMin,
                                                 image.uvMax);
            if (o.imageZoom && activated) {
                s.enlargedImage = r.target;
                s.enlargedCaption = r.text;
                s.imageView = {};
            }
            if (ImGui::IsItemHovered())
                ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            if (o.resizeImages) {
                const auto cursor = ImGui::GetCursorScreenPos();
                ImGui::SetCursorScreenPos({p.x + w - dp(24), p.y + h});
                ImGui::InvisibleButton("##resizeImage", dp(24, 8));
                const auto grip = ImGui::GetItemRectMin();
                ImGui::GetWindowDrawList()->AddLine({grip.x + dp(8), grip.y + dp(3)},
                                                    {grip.x + dp(22), grip.y + dp(3)}, palette().textFaint,
                                                    dp(2));
                if (ImGui::IsItemActivated()) {
                    s.resizingImage = imageId;
                    s.resizingWidth = w;
                }
                if (ImGui::IsItemActive()) {
                    s.resizingWidth = std::clamp(s.resizingWidth + ImGui::GetIO().MouseDelta.x, dp(24),
                                                 std::max(dp(24), ImGui::GetWindowWidth() - dp(32)));
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
                }
                if (s.resizingImage == imageId &&
                    (ImGui::IsKeyPressed(ImGuiKey_Escape) || detail::pointerLost()))
                    s.resizingImage = 0;
                if (s.resizingImage == imageId && !ImGui::IsMouseDown(0)) {
                    if (detail::pointerDragged()) {
                        result.resizedImage = r.target;
                        result.resizedWidth = s.resizingWidth / dp(1);
                    }
                    s.resizingImage = 0;
                }
                // The caption goes below the grip. An item, not the cursor alone, extends the parent.
                const float bottom = p.y + h, next = std::max(cursor.y, bottom + dp(10));
                ImGui::SetCursorScreenPos({cursor.x, bottom});
                ImGui::Dummy({0, std::max(0.f, next - bottom - ImGui::GetStyle().ItemSpacing.y)});
            }
            if (!r.text.empty())
                textDim("%s", r.text.c_str());
            return;
        }
        const ItemId id = ImGui::GetID(r.target.c_str());
        if (s.activeEmbeds.count(id) && services && services->embed) {
            if (ghostButton(trLabel("Close content").c_str()))
                s.activeEmbeds.erase(id);
            else if (services->embed({id, kind, r.target, r.text, r.width, r.height},
                                     {ImGui::GetContentRegionAvail().x, dp(o.embedHeight)}))
                return;
            else
                s.activeEmbeds.erase(id);
        }
        ImGui::BeginGroup();
        heading(r.text.empty() ? r.target.c_str() : r.text.c_str(), 3);
        textDim("%s", tr(kind == DocumentMediaKind::video ? "Video" : "Audio").c_str());
        textFaint("%s", r.target.c_str());
        if (ghostButton(trLabel("Open content").c_str())) {
            result.media = r.target;
            if (services && services->embed)
                s.activeEmbeds.insert(id);
        }
        ImGui::EndGroup();
    }
    void text(const std::vector<DocumentInline> &runs, float scale = 1, int align = 0) {
        auto origin = ImGui::GetCursorScreenPos();
        const float right = origin.x + std::max(dp(1), ImGui::GetContentRegionAvail().x);
        // Measured from the origin in whole pixels: the height must not depend on the scroll position.
        float x = origin.x, y = origin.y, below = 0;
        const float size = ImGui::GetFontSize() * scale, line = size + dp(4);
        bool any = false;
        const auto newLine = [&] {
            below += line;
            x = origin.x;
            y = origin.y + below;
        };
        auto *draw = ImGui::GetWindowDrawList();
        for (std::size_t n = 0; n < runs.size(); ++n) {
            const auto &r = runs[n];
            static const std::string space = " ";
            const auto &shownText = r.kind == DocumentInlineKind::softBreak && !o.breaks ? space : r.text;
            ScopedID rid{int(n)};
            if (r.kind == DocumentInlineKind::image) {
                if (any)
                    ImGui::Dummy({1, std::floor(below + line)});
                media(r);
                origin = ImGui::GetCursorScreenPos();
                x = origin.x;
                y = origin.y;
                below = 0;
                any = false;
                continue;
            }
            unsigned style = r.style;
            if (r.kind == DocumentInlineKind::code)
                style |= documentMono;
            if (r.kind == DocumentInlineKind::strong)
                style |= documentBold;
            if (r.kind == DocumentInlineKind::emphasis)
                style |= documentItalic;
            ImFont *font = style & (documentMono | documentKeyboard) ? monoFont()
                           : style & documentBold                    ? boldFont()
                                                                     : ImGui::GetFont();
            if (!font)
                font = ImGui::GetFont();
            const bool hidden = (style & documentSpoiler) && !s.spoilers.count(r.spoiler);
            if (r.spaced && x > origin.x)
                x += font->CalcTextSizeA(size, FLT_MAX, 0, " ").x;
            std::size_t at = 0, wordEnd = 0;
            while (at < shownText.size()) {
                if (shownText[at] == '\n') {
                    newLine();
                    ++at;
                    any = true;
                    continue;
                }
                const bool white = std::isspace(static_cast<unsigned char>(shownText[at])) != 0;
                if (at >= wordEnd) {
                    wordEnd = at;
                    while (wordEnd < shownText.size() && shownText[wordEnd] != '\n' &&
                           (std::isspace(static_cast<unsigned char>(shownText[wordEnd])) != 0) == white)
                        wordEnd = nextDocumentChar(shownText, wordEnd);
                }
                const char *remaining = nullptr;
                const float limit = std::nextafter(std::max(0.f, right - x), FLT_MAX);
                float width = font->CalcTextSizeA(size, limit, 0, shownText.data() + at,
                                                  shownText.data() + wordEnd, &remaining).x;
                auto end = std::size_t(remaining - shownText.data());
                if (end < wordEnd && x > origin.x) {
                    newLine();
                    if (white)
                        at = wordEnd;
                    continue;
                }
                if (end == at) { // Even a column narrower than one glyph must make UTF-8 progress.
                    end = nextDocumentChar(shownText, at);
                    width = font->CalcTextSizeA(size, FLT_MAX, 0, shownText.data() + at, shownText.data() + end).x;
                }
                float sx = x;
                if (runs.size() == 1 && at == 0 && end == shownText.size()) {
                    if (align == 2)
                        sx += (right - x - width) / 2;
                    else if (align == 3)
                        sx = right - width;
                }
                const Rect bounds{{sx, y}, {sx + width, y + line}};
                const bool hit = hovered() && hitDocument(bounds, ImGui::GetIO().MousePos);
                if (style & documentHighlight)
                    draw->AddRectFilled(bounds.min, {bounds.max.x, y + size + dp(2)},
                                        alpha(palette().warning, .25f), dp(2));
                if (style & (documentMono | documentKeyboard))
                    draw->AddRectFilled(bounds.min, {bounds.max.x, y + size + dp(2)}, palette().bg3, dp(2));
                if (hidden) {
                    draw->AddRectFilled(bounds.min, {bounds.max.x, y + size + dp(2)}, palette().bg3, dp(3));
                    if (hit) {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    }
                } else {
                    const auto color = !r.target.empty()      ? palette().accent
                                       : style & documentMono ? palette().codeString
                                                              : palette().text;
                    const int first = draw->VtxBuffer.Size;
                    draw->AddText(font, size, {sx, y}, color, shownText.data() + at, shownText.data() + end);
                    if (style & documentItalic)
                        for (int v = first; v < draw->VtxBuffer.Size; ++v)
                            draw->VtxBuffer[v].pos.x += (y + size - draw->VtxBuffer[v].pos.y) * .14f;
                    if (style & documentUnderline || !r.target.empty())
                        draw->AddLine({sx, y + size}, {sx + width, y + size}, color, dp(1));
                    if (style & documentStrike)
                        draw->AddLine({sx, y + size * .55f}, {sx + width, y + size * .55f}, color, dp(1));
                    s.hits.push_back({bounds, shownText.substr(at, end - at),
                                      r.sourceBegin + std::min(at, r.sourceEnd - r.sourceBegin),
                                      r.sourceBegin + std::min(end, r.sourceEnd - r.sourceBegin), font, size});
                }
                if ((hidden || !r.target.empty()) && !white) {
                    ScopedID wordId{int(at)};
                    const auto saved = ImGui::GetCursorScreenPos();
                    ImGui::SetCursorScreenPos(bounds.min);
                    const bool activate = ImGui::InvisibleButton(
                        "##documentAction", {std::max(dp(1), width), line}, ImGuiButtonFlags_EnableNav);
                    if (ImGui::IsItemHovered())
                        ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    const auto drag = ImGui::GetMouseDragDelta(0);
                    if (activate && drag.x * drag.x + drag.y * drag.y < dp(4) * dp(4)) {
                        if (hidden)
                            s.spoilers.insert(r.spoiler);
                        else if (r.target[0] == '#')
                            s.jumpTo = r.target.substr(1);
                        else
                            result.link = r.target;
                    }
                    ImGui::SetCursorScreenPos(saved);
                }
                x += width;
                at = end;
                any = true;
                if (at < wordEnd)
                    newLine();
            }
        }
        if (any)
            ImGui::Dummy({std::max(1.f, x - origin.x), std::floor(below + line)});
    }
    // Whether the height of a block only depends on its text and the layout. Media, link cards and
    // the columns of a table can change it at any time.
    bool steady(const DocumentBlock &b) const {
        const bool cards = o.linkPreviews && o.services && o.services->preview;
        return b.kind != DocumentBlockKind::table &&
               std::none_of(b.inlines.begin(), b.inlines.end(), [&](const auto &r) {
                   return r.kind == DocumentInlineKind::image || (cards && !r.target.empty());
               });
    }
    // The last block that starts at or before the source line of `offset`.
    std::size_t blockAt(std::size_t offset) const {
        const auto line = std::min(doc.markdown().find('\n', offset), doc.markdown().size());
        std::size_t found = 0;
        for (std::size_t n = 0; n < doc.blocks().size(); ++n)
            if (doc.blocks()[n].sourceBegin <= std::min(line, doc.blocks()[n].sourceEnd))
                found = n;
        return found;
    }
    void content() {
        s.codeViews.resize(doc.blocks().size());
        s.hits.clear();
        s.anchors.clear();
        auto sought = std::string::npos;
        if (s.scrolledSource != o.scrollToSource) {
            s.scrolledSource = o.scrollToSource;
            if (o.scrollToSource < doc.markdown().size())
                sought = blockAt(o.scrollToSource);
        }
        auto &known = s.layout;
        updateLayout(known, doc, o.breaks);
        // Drag selection and keyboard navigation look at the blocks outside the view too, and a code
        // block that has the focus must stay alive.
        const bool all = s.selecting || GImGui->NavAnyRequest || GImGui->NavActivateId;
        auto *window = ImGui::GetCurrentWindow();
        // Page Up/Down moves between items when the window has some, even out of sight.
        if (known.interactive)
            window->DC.NavLayersActiveMaskNext |= 1 << window->DC.NavLayerCurrent;
        const bool childFocused = GImGui->NavWindow && GImGui->NavWindow != window &&
                                  ImGui::IsWindowWithinBeginStackOf(GImGui->NavWindow, window);
        for (std::size_t n = 0; n < doc.blocks().size(); ++n) {
            const auto &b = doc.blocks()[n];
            const auto top = ImGui::GetCursorScreenPos();
            if (!b.anchor.empty())
                s.anchors[b.anchor] = ImGui::GetCursorPosY();
            if (n == sought)
                ImGui::SetScrollHereY(0);
            // Layout rounds positions down: a height only holds from a whole one.
            const bool whole = top.y == std::floor(top.y);
            if (!all && whole && !(childFocused && b.kind == DocumentBlockKind::code) &&
                outOfView(top.y, known.heights[n])) {
                ImGui::SetCursorScreenPos({top.x, top.y + known.heights[n]});
                space(5);
                continue;
            }
            ScopedID block{int(n)};
            const float indent = dp(float(std::max(0, b.indent - 1)) * 18 + float(b.quoteDepth) * 12);
            if (indent > 0)
                ImGui::Indent(indent);
            const auto start = ImGui::GetCursorScreenPos();
            switch (b.kind) {
            case DocumentBlockKind::heading:
                text(b.inlines, b.level == 1 ? 1.5f : b.level == 2 ? 1.25f : 1.1f);
                break;
            case DocumentBlockKind::rule:
                divider();
                break;
            case DocumentBlockKind::list:
                if (b.task) {
                    bool value = b.checked;
                    ImGui::BeginDisabled(!o.tasks);
                    if (ImGui::Checkbox("##task", &value)) {
                        result.taskOffset = b.taskOffset;
                        result.taskChecked = value;
                    }
                    ImGui::EndDisabled();
                } else if (b.number)
                    ImGui::Text("%u.", b.number);
                else
                    ImGui::Bullet();
                ImGui::SameLine();
                ImGui::BeginGroup();
                text(b.inlines);
                ImGui::EndGroup();
                break;
            case DocumentBlockKind::code:
                textFaint("%s", b.language.c_str());
                ImGui::SameLine();
                if (iconButton(icon::copy, tr("Copy code").c_str())) {
                    ImGui::SetClipboardText(b.text.c_str());
                    result.copiedBlock = int(n);
                }
                s.codeViews[n].searchBar = s.codeViews[n].lineNumbers = false;
                codeViewer("##block", s.codeViews[n], b.code,
                           {0, dp(std::clamp(float(b.code.lines().size()) * 20 + 16, 48.f, 320.f))});
                break;
            case DocumentBlockKind::table: {
                const auto columns = std::min<std::size_t>(32, b.alignments.size());
                if (columns &&
                    ImGui::BeginTable("##table", int(columns),
                                      ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                          ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingStretchSame)) {
                    for (std::size_t row = 0; row < b.cells.size(); ++row) {
                        ScopedID ri{int(row)};
                        ImGui::TableNextRow(row ? 0 : ImGuiTableRowFlags_Headers);
                        for (std::size_t col = 0; col < std::min(columns, b.cells[row].size()); ++col) {
                            ScopedID ci{int(col)};
                            ImGui::TableNextColumn();
                            text(b.cells[row][col], 1, b.alignments[col]);
                        }
                    }
                    ImGui::EndTable();
                }
                break;
            }
            default:
                text(b.inlines);
                break;
            }
            if (b.quoteDepth)
                ImGui::GetWindowDrawList()->AddLine({start.x - dp(7), start.y},
                                                    {start.x - dp(7), ImGui::GetCursorScreenPos().y - dp(3)},
                                                    palette().accent, dp(2));
            if (o.linkPreviews && o.services && o.services->preview) {
                int cards = 0;
                for (const auto &r : b.inlines)
                    if (r.kind == DocumentInlineKind::link && r.text == r.target &&
                        (r.target.rfind("http://", 0) == 0 || r.target.rfind("https://", 0) == 0) &&
                        cards < 5 && (!r.sourceBegin || doc.markdown()[r.sourceBegin - 1] != '<')) {
                        const auto p = o.services->preview(r.target);
                        if (p.title.empty())
                            continue;
                        ScopedID card{++cards};
                        ImGui::BeginGroup();
                        textFaint("%s", p.site.c_str());
                        if (linkText(p.title.c_str()))
                            result.link = r.target;
                        if (!p.description.empty())
                            ImGui::TextWrapped("%s", p.description.c_str());
                        if (p.image.texture && p.image.width > 0 && p.image.height > 0) {
                            const float w = std::min(dp(280), ImGui::GetContentRegionAvail().x);
                            ImGui::Image(p.image.texture, {w, w * p.image.height / p.image.width});
                        }
                        if (!p.embedSource.empty()) {
                            const ItemId id = ImGui::GetID(p.embedSource.c_str());
                            if (ghostButton(trLabel("Open content").c_str())) {
                                s.activeEmbeds.insert(id);
                                result.media = p.embedSource;
                            }
                            if (s.activeEmbeds.count(id) && o.services->embed &&
                                !o.services->embed({id, p.kind, p.embedSource, p.title},
                                                   {ImGui::GetContentRegionAvail().x, dp(o.embedHeight)}))
                                s.activeEmbeds.erase(id);
                        }
                        ImGui::EndGroup();
                    }
            }
            if (indent > 0)
                ImGui::Unindent(indent);
            known.heights[n] = whole && steady(b) ? ImGui::GetCursorScreenPos().y - top.y : -1.f;
            space(5);
        }
    }
    // Text of a source range as it reads, not as it is wrapped: a list keeps its markers when the
    // range spans several blocks, a table gives tabs and lines.
    std::string selectedText(std::size_t low, std::size_t high) const {
        const auto collect = [&](const std::vector<DocumentInline> &runs) {
            std::string out;
            for (const auto &r : runs) {
                if (r.sourceEnd <= low || r.sourceBegin >= high || r.kind == DocumentInlineKind::image ||
                    ((r.style & documentSpoiler) && !s.spoilers.count(r.spoiler)))
                    continue;
                if (r.kind == DocumentInlineKind::softBreak && !o.breaks) {
                    out += ' ';
                    continue;
                }
                const auto a = std::min(r.text.size(), low > r.sourceBegin ? low - r.sourceBegin : 0);
                const auto z =
                    high >= r.sourceEnd ? r.text.size() : std::min(r.text.size(), high - r.sourceBegin);
                out += r.text.substr(a, z > a ? z - a : 0);
            }
            return out;
        };
        std::vector<std::pair<const DocumentBlock *, std::string>> parts;
        for (const auto &b : doc.blocks()) {
            if (b.sourceBegin > b.sourceEnd || b.sourceEnd <= low || b.sourceBegin >= high)
                continue;
            std::string text;
            if (b.kind == DocumentBlockKind::code) {
                // It has a selection of its own; here it is only part of a larger one.
                if (b.sourceBegin >= low && b.sourceEnd <= high)
                    text = b.text.substr(0, b.text.find_last_not_of("\r\n") + 1);
            } else if (b.kind == DocumentBlockKind::table) {
                for (const auto &row : b.cells) {
                    std::string cells;
                    bool any = false;
                    for (std::size_t n = 0; n < row.size(); ++n) {
                        const auto cell = collect(row[n]);
                        any |= !cell.empty();
                        cells += (n ? "\t" : "") + cell;
                    }
                    if (any)
                        text += (text.empty() ? "" : "\n") + cells;
                }
            } else
                text = collect(b.inlines);
            if (!text.empty())
                parts.emplace_back(&b, std::move(text));
        }
        if (parts.size() == 1)
            return parts.front().second;
        std::string out;
        const DocumentBlock *previous = nullptr;
        int base = 0, depth = -1; // of the list: its first item may already be a nested one
        for (const auto &[b, text] : parts) {
            const bool list = b->kind == DocumentBlockKind::list;
            if (previous)
                out += list && previous->kind == DocumentBlockKind::list ? "\n" : "\n\n";
            if (list) {
                base = depth < 0 ? b->indent : std::min(base, b->indent);
                depth = std::min(depth + 1, b->indent - base);
                out += std::string(std::size_t(depth) * 4, ' ') +
                       (b->number ? std::to_string(b->number) + ". " : "- ") +
                       (b->task ? b->checked ? "[x] " : "[ ] " : "");
            } else if (!b->indent)
                depth = -1;
            out += text;
            previous = b;
        }
        return out;
    }
    void selection() {
        if (!o.selection) {
            s.selecting = false;
            return;
        }
        auto &io = ImGui::GetIO();
        s.selecting = s.selecting && s.selectionClickTime == io.MouseClickedTime[0] &&
                      (ImGui::IsMouseDown(0) || ImGui::IsMouseReleased(0));
        const bool pressed = ImGui::IsMouseClicked(0) && ImGui::IsWindowHovered();
        const DocumentHit *near = nullptr;
        if (pressed || s.selecting) {
            float bestY = FLT_MAX, bestX = FLT_MAX;
            for (const auto &h : s.hits) {
                if (hitDocument(h.bounds, io.MousePos) && ImGui::IsMouseHoveringRect(h.bounds.min, h.bounds.max)) {
                    near = &h;
                    break;
                }
                if (s.selecting) {
                    const float dx = std::max({h.bounds.min.x - io.MousePos.x, 0.f, io.MousePos.x - h.bounds.max.x});
                    const float dy = std::max({h.bounds.min.y - io.MousePos.y, 0.f, io.MousePos.y - h.bounds.max.y});
                    if (dy < bestY || (dy == bestY && dx < bestX)) {
                        near = &h;
                        bestY = dy;
                        bestX = dx;
                    }
                }
            }
        }
        if (s.selecting && !s.hits.empty() && io.MousePos.y < s.hits.front().bounds.min.y) {
            s.selectionEnd = s.hits.front().begin;
        } else if (s.selecting && !s.hits.empty() && io.MousePos.y >= s.hits.back().bounds.max.y) {
            s.selectionEnd = s.hits.back().end;
        } else if (near) {
            float width = 0;
            std::size_t index = 0;
            while (index < near->text.size()) {
                const auto next = nextDocumentChar(near->text, index);
                const float w = near->font->CalcTextSizeA(near->fontSize, FLT_MAX, 0, near->text.data() + index,
                                                          near->text.data() + next).x;
                if (io.MousePos.x < near->bounds.min.x + width + w * .5f)
                    break;
                width += w;
                index = next;
            }
            s.selectionEnd = near->begin + std::min(index, near->end - near->begin);
            if (pressed) {
                s.selectionBegin = s.selectionEnd;
                s.selectionClickTime = io.MouseClickedTime[0];
                s.selecting = true;
            }
        } else if (pressed) {
            s.selectionBegin = s.selectionEnd = 0;
        }
        if (ImGui::IsMouseReleased(0))
            s.selecting = false;
        if (s.selectionBegin == s.selectionEnd)
            return;
        const auto low = std::min(s.selectionBegin, s.selectionEnd),
                   high = std::max(s.selectionBegin, s.selectionEnd);
        for (const auto &h : s.hits)
            if (h.end > low && h.begin < high) {
                const auto a = std::min(h.text.size(), low > h.begin ? low - h.begin : 0),
                           b = std::min(h.text.size(), high - h.begin);
                if (b <= a)
                    continue;
                const float x = h.font->CalcTextSizeA(h.fontSize, FLT_MAX, 0, h.text.data(), h.text.data() + a).x,
                            w = h.font->CalcTextSizeA(h.fontSize, FLT_MAX, 0, h.text.data() + a, h.text.data() + b).x;
                ImGui::GetWindowDrawList()->AddRectFilled({h.bounds.min.x + x, h.bounds.min.y},
                                                          {h.bounds.min.x + x + w, h.bounds.max.y},
                                                          alpha(palette().selection, .5f));
            }
        result.selection = selectedText(low, high);
        if (ImGui::IsWindowFocused() && io.KeyCtrl && !io.KeyAlt && ImGui::IsKeyPressed(ImGuiKey_C) &&
            !result.selection.empty())
            ImGui::SetClipboardText(result.selection.c_str());
    }
};
void documentLightbox(DocumentState &s, const DocumentOptions &o) {
    if (s.enlargedImage.empty())
        return;
    ImGui::OpenPopup("##documentImage");
    const auto *v = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos({v->WorkPos.x + v->WorkSize.x * .5f, v->WorkPos.y + v->WorkSize.y * .5f},
                            ImGuiCond_Always, {.5f, .5f});
    ImGui::SetNextWindowSize({v->WorkSize.x * .9f, v->WorkSize.y * .9f}, ImGuiCond_Always);
    bool open = true;
    if (ImGui::BeginPopupModal("##documentImage", &open, ImGuiWindowFlags_NoSavedSettings)) {
        if (iconButton(icon::close, tr("Close content").c_str()) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            open = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        textDim("%s", s.enlargedCaption.c_str());
        const auto image = o.services && o.services->image ? o.services->image(s.enlargedImage) : ImageData{};
        imageViewport("##zoom", s.imageView, image, ImGui::GetContentRegionAvail());
        ImGui::EndPopup();
    }
    if (!open)
        s.enlargedImage.clear();
}
} // namespace
} // namespace cyui
