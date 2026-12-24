#include "cyui/modules/Spreadsheet.h"
#include "ModuleInternal.h"
#include <sstream>
#include <iomanip>
#include <charconv>
#include <cstring>
#include <set>

namespace cyui {
namespace {
SpreadsheetValue error(const char *s) {
    SpreadsheetValue v;
    v.empty = false;
    v.error = s;
    return v;
}
SpreadsheetValue number(double n) {
    if (!std::isfinite(n))
        return error("#NUM!");
    SpreadsheetValue v;
    v.number = n == 0 ? 0 : n; // never a negative zero
    v.numeric = true;
    v.empty = false;
    return v;
}
SpreadsheetValue text(std::string s) {
    SpreadsheetValue v;
    v.empty = s.empty();
    v.text = std::move(s);
    return v;
}
bool numeric(const std::string &s, double &n) {
    if (s.empty())
        return false;
    const char *begin = s.data();
    const char *end = begin + s.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(*begin)))
        ++begin;
    if (begin < end && *begin == '+')
        ++begin;
    const auto parsed = std::from_chars(begin, end, n);
    return parsed.ec == std::errc{} && parsed.ptr == end && std::isfinite(n);
}
std::string upper(std::string s) {
    for (auto &c : s)
        if (c >= 'a' && c <= 'z')
            c = char(c - 'a' + 'A');
    return s;
}
bool digit(char c) {
    return c >= '0' && c <= '9';
}
bool letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
// Characters of an unquoted function, sheet or cell name. Any UTF-8 letter may appear in a sheet name.
bool word(char c) {
    return letter(c) || digit(c) || c == '_' || c == '.' || c == '$' || static_cast<unsigned char>(c) >= 128;
}
std::string unquote(std::string s) {
    if (s.size() > 1 && s.front() == '\'' && s.back() == '\'') {
        s = s.substr(1, s.size() - 2);
        std::size_t at = 0;
        while ((at = s.find("''", at)) != std::string::npos)
            s.replace(at++, 2, "'");
    }
    return s;
}
std::size_t sheetIndex(const Workbook &book, const std::string &name) {
    for (std::size_t i = 0; i < book.sheets.size(); ++i)
        if (upper(book.sheets[i].name) == upper(unquote(name)))
            return i;
    return ~std::size_t(0);
}
using Values = std::vector<SpreadsheetValue>;
struct Evaluator;
struct Formula {
    Evaluator &eval;
    std::size_t sheet;
    const std::string &source;
    std::size_t at = 1, depth = 0;
    void ws() {
        while (at < source.size() && std::isspace(static_cast<unsigned char>(source[at])))
            ++at;
    }
    bool take(char c) {
        ws();
        if (at < source.size() && source[at] == c) {
            ++at;
            return true;
        }
        return false;
    }
    SpreadsheetValue scalar(const Values &v) {
        return v.size() == 1 ? v[0] : error("#VALUE!");
    }
    // A number, or the error as a value: only a formula that uses the operand fails.
    SpreadsheetValue numberOf(const Values &operand) {
        auto v = scalar(operand);
        double n = 0;
        if (!v.error.empty() || v.numeric)
            return v;
        return v.text.empty() || numeric(v.text, n) ? number(n) : error("#VALUE!");
    }
    SpreadsheetValue string(std::string s) {
        auto v = text(std::move(s));
        v.empty = false; // unlike a blank cell, "" does not equal 0
        return v;
    }
    Values expression(int level = 0);
    Values primary();
    std::string name() {
        ws();
        std::string s;
        if (at < source.size() && source[at] == '\'') {
            s += source[at++];
            while (at < source.size()) {
                char c = source[at++];
                s += c;
                if (c == '\'') {
                    if (at < source.size() && source[at] == '\'')
                        s += source[at++];
                    else
                        break;
                }
            }
            return s;
        }
        while (at < source.size() && word(source[at]))
            s += source[at++];
        return s;
    }
};
// Thrown to evaluate a distant dependency first instead of recursing deeper.
struct Deferred {
    std::size_t sheet;
    GridAddress address;
};
struct Evaluator {
    static constexpr std::size_t operationLimit = 4000000, nestingLimit = 16;
    const Workbook &book;
    std::vector<std::vector<SpreadsheetValue>> values;
    std::vector<std::vector<unsigned char>> states;
    std::size_t operations = 0, nesting = 0; // nesting counts operands across all open cells
    std::vector<Deferred> waiting;
    std::set<std::pair<std::size_t, std::size_t>> queued;
    explicit Evaluator(const Workbook &b) : book(b) {
        if (b.sheets.size() > 64)
            throw std::length_error("Workbook sheet limit");
        std::size_t count = 0;
        for (const auto &s : b.sheets) {
            count += s.grid.rows() * s.grid.columns();
            if (count > 1000000)
                throw std::length_error("Workbook cell limit");
            values.emplace_back(s.grid.rows() * s.grid.columns());
            states.emplace_back(values.back().size(), static_cast<unsigned char>(0));
        }
    }
    const SpreadsheetValue &cell(std::size_t sheet, GridAddress address) {
        static const SpreadsheetValue blank, missing = error("#REF!"), cycle = error("#CYCLE!");
        ++operations;
        if (sheet >= book.sheets.size())
            return missing;
        const auto &m = book.sheets[sheet].grid;
        if (address.row >= m.rows() || address.column >= m.columns())
            return blank;
        const auto index = address.row * m.columns() + address.column;
        auto &state = states[sheet][index];
        auto &value = values[sheet][index];
        if (state == 2)
            return value;
        if (state == 1)
            return cycle;
        const auto &input = m.cell(address.row, address.column);
        const auto &raw = input.text;
        double n = 0;
        if (raw.empty())
            value = blank;
        else if (input.literal)
            value = text(raw);
        else if (raw.front() != '=')
            value = numeric(raw, n) ? number(n) : text(raw[0] == '\'' ? raw.substr(1) : raw);
        else if (raw.size() > 8192 || operations > operationLimit)
            value = error("#LIMIT!");
        else if (nesting > nestingLimit)
            throw Deferred{sheet, address};
        else {
            struct Running { // a deferred cell starts again later
                unsigned char &state;
                ~Running() {
                    if (state == 1)
                        state = 0;
                }
            } running{state};
            state = 1;
            try {
                Formula parser{*this, sheet, raw};
                auto parsed = parser.expression();
                parser.ws();
                value = parser.at == raw.size() ? parser.scalar(parsed) : error("#VALUE!");
            } catch (const std::string &e) {
                value = error(e.c_str());
            }
        }
        state = 2;
        return value;
    }
    void evaluate(std::size_t sheet, GridAddress address) {
        if (book.sheets[sheet].grid.cell(address.row, address.column).text.empty())
            return;
        queued.clear();
        waiting.push_back({sheet, address});
        while (!waiting.empty())
            try {
                cell(waiting.back().sheet, waiting.back().address);
                waiting.pop_back();
            } catch (const Deferred &next) {
                const auto index =
                    next.address.row * book.sheets[next.sheet].grid.columns() + next.address.column;
                if (queued.insert({next.sheet, index}).second)
                    waiting.push_back(next);
                else { // needed again by what it is waiting for
                    values[next.sheet][index] = error("#CYCLE!");
                    states[next.sheet][index] = 2;
                }
            }
    }
};
// Rounds halves away from zero as a spreadsheet does: 1.005 is a half although its binary value is below it.
double rounded(double value, int digits) {
    if (!digits)
        return std::round(value);
    const double factor = std::pow(10., std::abs(digits));
    double scaled = digits > 0 ? value * factor : value / factor;
    if (!(std::abs(scaled) < 1e15)) // no digit left to round
        return value;
    if (std::abs(scaled) < 1e13) { // keep the 15 digits that are certain
        char buffer[64];
        const auto text =
            std::to_chars(buffer, buffer + sizeof(buffer), scaled, std::chars_format::scientific, 14);
        std::from_chars(buffer, text.ptr, scaled);
    }
    scaled = std::round(scaled);
    return digits > 0 ? scaled / factor : scaled * factor;
}
Values Formula::primary() {
    ws();
    if (++depth > 64)
        throw std::string("#LIMIT!");
    ++eval.nesting;
    struct Guard {
        std::size_t &own, &total;
        ~Guard() {
            --own;
            --total;
        }
    } guard{depth, eval.nesting};
    if (take('(')) {
        auto result = expression();
        if (!take(')'))
            throw std::string("#VALUE!");
        return result;
    }
    if (take('+'))
        return {numberOf(primary())};
    if (take('-')) {
        auto v = numberOf(primary());
        return {v.error.empty() ? number(-v.number) : v};
    }
    if (at >= source.size())
        throw std::string("#VALUE!");
    if (source[at] == '\"') {
        ++at;
        std::string s;
        bool closed = false;
        while (at < source.size()) {
            char c = source[at++];
            if (c == '\"') {
                if (at < source.size() && source[at] == '\"') {
                    s += '\"';
                    ++at;
                } else {
                    closed = true;
                    break;
                }
            } else
                s += c;
        }
        if (!closed)
            throw std::string("#VALUE!");
        return {string(std::move(s))};
    }
    if (std::isdigit(static_cast<unsigned char>(source[at])) || source[at] == '.') {
        double n = 0;
        auto parsed = std::from_chars(source.data() + at, source.data() + source.size(), n);
        if (parsed.ec == std::errc::result_out_of_range)
            throw std::string("#NUM!");
        if (parsed.ec != std::errc{})
            throw std::string("#VALUE!");
        at = std::size_t(parsed.ptr - source.data());
        auto v = number(n);
        if (take('%'))
            v = number(v.number / 100);
        return {v};
    }
    if (source.compare(at, 5, "#REF!") == 0) {
        at += 5;
        if (take(':')) // the other end of a range whose cells were removed
            primary();
        return {error("#REF!")};
    }
    auto identifier = name();
    if (identifier.empty())
        throw std::string("#VALUE!");
    auto function = upper(identifier);
    if (take('(')) {
        std::vector<Values> args;
        if (!take(')')) {
            do {
                args.push_back(expression());
            } while (take(',') || take(';'));
            if (!take(')'))
                throw std::string("#VALUE!");
        }
        if (function == "IF") {
            if (args.size() < 2 || args.size() > 3)
                return {error("#VALUE!")};
            auto test = numberOf(args[0]);
            if (!test.error.empty())
                return {test};
            return test.number != 0 ? args[1] : args.size() == 3 ? args[2] : Values{number(0)};
        }
        if (function != "SUM" && function != "AVERAGE" && function != "MIN" && function != "MAX" &&
            function != "COUNT" && function != "COUNTA" && function != "ABS" && function != "ROUND")
            return {error("#NAME?")};
        std::vector<double> numbers;
        std::size_t nonempty = 0;
        for (const auto &arg : args)
            for (const auto &v : arg) {
                if (!v.error.empty())
                    return {v};
                if (!v.empty)
                    ++nonempty;
                if (v.numeric)
                    numbers.push_back(v.number);
                else if (arg.size() == 1 && !v.empty) {
                    double n = 0;
                    if (numeric(v.text, n))
                        numbers.push_back(n);
                }
            }
        if (function == "COUNT")
            return {number(double(numbers.size()))};
        if (function == "COUNTA")
            return {number(double(nonempty))};
        if (function == "SUM" || function == "AVERAGE" || function == "MIN" || function == "MAX") {
            double sum = 0;
            for (double n : numbers)
                sum += n;
            if (function == "SUM")
                return {number(sum)};
            if (numbers.empty())
                return {function == "AVERAGE" ? error("#DIV/0!") : number(0)};
            if (function == "AVERAGE")
                return {number(sum / numbers.size())};
            return {number(function == "MIN" ? *std::min_element(numbers.begin(), numbers.end())
                                             : *std::max_element(numbers.begin(), numbers.end()))};
        }
        if (function == "ABS" && args.size() == 1) {
            auto v = numberOf(args[0]);
            return {v.error.empty() ? number(std::abs(v.number)) : v};
        }
        if (function == "ROUND" && args.size() == 2) {
            const auto v = numberOf(args[0]), digits = numberOf(args[1]);
            if (!v.error.empty() || !digits.error.empty())
                return {v.error.empty() ? digits : v};
            if (std::abs(digits.number) > 15)
                return {error("#NUM!")};
            return {number(rounded(v.number, int(digits.number)))};
        }
        return {error("#NAME?")};
    }
    if (function == "TRUE")
        return {number(1)};
    if (function == "FALSE")
        return {number(0)};
    std::size_t target = sheet;
    if (take('!')) {
        target = sheetIndex(eval.book, identifier);
        identifier = name();
    }
    GridAddress a, b;
    if (!gridParseAddress(identifier, a))
        return {error("#NAME?")};
    if (take(':')) {
        ws();
        if (source.compare(at, 5, "#REF!") == 0) {
            at += 5;
            return {error("#REF!")};
        }
        auto last = name();
        if (take('!'))
            last = name();
        if (!gridParseAddress(last, b))
            return {error("#REF!")};
        GridRange range{a, b};
        range = range.normalized();
        if (range.last.row - range.first.row > 100000 || range.last.column - range.first.column > 256)
            return {error("#LIMIT!")};
        Values out;
        for (std::size_t r = range.first.row; r <= range.last.row; ++r)
            for (std::size_t c = range.first.column; c <= range.last.column; ++c) {
                if (out.size() >= 1000000 || eval.operations > Evaluator::operationLimit)
                    throw std::string("#LIMIT!");
                out.push_back(eval.cell(target, {r, c}));
            }
        return out;
    }
    return {eval.cell(target, a)};
}
// Compares as Excel does: a blank cell equals 0 and "", numbers sort before text, ASCII case is ignored.
int compare(const SpreadsheetValue &a, const SpreadsheetValue &b) {
    if ((a.numeric || a.empty) && (b.numeric || b.empty))
        return a.number < b.number ? -1 : a.number > b.number ? 1 : 0;
    if (a.numeric || b.numeric)
        return a.numeric ? -1 : 1;
    return upper(a.text).compare(upper(b.text));
}
Values Formula::expression(int level) {
    if (++depth > 128)
        throw std::string("#LIMIT!");
    struct Guard {
        std::size_t &n;
        ~Guard() {
            --n;
        }
    } guard{depth};
    auto left = primary();
    while (take('%')) {
        auto v = numberOf(left);
        left = {v.error.empty() ? number(v.number / 100) : v};
    }
    // Precedence climbing; every operator is left associative, including ^.
    while (true) {
        ws();
        const char c = at < source.size() ? source[at] : '\0';
        const int precedence = c == '=' || c == '<' || c == '>' ? 0
                               : c == '&'                       ? 1
                               : c == '+' || c == '-'           ? 2
                               : c == '*' || c == '/'           ? 3
                               : c == '^'                       ? 4
                                                                : -1;
        if (precedence < level)
            break;
        std::string op(1, c);
        if (precedence == 0 && at + 1 < source.size() &&
            (source[at + 1] == '=' || (c == '<' && source[at + 1] == '>')))
            op += source[at + 1];
        at += op.size();
        const auto right = expression(precedence + 1);
        if (precedence > 1) {
            const auto x = numberOf(left), y = numberOf(right);
            left = {!x.error.empty()              ? x
                    : !y.error.empty()            ? y
                    : c == '+'                    ? number(x.number + y.number)
                    : c == '-'                    ? number(x.number - y.number)
                    : c == '*'                    ? number(x.number * y.number)
                    : c == '/' && y.number == 0   ? error("#DIV/0!")
                    : c == '/'                    ? number(x.number / y.number)
                                                  : number(std::pow(x.number, y.number))};
            continue;
        }
        const auto a = scalar(left), b = scalar(right);
        if (!a.error.empty() || !b.error.empty()) {
            left = {a.error.empty() ? b : a};
            continue;
        }
        if (precedence == 1) {
            left = {string(a.display() + b.display())};
            continue;
        }
        const int order = compare(a, b);
        left = {number(op == "="    ? order == 0
                       : op == "<>" ? order != 0
                       : op == "<"  ? order < 0
                       : op == ">"  ? order > 0
                       : op == "<=" ? order <= 0
                                    : order >= 0)};
    }
    return left;
}
// An A1 reference in formula source, with its optional sheet name as written ('My sheet' or Data).
struct Reference {
    std::size_t begin = 0, end = 0;
    std::string sheet, cell;
};
// End of the quoted text starting at `at`; a doubled quote inside it is one character.
std::size_t quotedEnd(const std::string &source, std::size_t at) {
    const char quote = source[at];
    for (++at; at < source.size(); ++at)
        if (source[at] == quote) {
            if (at + 1 == source.size() || source[at + 1] != quote)
                return at + 1;
            ++at;
        }
    return source.size();
}
bool scanReference(const std::string &source, std::size_t at, Reference &out) {
    const auto peek = [&](std::size_t i) { return i < source.size() ? source[i] : '\0'; };
    out = {};
    out.begin = at;
    auto end = at;
    if (peek(at) == '\'')
        end = quotedEnd(source, at);
    else if (!digit(peek(at)))
        while (word(peek(end)) && peek(end) != '$')
            ++end;
    if (end > at && peek(end) == '!') {
        out.sheet = source.substr(at, end - at);
        at = end + 1;
    }
    end = at + (peek(at) == '$');
    const auto column = end;
    while (letter(peek(end)))
        ++end;
    if (end == column || end - column > 3)
        return false;
    end += peek(end) == '$';
    const auto row = end;
    while (digit(peek(end)))
        ++end;
    if (end == row || end - row > 7 || source[row] == '0' || word(peek(end)) || peek(end) == '(')
        return false;
    out.cell = source.substr(at, end - at);
    out.end = end;
    return true;
}
// Calls replace(reference, sheet, other) for every reference outside string literals. `sheet` is the
// effective sheet name (the second end of a range belongs to the sheet of the first one), `other` the
// cell at the other end of a range, or null.
template <class Fn> std::string references(const std::string &source, Fn replace) {
    std::string out;
    const auto copy = [&](std::size_t &at, std::size_t end) {
        out.append(source, at, end - at);
        at = end;
    };
    const auto blanks = [&](std::size_t at) {
        while (at < source.size() && std::strchr(" \t\r\n", source[at]))
            ++at;
        return at;
    };
    Reference ref, last;
    std::size_t at = 0;
    while (at < source.size()) {
        const char c = source[at];
        if (c == '[' || c == ']')
            return source; // External workbook and structured references are preserved.
        if (c == '\"')
            copy(at, quotedEnd(source, at));
        else if ((c == '\'' || word(c)) && (!at || source[at - 1] != '!') && scanReference(source, at, ref)) {
            const auto colon = blanks(ref.end);
            const bool range = colon < source.size() && source[colon] == ':' &&
                               scanReference(source, blanks(colon + 1), last) &&
                               (last.sheet.empty() || upper(last.sheet) == upper(ref.sheet));
            out += replace(ref, ref.sheet, range ? &last.cell : nullptr);
            at = ref.end;
            if (range) {
                copy(at, last.begin);
                out += replace(last, ref.sheet, &ref.cell);
                at = last.end;
            }
        } else if (c == '\'')
            copy(at, quotedEnd(source, at));
        else {
            auto end = at + 1;
            while (word(c) && end < source.size() && word(source[end]))
                ++end;
            copy(at, end);
        }
    }
    return out;
}
template <class Fn> void rewriteFormulas(Workbook &book, Fn replace) {
    for (std::size_t sheet = 0; sheet < book.sheets.size(); ++sheet) {
        auto &m = book.sheets[sheet].grid;
        std::vector<GridCell> cells;
        for (std::size_t r = 0; r < m.rows(); ++r)
            for (std::size_t c = 0; c < m.columns(); ++c) {
                const auto &cell = m.cell(r, c);
                if (cell.literal || cell.text.empty() || cell.text[0] != '=')
                    continue;
                auto formula = references(
                    cell.text, [&](const Reference &ref, const std::string &scope, const std::string *other) {
                        return replace(sheet, ref, scope, other);
                    });
                if (formula == cell.text)
                    continue;
                if (cells.empty())
                    cells = m.cells();
                cells[r * m.columns() + c].text = std::move(formula);
            }
        if (!cells.empty())
            m.assign(m.rows(), m.columns(), cells);
    }
}
constexpr const char *plainName = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_";
std::string withSheet(const Reference &ref, const std::string &cell) {
    return ref.sheet.empty() ? cell : ref.sheet + '!' + cell;
}
void shiftReferences(Workbook &book, std::size_t target, int op, std::size_t at, std::size_t count) {
    const auto axis = [op](GridAddress &a) -> std::size_t & { return std::abs(op) == 1 ? a.row : a.column; };
    const auto removed = [&](std::size_t index) { return op < 0 && index >= at && index - at < count; };
    rewriteFormulas(book, [&](std::size_t sheet, const Reference &ref, const std::string &scope,
                              const std::string *other) {
        const auto refSheet = scope.empty() ? sheet : sheetIndex(book, scope);
        GridAddress addr, opposite;
        if (refSheet != target || !gridParseAddress(ref.cell, addr))
            return withSheet(ref, ref.cell);
        auto &index = axis(addr);
        if (index < at)
            return withSheet(ref, ref.cell);
        if (removed(index)) {
            // A range shrinks to the cells that remain; it is lost only when all of them are removed.
            if (!other || !gridParseAddress(*other, opposite) || removed(axis(opposite)))
                return std::string("#REF!");
            index = index < axis(opposite) ? at : at - 1;
        } else
            index = op > 0 ? index + count : index - count;
        if (addr.row >= 1048576 || addr.column >= 16384)
            return std::string("#REF!");
        const bool ac = ref.cell.front() == '$', ar = ref.cell.find('$', 1) != std::string::npos;
        return withSheet(ref, (ac ? "$" : "") + gridColumnName(addr.column) + (ar ? "$" : "") +
                                  std::to_string(addr.row + 1));
    });
}
void remember(SpreadsheetState &s, Workbook before) {
    s.undo.push_back(std::move(before));
    s.redo.clear();
    while (s.undo.size() > 32)
        s.undo.erase(s.undo.begin());
    std::size_t cells = 0;
    for (auto i = s.undo.rbegin(); i != s.undo.rend(); ++i) {
        for (const auto &sheet : i->sheets)
            cells += sheet.grid.rows() * sheet.grid.columns();
        if (cells > 500000 && i != s.undo.rbegin()) { // the last step stays available at any size
            s.undo.erase(s.undo.begin(), i.base());
            break;
        }
    }
}
} // namespace
std::string SpreadsheetValue::display(int decimals) const {
    if (!error.empty())
        return error;
    if (!numeric)
        return text;
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    if (decimals >= 0)
        stream << std::fixed << std::setprecision(std::clamp(decimals, 0, 15));
    else
        stream << std::setprecision(15);
    stream << number;
    return stream.str();
}
std::vector<std::vector<SpreadsheetValue>> evaluateWorkbook(const Workbook &b) {
    Evaluator eval(b);
    for (std::size_t s = 0; s < b.sheets.size(); ++s)
        for (std::size_t r = 0; r < b.sheets[s].grid.rows(); ++r)
            for (std::size_t c = 0; c < b.sheets[s].grid.columns(); ++c)
                eval.evaluate(s, {r, c});
    return std::move(eval.values);
}
bool spreadsheetStructure(Workbook &b, std::size_t sheet, int op, std::size_t at, std::size_t count) {
    if (sheet >= b.sheets.size() || !count || op < -2 || op > 2 || op == 0)
        return false;
    auto next = b;
    auto &m = next.sheets[sheet].grid;
    bool changed = op == 1    ? m.insertRows(at, count)
                   : op == 2  ? m.insertColumns(at, count)
                   : op == -1 ? m.removeRows(at, count)
                              : m.removeColumns(at, count);
    if (!changed)
        return false;
    shiftReferences(next, sheet, op, at, count);
    b = std::move(next);
    return true;
}
bool spreadsheetRenameSheet(Workbook &book, std::size_t sheet, const std::string &name) {
    if (sheet >= book.sheets.size() || name.empty() || name.size() > 31 ||
        name.find_first_of("[]:*?/\\") != std::string::npos || name.front() == '\'' || name.back() == '\'' ||
        name == book.sheets[sheet].name)
        return false;
    const auto existing = sheetIndex(book, name);
    if (existing < book.sheets.size() && existing != sheet)
        return false;
    auto next = book;
    const auto old = upper(next.sheets[sheet].name);
    std::string escaped = "'";
    for (char c : name) {
        escaped += c;
        if (c == '\'')
            escaped += c;
    }
    escaped += "'!";
    rewriteFormulas(next, [&](std::size_t, const Reference &ref, const std::string &, const std::string *) {
        return upper(unquote(ref.sheet)) == old ? escaped + ref.cell : withSheet(ref, ref.cell);
    });
    next.sheets[sheet].name = name;
    book = std::move(next);
    return true;
}
std::string spreadsheetFormulaFromODF(const std::string &s) {
    auto at = s.find(":=");
    std::string out = "=";
    std::string input = at == std::string::npos ? (s.empty()     ? ""
                                                   : s[0] == '=' ? s.substr(1)
                                                                 : s)
                                                : s.substr(at + 2);
    bool str = false;
    for (std::size_t i = 0; i < input.size(); ++i) {
        char c = input[i];
        if (c == '\"')
            str = !str;
        if (!str && c == '[') {
            auto end = input.find(']', i);
            if (end == std::string::npos)
                return "=#REF!";
            auto ref = input.substr(i + 1, end - i - 1);
            std::string cleaned;
            bool quoted = false;
            std::size_t part = 0; // start of the current end of the range
            for (char ch : ref) {
                if (ch == '\'')
                    quoted = !quoted;
                if (ch == '.' && !quoted) {
                    if (cleaned.size() == part)
                        continue;
                    if (cleaned[part] == '$')
                        cleaned.erase(part, 1);
                    ch = '!';
                }
                cleaned += ch;
                if (ch == ':' && !quoted)
                    part = cleaned.size();
            }
            out += cleaned;
            i = end;
        } else
            out += !str && c == ';' ? ',' : c;
    }
    return out;
}
std::string spreadsheetFormulaToODF(const std::string &s) {
    if (s.empty() || s[0] != '=')
        return s;
    auto converted =
        references(s.substr(1), [](const Reference &ref, const std::string &, const std::string *) {
            auto name = ref.sheet;
            if (!name.empty() && name[0] != '\'' && name.find_first_not_of(plainName) != std::string::npos)
                name = "'" + name + "'";
            return "[" + name + "." + ref.cell + "]";
        });
    std::size_t at = 0;
    while ((at = converted.find("]:[", at)) != std::string::npos)
        converted.replace(at, 3, ":");
    bool string = false;
    for (char &c : converted) {
        if (c == '\"')
            string = !string;
        if (c == ',' && !string)
            c = ';';
    }
    return "of:=" + converted;
}
std::string spreadsheetTranslateFormula(const std::string &formula, std::int64_t rows, std::int64_t columns) {
    if (formula.empty() || formula[0] != '=')
        return formula;
    return references(formula, [&](const Reference &ref, const std::string &, const std::string *) {
        GridAddress a;
        if (!gridParseAddress(ref.cell, a))
            return withSheet(ref, ref.cell);
        const bool absoluteColumn = ref.cell.front() == '$',
                   absoluteRow = ref.cell.find('$', 1) != std::string::npos;
        const auto row = std::int64_t(a.row) + (absoluteRow ? 0 : rows),
                   column = std::int64_t(a.column) + (absoluteColumn ? 0 : columns);
        if (row < 0 || column < 0 || row >= 1048576 || column >= 16384)
            return std::string("#REF!");
        return withSheet(ref, (absoluteColumn ? "$" : "") + gridColumnName(std::size_t(column)) +
                                  (absoluteRow ? "$" : "") + std::to_string(row + 1));
    });
}
bool spreadsheetUndo(Workbook &b, SpreadsheetState &s) {
    if (s.undo.empty())
        return false;
    s.redo.push_back(std::move(b));
    b = std::move(s.undo.back());
    s.undo.pop_back();
    s.sheet = std::min(s.sheet, std::max<std::size_t>(b.sheets.size(), 1) - 1);
    s.grid.editing = false;
    s.formulaSheet = ~std::size_t(0);
    s.revisions.clear();
    return true;
}
bool spreadsheetRedo(Workbook &b, SpreadsheetState &s) {
    if (s.redo.empty())
        return false;
    s.undo.push_back(std::move(b));
    b = std::move(s.redo.back());
    s.redo.pop_back();
    s.sheet = std::min(s.sheet, std::max<std::size_t>(b.sheets.size(), 1) - 1);
    s.grid.editing = false;
    s.formulaSheet = ~std::size_t(0);
    s.revisions.clear();
    return true;
}
bool spreadsheet(const char *id, SpreadsheetState &s, Workbook &book, ImVec2 size,
                 const SpreadsheetOptions &o) {
    ScopedID scope{id};
    if (book.sheets.empty())
        book.sheets.push_back({});
    s.sheet = std::min(s.sheet, book.sheets.size() - 1);
    const auto shownSheet = s.sheet;
    if (size.x <= 0)
        size.x = ImGui::GetContentRegionAvail().x;
    if (size.y <= 0)
        size.y = dp(480);
    ImGui::BeginChild("##spreadsheet", size);
    bool changed = false;
    std::unique_ptr<Workbook> before;
    auto backup = [&] {
        if (!before)
            before.reset(new Workbook(book));
    };
    auto rollback = [&](const char *message) {
        book = std::move(*before);
        s.sheet = std::min(s.sheet, book.sheets.size() - 1);
        s.grid = {};
        s.grid.error = message;
        s.revisions.clear();
        s.formulaSheet = ~std::size_t(0);
    };
    auto action = [&](auto fn) {
        backup();
        try {
            fn();
            changed = true;
        } catch (const std::exception &e) {
            s.grid.error = e.what();
        }
    };
    if (o.toolbar) {
        ImGui::BeginDisabled(o.readOnly);
        if (ghostButton(trLabel("Add sheet").c_str()) && book.sheets.size() < 64)
            action([&] {
                SpreadsheetSheet sheet;
                sheet.name = "Sheet" + std::to_string(book.sheets.size() + 1);
                while (sheetIndex(book, sheet.name) != ~std::size_t(0))
                    sheet.name += "_";
                book.sheets.push_back(std::move(sheet));
                s.sheet = book.sheets.size() - 1;
                s.requestedSheet = s.sheet;
                s.grid = {};
            });
        ImGui::SameLine();
        if (ghostButton(trLabel("Undo").c_str()))
            changed |= spreadsheetUndo(book, s);
        ImGui::SameLine();
        if (ghostButton(trLabel("Redo").c_str()))
            changed |= spreadsheetRedo(book, s);
        ImGui::EndDisabled();
    }
    if (ImGui::BeginTabBar("##sheets")) {
        for (std::size_t n = 0; n < book.sheets.size(); ++n) {
            ScopedID sheetKey{int(n)};
            bool open = true;
            if (ImGui::BeginTabItem((book.sheets[n].name + "###sheet").c_str(),
                                    o.readOnly || book.sheets.size() == 1 ? nullptr : &open,
                                    s.requestedSheet == n ? ImGuiTabItemFlags_SetSelected : 0)) {
                if (s.sheet != n) {
                    s.sheet = n;
                    s.grid = {};
                    s.formulaActive = false;
                }
                ImGui::EndTabItem();
            }
            if (!open) {
                action([&] { book.sheets.erase(book.sheets.begin() + n); });
                s.sheet = std::min(s.sheet, book.sheets.size() - 1);
                s.grid = {};
                break;
            }
            if (ImGui::BeginPopupContextItem("##sheetName")) {
                if (!o.readOnly) {
                    detail::inputText(trLabel("Sheet name").c_str(), s.sheetName);
                    if (primaryButton(trLabel("Rename").c_str())) {
                        backup();
                        try {
                            if (spreadsheetRenameSheet(book, n, s.sheetName)) {
                                changed = true;
                                s.revisions.clear(); // formulas naming this sheet become valid
                                ImGui::CloseCurrentPopup();
                            }
                        } catch (const std::exception &error) {
                            s.grid.error = error.what();
                        }
                    }
                }
                ImGui::EndPopup();
            }
        }
        ImGui::EndTabBar();
    }
    if (s.requestedSheet < book.sheets.size()) {
        s.sheet = s.requestedSheet;
        s.requestedSheet = ~std::size_t(0);
        s.grid = {};
        s.formulaActive = false;
    }
    auto &model = book.sheets[s.sheet].grid;
    s.grid.current.row = std::min(s.grid.current.row, model.rows() - 1);
    s.grid.current.column = std::min(s.grid.current.column, model.columns() - 1);
    if ((!s.formulaActive &&
         (!(s.formulaCell == s.grid.current) || s.formulaRevision != model.revision())) ||
        s.formulaSheet != s.sheet) {
        s.formulaRevision = model.revision();
        s.formulaCell = s.grid.current;
        s.formulaSheet = s.sheet;
        s.formula = model.cell(s.formulaCell.row, s.formulaCell.column).text;
    }
    textDim("%s", gridAddressName(s.grid.current).c_str());
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-dp(1));
    ImGui::BeginDisabled(o.readOnly);
    bool submit = detail::inputText("##formula", s.formula,
                                    ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_NoUndoRedo);
    s.formulaActive = ImGui::IsItemActive();
    if ((submit || ImGui::IsItemDeactivatedAfterEdit()) &&
        (s.formulaCell.row >= model.rows() || s.formulaCell.column >= model.columns() ||
         model.cell(s.formulaCell.row, s.formulaCell.column).text != s.formula))
        action([&] { model.setText(s.formulaCell.row, s.formulaCell.column, s.formula); });
    ImGui::EndDisabled();
    std::vector<std::uint64_t> revisions;
    for (const auto &sh : book.sheets)
        revisions.push_back(sh.grid.revision());
    if (s.revisions != revisions) {
        try {
            s.values = evaluateWorkbook(book);
        } catch (const std::exception &error) {
            s.values.clear();
            s.grid.error = error.what();
        }
        s.revisions = revisions;
    }
    GridOptions gridOptions;
    gridOptions.readOnly = o.readOnly;
    gridOptions.toolbar = o.toolbar;
    gridOptions.history = false;
    gridOptions.clipboard = false;
    const auto focused = ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_NoPopupHierarchy;
    if (ImGui::IsWindowFocused(focused) && s.grid.hasSelection && !s.grid.editing && !s.formulaActive) {
        const auto &io = ImGui::GetIO();
        if ((io.KeyCtrl || io.KeySuper) && !io.KeyAlt) { // AltGr is Ctrl+Alt
            if (ImGui::IsKeyPressed(ImGuiKey_C)) {
                auto range = s.grid.selection();
                s.copyOrigin = range.first;
                s.copyRows = range.last.row - range.first.row + 1;
                s.copyColumns = range.last.column - range.first.column + 1;
                s.copiedText = model.copy(range);
                s.copiedCells.clear();
                for (std::size_t row = range.first.row; row <= range.last.row; ++row)
                    for (std::size_t column = range.first.column; column <= range.last.column; ++column)
                        s.copiedCells.push_back(model.cell(row, column));
                ImGui::SetClipboardText(s.copiedText.c_str());
            }
            if (!o.readOnly && ImGui::IsKeyPressed(ImGuiKey_V)) {
                const char *clipboard = ImGui::GetClipboardText();
                // Empty when the clipboard holds no text, such as an image, or for a copied empty cell.
                if (clipboard && (*clipboard || (s.copyRows && s.copiedText.empty())))
                    action([&] {
                        auto destination = s.grid.selection().first;
                        if (s.copyRows && s.copyColumns &&
                            s.copiedCells.size() == s.copyRows * s.copyColumns && s.copiedText == clipboard) {
                            const auto rows = std::max(model.rows(), destination.row + s.copyRows),
                                       columns =
                                           std::max(model.columns(), destination.column + s.copyColumns);
                            if (rows > 100000 || columns > 256 || rows > 1000000 / columns)
                                throw std::length_error("Clipboard worksheet limit");
                            std::vector<GridCell> cells(rows * columns);
                            for (std::size_t r = 0; r < model.rows(); ++r)
                                for (std::size_t c = 0; c < model.columns(); ++c)
                                    cells[r * columns + c] = model.cell(r, c);
                            for (std::size_t r = 0; r < s.copyRows; ++r)
                                for (std::size_t c = 0; c < s.copyColumns; ++c) {
                                    auto cell = s.copiedCells[r * s.copyColumns + c];
                                    if (!cell.literal)
                                        cell.text = spreadsheetTranslateFormula(
                                            cell.text,
                                            std::int64_t(destination.row) - std::int64_t(s.copyOrigin.row),
                                            std::int64_t(destination.column) -
                                                std::int64_t(s.copyOrigin.column));
                                    cells[(r + destination.row) * columns + c + destination.column] =
                                        std::move(cell);
                                }
                            model.assign(rows, columns, cells);
                        } else
                            model.paste(destination, clipboard);
                        s.formulaSheet = ~std::size_t(0);
                    });
            }
        }
    }
    gridOptions.beforeChange = backup;
    gridOptions.display = [&](std::size_t r, std::size_t c, const GridCell &cell) {
        return s.sheet < s.values.size() && r * model.columns() + c < s.values[s.sheet].size()
                   ? s.values[s.sheet][r * model.columns() + c].display(cell.decimals)
                   : cell.text;
    };
    const auto edit = dataGrid("##data", s.grid, model, ImGui::GetContentRegionAvail(), gridOptions);
    if (submit || s.sheet != shownSheet) // the keyboard goes back to the cells
        ImGui::FocusWindow(ImGui::GetCurrentWindow()->DC.ChildWindows.back());
    if (edit.changed) {
        changed = true;
        if (edit.structure) {
            try {
                shiftReferences(book, s.sheet, edit.structure, edit.at, edit.count);
            } catch (const std::exception &error) {
                rollback(error.what());
                ImGui::EndChild();
                return false;
            }
        }
        s.formulaSheet = ~std::size_t(0);
    }
    if (!o.readOnly && ImGui::IsWindowFocused(focused) && !s.grid.editing && !s.formulaActive) {
        const auto &io = ImGui::GetIO();
        if ((io.KeyCtrl || io.KeySuper) && !io.KeyAlt) {
            if (ImGui::IsKeyPressed(ImGuiKey_Z))
                changed |= io.KeyShift ? spreadsheetRedo(book, s) : spreadsheetUndo(book, s);
            if (ImGui::IsKeyPressed(ImGuiKey_Y))
                changed |= spreadsheetRedo(book, s);
        }
    }
    if (before && changed) {
        std::size_t cells = 0;
        for (const auto &sheet : book.sheets)
            cells += sheet.grid.rows() * sheet.grid.columns();
        if (cells > 1000000 || book.sheets.size() > 64) {
            rollback("Workbook cell/sheet limit");
            ImGui::EndChild();
            return false;
        }
        remember(s, std::move(*before));
        for (auto &sh : book.sheets)
            sh.grid.clearHistory();
    }
    ImGui::EndChild();
    return changed;
}
} // namespace cyui
