#include "cyui/modules/DataView.h"
#include "cyui/Numeric.h"
#include "ModuleInternal.h"
#include <charconv>
#include <iomanip>
#include <locale>
#include <sstream>
#include <type_traits>
namespace cyui {
std::string dataCellText(const DataCell &v) {
    return std::visit(
        [&](const auto &n) -> std::string {
            using T = std::decay_t<decltype(n)>;
            if constexpr (std::is_same_v<T, std::string>)
                return n;
            else if constexpr (std::is_same_v<T, bool>)
                return n ? "true" : "false";
            else if constexpr (std::is_same_v<T, std::int64_t>)
                return std::to_string(n);
            else if constexpr (std::is_arithmetic_v<T>) {
                char buffer[64];
                const auto text = std::to_chars(buffer, buffer + sizeof(buffer), n);
                return text.ec == std::errc() ? std::string(buffer, text.ptr) : std::string{};
            } else
                return propertyValueText(v);
        },
        v);
}
namespace {
// Total order of cell values: by type, then value, NaN after every number. It never allocates: the
// displayed order is verified against it on each frame.
int compareCells(const PropertyValue &a, const PropertyValue &b);
template <class T> int compareValues(const T &a, const T &b) {
    if constexpr (std::is_floating_point_v<T>)
        if (std::isnan(a) || std::isnan(b))
            return int(std::isnan(a)) - int(std::isnan(b));
    if constexpr (std::is_same_v<T, std::string>)
        return a.compare(b);
    else if constexpr (std::is_same_v<T, PropertyValue>)
        return compareCells(a, b);
    else
        return a < b ? -1 : b < a ? 1 : 0;
}
template <class V, class F> int compareLists(const V &a, const V &b, F &&compare) {
    auto x = a.begin();
    auto y = b.begin();
    for (; x != a.end() && y != b.end(); ++x, ++y)
        if (const int order = compare(*x, *y))
            return order;
    return int(x != a.end()) - int(y != b.end());
}
int compareCells(const PropertyValue &a, const PropertyValue &b) {
    if (a.index() != b.index())
        return a.index() < b.index() ? -1 : 1;
    const auto values = [](const auto &x, const auto &y) { return compareValues(x, y); };
    const auto either = [](int first, int second) { return first ? first : second; };
    return std::visit(
        [&](const auto &x) -> int {
            using T = std::decay_t<decltype(x)>;
            const auto &y = std::get<T>(b);
            if constexpr (std::is_same_v<T, PropertyVector> || std::is_same_v<T, PropertyArray> ||
                          std::is_same_v<T, PropertySet>)
                return compareLists(x.values, y.values, values);
            else if constexpr (std::is_same_v<T, PropertyColor>)
                return compareLists(x.rgba, y.rgba, values);
            else if constexpr (std::is_same_v<T, PropertyEnum>)
                return compareValues(x.value, y.value);
            else if constexpr (std::is_same_v<T, PropertyAsset>)
                return either(x.type.compare(y.type), x.path.compare(y.path));
            else if constexpr (std::is_same_v<T, PropertyCustom>)
                return either(x.type.compare(y.type), x.json.compare(y.json));
            else if constexpr (std::is_same_v<T, PropertyObject>)
                return either(x.type.compare(y.type),
                              compareLists(x.fields, y.fields, [&](const auto &m, const auto &n) {
                                  return either(m.first.compare(n.first), compareCells(m.second, n.second));
                              }));
            else if constexpr (std::is_same_v<T, PropertyMap>)
                return compareLists(x.entries, y.entries, [&](const auto &m, const auto &n) {
                    return either(compareCells(m.key, n.key), compareCells(m.value, n.value));
                });
            else if constexpr (std::is_same_v<T, PropertyOptional>)
                return x.value && y.value ? compareCells(*x.value, *y.value)
                                          : int(!!x.value) - int(!!y.value);
            else
                return compareValues(x, y);
        },
        a);
}
bool cellMatches(const DataCell &cell, const std::string &filter) {
    if (const auto *text = std::get_if<std::string>(&cell))
        return detail::containsFolded(*text, filter);
    return detail::containsFolded(dataCellText(cell), filter);
}
} // namespace
std::vector<std::size_t> dataViewRows(ArrayView<DataRow> rows, const DataViewState &state) {
    std::vector<std::size_t> result;
    std::vector<std::pair<std::size_t, std::string>> filters;
    for (std::size_t c = 0; c < state.filters.size(); ++c)
        if (!state.filters[c].empty())
            filters.emplace_back(c, detail::folded(state.filters[c]));
    for (std::size_t i = 0; i < rows.count; ++i)
        if (std::all_of(filters.begin(), filters.end(), [&](const auto &filter) {
                return filter.first < rows[i].cells.size() &&
                       cellMatches(rows[i].cells[filter.first], filter.second);
            }))
            result.push_back(i);
    if (state.sort.empty())
        return result;
    // The row index decides between equal cells, so exactly one order is valid.
    const auto before = [&](std::size_t a, std::size_t b) {
        for (const auto &sort : state.sort) {
            const bool left = sort.column < rows[a].cells.size(), right = sort.column < rows[b].cells.size();
            if (left != right)
                return left; // missing cells come last in both directions
            const int order = left ? compareCells(rows[a].cells[sort.column], rows[b].cells[sort.column]) : 0;
            if (order)
                return sort.descending ? order > 0 : order < 0;
        }
        return a < b;
    };
    // Sorting costs far more than checking that the previous order still holds for the same rows.
    const auto &previous = state.rowOrder;
    if (previous.size() == result.size()) {
        std::vector<char> matching(rows.count);
        for (auto row : result)
            matching[row] = 1;
        bool valid = true;
        for (std::size_t n = 0; valid && n < previous.size(); ++n)
            valid = previous[n] < rows.count && matching[previous[n]] &&
                    (!n || before(previous[n - 1], previous[n]));
        if (valid)
            return previous;
    }
    std::sort(result.begin(), result.end(), before);
    return result;
}
namespace {
std::vector<std::size_t> orderedColumns(const DataViewState &state, std::size_t count) {
    std::vector<std::size_t> result;
    if (state.columnOrder.empty())
        for (std::size_t c = 0; c < count; ++c)
            result.push_back(c);
    else
        for (auto c : state.columnOrder)
            if (c < count && std::find(result.begin(), result.end(), c) == result.end())
                result.push_back(c);
    return result;
}
std::pair<std::size_t, std::size_t> columnRange(const std::vector<std::size_t> &order,
                                                const DataViewState &state) {
    auto a = std::size_t(std::find(order.begin(), order.end(), state.anchorColumn) - order.begin());
    auto b = std::size_t(std::find(order.begin(), order.end(), state.activeColumn) - order.begin());
    if (a == order.size() || b == order.size())
        return {order.size(), order.size()};
    return {std::min(a, b), std::max(a, b)};
}
std::pair<std::size_t, std::size_t> range(const std::vector<std::size_t> &order, ArrayView<DataRow> rows,
                                          const DataViewState &s) {
    auto find = [&](ItemId id) {
        auto i = std::find_if(order.begin(), order.end(), [&](auto n) { return rows[n].id == id; });
        return i == order.end() ? order.size() : std::size_t(i - order.begin());
    };
    auto a = find(s.anchor), b = find(s.active);
    if (a == order.size()) // hidden by a filter: the other end is still selected
        a = b;
    if (b == order.size())
        b = a;
    return {std::min(a, b), std::max(a, b)};
}
std::vector<std::vector<std::string>> parseTsv(const std::string &text) {
    if (text.size() > 1024 * 1024)
        throw std::invalid_argument("Clipboard exceeds 1 MiB");
    std::vector<std::vector<std::string>> rows(1);
    std::string cell;
    bool quoted = false, closed = false, begin = true;
    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < text.size() && text[i + 1] == '"') {
                    cell += '"';
                    ++i;
                } else {
                    quoted = false;
                    closed = true;
                }
            } else
                cell += c;
        } else if (c == '"' && begin) {
            quoted = true;
            begin = false;
        } else if (c == '\t' || c == '\n' || c == '\r') {
            rows.back().push_back(cell);
            cell.clear();
            begin = true;
            closed = false;
            if (c != '\t') {
                if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n')
                    ++i;
                rows.emplace_back();
            }
        } else {
            if (closed)
                throw std::invalid_argument("Invalid quoted cell");
            cell += c;
            begin = false;
        }
    }
    if (quoted)
        throw std::invalid_argument("Unterminated quoted cell");
    rows.back().push_back(cell);
    if (rows.size() > 1 && rows.back().size() == 1 && rows.back()[0].empty())
        rows.pop_back();
    return rows;
}
bool isSecret(const DataColumn &column, const DataCell &cell) {
    return column.metadata.password || propertyHoldsPassword(cell);
}
Property columnProperty(const DataColumn &column, const DataCell &original) {
    Property p;
    p.id = column.id;
    p.label = column.label;
    p.value = original;
    const auto &m = column.metadata;
    p.readOnly = !column.editable || m.readOnly;
    p.password = m.password;
    p.choices = m.choices;
    p.bounded = column.bounded || m.bounded;
    p.minimum = m.bounded ? m.minimum : column.minimum;
    p.maximum = m.bounded ? m.maximum : column.maximum;
    if (m.bounded) {
        p.integerMinimum = m.integerMinimum;
        p.integerMaximum = m.integerMaximum;
    } else if (column.bounded && std::holds_alternative<std::int64_t>(original)) {
        if (!std::isfinite(column.minimum) || !std::isfinite(column.maximum) ||
            std::ceil(column.minimum) > std::floor(column.maximum) || column.minimum < -9007199254740991. ||
            column.maximum > 9007199254740991.)
            throw std::invalid_argument("Invalid integer bounds");
        p.integerMinimum = static_cast<std::int64_t>(std::ceil(column.minimum));
        p.integerMaximum = static_cast<std::int64_t>(std::floor(column.maximum));
    }
    return p;
}
DataCell convert(const DataColumn &column, const DataCell &original, const std::string &text) {
    auto p = columnProperty(column, original);
    if (p.readOnly)
        throw std::invalid_argument("Column is read-only");
    DataCell value;
    if (std::holds_alternative<std::string>(original))
        value = text;
    else if (std::holds_alternative<bool>(original)) {
        if (text == "true" || text == "1")
            value = true;
        else if (text == "false" || text == "0")
            value = false;
        else
            throw std::invalid_argument("Expected true or false");
    } else if (std::holds_alternative<double>(original) || std::holds_alternative<float>(original) ||
               std::holds_alternative<std::int64_t>(original)) {
        std::string error;
        if (!evaluatePropertyExpression(p, text, value, error))
            throw std::invalid_argument(error);
    } else {
        auto paste = propertyFromJson(p, text);
        if (!paste)
            throw std::invalid_argument(paste.error);
        return paste.edits.front().edit.value;
    }
    std::string error;
    if (!normalizePropertyValue(p, value, error))
        throw std::invalid_argument(error);
    return value;
}
} // namespace
std::string copyDataCells(ArrayView<DataRow> rows, const DataViewState &s) {
    return copyDataCells({}, rows, s);
}
std::string copyDataCells(ArrayView<DataColumn> header, ArrayView<DataRow> rows, const DataViewState &s) {
    const auto order = dataViewRows(rows, s);
    auto [a, b] = range(order, rows, s);
    if (b >= order.size())
        return {};
    std::size_t count = 0;
    for (auto i = a; i <= b; ++i)
        count = std::max(count, rows[order[i]].cells.size());
    const auto columns = orderedColumns(s, count);
    const auto [lo, hi] = columnRange(columns, s);
    if (hi >= columns.size())
        return {};
    std::string out;
    std::size_t line = 0;
    for (auto i = a; i <= b; ++i) {
        if (i > a)
            out += '\n';
        line = out.size();
        for (auto c = lo; c <= hi; ++c) {
            if (c > lo)
                out += '\t';
            const auto column = columns[c];
            if (column >= rows[order[i]].cells.size() ||
                (column < header.count && isSecret(header[column], rows[order[i]].cells[column])))
                continue;
            const auto &cell = rows[order[i]].cells[column];
            Property field;
            field.value = cell;
            auto text = cell.index() <= 4 ? dataCellText(cell) : propertyToJson(field);
            if (text.find_first_of("\t\r\n\"") != std::string::npos) {
                out += '"';
                for (char x : text) {
                    out += x;
                    if (x == '"')
                        out += '"';
                }
                out += '"';
            } else
                out += text;
            if (out.size() > 1024 * 1024)
                throw std::length_error("Clipboard exceeds 1 MiB");
        }
    }
    if (line == out.size()) // only a line break tells a last empty cell from the end of the text
        out += '\n';
    return out;
}
DataPasteResult pasteDataCells(ArrayView<DataColumn> columns, ArrayView<DataRow> rows, const DataViewState &s,
                               const std::string &text, const DataViewOptions &o) {
    try {
        if (o.readOnly)
            throw std::invalid_argument("Table is read-only");
        auto values = parseTsv(text);
        auto order = dataViewRows(rows, s);
        auto [a, b] = range(order, rows, s);
        (void)b;
        const auto columnOrder = orderedColumns(s, columns.count);
        const auto [first, last] = columnRange(columnOrder, s);
        (void)last;
        if (first >= columnOrder.size())
            throw std::invalid_argument("Paste exceeds editable cells");
        if (a >= order.size() || values.size() > order.size() - a)
            throw std::invalid_argument("Paste exceeds visible rows");
        DataPasteResult result;
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto &row = rows[order[a + i]];
            if (row.readOnly || values[i].size() > columnOrder.size() - first)
                throw std::invalid_argument("Paste exceeds editable cells");
            for (std::size_t c = 0; c < values[i].size(); ++c) {
                const auto column = columnOrder[first + c];
                if (column >= row.cells.size())
                    throw std::invalid_argument("Paste exceeds editable cells");
                const auto &col = columns[column];
                if (!col.editable)
                    throw std::invalid_argument("Column is read-only");
                if (values[i][c].empty() && isSecret(col, row.cells[column]))
                    continue; // copied from a password
                auto value = convert(col, row.cells[column], values[i][c]);
                if (o.validate) {
                    auto error = o.validate(row.id, col.id, value);
                    if (!error.empty())
                        throw std::invalid_argument(error);
                }
                result.edits.push_back({row.id, col.id, {EditPhase::commit, value}});
            }
        }
        return result;
    } catch (const std::exception &e) {
        return {{}, e.what()};
    }
}
std::vector<DataCellEdit> dataView(const char *id, DataViewState &s, ArrayView<DataColumn> columns,
                                   ArrayView<DataRow> rows, ImVec2 size, const DataViewOptions &o) {
    ScopedID scope(id);
    std::vector<DataCellEdit> result;
    if (!columns.count)
        return result;
    s.filters.resize(columns.count);
    if (s.revision != o.revision) {
        s.editing = 0;
        s.draft.clear();
        s.error.clear();
        s.revision = o.revision;
        s.editors = {};
        s.richProperty.reset();
    }
    const auto flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable |
                       ImGuiTableFlags_Reorderable | ImGuiTableFlags_Hideable | ImGuiTableFlags_Sortable |
                       ImGuiTableFlags_SortMulti | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX;
    if (ImGui::BeginTable("##data", int(columns.count), flags, size)) {
        for (std::size_t c = 0; c < columns.count; ++c)
            ImGui::TableSetupColumn(trLabel(columns[c].label.c_str()).c_str(),
                                    ImGuiTableColumnFlags_WidthFixed, dp(columns[c].width), ImGuiID(c));
        ImGui::TableSetupScrollFreeze(0, o.filters ? 2 : 1);
        ImGui::TableHeadersRow();
        s.columnOrder.clear();
        const auto *table = ImGui::GetCurrentTable();
        for (int display = 0; display < int(columns.count); ++display) {
            const auto column = table->DisplayOrderToIndex[display];
            if (table->Columns[column].IsEnabled)
                s.columnOrder.push_back(std::size_t(column));
        }
        const auto [firstColumn, lastColumn] = columnRange(s.columnOrder, s);
        std::vector<std::size_t> columnPositions(columns.count, s.columnOrder.size());
        for (std::size_t display = 0; display < s.columnOrder.size(); ++display)
            columnPositions[s.columnOrder[display]] = display;
        if (auto specs = ImGui::TableGetSortSpecs(); specs && specs->SpecsDirty) {
            s.sort.clear();
            for (int i = 0; i < specs->SpecsCount; ++i)
                s.sort.push_back({std::size_t(specs->Specs[i].ColumnUserID),
                                  specs->Specs[i].SortDirection == ImGuiSortDirection_Descending});
            specs->SpecsDirty = false;
        }
        if (o.filters) {
            ImGui::TableNextRow();
            for (std::size_t c = 0; c < columns.count; ++c) {
                ImGui::TableSetColumnIndex(int(c));
                ScopedID col{int(c)};
                ImGui::SetNextItemWidth(-1);
                detail::inputText("##filter", s.filters[c]);
            }
        }
        s.rowOrder = dataViewRows(rows, s);
        const auto &order = s.rowOrder;
        ImGuiListClipper clip;
        // Tables add cell padding to a selectable's height. Let the clipper
        // measure the real table row pitch instead of assuming a widget pitch.
        clip.Begin(int(order.size()));
        for (std::size_t n = 0; s.editing && n < order.size(); ++n)
            if (rows[order[n]].id == s.editing) {
                clip.IncludeItemByIndex(int(n));
                break;
            }
        auto [a, b] = range(order, rows, s);
        while (clip.Step())
            for (int i = clip.DisplayStart; i < clip.DisplayEnd; ++i) {
                const auto &row = rows[order[std::size_t(i)]];
                ItemScope key(row.id);
                ImGui::TableNextRow(0, ImGui::GetFrameHeightWithSpacing());
                for (std::size_t c = 0; c < columns.count && c < row.cells.size(); ++c) {
                    if (!ImGui::TableSetColumnIndex(int(c)))
                        continue;
                    ScopedID col{int(c)};
                    const bool picked = std::size_t(i) >= a && std::size_t(i) <= b &&
                                        firstColumn < s.columnOrder.size() &&
                                        columnPositions[c] >= firstColumn && columnPositions[c] <= lastColumn;
                    if (s.editing == row.id && s.editingColumn == c) {
                        if (row.cells[c].index() > 4 || !columns[c].metadata.choices.empty()) {
                            try {
                                if (!s.richProperty)
                                    s.richProperty = columnProperty(columns[c], row.cells[c]);
                                auto &field = *s.richProperty;
                                field.readOnly = o.readOnly || row.readOnly || !columns[c].editable ||
                                                 columns[c].metadata.readOnly;
                                ImGui::SetNextItemWidth(-1);
                                if (s.editFocus)
                                    ImGui::SetKeyboardFocusHere();
                                auto editors = o.editors;
                                if (o.editors.editCustom)
                                    editors.editCustom = [&](ItemId owner,
                                                             const std::vector<std::string> &path,
                                                             const PropertyCustom &v) {
                                        auto address = path;
                                        address.insert(address.begin(), std::to_string(row.id));
                                        return o.editors.editCustom(owner, address, v);
                                    };
                                if (o.editors.browseAssetAt)
                                    editors.browseAssetAt = [&](ItemId owner,
                                                                const std::vector<std::string> &path) {
                                        auto address = path;
                                        address.insert(address.begin(), std::to_string(row.id));
                                        o.editors.browseAssetAt(owner, address);
                                    };
                                const auto edit = propertyEditor(
                                    "##richCell", s.editors, field, o.revision,
                                    [&](ItemId, const PropertyValue &v) {
                                        return o.validate ? o.validate(row.id, columns[c].id, v)
                                                          : std::string{};
                                    },
                                    editors);
                                s.editFocus = false;
                                const auto found = s.editors.drafts.find(field.id);
                                if (found != s.editors.drafts.end())
                                    s.error = found->second.error;
                                if (edit.phase != EditPhase::none)
                                    result.push_back({row.id, columns[c].id, edit});
                                // A click that changes nothing also reports a cancel, for instance the one
                                // that opens a combo: only Escape leaves the cell.
                                if (edit.committed() || field.readOnly ||
                                    ImGui::IsKeyPressed(ImGuiKey_Escape))
                                    s.editing = 0;
                            } catch (const std::exception &e) {
                                s.error = e.what();
                            }
                            continue;
                        }
                        if (s.editFocus) {
                            ImGui::SetKeyboardFocusHere();
                            s.editFocus = false;
                        }
                        ImGui::SetNextItemWidth(-1);
                        if (detail::inputText(
                                "##edit", s.draft,
                                ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll |
                                    (columns[c].metadata.password ? ImGuiInputTextFlags_Password : 0)) &&
                            !o.readOnly && !row.readOnly && columns[c].editable) {
                            try {
                                auto v = convert(columns[c], row.cells[c], s.draft);
                                s.error = o.validate ? o.validate(row.id, columns[c].id, v) : "";
                                if (s.error.empty()) {
                                    result.push_back({row.id, columns[c].id, {EditPhase::commit, v}});
                                    s.editing = 0;
                                }
                            } catch (const std::exception &e) {
                                s.error = e.what();
                            }
                        }
                        if (ImGui::IsKeyPressed(ImGuiKey_Escape) || o.readOnly)
                            s.editing = 0;
                    } else {
                        const auto text = dataCellText(row.cells[c]);
                        const bool secret = !text.empty() && isSecret(columns[c], row.cells[c]);
                        if (ImGui::Selectable(((secret ? "********" : text) + "###cell").c_str(), picked,
                                              ImGuiSelectableFlags_AllowDoubleClick,
                                              {0, ImGui::GetFrameHeight()})) {
                            if (!ImGui::GetIO().KeyShift) {
                                s.anchor = row.id;
                                s.anchorColumn = c;
                            }
                            s.active = row.id;
                            s.activeColumn = c;
                            s.selection = {row.id};
                            if (ImGui::IsMouseDoubleClicked(0) && columns[c].editable &&
                                !columns[c].metadata.readOnly && !o.readOnly && !row.readOnly) {
                                s.editing = row.id;
                                s.editingColumn = c;
                                s.draft = text;
                                s.editFocus = true;
                                s.editors = {};
                                s.richProperty.reset();
                            }
                        }
                    }
                }
            }
        if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_NoPopupHierarchy) &&
            !ImGui::GetIO().WantTextInput && ImGui::GetIO().KeyCtrl) {
            if (ImGui::IsKeyPressed(ImGuiKey_C))
                try {
                    const auto text = copyDataCells(columns, rows, s);
                    if (!text.empty()) // nothing selected: keep the clipboard
                        ImGui::SetClipboardText(text.c_str());
                    s.error.clear();
                } catch (const std::exception &e) {
                    s.error = e.what();
                }
            if (ImGui::IsKeyPressed(ImGuiKey_V)) {
                auto text = ImGui::GetClipboardText();
                auto paste = pasteDataCells(columns, rows, s, text ? text : "", o);
                s.error = paste.error;
                if (paste)
                    result = std::move(paste.edits);
            }
        }
        ImGui::EndTable();
    }
    if (!s.error.empty())
        textColoured(palette().error, "%s", tr(s.error.c_str()).c_str());
    return result;
}
} // namespace cyui
