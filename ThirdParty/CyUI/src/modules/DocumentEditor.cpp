#include "cyui/modules/DocumentEditor.h"
#include "cyui/modules/DataGrid.h"
#include "DocumentLayout.h"
#include "cyui/modules/CodeEditor.h"
#include <TextEditor.h>
#include <cmath>
#include <cstring>
#include <deque>
#include <functional>
#include <imgui_internal.h>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace cyui {
namespace {
bool boundary(const std::string &s, std::size_t at) {
    return at <= s.size() && (at == s.size() || (static_cast<unsigned char>(s[at]) & 0xc0) != 0x80);
}
bool blank(char c) {
    return c == ' ' || c == '\t';
}
// "&amp;" would be decoded when parsed again; the "&" of "AT&T" would not.
bool entityAt(const std::string &s, std::size_t at) {
    auto end = at + 1;
    while (end < s.size() && end - at < 50 &&
           (std::isalnum(static_cast<unsigned char>(s[end])) || s[end] == '#'))
        ++end;
    return s[at] == '&' && end > at + 1 && end < s.size() && s[end] == ';';
}
std::string escapeMarkdown(const std::string &s) {
    std::string out;
    for (std::size_t at = 0; at < s.size(); ++at) {
        if ((s[at] && std::strchr("\\`*_{}[]<>#~|", s[at])) || entityAt(s, at))
            out += '\\';
        out += s[at];
    }
    return out;
}
// "<url>" or "<url> \"title\"", between the parentheses of a link or image.
std::string destination(const DocumentInline &r) {
    std::string out = "<";
    for (std::size_t at = 0; at < r.target.size(); ++at) {
        const char c = r.target[at];
        const char next = at + 1 < r.target.size() ? r.target[at + 1] : '>';
        if (c == '<' || c == '>' || entityAt(r.target, at) ||
            (c == '\\' && std::ispunct(static_cast<unsigned char>(next))))
            out += '\\';
        out += c;
    }
    out += '>';
    if (!r.title.empty()) {
        out += " \"";
        for (const char c : escapeMarkdown(r.title)) {
            if (c == '"')
                out += '\\';
            out += c == '\n' ? ' ' : c;
        }
        out += '"';
    }
    return out;
}
// `tags` spells emphasis as HTML, for places where "**" cannot open or close ("a**(b)**c").
std::string serialize(const DocumentInline &r, bool tags = false) {
    if (r.kind == DocumentInlineKind::image) {
        auto size = r.width > 0 ? "|" + std::to_string(int(r.width)) : std::string{};
        if (r.width > 0 && r.height > 0)
            size += "x" + std::to_string(int(r.height));
        return "![" + escapeMarkdown(r.text) + size + "](" + destination(r) + ")";
    }
    // A style cannot cross a blank paragraph boundary in CommonMark. Keep its
    // visible characters styled on each line, with the breaks outside delimiters.
    if (r.text.find('\n') != std::string::npos) {
        std::string out;
        for (std::size_t at = 0; at <= r.text.size();) {
            const auto end = r.text.find('\n', at);
            auto line = r;
            line.text = r.text.substr(at, end == std::string::npos ? end : end - at);
            if (!line.text.empty())
                out += serialize(line, tags);
            if (end == std::string::npos)
                break;
            out += '\n';
            at = end + 1;
        }
        return out;
    }
    unsigned style = r.style;
    // Delimiters must touch the text they style: outer blanks stay outside.
    if (style & (documentBold | documentItalic | documentStrike | documentSpoiler) &&
        !(style & documentMono) && !tags) {
        const auto first = r.text.find_first_not_of(" \t"), last = r.text.find_last_not_of(" \t") + 1;
        if (first == std::string::npos)
            return r.text;
        if (first || last < r.text.size()) {
            auto core = r;
            core.text = r.text.substr(first, last - first);
            return r.text.substr(0, first) + serialize(core) + r.text.substr(last);
        }
    }
    std::string value = escapeMarkdown(r.text);
    if (style & documentMono && !r.text.empty()) {
        std::string fence = "`";
        while (r.text.find(fence) != std::string::npos)
            fence += '`';
        const bool pad = r.text.front() == '`' || r.text.back() == '`' ||
                         (r.text.front() == ' ' && r.text.back() == ' ' &&
                          r.text.find_first_not_of(' ') != std::string::npos);
        value = fence + (pad ? " " + r.text + " " : r.text) + fence;
    }
    if (style & documentBold)
        value = tags ? "<strong>" + value + "</strong>" : "**" + value + "**";
    if (style & documentItalic)
        value = tags ? "<em>" + value + "</em>" : "*" + value + "*";
    if (style & documentUnderline)
        value = "<u>" + value + "</u>";
    if (style & documentStrike)
        value = tags ? "<del>" + value + "</del>" : "~~" + value + "~~";
    if (style & documentHighlight)
        value = "<mark>" + value + "</mark>";
    if (style & documentKeyboard)
        value = "<kbd>" + value + "</kbd>";
    if (style & documentSpoiler)
        value = "||" + value + "||";
    if (!r.target.empty())
        value = "[" + value + "](" + destination(r) + ")";
    return value;
}
std::string serialize(const std::vector<DocumentInline> &runs, bool tags) {
    const auto joins = [&](std::size_t a, std::size_t b, unsigned ignored, bool target) {
        // The other kinds only repeat what style and target say.
        return b < runs.size() && runs[a].kind != DocumentInlineKind::image &&
               runs[b].kind != DocumentInlineKind::image &&
               (runs[a].style | ignored) == (runs[b].style | ignored) &&
               (!target || (runs[a].target == runs[b].target && runs[a].title == runs[b].title));
    };
    std::string out;
    for (std::size_t n = 0; n < runs.size();) {
        auto merged = runs[n];
        auto end = n + 1;
        for (; joins(n, end, 0, true); ++end)
            merged.text += runs[end].text;
        // One link or spoiler around differently styled text, not one for each style.
        const bool link = !merged.target.empty() && merged.kind != DocumentInlineKind::image;
        if (link || merged.style & documentSpoiler) {
            auto text = merged.text;
            auto last = end;
            for (; joins(n, last, link ? ~0u : ~unsigned(documentSpoiler), link); ++last)
                text += runs[last].text;
            if (last > end && text.find("\n\n") == std::string::npos) {
                std::vector<DocumentInline> inner(runs.begin() + std::ptrdiff_t(n),
                                                  runs.begin() + std::ptrdiff_t(last));
                for (auto &r : inner) {
                    if (link)
                        r.target.clear();
                    else
                        r.style &= ~unsigned(documentSpoiler);
                }
                text = serialize(inner, tags);
                if (link)
                    out += "[" + text + "](" + destination(merged) + ")";
                else
                    out += "||" + text + "||";
                n = last;
                continue;
            }
        }
        out += serialize(merged, tags);
        n = end;
    }
    return out;
}
TextEditor::DocPos position(const std::string &s, std::size_t offset) {
    TextEditor::DocPos p;
    for (std::size_t i = 0; i < std::min(s.size(), offset); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c == '\n') {
            ++p.line;
            p.index = 0;
        } else if (c != '\r' && (c & 0xc0) != 0x80)
            ++p.index;
    }
    return p;
}
std::pair<std::size_t, std::size_t> blockRange(const DocumentBlock &b, const std::string &source) {
    const auto begin =
        b.sourceBegin ? source.rfind('\n', std::min(b.sourceBegin - 1, source.size())) : std::string::npos;
    auto end = source.find('\n', std::min(b.sourceEnd, source.size()));
    if (end == std::string::npos)
        end = source.size();
    if (end && source[end - 1] == '\r')
        --end;
    return {begin == std::string::npos ? 0 : begin + 1, end};
}
// Skips a "- ", "3) " or "+" list marker and the blanks after it; `at` when there is none.
std::size_t skipListMarker(const std::string &s, std::size_t at, std::size_t last) {
    auto end = at;
    while (end < last && end - at < 9 && s[end] >= '0' && s[end] <= '9')
        ++end;
    if (end >= last ||
        (end > at ? s[end] != '.' && s[end] != ')' : s[end] != '-' && s[end] != '*' && s[end] != '+'))
        return at;
    ++end;
    if (end < last && !blank(s[end]) && s[end] != '\r')
        return at;
    while (end < last && blank(s[end]))
        ++end;
    return end;
}
std::size_t skipTaskBox(const std::string &s, std::size_t at, std::size_t last) {
    if (last - at < 3 || s[at] != '[' || s[at + 2] != ']' || (last - at > 3 && !blank(s[at + 3])))
        return at;
    for (at += 3; at < last && blank(s[at]);)
        ++at;
    return at;
}
// Skips the "# " to "###### " of an ATX heading.
std::size_t skipHashes(const std::string &s, std::size_t at, std::size_t last) {
    auto end = at;
    while (end < last && s[end] == '#')
        ++end;
    if (end == at || end - at > 6 || (end < last && !blank(s[end]) && s[end] != '\r'))
        return at;
    while (end < last && blank(s[end]))
        ++end;
    return end;
}
// "- ", "> 1) ", "- [ ] " or "# " alone on its line: text typed next belongs to that block.
bool bareMarker(const std::string &s, std::size_t first, std::size_t last) {
    bool quote = false;
    for (; first < last && (blank(s[first]) || s[first] == '>'); ++first)
        quote = quote || s[first] == '>';
    const auto item = skipListMarker(s, first, last);
    const auto end = skipHashes(s, item > first ? skipTaskBox(s, item, last) : first, last);
    return end == last && (quote || end > first) && blank(s[last - 1]);
}
// The blocks of a document for Live. The parser has no position for items and headings without
// text: `located` holds copies placed at the end of their marker, where the text would go.
std::vector<const DocumentBlock *> liveBlocks(const Document &doc, std::deque<DocumentBlock> &located) {
    const auto &blocks = doc.blocks();
    const auto &source = doc.markdown();
    const auto placed = [](const DocumentBlock &b) { return b.sourceBegin <= b.sourceEnd; };
    located.clear();
    std::vector<const DocumentBlock *> out;
    out.reserve(blocks.size());
    std::size_t line = 0, next = 0;
    for (std::size_t n = 0; n < blocks.size(); ++n) {
        const auto &b = blocks[n];
        out.push_back(&b);
        if (placed(b)) {
            line = std::min(source.find('\n', b.sourceEnd), source.size() - 1) + 1;
            continue;
        }
        if (b.kind != DocumentBlockKind::list && b.kind != DocumentBlockKind::heading)
            continue;
        for (next = std::max(next, n + 1); next < blocks.size() && !placed(blocks[next]);)
            ++next;
        const auto limit = next == blocks.size() ? source.size() : blocks[next].sourceBegin;
        while (line < limit) {
            const auto newline = std::min(source.find('\n', line), source.size());
            const auto end = newline - (newline > line && source[newline - 1] == '\r');
            const auto begin = line;
            line = newline + 1;
            if (end <= limit && end > begin && bareMarker(source, begin, end)) {
                located.push_back(b);
                located.back().sourceBegin = located.back().sourceEnd = end;
                out.back() = &located.back();
                break;
            }
        }
    }
    return out;
}
// Position after the quote, list, task and heading markers of a block whose source line is `line`.
std::size_t skipMarkers(const DocumentBlock &b, const std::string &source, std::size_t line) {
    const auto last = std::min(source.find('\n', line), source.size());
    auto at = line;
    for (int quotes = b.quoteDepth, items = b.indent;;) {
        while (at < last && blank(source[at]))
            ++at;
        if (quotes && at < last && source[at] == '>') {
            ++at;
            --quotes;
            continue;
        }
        const auto next = items ? skipListMarker(source, at, last) : at;
        if (next == at)
            break;
        at = next;
        --items;
    }
    if (b.task)
        at = skipTaskBox(source, at, last);
    return b.kind == DocumentBlockKind::heading ? skipHashes(source, at, last) : at;
}
std::string prefix(const DocumentBlock &b) {
    std::string out;
    for (int q = 0; q < b.quoteDepth; ++q)
        out += "> ";
    out += std::string(std::size_t(std::max(0, b.indent - 1)) * 2, ' ');
    if (b.kind == DocumentBlockKind::heading)
        out += std::string(std::size_t(b.level), '#') + " ";
    if (b.kind == DocumentBlockKind::list)
        out += b.task ? (b.checked ? "- [x] " : "- [ ] ") : b.number ? std::to_string(b.number) + ". " : "- ";
    return out;
}
// "Title" underlined by "===" or "---" instead of prefixed with "#".
bool isSetext(const DocumentBlock &b, const std::string &source, std::size_t line) {
    return b.kind == DocumentBlockKind::heading &&
           std::min(source.find('#', line), source.size()) >= skipMarkers(b, source, line);
}
// The markers in front of a block as its source spells them: rewriting the text must keep the
// nesting, the numbering style and the quotes. A setext heading becomes an ATX one.
std::string markers(const DocumentBlock &b, const std::string &source, std::size_t line) {
    auto out = source.substr(line, skipMarkers(b, source, line) - line);
    if (isSetext(b, source, line))
        out += std::string(std::size_t(b.level), '#') + " ";
    return out;
}
// The markers of the item that follows: next number, unchecked, outer items turned into indentation.
std::string nextMarkers(const DocumentBlock &b, std::string text) {
    auto item = std::string::npos;
    for (std::size_t at = 0; at < text.size();) {
        const auto next = skipListMarker(text, at, text.size());
        if (next != at)
            item = at;
        at = std::max(at + 1, next);
    }
    if (item == std::string::npos) {
        auto next = b;
        next.number += next.number != 0;
        next.checked = false;
        return prefix(next);
    }
    for (std::size_t at = 0; at < item; ++at)
        if (text[at] != '>')
            text[at] = ' ';
    if (const auto box = text.find('[', item); box != std::string::npos)
        text[box + 1] = ' ';
    if (b.number)
        text.replace(item, text.find_first_of(".)", item) - item, std::to_string(b.number + 1));
    return blank(text.back()) ? text : text + ' ';
}
// Where text typed at the end of a block goes, `at` being in its last line: before the closing
// "#"s of a heading.
std::size_t textEnd(const DocumentBlock &b, const std::string &source, std::size_t at) {
    auto end = std::min(source.find('\n', at), source.size());
    if (end > at && source[end - 1] == '\r')
        --end;
    if (b.kind != DocumentBlockKind::heading)
        return end;
    auto text = end;
    while (text > at && blank(source[text - 1]))
        --text;
    const auto hashes = text;
    while (text > at && source[text - 1] == '#')
        --text;
    if (text == hashes || (text && !blank(source[text - 1]) && text > at))
        return end;
    while (text > at && blank(source[text - 1]))
        --text;
    return text;
}
// blockRange, with the fences of a code block or the "===" line under a setext heading.
std::pair<std::size_t, std::size_t> rewriteRange(const DocumentBlock &b, const std::string &source) {
    auto range = blockRange(b, source);
    const auto skipMargin = [&](std::size_t at) {
        while (at < source.size() && (blank(source[at]) || source[at] == '>'))
            ++at;
        return at;
    };
    const auto fence = [&](std::size_t line) {
        const auto end = source.find('\n', line);
        const auto text = source.substr(line, end == std::string::npos ? end : end - line);
        return text.find("```") != std::string::npos || text.find("~~~") != std::string::npos;
    };
    if (b.kind == DocumentBlockKind::code) {
        const bool indented = !b.quoteDepth && !b.indent &&
                              (b.sourceBegin >= range.first + 4 || source.compare(range.first, 1, "\t") == 0);
        const auto previous = range.first > 1 ? source.rfind('\n', range.first - 2) + 1 : 0;
        const bool fenced = range.first && !indented && fence(previous);
        if (fenced)
            range.first = previous;
        // The text ends with its last line break; only a closing fence follows it.
        const auto close = skipMargin(b.sourceEnd);
        if (!fenced || (source.compare(close, 3, "```") != 0 && source.compare(close, 3, "~~~") != 0)) {
            range.second = std::min(b.sourceEnd, source.size());
            while (range.second > range.first && std::strchr("\r\n", source[range.second - 1]))
                --range.second;
        }
        return range;
    }
    const auto newline = source.find('\n', range.second);
    if (newline == std::string::npos || !isSetext(b, source, range.first))
        return range;
    auto at = skipMargin(newline + 1);
    const char line = at < source.size() ? source[at] : '\0';
    if (line != '=' && line != '-')
        return range;
    while (at < source.size() && source[at] == line)
        ++at;
    const auto end = at;
    while (at < source.size() && (blank(source[at]) || source[at] == '\r'))
        ++at;
    if (at == source.size() || source[at] == '\n')
        range.second = end;
    return range;
}
struct LiveField {
    std::vector<char> buffer;
    int first = 0, last = 0, cursor = 0;
    std::string lexicalSource;
    std::vector<CodeToken> tokens;
    std::uint64_t languageRevision = 0;
    RichText rich;
    DocumentBlock block;
    std::string canonical;
    // Source offsets of each visible byte, and of the end of the byte before it.
    std::vector<std::size_t> projection, ends;
    std::size_t regionFirst = 0, blocks = 1, revision = 0;
    bool cached = false;
    int requestCursor = -1;
};
// Blocks Live draws without a text input: the caret cannot enter them.
bool isSpecial(const DocumentBlock &b) {
    return b.kind == DocumentBlockKind::table || b.kind == DocumentBlockKind::rule ||
           b.sourceBegin > b.sourceEnd ||
           (b.kind == DocumentBlockKind::code && (b.text.empty() || b.indent > 0 || b.quoteDepth > 0)) ||
           std::any_of(b.inlines.begin(), b.inlines.end(),
                       [](const auto &r) { return r.kind == DocumentInlineKind::image; });
}
// Before a character of styled or linked text, where a line break would separate the delimiters.
bool insideStyle(const RichText &rich, std::size_t cursor) {
    std::size_t at = 0;
    for (const auto &r : rich.runs()) {
        if (cursor >= at && cursor < at + r.text.size())
            return r.style || !r.target.empty();
        at += r.text.size();
    }
    return false;
}
// Same visible text, styles and links, however split into runs. Outer blanks, which Markdown
// drops, and the style of inner ones do not count.
bool sameContent(const std::vector<DocumentInline> &a, const std::vector<DocumentInline> &b) {
    const auto glyphs = [](const std::vector<DocumentInline> &runs) {
        std::vector<std::pair<char, const DocumentInline *>> out;
        for (const auto &r : runs)
            for (const char c : r.text)
                if (!out.empty() || !std::isspace(static_cast<unsigned char>(c)))
                    out.emplace_back(c, &r);
        while (!out.empty() && std::isspace(static_cast<unsigned char>(out.back().first)))
            out.pop_back();
        return out;
    };
    const auto left = glyphs(a), right = glyphs(b);
    return std::equal(left.begin(), left.end(), right.begin(), right.end(), [](const auto &x, const auto &y) {
        return x.first == y.first &&
               (std::isspace(static_cast<unsigned char>(x.first)) ||
                (x.second->style == y.second->style && x.second->target == y.second->target &&
                 x.second->title == y.second->title));
    });
}
// Parses a block on its own. Its indentation, which alone would make it code, is skipped;
// `skipped` maps the offsets back.
Document parseBlock(const std::string &source, std::size_t &skipped) {
    skipped = std::min(source.find_first_not_of(" \t"), source.size());
    Document doc;
    doc.setMarkdown(source.substr(skipped));
    return doc;
}
// Whether `source` is one block of this kind that shows exactly these runs.
bool shows(const std::string &source, DocumentBlockKind kind, const std::vector<DocumentInline> &runs) {
    std::size_t skipped = 0;
    const auto doc = parseBlock(source, skipped);
    return doc.blocks().size() == 1 && doc.blocks().front().kind == kind &&
           sameContent(doc.blocks().front().inlines, runs);
}
// Source offset of a visible position of a block parsed on its own.
std::size_t sourceOf(const std::string &source, std::size_t visible) {
    std::size_t skipped = 0;
    const auto doc = parseBlock(source, skipped);
    if (!doc.blocks().empty())
        for (const auto &run : doc.blocks().front().inlines) {
            if (visible <= run.text.size())
                return skipped + run.sourceBegin + std::min(visible, run.sourceEnd - run.sourceBegin);
            visible -= run.text.size();
        }
    return source.size();
}
// Where to insert text in front of the character at `at`: ahead of the backslash that escapes it.
std::size_t beforeEscape(const std::string &source, std::size_t at) {
    if (at >= source.size() || !std::ispunct(static_cast<unsigned char>(source[at])))
        return at;
    std::size_t slashes = 0;
    while (slashes < at && source[at - slashes - 1] == '\\')
        ++slashes;
    return at - slashes % 2;
}
// Text that would start a list, a rule or a heading underline at the start of a line.
void escapeLineStart(std::string &line) {
    const auto first = line.find_first_not_of(" \t");
    if (first == std::string::npos)
        return;
    const auto marker = line.find_first_not_of("0123456789", first);
    if (skipListMarker(line, first, line.size()) != first)
        line.insert(marker, 1, '\\');
    else if ((line[first] == '-' || line[first] == '=') &&
             line.find_last_not_of(line[first], line.find_last_not_of(" \t")) + 1 == first)
        line.insert(first, 1, '\\');
}
// This is one rich block. Inline breaks must survive parsing at its end, in headings and list
// items too. Paragraph boundaries are separate source transactions. `lineStart` is false where
// "- " or "1. " is plain text: in a heading, or after other text.
std::string inlineMarkup(const std::vector<DocumentInline> &runs, bool lineStart) {
    const auto markup = [&](bool tags) {
        std::string out;
        for (const auto c : serialize(runs, tags)) {
            if (c == '\n')
                out += "<br>";
            else if (c != '\r')
                out += c;
        }
        if (lineStart)
            escapeLineStart(out);
        return out;
    };
    const auto exact = [&](const std::string &text) {
        return shows("# " + text, DocumentBlockKind::heading, runs);
    };
    const auto text = markup(false);
    if (exact(text))
        return text;
    const auto tagged = markup(true);
    return exact(tagged) ? tagged : text;
}
std::string liveMarkup(const DocumentBlock &block, const std::string &markers, const RichText &rich) {
    const bool heading = block.kind == DocumentBlockKind::heading;
    const auto &runs = rich.runs();
    const auto hasText = [&](std::size_t n) {
        return n < runs.size() && runs[n].text.find_first_not_of(" \t\r\n") != std::string::npos;
    };
    // Source lines stay separate lines, under the block's own indentation and quotes.
    std::string next = "\n";
    for (const char c : markers)
        next += c == '>' ? '>' : ' ';
    // More blanks than its marker needs would turn the text of an item into code.
    const auto text = [&](const std::vector<DocumentInline> &line) {
        auto out = inlineMarkup(line, !heading);
        return out.erase(0, out.find_first_not_of(" \t"));
    };
    std::string output = markers;
    std::vector<DocumentInline> line;
    for (std::size_t n = 0; n < runs.size(); ++n) {
        if (!heading && runs[n].kind == DocumentInlineKind::softBreak && runs[n].text == "\n" && n &&
            hasText(n - 1) && hasText(n + 1)) {
            output += text(line) + next;
            line.clear();
        } else
            line.push_back(runs[n]);
    }
    return output + text(line);
}
// Source offset of each character of a code block, and of its end. The lines of the source can have
// more in front (an indentation) and behind (a '\r').
std::vector<std::size_t> codeOffsets(const std::string &text, const std::string &source, std::size_t line) {
    std::vector<std::size_t> offsets;
    offsets.reserve(text.size() + 1);
    for (std::size_t at = 0; at < text.size();) {
        const auto next = std::min(source.find('\n', line), source.size());
        const auto last = next - (next > line && source[next - 1] == '\r');
        const auto end = std::min(text.find('\n', at), text.size() - 1);
        for (auto offset = last - std::min(last - line, end - at); at <= end; ++at, ++offset)
            offsets.push_back(std::min(offset, last));
        line = std::min(next + 1, source.size());
    }
    offsets.push_back(line);
    return offsets;
}
void projectField(LiveField &field) {
    const auto plain = field.rich.text();
    field.projection.assign(plain.size() + 1, field.regionFirst);
    field.ends.assign(plain.size() + 1, std::string::npos);
    std::size_t skipped = 0;
    const auto projected = parseBlock(field.canonical, skipped);
    field.blocks = std::max<std::size_t>(1, projected.blocks().size());
    if (field.block.kind == DocumentBlockKind::code) {
        const auto body = field.canonical.find('\n');
        const auto offset = body == std::string::npos ? 0 : body + 1;
        field.projection = codeOffsets(plain, field.canonical, offset);
        for (auto &at : field.projection)
            at += field.regionFirst;
        field.ends = field.projection;
        return;
    }
    const auto region = field.regionFirst + skipped;
    // Blanks the parser drops in front of the text come after its markers.
    std::size_t search = 0, last = skipMarkers(field.block, field.canonical, 0) - skipped;
    for (const auto &block : projected.blocks())
        for (const auto &run : block.inlines) {
            if (run.text.empty())
                continue;
            const auto at = plain.find(run.text, search);
            if (at == std::string::npos)
                continue;
            for (std::size_t i = search; i < at; ++i)
                field.projection[i] = region + std::min(std::max(last, run.sourceBegin), last + i - search);
            for (std::size_t i = 0; i < run.text.size(); ++i)
                field.projection[at + i] =
                    region + run.sourceBegin + std::min(i, run.sourceEnd - run.sourceBegin);
            search = at + run.text.size();
            last = run.sourceEnd;
            field.projection[search] = region + last;
            field.ends[search] = region + last;
        }
    field.projection.back() = field.regionFirst + (field.block.kind == DocumentBlockKind::heading
                                                       ? textEnd(field.block, field.canonical, skipped + last)
                                                       : field.canonical.size());
    // Blanks it drops at the end come after the closing delimiters.
    for (std::size_t at = search; at < plain.size(); ++at)
        field.projection[at] = std::max(
            region + last, field.projection.back() - std::min(field.projection.back(), plain.size() - at));
    for (std::size_t at = 0; at <= plain.size(); ++at)
        if (field.ends[at] == std::string::npos)
            field.ends[at] = field.projection[at];
}
int liveCallback(ImGuiInputTextCallbackData *data) {
    auto &s = *static_cast<LiveField *>(data->UserData);
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        s.buffer.resize(std::size_t(data->BufSize));
        data->Buf = s.buffer.data();
    } else {
        if (s.requestCursor >= 0) {
            data->CursorPos = data->SelectionStart = data->SelectionEnd =
                std::min(s.requestCursor, data->BufTextLen);
            s.requestCursor = -1;
        }
        s.first = data->SelectionStart;
        s.last = data->SelectionEnd;
        s.cursor = data->CursorPos;
    }
    return 0;
}
int liveLines(const std::string &text, float wrap) {
    const auto *at = text.data(), *end = at + text.size();
    int lines = 0;
    while (at < end) {
        ++lines;
        const auto *next = ImFontCalcWordWrapPositionEx(ImGui::GetFont(), ImGui::GetFontSize(), at, end, wrap,
                                                        ImDrawTextFlags_WrapKeepBlanks);
        at = next > at ? next : at + 1;
        if (at < end && *at == '\n')
            ++at;
    }
    if (!lines || (!text.empty() && text.back() == '\n'))
        ++lines;
    return lines;
}
// Size the native field for this frame's input, including a newly inserted empty line.
// Otherwise InputText scrolls the old, shorter field and hides the preceding text.
std::string livePendingText(ImGuiID id, const std::string &plain, bool code, bool readOnly) {
    auto text = plain;
    const auto *input = ImGui::GetInputTextState(id);
    if (readOnly || GImGui->ActiveId != id || !input)
        return text;
    auto first = std::min<std::size_t>(std::max(0, input->GetSelectionStart()), text.size());
    auto last = std::min<std::size_t>(std::max(0, input->GetSelectionEnd()), text.size());
    if (first > last)
        std::swap(first, last);
    auto replace = [&](const std::string &value) {
        text.replace(first, last - first, value);
        first += value.size();
        last = first;
    };
    const auto &io = ImGui::GetIO();
    const bool modifier = io.KeyCtrl || io.KeySuper;
    if (!modifier || io.KeyAlt) {
        std::string typed;
        for (const auto c : io.InputQueueCharacters) {
            if (c < 32 || c == 127)
                continue;
            char utf8[5]{};
            ImTextCharToUtf8(utf8, c);
            typed += utf8;
        }
        if (!typed.empty())
            replace(typed);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Enter) && (io.KeyShift || (code && !modifier)))
        replace("\n");
    else if (modifier && ImGui::IsKeyPressed(ImGuiKey_V, false) &&
             (ImGui::GetKeyOwner(ImGuiKey_V) == ImGuiKeyOwner_NoOwner ||
              ImGui::GetKeyOwner(ImGuiKey_V) == id)) {
        if (const auto *clipboard = ImGui::GetClipboardText())
            replace(clipboard);
    } else if (!modifier && ImGui::IsKeyPressed(ImGuiKey_Backspace)) {
        if (first == last && first) {
            --first;
            while (first && !boundary(text, first))
                --first;
        }
        replace("");
    } else if (!modifier && ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        if (first == last && last < text.size())
            last = nextDocumentChar(text, last);
        replace("");
    }
    return text;
}
// Rich glyphs share the input field's exact advances and wrap positions, preserving native
// selection, keyboard and IME geometry. Appending to its child draw list keeps clipping/order.
void decorateLive(ImGuiID id, const RichText &rich, const std::vector<CodeToken> *tokens = nullptr,
                  const std::vector<DocumentSpellingIssue> *issues = nullptr, DocumentState *view = nullptr,
                  DocumentResult *result = nullptr, const std::vector<std::size_t> *projection = nullptr,
                  std::pair<std::size_t, std::size_t> selection = {}) {
    auto *parent = ImGui::GetCurrentWindow();
    ImGuiWindow *child = nullptr;
    for (auto *candidate : parent->DC.ChildWindows)
        if (candidate->ChildId == id) {
            child = candidate;
            break;
        }
    if (!child)
        return;
    const auto plain = rich.text();
    auto *input = ImGui::GetInputTextState(id);
    auto *font = ImGui::GetFont();
    const float size = ImGui::GetFontSize(),
                wrap = input ? input->WrapWidth
                             : std::max(dp(1), child->InnerRect.GetWidth() -
                                                   ImGui::GetStyle().FramePadding.x * 2 -
                                                   ImGui::GetStyle().ScrollbarSize);
    const auto origin = child->DC.CursorStartPos;
    ImVec2 p{origin.x + ImGui::GetStyle().FramePadding.x, origin.y + ImGui::GetStyle().FramePadding.y};
    const float startX = p.x;
    auto *draw = child->DrawList;
    draw->PushClipRect(child->InnerClipRect.Min, child->InnerClipRect.Max, true);
    std::size_t at = 0, runIndex = 0, runEnd = rich.runs().empty() ? 0 : rich.runs()[0].text.size();
    const char *lineEnd = ImFontCalcWordWrapPositionEx(font, size, plain.data(), plain.data() + plain.size(),
                                                       wrap, ImDrawTextFlags_WrapKeepBlanks);
    std::size_t tokenIndex = 0;
    while (at <= plain.size()) {
        if (at == plain.size())
            break;
        if (plain.data() + at == lineEnd) {
            p.x = startX;
            p.y += size;
            if (plain[at] == '\n') {
                ++at;
                if (at == plain.size())
                    continue;
            }
            lineEnd = ImFontCalcWordWrapPositionEx(font, size, plain.data() + at, plain.data() + plain.size(),
                                                   wrap, ImDrawTextFlags_WrapKeepBlanks);
        }
        while (runIndex + 1 < rich.runs().size() && at >= runEnd) {
            ++runIndex;
            runEnd += rich.runs()[runIndex].text.size();
        }
        if (rich.runs().empty())
            break;
        const auto &r = rich.runs()[runIndex];
        const auto next = nextDocumentChar(plain, at);
        const float width = font->CalcTextSizeA(size, FLT_MAX, 0, plain.data() + at, plain.data() + next).x;
        if (r.style & documentHighlight)
            draw->AddRectFilled(p, {p.x + width, p.y + size}, alpha(palette().warning, .25f));
        if (r.style & (documentMono | documentKeyboard))
            draw->AddRectFilled(p, {p.x + width, p.y + size}, palette().bg3);
        auto color = !r.target.empty() ? palette().accent : palette().text;
        if (tokens) {
            while (tokenIndex < tokens->size() &&
                   at >= (*tokens)[tokenIndex].start + (*tokens)[tokenIndex].length)
                ++tokenIndex;
            if (tokenIndex < tokens->size() && at >= (*tokens)[tokenIndex].start)
                color = tokenColor((*tokens)[tokenIndex].role, palette().bg0);
        }
        const std::size_t runStart = runEnd - r.text.size();
        const auto sourceAt = projection && at < projection->size()
                                  ? (*projection)[at]
                                  : r.sourceBegin + std::min(at - runStart, r.sourceEnd - r.sourceBegin);
        const auto sourceEnd = projection && next < projection->size()
                                   ? (*projection)[next]
                                   : r.sourceBegin + std::min(next - runStart, r.sourceEnd - r.sourceBegin);
        if (sourceEnd > selection.first && sourceAt < selection.second)
            draw->AddRectFilled(p, {p.x + width, p.y + size}, palette().selection);
        const int vertex = draw->VtxBuffer.Size;
        auto *shown = (r.style & documentBold) && boldFont() ? boldFont() : font;
        const bool hidden = (r.style & documentSpoiler) && !(input && GImGui->ActiveId == id);
        if (hidden)
            draw->AddRectFilled(p, {p.x + width, p.y + size}, palette().bg4, dp(2));
        else
            draw->AddText(shown, size, p, color, plain.data() + at, plain.data() + next);
        if (view)
            view->hits.push_back(
                {{p, {p.x + width, p.y + size}}, plain.substr(at, next - at), sourceAt, sourceEnd});
        if (result && !r.target.empty() && (ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeySuper) && ImGui::IsMouseClicked(0) &&
            hitDocument({p, {p.x + width, p.y + size}}, ImGui::GetIO().MousePos))
            result->link = r.target;
        if (r.style & documentItalic)
            for (int v = vertex; v < draw->VtxBuffer.Size; ++v)
                draw->VtxBuffer[v].pos.x += (p.y + size - draw->VtxBuffer[v].pos.y) * .14f;
        if (r.style & documentUnderline || !r.target.empty())
            draw->AddLine({p.x, p.y + size}, {p.x + width, p.y + size}, color, dp(1));
        if (r.style & documentStrike)
            draw->AddLine({p.x, p.y + size * .55f}, {p.x + width, p.y + size * .55f}, color, dp(1));
        if (issues) {
            const auto source = sourceAt;
            for (const auto &issue : *issues)
                if (source >= issue.begin && source < issue.end) {
                    draw->AddLine({p.x, p.y + size}, {p.x + width, p.y + size}, palette().warning, dp(1));
                    break;
                }
        }
        p.x += width;
        at = next;
    }
    draw->PopClipRect();
}
} // namespace
std::string RichText::text() const {
    std::string out;
    for (const auto &r : runs_)
        out += r.text;
    return out;
}
std::string RichText::markdown() const {
    return serialize(runs_, false);
}
bool RichText::replace(std::size_t first, std::size_t last, const std::string &value) {
    const auto plain = text();
    if (first > last || !boundary(plain, first) || !boundary(plain, last) ||
        value.size() > 32 * 1024 * 1024 || plain.size() - (last - first) + value.size() > 32 * 1024 * 1024)
        return false;
    std::vector<DocumentInline> before, after;
    DocumentInline inserted;
    std::size_t at = 0;
    bool found = false;
    for (const auto &r : runs_) {
        const auto end = at + r.text.size();
        if (!found && first >= at && (first < end || (first == end && first == plain.size()))) {
            inserted = r;
            inserted.kind = r.kind == DocumentInlineKind::image ? DocumentInlineKind::text : r.kind;
            found = true;
        }
        if (at < first) {
            auto copy = r;
            copy.text = r.text.substr(0, std::min(r.text.size(), first - at));
            if (!copy.text.empty())
                before.push_back(std::move(copy));
        }
        if (end > last) {
            auto copy = r;
            copy.text = r.text.substr(last > at ? last - at : 0);
            if (!copy.text.empty())
                after.push_back(std::move(copy));
        }
        at = end;
    }
    inserted.text = value;
    inserted.sourceBegin = inserted.sourceEnd = 0;
    if (!value.empty())
        before.push_back(inserted);
    before.insert(before.end(), after.begin(), after.end());
    runs_ = std::move(before);
    return true;
}
struct DocumentEditor::Impl {
    CodeEditor source;
    Document doc;
    std::size_t parsedRevision = ~std::size_t(0);
    std::vector<const DocumentBlock *> shown; // blocks of `doc` as Live edits them
    std::deque<DocumentBlock> located;
    DocumentLayoutCache liveLayout;
    std::vector<std::size_t> lineStarts{0};
    TextEditor::DocSelection sourceSelection;
    std::size_t selectionRevision = ~std::size_t(0), sourceFirst = 0, sourceLast = 0;
    DocumentState view;
    DocumentMode mode = DocumentMode::live;
    std::unordered_map<std::size_t, LiveField> fields;
    struct TableField {
        GridModel grid;
        GridState state;
        std::string source;
    };
    std::unordered_map<std::size_t, TableField> tables;
    std::size_t first = 0, last = 0;
    bool readOnly = false, changed = false, preserveCRLF = false;
    ImGuiID activeInput = 0;
    int liveFrame = -1; // last one in which Live was drawn
    std::vector<DocumentSpellingIssue> issues;
    std::uint64_t spellingDocument = ~std::uint64_t(0), spellingRevision = 0;
    std::string spellingLanguage;
    std::array<char, 2048> link{};
    ImVec2 floatingPosition{};
    std::pair<std::size_t, std::size_t> floatingSelection{};
    std::size_t focusAt = std::string::npos, emptyAt = std::string::npos;
    std::size_t activationAt = std::string::npos;
    bool documentSelection = false;
    bool gridFocused = false; // a table has the keyboard: text shortcuts must not reach the document
    std::size_t gestureAnchor = 0;
    ImRect gestureBounds;
    bool gestureArmed = false;
    bool openLink = false;
    Impl() {
        source.setLanguage(CodeLanguage::markdown);
        source.native().SetWordWrapEnabled(true);
    }
    bool replace(std::size_t a, std::size_t b, const std::string &value) {
        const auto text = source.text();
        if (readOnly || a > b || !boundary(text, a) || !boundary(text, b) ||
            text.size() - (b - a) + value.size() > 32 * 1024 * 1024)
            return false;
        source.native().ReplaceSectionText(position(text, a), position(text, b), value);
        first = a;
        last = a + value.size();
        changed = true;
        return true;
    }
    // Source text with the line ends of the document.
    std::string lines(const std::string &text) const {
        if (!preserveCRLF)
            return text;
        std::string out;
        for (const char c : text) {
            if (c == '\n' && (out.empty() || out.back() != '\r'))
                out += '\r';
            out += c;
        }
        return out;
    }
    // Markdown of a selection that spans several blocks. Whole blocks keep their source; the ends
    // are cut between glyphs, with their styles closed.
    std::string selectedMarkdown() const {
        const auto from = std::min(first, last), to = std::max(first, last);
        const auto &text = doc.markdown();
        if (from == 0 && to >= text.size())
            return text;
        const DocumentBlock *head = nullptr, *tail = nullptr;
        for (const auto &b : doc.blocks())
            if (b.sourceBegin <= b.sourceEnd && b.sourceEnd > from && b.sourceBegin < to) {
                if (!head)
                    head = &b;
                tail = &b;
            }
        if (!head)
            return text.substr(from, to - from);
        const auto cut = [&](const DocumentBlock &b) {
            const auto range = rewriteRange(b, text);
            if ((from <= b.sourceBegin && to >= b.sourceEnd) || b.inlines.empty())
                return text.substr(range.first, range.second - range.first);
            std::vector<DocumentInline> runs;
            for (auto run : b.inlines) {
                if (run.sourceEnd <= from || run.sourceBegin >= to)
                    continue;
                if (run.sourceEnd - run.sourceBegin == run.text.size()) {
                    const auto a = from > run.sourceBegin ? from - run.sourceBegin : 0;
                    run.text = run.text.substr(a, std::min(to, run.sourceEnd) - run.sourceBegin - a);
                }
                runs.push_back(std::move(run));
            }
            const auto prefix = from <= b.sourceBegin ? markers(b, text, range.first) : std::string{};
            return liveMarkup(from <= b.sourceBegin ? b : DocumentBlock{}, prefix, RichText(std::move(runs)));
        };
        if (head == tail)
            return cut(*head);
        const auto begin = rewriteRange(*head, text).second;
        const auto end = std::max(begin, rewriteRange(*tail, text).first);
        return cut(*head) + text.substr(begin, end - begin) + cut(*tail);
    }
    // Heading, list, quote and indentation commands work on whole source lines.
    bool formatLines(DocumentCommand command) {
        const auto value = source.text();
        const bool collapsed = first == last;
        const auto caret = std::min(last, value.size());
        const auto low = std::min(first, caret), high = std::max(first, caret);
        auto begin = low ? value.rfind('\n', low - 1) + 1 : 0;
        auto end = std::min(value.find('\n', high), value.size());
        const int level = command == DocumentCommand::heading1   ? 1
                          : command == DocumentCommand::heading2 ? 2
                          : command == DocumentCommand::heading3 ? 3
                                                                 : 0;
        const bool item = command == DocumentCommand::bullet || command == DocumentCommand::numbered ||
                          command == DocumentCommand::task;
        // Live formats whole blocks, and its code and tables keep their lines. Source formats lines.
        const bool live = mode == DocumentMode::live;
        std::vector<std::pair<const DocumentBlock *, std::pair<std::size_t, std::size_t>>> touched;
        for (const auto &b : doc.blocks()) {
            const auto range = rewriteRange(b, value);
            const bool setext = isSetext(b, value, range.first);
            if (b.sourceBegin > b.sourceEnd || range.first > end || range.second < begin || !(live || setext))
                continue;
            if (live && (level || item) &&
                (b.kind == DocumentBlockKind::code || b.kind == DocumentBlockKind::table))
                return false;
            touched.push_back({&b, range});
        }
        if (!touched.empty()) {
            begin = std::min(begin, touched.front().second.first);
            end = std::max(end, touched.back().second.second);
        }
        std::string text;
        std::set<std::size_t> continued; // where the later lines of a block start in `text`
        auto copied = begin;
        for (const auto &[b, range] : touched) {
            text += value.substr(copied, range.first - copied);
            const auto at = text.size();
            if (level || (item && isSetext(*b, value, range.first))) {
                // A heading is one line, and its underline would be left behind as text.
                auto line = *b;
                line.kind = DocumentBlockKind::heading;
                text += lines(liveMarkup(line, markers(*b, value, range.first), RichText(b->inlines)));
            } else
                text += value.substr(range.first, range.second - range.first);
            if (live)
                for (auto next = text.find('\n', at); next != std::string::npos;
                     next = text.find('\n', next + 1))
                    continued.insert(next + 1);
            copied = range.second;
        }
        text += value.substr(copied, end - copied);
        struct Line {
            std::size_t at, quote, indent, list, box, hashes, size; // start, ends of the leading parts
            std::string text;
        };
        std::vector<Line> rows;
        for (std::size_t at = 0; at <= text.size();) {
            const auto next = std::min(text.find('\n', at), text.size());
            Line row{};
            row.at = at;
            row.text = text.substr(at, next - at);
            row.size = row.text.size() - (!row.text.empty() && row.text.back() == '\r');
            while (row.indent < row.size && (blank(row.text[row.indent]) || row.text[row.indent] == '>'))
                if (row.text[row.indent++] == '>')
                    row.quote = row.indent;
            if (row.quote && row.quote < row.indent)
                ++row.quote;
            row.list = skipListMarker(row.text, row.indent, row.size);
            row.box = row.list > row.indent ? skipTaskBox(row.text, row.list, row.size) : row.list;
            row.hashes = skipHashes(row.text, row.box, row.size);
            rows.push_back(std::move(row));
            at = next + 1;
        }
        // The same heading again turns the lines back into text.
        const auto levelOf = [](const Line &row) {
            const auto end = std::min(row.text.find_first_not_of('#', row.box), row.size);
            return row.hashes > row.box ? int(end - row.box) : 0;
        };
        const bool toggle = level && levelOf(rows.back()) == level &&
                            std::all_of(rows.begin(), rows.end(), [&](const Line &row) {
                                return row.indent == row.size || levelOf(row) == level;
                            });
        std::string out;
        std::map<std::size_t, int> numbers;
        std::size_t width = 2; // one level: the marker that nested text has to line up with
        for (std::size_t n = 0; n < rows.size(); ++n) {
            const auto &row = rows[n];
            const auto part = [&](std::size_t from, std::size_t to) {
                return row.text.substr(from, to - from);
            };
            DocumentBlock heading;
            heading.kind = DocumentBlockKind::heading;
            const auto close = row.hashes > row.box ? textEnd(heading, row.text, row.hashes) : row.size;
            const auto body = part(row.hashes, close) + part(row.size, row.text.size());
            const bool blankLine = row.indent == row.size && rows.size() > 1;
            const bool more = continued.count(row.at) != 0;
            if (!more)
                width = row.list > row.indent ? row.list - row.indent : 2;
            if (n)
                out += '\n';
            if (command == DocumentCommand::quote)
                out += (blankLine ? ">" : "> ") + row.text;
            else if (blankLine || (item && more))
                out += row.text;
            else if (level)
                out += part(0, row.quote) + (toggle ? "" : std::string(std::size_t(level), '#') + " ") + body;
            else if (item) {
                numbers.erase(numbers.upper_bound(row.indent), numbers.end());
                const auto number = std::to_string(++numbers[row.indent]) + ". ";
                out += part(0, row.indent) + (command == DocumentCommand::bullet     ? "- "
                                              : command == DocumentCommand::numbered ? number
                                                                                     : "- [ ] ");
                // An item that is already a task keeps its state.
                if (command == DocumentCommand::task && row.box > row.list)
                    out.replace(out.size() - 4, 4, part(row.list, row.box));
                out += body;
            } else {
                auto from = row.quote;
                if (command == DocumentCommand::outdent)
                    from +=
                        from < row.indent && row.text[from] == '\t' ? 1 : std::min(width, row.indent - from);
                out += part(0, row.quote) + std::string(command == DocumentCommand::indent ? width : 0, ' ') +
                       row.text.substr(from);
            }
        }
        const auto tail = end - std::min(end, caret);
        if (!replace(begin, end, out))
            return false;
        if (collapsed) {
            first = last = begin + out.size() - std::min(out.size(), tail);
            if (mode == DocumentMode::live && rows.size() == 1 && rows[0].hashes == rows[0].size) {
                // Nothing to show yet: keep a field to type the text into.
                emptyAt = last;
                if (activeInput && GImGui->ActiveId == activeInput)
                    focusAt = last;
            }
        }
        reload();
        return true;
    }
    void refresh() {
        const auto revision = source.native().GetTextRevision();
        if (revision == parsedRevision)
            return;
        if (doc.setMarkdown(source.text())) {
            lineStarts.assign(1, 0);
            const auto &text = doc.markdown();
            for (std::size_t newline = text.find('\n'); newline != std::string::npos;
                 newline = text.find('\n', newline + 1))
                lineStarts.push_back(newline + 1);
            shown = liveBlocks(doc, located);
        }
        parsedRevision = revision;
    }
    std::size_t offset(TextEditor::DocPos p) const {
        const auto &text = doc.markdown();
        if (p.line >= lineStarts.size())
            return text.size();
        auto at = lineStarts[p.line];
        for (std::size_t glyph = 0; glyph < p.index && at < text.size() && text[at] != '\n';) {
            if (text[at++] == '\r')
                continue;
            while (at < text.size() && (static_cast<unsigned char>(text[at]) & 0xc0) == 0x80)
                ++at;
            ++glyph;
        }
        return at;
    }
    void reload() {
        if (activeInput) {
            if (GImGui->InputTextDeactivatedState.ID == activeInput)
                GImGui->InputTextDeactivatedState.ID = 0;
            if (auto *input = ImGui::GetInputTextState(activeInput)) {
                if (GImGui->ActiveId == activeInput)
                    input->ReloadUserBufAndKeepSelection();
                else {
                    input->ID = 0;
                    input->WantReloadUserBuf = false;
                }
            }
        }
    }
    DocumentResult live(const char *id, ImVec2 size, const DocumentOptions &options) {
        ImGui::BeginChild(id, size);
        // InputText intentionally ignores character input on its activation frame. A paragraph
        // transition must nevertheless accept characters already queued by a fast typist.
        if ((focusAt != std::string::npos || activationAt != std::string::npos) && !readOnly &&
            !ImGui::GetIO().InputQueueCharacters.empty()) {
            std::string queued;
            for (const auto c : ImGui::GetIO().InputQueueCharacters) {
                char utf8[5]{};
                ImTextCharToUtf8(utf8, c);
                queued += utf8;
            }
            const auto at =
                std::min(focusAt != std::string::npos ? focusAt : activationAt, source.text().size());
            replace(at, at, queued);
            focusAt = at + queued.size();
            first = last = focusAt;
            ImGui::GetIO().InputQueueCharacters.clear();
            refresh();
        }
        const auto &current = doc.markdown();
        DocumentRenderer renderer{view, doc, options};
        const bool focused = !gridFocused && ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows |
                                                                    ImGuiFocusedFlags_NoPopupHierarchy);
        auto &io = ImGui::GetIO();
        const bool mod = (io.KeyCtrl || io.KeySuper) && !io.KeyAlt; // AltGr is Ctrl+Alt
        if (gridFocused)
            documentSelection = false;
        gridFocused = false;
        if (focused && mod && ImGui::IsKeyPressed(ImGuiKey_A, false)) {
            documentSelection = true;
            first = 0;
            last = current.size();
            ImGui::SetKeyOwner(ImGuiKey_A, ImGui::GetID("##selectAll"), ImGuiInputFlags_LockThisFrame);
            ImGui::ClearActiveID();
            ImGui::FocusWindow(ImGui::GetCurrentWindow());
        }
        view.hits.clear();
        if (documentSelection &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_NoPopupHierarchy)) {
            ImGui::SetNextFrameWantCaptureKeyboard(true);
            const bool cut = mod && !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_X); // Shift: strikethrough
            if (cut || (mod && ImGui::IsKeyPressed(ImGuiKey_C)))
                ImGui::SetClipboardText(selectedMarkdown().c_str());
            std::string inserted;
            for (const auto c : io.InputQueueCharacters) {
                char utf8[5]{};
                ImTextCharToUtf8(utf8, c);
                inserted += utf8;
            }
            const bool erase =
                ImGui::IsKeyPressed(ImGuiKey_Backspace) || ImGui::IsKeyPressed(ImGuiKey_Delete);
            if (mod && ImGui::IsKeyPressed(ImGuiKey_V)) {
                if (const auto *clipboard = ImGui::GetClipboardText())
                    inserted = lines(clipboard);
            }
            if (!readOnly && (!inserted.empty() || erase || cut)) {
                replace(std::min(first, last), std::max(first, last), inserted);
                focusAt = std::min(first, last) + inserted.size();
                first = last = focusAt;
                io.InputQueueCharacters.clear();
                documentSelection = false;
                fields.clear();
                ImGui::EndChild();
                return {};
            }
        }
        if (ImGui::IsMouseClicked(0))
            gestureArmed = false;
        auto blocks = shown;
        std::deque<DocumentBlock> added;
        const auto blankAt = [&](std::size_t at) {
            added.emplace_back();
            added.back().sourceBegin = added.back().sourceEnd = at;
            const auto next = std::find_if(blocks.begin(), blocks.end(), [&](const auto *b) {
                return b->kind != DocumentBlockKind::rule && b->sourceBegin >= at;
            });
            blocks.insert(next, &added.back());
        };
        // Not in front of the markers of a block, which its range leaves out.
        if (emptyAt != std::string::npos && emptyAt <= current.size() &&
            (emptyAt == current.size() || current[emptyAt] == '\n' || current[emptyAt] == '\r') &&
            std::none_of(blocks.begin(), blocks.end(), [&](const auto *b) {
                return b->sourceBegin <= emptyAt &&
                       (b->sourceEnd > emptyAt || (b->sourceEnd == emptyAt && b->inlines.empty()));
            }))
            blankAt(emptyAt);
        if (!readOnly &&
            (blocks.empty() || blocks.back()->sourceEnd != current.size() || !blocks.back()->inlines.empty()))
            blankAt(current.size());
        const auto requestedFocus = focusAt;
        focusAt = std::string::npos;
        bool focusApplied = false;
        if (requestedFocus != std::string::npos) {
            fields.clear();
            if (GImGui->ActiveId == activeInput)
                ImGui::ClearActiveID();
            if (GImGui->InputTextDeactivatedState.ID == activeInput)
                GImGui->InputTextDeactivatedState.ID = 0;
            if (auto *input = ImGui::GetInputTextState(activeInput)) {
                input->ID = 0;
                input->WantReloadUserBuf = false;
            }
        }
        // An input that is active although Live was not drawn belongs to another editor with the same
        // id, such as the document of another tab. Its text must not land in this document.
        const bool resumed = liveFrame != ImGui::GetFrameCount() - 1;
        liveFrame = ImGui::GetFrameCount();
        updateLayout(liveLayout, doc, options.breaks);
        // Focus changes, drag selection and keyboard navigation look at the blocks out of view too.
        const bool all = requestedFocus != std::string::npos || activationAt != std::string::npos ||
                         gestureArmed || GImGui->NavAnyRequest || GImGui->NavActivateId;
        std::vector<std::tuple<std::size_t, std::size_t, std::string>> edits;
        LiveField *pending = nullptr;
        std::size_t blockIndex = 0;
        for (std::size_t n = 0; n < blocks.size() + 2; ++n) {
            ScopedID key{int(n)};
            auto &field = fields[n];
            const auto inputId = ImGui::GetID("##rich");
            if (resumed && GImGui->ActiveId == inputId)
                ImGui::ClearActiveID();
            if (resumed && GImGui->InputTextDeactivatedState.ID == inputId)
                GImGui->InputTextDeactivatedState.ID = 0;
            const bool cached =
                field.cached && GImGui->ActiveId == inputId &&
                field.revision == source.native().GetTextRevision() && field.regionFirst <= current.size() &&
                current.compare(field.regionFirst, field.canonical.size(), field.canonical) == 0;
            if (field.cached && !cached) {
                field.cached = false;
                if (GImGui->InputTextDeactivatedState.ID == inputId)
                    GImGui->InputTextDeactivatedState.ID = 0;
                if (auto *input = ImGui::GetInputTextState(inputId)) {
                    if (GImGui->ActiveId == inputId)
                        input->ReloadUserBufAndKeepSelection();
                    else {
                        input->ID = 0;
                        input->WantReloadUserBuf = false;
                    }
                }
            }
            const bool empty = blocks.empty() && n == 0;
            if (blockIndex >= blocks.size() && !cached && !empty)
                break;
            DocumentBlock blank;
            blank.sourceBegin = blank.sourceEnd = 0;
            const auto &b = cached ? field.block : blockIndex < blocks.size() ? *blocks[blockIndex] : blank;
            const std::size_t consumed = cached ? field.blocks : blockIndex < blocks.size() ? 1 : 0;
            const bool synthetic = b.inlines.empty() && b.text.empty() && b.sourceBegin == b.sourceEnd;
            if (isSpecial(b)) {
                if (b.kind == DocumentBlockKind::table) {
                    std::size_t gridColumns = 1;
                    for (const auto &row : b.cells)
                        gridColumns = std::max(gridColumns, row.size());
                    if (b.cells.size() > 100000 || gridColumns > 256 ||
                        b.cells.size() > 1000000 / gridColumns) {
                        callout(Tone::info,
                                tr("Table exceeds native grid limits. Edit it in Source.").c_str());
                    } else {
                        auto &session = tables[n];
                        const auto range = blockRange(b, current);
                        const auto original = current.substr(range.first, range.second - range.first);
                        if (session.source != original) {
                            std::size_t columns = 1;
                            for (const auto &row : b.cells)
                                columns = std::max(columns, row.size());
                            std::vector<GridCell> cells(b.cells.size() * columns);
                            for (std::size_t row = 0; row < b.cells.size(); ++row)
                                for (std::size_t column = 0; column < b.cells[row].size(); ++column) {
                                    auto &cell = cells[row * columns + column];
                                    cell.text = RichText(b.cells[row][column]).markdown();
                                    if (column < b.alignments.size())
                                        cell.alignment = GridAlignment(b.alignments[column]);
                                }
                            session.grid.assign(b.cells.size(), columns, cells);
                            session.grid.clearHistory();
                            session.state = {};
                            session.source = original;
                        }
                        GridOptions gridOptions;
                        gridOptions.readOnly = readOnly;
                        gridOptions.history = false;
                        gridOptions.formatting = false;
                        gridOptions.toolbar = gridOptions.rowHeaders = gridOptions.columnHeaders = false;
                        gridOptions.rowHeight = 26;
                        gridOptions.columnWidth = std::max(80.f, ImGui::GetContentRegionAvail().x / dp(1) /
                                                                     float(session.grid.columns()));
                        gridOptions.display = [](std::size_t, std::size_t, const GridCell &cell) {
                            Document parsed;
                            parsed.setMarkdown(cell.text);
                            return parsed.plainText();
                        };
                        const auto edit = dataGrid("##table", session.state, session.grid,
                                                   {0, dp(std::min(360.f, 12.f + float(session.grid.rows()) *
                                                                                     gridOptions.rowHeight))},
                                                   gridOptions);
                        const auto &children = ImGui::GetCurrentWindow()->DC.ChildWindows;
                        if (!children.empty() && GImGui->NavWindow)
                            gridFocused |=
                                ImGui::IsWindowWithinBeginStackOf(GImGui->NavWindow, children.back());
                        if (edit.changed) {
                            std::string markup;
                            for (std::size_t row = 0; row < session.grid.rows(); ++row) {
                                markup += '|';
                                for (std::size_t column = 0; column < session.grid.columns(); ++column) {
                                    const auto &text = session.grid.cell(row, column).text;
                                    for (std::size_t at = 0; at < text.size(); ++at) {
                                        char ch = text[at];
                                        if (ch == '|' && (at == 0 || text[at - 1] != '\\'))
                                            markup += '\\';
                                        if (ch == '\n')
                                            markup += "<br>";
                                        else
                                            markup += ch;
                                    }
                                    markup += " |";
                                }
                                if (row + 1 < session.grid.rows() || row == 0)
                                    markup += '\n';
                                if (row == 0) {
                                    markup += '|';
                                    for (std::size_t column = 0; column < session.grid.columns(); ++column) {
                                        auto align = session.grid.cell(0, column).alignment;
                                        markup += align == GridAlignment::center  ? " :---: |"
                                                  : align == GridAlignment::right ? " ---: |"
                                                                                  : " --- |";
                                    }
                                    if (session.grid.rows() > 1)
                                        markup += '\n';
                                }
                            }
                            session.source = lines(markup);
                            edits.emplace_back(range.first, range.second, session.source);
                        }
                    }
                } else if (b.kind == DocumentBlockKind::rule)
                    divider();
                else if (b.kind == DocumentBlockKind::code)
                    renderer.text({{DocumentInlineKind::code, b.text}});
                else
                    renderer.text(b.inlines);
                if (b.kind == DocumentBlockKind::table || b.kind == DocumentBlockKind::code ||
                    b.sourceBegin > b.sourceEnd) {
                    if (ImGui::BeginPopupContextItem("##blockActions")) {
                        if (ImGui::MenuItem(trLabel("Edit source").c_str())) {
                            mode = DocumentMode::source;
                            first = b.sourceBegin;
                            last = first;
                            source.native().SetCursor(position(current, first));
                        }
                        ImGui::EndPopup();
                    }
                }
                if (!renderer.result.resizedImage.empty() && !readOnly) {
                    for (const auto &run : b.inlines)
                        if (run.kind == DocumentInlineKind::image &&
                            run.target == renderer.result.resizedImage && run.sourceBegin < current.size()) {
                            auto start = current.rfind("![", run.sourceBegin);
                            auto end = current.find(']', run.sourceBegin);
                            if (start != std::string::npos && end != std::string::npos && start < end)
                                edits.emplace_back(start + 2, end,
                                                   escapeMarkdown(run.text) + "|" +
                                                       std::to_string(int(renderer.result.resizedWidth)));
                            break;
                        }
                    renderer.result.resizedImage.clear();
                }
                space(6);
                blockIndex += consumed;
                continue;
            }
            const auto top = ImGui::GetCursorScreenPos();
            const auto *data = doc.blocks().data();
            // The last block and those Live adds or places itself are always drawn.
            const auto known = !cached && blockIndex + 1 < blocks.size() && top.y == std::floor(top.y) &&
                                       std::less_equal<>{}(data, &b) &&
                                       std::less<>{}(&b, data + doc.blocks().size())
                                   ? &liveLayout.heights[std::size_t(&b - data)]
                                   : nullptr;
            const bool alive = GImGui->ActiveId == inputId ||
                               GImGui->InputTextDeactivatedState.ID == inputId || field.requestCursor >= 0 ||
                               (GImGui->NavWindow && GImGui->NavWindow->ChildId == inputId);
            if (!all && !alive && known && outOfView(top.y, *known)) {
                ImGui::SetCursorScreenPos({top.x, top.y + *known});
                blockIndex += consumed;
                continue;
            }
            const float indent = dp(float(std::max(0, b.indent - 1)) * 18 + float(b.quoteDepth) * 12);
            if (indent > 0)
                ImGui::Indent(indent);
            if (b.task) {
                bool checked = b.checked;
                ImGui::BeginDisabled(readOnly);
                if (ImGui::Checkbox("##task", &checked) && !readOnly)
                    edits.emplace_back(b.taskOffset, b.taskOffset + 1, checked ? "x" : " ");
                ImGui::EndDisabled();
                ImGui::SameLine();
            } else if (b.kind == DocumentBlockKind::list) {
                if (b.number)
                    ImGui::Text("%u.", b.number);
                else
                    ImGui::Bullet();
                ImGui::SameLine();
            }
            const bool code = b.kind == DocumentBlockKind::code;
            if (code)
                textFaint("%s", b.language.c_str());
            RichText rich =
                cached
                    ? field.rich
                    : RichText{code
                                   ? std::vector<DocumentInline>{{DocumentInlineKind::code, b.text, "", false,
                                                                  documentMono, b.sourceBegin, b.sourceEnd}}
                                   : b.inlines};
            auto plain = rich.text();
            field.buffer.assign(plain.begin(), plain.end());
            field.buffer.resize(std::max<std::size_t>(256, plain.size() + 64), 0);
            const float scale = b.kind == DocumentBlockKind::heading ? (b.level == 1   ? 1.5f
                                                                        : b.level == 2 ? 1.25f
                                                                                       : 1.1f)
                                                                     : 1;
            ImGui::PushFont(code && monoFont()                                   ? monoFont()
                            : b.kind == DocumentBlockKind::heading && boldFont() ? boldFont()
                                                                                 : ImGui::GetFont(),
                            ImGui::GetFontSize() * scale);
            ScopedVar fieldPadding{ImGuiStyleVar_FramePadding, dp(0, 2)};
            const float width = std::max(dp(40), ImGui::GetContentRegionAvail().x);
            const auto pendingText = livePendingText(inputId, plain, code, readOnly || documentSelection);
            const float wrap = std::max(dp(1), width - ImGui::GetStyle().ScrollbarSize);
            const float height = std::clamp(float(liveLines(pendingText, wrap)) * ImGui::GetFontSize() +
                                                ImGui::GetStyle().FramePadding.y * 2,
                                            std::max(dp(20), ImGui::GetFontSize() + dp(4)), dp(900));
            const auto offsets = code && !cached && plain.size() != b.sourceEnd - b.sourceBegin
                                     ? codeOffsets(plain, current, b.sourceBegin)
                                     : std::vector<std::size_t>{};
            const auto *projection = cached ? &field.projection : &offsets;
            auto sourceOffset = [&](std::size_t pos, bool right) {
                if (!projection->empty())
                    return (right || !cached ? *projection
                                             : field.ends)[std::min(pos, projection->size() - 1)];
                std::size_t sum = 0;
                for (const auto &run : rich.runs()) {
                    if (pos < sum + run.text.size() || (!right && pos == sum + run.text.size())) {
                        const auto local = pos - sum;
                        if (run.text.size() != run.sourceEnd - run.sourceBegin)
                            return local == 0 ? run.sourceBegin : run.sourceEnd;
                        return run.sourceBegin + local;
                    }
                    sum += run.text.size();
                }
                return !code && right && !synthetic ? textEnd(b, current, b.sourceEnd) : b.sourceEnd;
            };
            // All of the block's source, and its lines without the underline of a setext heading.
            const auto wholeRange = [&] {
                return synthetic ? std::make_pair(b.sourceBegin, b.sourceEnd)
                       : cached
                           ? std::make_pair(field.regionFirst, field.regionFirst + field.canonical.size())
                           : rewriteRange(b, current);
            };
            const auto holdsFocus = [&] {
                const auto range =
                    synthetic ? std::make_pair(b.sourceBegin, b.sourceEnd) : blockRange(b, current);
                return requestedFocus >= range.first && requestedFocus <= range.second;
            };
            if (!focusApplied && requestedFocus != std::string::npos && holdsFocus()) {
                std::size_t cursor = 0;
                while (cursor < plain.size() && sourceOffset(cursor, true) < requestedFocus)
                    cursor = nextDocumentChar(plain, cursor);
                field.requestCursor = int(cursor);
                activationAt = requestedFocus;
                ImGui::SetKeyboardFocusHere();
                focusApplied = true;
            }
            if (!readOnly && (GImGui->ActiveId == inputId || field.requestCursor >= 0)) {
                const auto *input = ImGui::GetInputTextState(inputId);
                const auto cursor = std::size_t(field.requestCursor >= 0 ? field.requestCursor
                                                : input                  ? std::max(0, input->GetCursorPos())
                                                                         : 0);
                const bool collapsed = field.requestCursor >= 0 ||
                                       (input && input->GetSelectionStart() == input->GetSelectionEnd());
                const bool enter = collapsed && ImGui::IsKeyPressed(ImGuiKey_Enter) && !io.KeyShift && !code;
                const bool erase = collapsed && cursor == 0 && ImGui::IsKeyPressed(ImGuiKey_Backspace, false);
                const bool list = b.kind == DocumentBlockKind::list;
                const auto line = !synthetic || !b.sourceBegin ? wholeRange().first
                                                               : current.rfind('\n', b.sourceBegin - 1) + 1;
                if ((enter || erase) && pendingText.empty() &&
                    (list || (synthetic && bareMarker(current, line, b.sourceBegin)))) {
                    // An empty item ends its list. Keep a blank line before the item that follows.
                    const auto end = wholeRange().second;
                    const auto next = current.find('\n', end);
                    const bool joined = next != std::string::npos && next + 1 < current.size() &&
                                        current[next + 1] != '\r' && current[next + 1] != '\n';
                    edits.emplace_back(line, end, joined ? lines("\n") : "");
                    focusAt = emptyAt = line;
                } else if (enter) {
                    const auto range = wholeRange();
                    const bool typed = pendingText.size() > plain.size();
                    auto at = cursor < plain.size() ? beforeEscape(current, sourceOffset(cursor, true))
                              : synthetic           ? b.sourceEnd
                                                    : range.second;
                    if (cursor == 0 && !plain.empty() && !typed)
                        at = list ? skipMarkers(b, current, range.first) : range.first;
                    // InputText processes queued characters before Enter. The source split must
                    // use that same order when both arrive in one frame.
                    if (typed)
                        at += pendingText.size() - plain.size();
                    const auto marker =
                        list ? nextMarkers(b, markers(b, current, range.first)) : std::string{};
                    const auto insert = lines(list ? "\n" : "\n\n") + marker;
                    const auto end = sourceOffset(plain.size(), true);
                    const bool closed = b.kind == DocumentBlockKind::heading && end < range.second;
                    const bool nested = b.indent || b.quoteDepth;
                    if (cursor && cursor < plain.size() && pendingText.size() == plain.size() &&
                        (closed || insideStyle(rich, cursor) ||
                         (nested && current.find('\n', at) < range.second))) {
                        // Both halves need their own delimiters and line prefixes. What closes a
                        // heading goes away.
                        auto left = rich, right = rich;
                        left.replace(cursor, plain.size(), "");
                        right.replace(0, cursor, "");
                        const auto head =
                            lines(liveMarkup(b, markers(b, current, range.first), left)) + insert;
                        edits.emplace_back(range.first, range.second,
                                           head.substr(0, head.size() - marker.size()) +
                                               lines(liveMarkup(DocumentBlock{}, marker, right)));
                        focusAt = emptyAt = range.first + head.size();
                    } else {
                        edits.emplace_back(at, at, insert);
                        focusAt = emptyAt = at + insert.size();
                    }
                    // A line right below would continue the new paragraph.
                    const auto below = range.second + lines("\n").size();
                    if (!list && !b.quoteDepth && !synthetic && below < current.size() &&
                        current[below] != '\r' && current[below] != '\n')
                        edits.emplace_back(range.second, range.second, lines("\n"));
                } else if (erase && blockIndex && blocks[blockIndex - 1]->kind != DocumentBlockKind::table &&
                           blocks[blockIndex - 1]->kind != DocumentBlockKind::code &&
                           blocks[blockIndex - 1]->sourceBegin <= blocks[blockIndex - 1]->sourceEnd) {
                    const auto &previous = *blocks[blockIndex - 1];
                    const auto a = rewriteRange(previous, current), z = wholeRange();
                    // Drop what separates the two texts, or spell both again when that is not enough.
                    const auto text = synthetic ? z.second : skipMarkers(b, current, z.first);
                    auto joined =
                        current.substr(a.first, a.second - a.first) + current.substr(text, z.second - text);
                    auto runs = previous.inlines;
                    runs.insert(runs.end(), rich.runs().begin(), rich.runs().end());
                    if (!shows(joined, previous.kind, runs))
                        joined = lines(liveMarkup(previous, markers(previous, current, a.first),
                                                  RichText(std::move(runs))));
                    focusAt = a.first + sourceOf(joined, RichText(previous.inlines).text().size());
                    // The next item may only start one after a blank line, as "2." does.
                    const auto next = z.second + lines("\n").size();
                    if (list && previous.kind != DocumentBlockKind::list && next < current.size() &&
                        current[next] != '\r' && current[next] != '\n')
                        joined += lines("\n");
                    edits.emplace_back(a.first, z.second, std::move(joined));
                    emptyAt = std::string::npos;
                }
                if (enter)
                    ImGui::SetKeyOwner(ImGuiKey_Enter, ImGui::GetID("##paragraph"),
                                       ImGuiInputFlags_LockThisFrame);
                if (erase && focusAt != std::string::npos)
                    ImGui::SetKeyOwner(ImGuiKey_Backspace, ImGui::GetID("##join"),
                                       ImGuiInputFlags_LockThisFrame);
                const bool back = collapsed && cursor == 0 &&
                                  (ImGui::IsKeyPressed(ImGuiKey_UpArrow, false) ||
                                   ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false));
                const bool forward = collapsed && cursor == plain.size() &&
                                     (ImGui::IsKeyPressed(ImGuiKey_DownArrow, false) ||
                                      ImGui::IsKeyPressed(ImGuiKey_RightArrow, false));
                // Rules, tables and images have no caret: go on to the next text.
                if (back)
                    for (auto other = blockIndex; other-- > 0;)
                        if (!isSpecial(*blocks[other])) {
                            focusAt = blocks[other]->sourceEnd;
                            break;
                        }
                if (forward)
                    for (auto other = blockIndex + 1; other < blocks.size(); ++other)
                        if (!isSpecial(*blocks[other])) {
                            focusAt = blocks[other]->sourceBegin;
                            break;
                        }
            }
            // InputText would revert everything typed since the caret entered this block.
            if (GImGui->ActiveId == inputId && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                ImGui::SetKeyOwner(ImGuiKey_Escape, ImGui::GetID("##escape"), ImGuiInputFlags_LockThisFrame);
            ImGui::PushStyleColor(ImGuiCol_Text, alpha(palette().text, 0));
            ImGui::PushStyleColor(ImGuiCol_FrameBg, alpha(palette().bg0, 0));
            ImGui::PushStyleColor(ImGuiCol_NavCursor, alpha(palette().accent, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0);
            const bool edit = ImGui::InputTextMultiline(
                "##rich", field.buffer.data(), field.buffer.size(), {width, height},
                ImGuiInputTextFlags_WordWrap | ImGuiInputTextFlags_CallbackResize |
                    ImGuiInputTextFlags_CallbackAlways | ImGuiInputTextFlags_NoUndoRedo |
                    (readOnly || documentSelection ? ImGuiInputTextFlags_ReadOnly : 0),
                liveCallback, &field);
            ImGui::PopStyleVar();
            ImGui::PopStyleColor(3);
            if (ImGui::IsItemClicked()) {
                documentSelection = false;
                gestureAnchor = sourceOffset(std::size_t(std::max(0, field.cursor)), true);
                gestureBounds = {ImGui::GetItemRectMin(), ImGui::GetItemRectMax()};
                gestureArmed = true;
            }
            if (ImGui::IsItemActive() && !documentSelection) {
                activeInput = inputId;
                activationAt = std::string::npos;
                first = sourceOffset(std::size_t(std::max(0, field.first)), true);
                last = sourceOffset(std::size_t(std::max(0, field.last)), field.first == field.last);
            }
            if (edit) {
                const std::string next(field.buffer.data());
                std::size_t a = 0, z = 0;
                while (a < std::min(plain.size(), next.size()) && plain[a] == next[a])
                    ++a;
                while (a && !boundary(plain, a))
                    --a;
                while (z < plain.size() - a && z < next.size() - a &&
                       plain[plain.size() - 1 - z] == next[next.size() - 1 - z])
                    ++z;
                while (z && (!boundary(plain, plain.size() - z) || !boundary(next, next.size() - z)))
                    --z;
                // Map through the unmodified runs: replacement runs have no source offsets yet.
                const auto range = wholeRange();
                const auto typed = next.substr(a, next.size() - a - z);
                const auto textAt = sourceOffset(a, true);
                const auto insertionAt = synthetic ? b.sourceBegin : beforeEscape(current, textAt);
                const auto previousEnd = a ? sourceOffset(a, false) : insertionAt;
                rich.replace(a, plain.size() - z, typed);
                // Insert typed Markdown into the canonical source, then project the caret back onto
                // visible text. This recognizes headings and delimiters instead of escaping them.
                const bool inserting = !code && a == plain.size() - z;
                const bool lineBreak = inserting && io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_Enter);
                const auto line = insertionAt ? current.rfind('\n', insertionAt - 1) + 1 : 0;
                const bool marker = synthetic && bareMarker(current, line, insertionAt);
                auto inserted = typed;
                if (lineBreak && !inserted.empty() && inserted.back() == '\n')
                    inserted.replace(inserted.size() - 1, 1, "<br>");
                if (synthetic && insertionAt && !marker) {
                    // A new paragraph starts after a blank line.
                    const auto text = current.find_last_not_of("\r\n", insertionAt - 1);
                    const auto breaks = std::count(current.begin() + std::ptrdiff_t(text + 1),
                                                   current.begin() + std::ptrdiff_t(insertionAt), '\n');
                    if (text != std::string::npos && breaks < 2)
                        inserted.insert(0, std::size_t(2 - breaks), '\n');
                }
                inserted = lines(inserted);
                auto canonical = current.substr(range.first, range.second - range.first);
                if (inserting)
                    canonical.insert(insertionAt - range.first, inserted);
                std::size_t skipped = 0;
                const auto parsed = inserting ? parseBlock(canonical, skipped) : Document{};
                // Keep the native input/caret for ordinary typing and soft line breaks.
                // Only reproject when Markdown actually changes the visible text or block type.
                auto visible = next;
                while (!visible.empty() && std::strchr(" \t\r\n", visible.back()))
                    visible.pop_back();
                const auto parsedText = parsed.blocks().size() == 1
                                            ? RichText(parsed.blocks().front().inlines).text()
                                            : std::string{};
                const bool sameText =
                    parsed.blocks().size() == 1 && (parsedText == next || parsedText == visible);
                // Letters are never Markdown, and a blank only after a marker. When they stop a
                // delimiter from working ("~~a~~b"), the block has to be spelled differently.
                const bool blanks = typed.find_first_not_of(" \t") == std::string::npos;
                const auto start = plain.substr(0, a) + typed;
                const bool letters =
                    lineBreak || (blanks ? !bareMarker(start, 0, start.size()) &&
                                               skipTaskBox(start, 0, start.size()) != start.size()
                                         : std::all_of(typed.begin(), typed.end(), [](unsigned char c) {
                                               return c >= 128 || std::isalnum(c);
                                           }));
                if (inserting && !synthetic && blanks && plain.find_first_not_of(" \t") >= a) {
                    // Markdown has no blanks before the text of a block; they could only move its children.
                    focusAt = insertionAt;
                    field.cached = false;
                } else if (inserting && (sameText || synthetic || !letters)) {
                    edits.emplace_back(insertionAt, insertionAt, inserted);
                    if (!marker && ((sameText && parsed.blocks().front().kind == b.kind) ||
                                    (parsed.blocks().empty() && visible.empty()))) {
                        field.rich = sameText ? RichText(parsed.blocks().front().inlines) : rich;
                        if (sameText && parsedText.size() < next.size())
                            field.rich.replace(parsedText.size(), parsedText.size(),
                                               next.substr(parsedText.size()));
                        // The line breaks in front of a new paragraph are not part of it.
                        const auto breaks =
                            synthetic ? std::min(canonical.find_first_not_of("\r\n"), canonical.size())
                                      : std::size_t(0);
                        field.canonical = canonical.substr(breaks);
                        field.regionFirst = range.first + breaks;
                        field.block = b;
                        field.block.sourceBegin = std::max(b.sourceBegin, field.regionFirst);
                        field.block.sourceEnd = field.regionFirst + field.canonical.size();
                        field.cached = true;
                        pending = &field;
                    } else {
                        focusAt = insertionAt + inserted.size();
                        field.cached = false;
                    }
                } else {
                    std::string replacement;
                    if (code) {
                        std::string fence = "```";
                        while (next.find(fence) != std::string::npos)
                            fence += '`';
                        replacement = lines(fence + b.language + "\n" + next +
                                            (next.empty() || next.back() != '\n' ? "\n" : "") + fence);
                    } else {
                        // Inside one run, change only those characters and leave the rest of the
                        // block as its author wrote it.
                        const auto length = plain.size() - z - a;
                        const auto change = [&](std::size_t from, std::size_t to) {
                            replacement = current.substr(range.first, from - range.first) + inserted +
                                          current.substr(to, range.second - to);
                            return shows(replacement, b.kind, rich.runs());
                        };
                        const bool contiguous = textAt + length <= range.second &&
                                                current.compare(textAt, length, plain, a, length) == 0;
                        if (!(contiguous && change(insertionAt, textAt + length)) &&
                            !(inserting && change(previousEnd, previousEnd)))
                            replacement = lines(liveMarkup(b, markers(b, current, range.first), rich));
                    }
                    field.rich = rich;
                    field.block = b;
                    field.block.sourceEnd = range.first + replacement.size();
                    field.canonical = replacement;
                    field.regionFirst = range.first;
                    field.cached = true;
                    pending = &field;
                    edits.emplace_back(range.first, range.second, std::move(replacement));
                }
            }
            if (code &&
                (field.lexicalSource != rich.text() || field.languageRevision != codeLanguageRevision())) {
                field.lexicalSource = rich.text();
                field.languageRevision = codeLanguageRevision();
                field.tokens = highlightCode(field.lexicalSource, codeLanguageFromName(b.language));
            }
            decorateLive(inputId, rich, code ? &field.tokens : nullptr, code ? nullptr : &issues, &view,
                         &renderer.result, projection->empty() ? nullptr : projection,
                         documentSelection ? std::make_pair(std::min(first, last), std::max(first, last))
                                           : std::pair<std::size_t, std::size_t>{});
            ImGui::PopFont();
            if (indent > 0)
                ImGui::Unindent(indent);
            if (b.kind != DocumentBlockKind::list)
                space(3);
            if (known)
                *known = ImGui::GetCursorScreenPos().y - top.y;
            blockIndex += consumed;
        }
        if (gestureArmed && ImGui::IsMouseDragging(0) && !gestureBounds.Contains(io.MousePos) &&
            !view.hits.empty()) {
            const DocumentHit *nearest = &view.hits.front();
            float distance = FLT_MAX;
            for (const auto &hit : view.hits) {
                const auto dx = io.MousePos.x - hit.bounds.min.x, dy = io.MousePos.y - hit.bounds.min.y;
                const auto next = dx * dx + dy * dy * 16;
                if (next < distance) {
                    nearest = &hit;
                    distance = next;
                }
            }
            first = gestureAnchor;
            last = nearest->end;
            documentSelection = true;
            ImGui::ClearActiveID();
            ImGui::FocusWindow(ImGui::GetCurrentWindow());
        }
        if (!ImGui::IsMouseDown(0))
            gestureArmed = false;
        if (doc.blocks().empty()) {
            if (ghostButton(trLabel("Start writing").c_str()) && !readOnly)
                replace(0, 0, tr("New paragraph").c_str());
        }
        ImGui::EndChild();
        auto caret = last;
        for (auto it = edits.rbegin(); it != edits.rend(); ++it) {
            const auto &[from, to, value] = *it;
            if (!replace(from, to, value))
                continue;
            const auto moved = [&, from = from, to = to, size = value.size()](std::size_t at) {
                return at <= from ? at : at < to ? from : at - (to - from) + size;
            };
            caret = moved(caret);
            if (focusAt == std::string::npos && emptyAt != std::string::npos)
                emptyAt = moved(emptyAt);
        }
        if (focusAt != std::string::npos)
            first = last = focusAt;
        else if (!edits.empty() && !pending)
            first = last = caret; // a checkbox, a table cell or an image is not a text selection
        if (pending) {
            const auto updated = source.text();
            pending->cached =
                pending->regionFirst <= updated.size() &&
                updated.compare(pending->regionFirst, pending->canonical.size(), pending->canonical) == 0;
            if (pending->cached) {
                pending->revision = source.native().GetTextRevision();
                projectField(*pending);
                first = pending->projection[std::min<std::size_t>(std::size_t(std::max(0, pending->first)),
                                                                  pending->projection.size() - 1)];
                last = pending->projection[std::min<std::size_t>(std::size_t(std::max(0, pending->last)),
                                                                 pending->projection.size() - 1)];
            } else
                reload();
        }
        documentLightbox(view, options);
        return renderer.result;
    }
};
DocumentEditor::DocumentEditor() : impl_(new Impl) {}
DocumentEditor::~DocumentEditor() = default;
void DocumentEditor::setMarkdown(const std::string &value) {
    if (value.size() > 32 * 1024 * 1024)
        throw std::length_error("Document exceeds 32 MiB");
    impl_->preserveCRLF = value.find("\r\n") != std::string::npos;
    impl_->source.setText(value, true);
    impl_->parsedRevision = ~std::size_t(0);
    impl_->first = impl_->last = 0;
    impl_->fields.clear();
    impl_->focusAt = impl_->emptyAt = impl_->activationAt = std::string::npos;
    impl_->documentSelection = false;
    impl_->view = {};
    impl_->refresh();
    impl_->reload();
}
std::string DocumentEditor::markdown() const {
    return document().markdown();
}
const Document &DocumentEditor::document() const {
    impl_->refresh();
    return impl_->doc;
}
void DocumentEditor::setMode(DocumentMode mode) {
    auto &s = *impl_;
    if (s.mode != mode && (mode == DocumentMode::source || mode == DocumentMode::split)) {
        const auto &text = document().markdown();
        s.source.native().SelectRegion(position(text, s.first), position(text, s.last));
        s.source.native().ScrollToLine(position(text, s.first).line);
    }
    s.mode = mode;
}
DocumentMode DocumentEditor::mode() const {
    return impl_->mode;
}
bool DocumentEditor::select(std::size_t first, std::size_t last) {
    const auto &value = document().markdown();
    if (!boundary(value, first) || !boundary(value, last))
        return false;
    impl_->first = first;
    impl_->last = last;
    impl_->source.native().SelectRegion(position(value, first), position(value, last));
    return true;
}
std::pair<std::size_t, std::size_t> DocumentEditor::selection() const {
    return {impl_->first, impl_->last};
}
void DocumentEditor::focus() {
    impl_->focusAt = std::min(impl_->last, document().markdown().size());
    impl_->documentSelection = false;
    if (impl_->mode == DocumentMode::source || impl_->mode == DocumentMode::split)
        impl_->source.native().SetFocus();
}
bool DocumentEditor::insert(const std::string &value) {
    auto &s = *impl_;
    return s.replace(std::min(s.first, s.last), std::max(s.first, s.last), value);
}
bool DocumentEditor::canUndo() const {
    return impl_->source.native().CanUndo();
}
bool DocumentEditor::canRedo() const {
    return impl_->source.native().CanRedo();
}
bool DocumentEditor::command(DocumentCommand command, const std::string &argument) {
    auto &s = *impl_;
    if (command == DocumentCommand::find) {
        setMode(DocumentMode::source);
        s.source.native().OpenFindReplaceWindow();
        return true;
    }
    if (s.readOnly)
        return false;
    if (command == DocumentCommand::undo || command == DocumentCommand::redo) {
        const bool undo = command == DocumentCommand::undo;
        if (!(undo ? canUndo() : canRedo()))
            return false;
        if (undo)
            s.source.native().Undo();
        else
            s.source.native().Redo();
        s.changed = true;
        s.reload();
        return true;
    }
    const auto value = markdown();
    auto first = std::min(s.first, s.last), last = std::max(s.first, s.last);
    if (last > value.size())
        return false;
    if (command == DocumentCommand::table) {
        // After the block that holds the selection, between blank lines.
        auto at = last;
        for (const auto &block : s.doc.blocks()) {
            const auto range = rewriteRange(block, value);
            if (block.sourceBegin <= block.sourceEnd && range.first <= last && last <= range.second)
                at = range.second;
        }
        const auto next = value.find_first_not_of("\r\n", at);
        const auto after = std::min(next, value.size());
        const auto breaks =
            std::count(value.begin() + std::ptrdiff_t(at), value.begin() + std::ptrdiff_t(after), '\n');
        std::string table = "| A | B |\n| --- | --- |\n|   |   |";
        if (value.find_first_not_of("\r\n") < at)
            table.insert(0, "\n\n");
        table.append(std::size_t(std::max<std::ptrdiff_t>(0, (next == std::string::npos ? 1 : 2) - breaks)),
                     '\n');
        if (!s.replace(at, at, s.lines(table)))
            return false;
        s.first = s.last;
        return true;
    }
    const unsigned flag = command == DocumentCommand::bold        ? documentBold
                          : command == DocumentCommand::italic    ? documentItalic
                          : command == DocumentCommand::underline ? documentUnderline
                          : command == DocumentCommand::strike    ? documentStrike
                          : command == DocumentCommand::spoiler   ? documentSpoiler
                          : command == DocumentCommand::code      ? documentMono
                                                                  : 0;
    std::string open, close;
    switch (command) {
    case DocumentCommand::bold:
        open = close = "**";
        break;
    case DocumentCommand::italic:
        open = close = "*";
        break;
    case DocumentCommand::underline:
        open = "<u>";
        close = "</u>";
        break;
    case DocumentCommand::strike:
        open = close = "~~";
        break;
    case DocumentCommand::spoiler:
        open = close = "||";
        break;
    case DocumentCommand::code:
        open = close = "`";
        break;
    case DocumentCommand::link:
        open = "[";
        close = "](" + destination({DocumentInlineKind::link, "", argument}) + ")";
        break;
    default:
        return s.formatLines(command);
    }
    // In Live, change the rich spans instead of inserting delimiters into a possibly
    // escaped/entity-encoded source range. Source mode intentionally edits raw Markdown.
    if (s.mode == DocumentMode::live && first != last && (flag || command == DocumentCommand::link)) {
        s.refresh();
        // Delimiters must touch the text: leave out the blanks around it.
        while (first < last && std::isspace(static_cast<unsigned char>(value[first])))
            ++first;
        while (last > first && std::isspace(static_cast<unsigned char>(value[last - 1])))
            --last;
        if (first == last)
            return false;
        for (std::size_t index = 0; index < s.doc.blocks().size(); ++index) {
            const auto &block = s.doc.blocks()[index];
            if (block.kind == DocumentBlockKind::code && first >= block.sourceBegin &&
                last <= block.sourceEnd)
                return false;
            if (first >= block.sourceEnd || last <= block.sourceBegin ||
                block.kind == DocumentBlockKind::code || block.kind == DocumentBlockKind::table)
                continue;
            const auto range = rewriteRange(block, value);
            if (first < range.first || last > range.second)
                continue;
            first = std::max(first, block.sourceBegin);
            last = std::min(last, block.sourceEnd);
            bool remove = flag != 0, found = false;
            for (const auto &run : block.inlines)
                if (run.sourceEnd > first && run.sourceBegin < last) {
                    found = true;
                    remove = remove && (run.style & flag) != 0;
                }
            if (!found)
                return false;
            std::vector<DocumentInline> runs;
            std::size_t flat = 0, visibleFirst = 0, visibleLast = 0;
            bool haveFirst = false;
            for (const auto &run : block.inlines) {
                if (run.sourceEnd <= first || run.sourceBegin >= last ||
                    run.kind == DocumentInlineKind::image) {
                    runs.push_back(run);
                    flat += run.text.size();
                    continue;
                }
                const bool exact = run.sourceEnd - run.sourceBegin == run.text.size();
                const auto a = exact && first > run.sourceBegin ? first - run.sourceBegin : 0;
                const auto b = exact ? std::min(run.text.size(), last - run.sourceBegin) : run.text.size();
                if (!haveFirst) {
                    visibleFirst = flat + a;
                    haveFirst = true;
                }
                visibleLast = flat + b;
                if (a) {
                    auto copy = run;
                    copy.text.resize(a);
                    runs.push_back(copy);
                }
                auto selected = run;
                selected.text = run.text.substr(a, b - a);
                if (flag)
                    selected.style = remove ? selected.style & ~flag : selected.style | flag;
                else
                    selected.target = argument;
                runs.push_back(std::move(selected));
                if (b < run.text.size()) {
                    auto copy = run;
                    copy.text.erase(0, b);
                    runs.push_back(copy);
                }
                flat += run.text.size();
            }
            const auto selected = value.substr(first, last - first);
            std::string replacement;
            if (!remove)
                replacement = value.substr(range.first, first - range.first) + open + selected + close +
                              value.substr(last, range.second - last);
            else if (delimited(value, first, last, open, close))
                replacement = value.substr(range.first, first - open.size() - range.first) + selected +
                              value.substr(last + close.size(), range.second - last - close.size());
            // Spell the whole block again only when the delimiters alone do not give that result.
            if (replacement.empty() || !shows(replacement, block.kind, runs))
                replacement =
                    s.lines(liveMarkup(block, markers(block, value, range.first), RichText(std::move(runs))));
            if (!s.replace(range.first, range.second, replacement))
                return false;
            s.refresh();
            if (index < s.doc.blocks().size()) {
                const auto &updated = s.doc.blocks()[index];
                auto sourcePosition = [&](std::size_t position, bool right) {
                    std::size_t cursor = 0;
                    for (const auto &run : updated.inlines) {
                        if (position < cursor + run.text.size() ||
                            (!right && position == cursor + run.text.size()))
                            return run.sourceBegin +
                                   std::min(position - cursor, run.sourceEnd - run.sourceBegin);
                        cursor += run.text.size();
                    }
                    return updated.sourceEnd;
                };
                s.first = sourcePosition(visibleFirst, true);
                s.last = sourcePosition(visibleLast, false);
            }
            s.reload();
            return true;
        }
    }
    const auto selected = first == last ? tr("Text") : value.substr(first, last - first);
    if (delimited(value, first, last, open, close))
        return s.replace(first - open.size(), last + close.size(), selected);
    const bool ok = s.replace(first, last, open + selected + close);
    if (ok) {
        s.first = first + open.size();
        s.last = s.first + selected.size();
        s.reload();
    }
    return ok;
}
DocumentEditorResult DocumentEditor::draw(const char *id, ImVec2 size, const DocumentEditorOptions &options) {
    ScopedID scope{id};
    auto &s = *impl_;
    s.readOnly = options.readOnly;
    s.source.setReadOnly(options.readOnly);
    s.refresh();
    DocumentEditorResult result;
    if (size.y <= 0)
        size.y = dp(480);
    if (size.x <= 0)
        size.x = ImGui::GetContentRegionAvail().x;
    ImGui::BeginChild("##editor", size);
    if (options.spelling &&
        (s.spellingDocument != s.doc.revision() || s.spellingRevision != options.spellingRevision ||
         s.spellingLanguage != options.spellingLanguage)) {
        s.issues = options.spelling(s.doc.markdown(), options.spellingLanguage);
        if (s.issues.size() > 4096)
            s.issues.resize(4096);
        const auto &raw = s.doc.markdown();
        s.issues.erase(std::remove_if(s.issues.begin(), s.issues.end(),
                                      [&](const auto &issue) {
                                          return issue.begin >= issue.end || !boundary(raw, issue.begin) ||
                                                 !boundary(raw, issue.end);
                                      }),
                       s.issues.end());
        s.spellingDocument = s.doc.revision();
        s.spellingRevision = options.spellingRevision;
        s.spellingLanguage = options.spellingLanguage;
    } else if (!options.spelling)
        s.issues.clear();
    if (options.modeSelector) {
        const char *labels[]{"Live", "Side by side", "Source", "Reading"};
        int mode = int(s.mode);
        ImGui::SetNextItemWidth(dp(170));
        std::vector<std::string> translated;
        const char *items[4];
        for (int n = 0; n < 4; ++n) {
            translated.push_back(tr(labels[n]));
        }
        for (int n = 0; n < 4; ++n)
            items[n] = translated[n].c_str();
        if (ImGui::Combo("##mode", &mode, items, 4))
            setMode(DocumentMode(mode));
    }
    bool linkRequested = s.openLink;
    s.openLink = false;
    if (options.toolbar) {
        ImGui::BeginDisabled(options.readOnly);
        const std::pair<const char *, DocumentCommand> buttons[]{{"Bold", DocumentCommand::bold},
                                                                 {"Italic", DocumentCommand::italic},
                                                                 {"Underline", DocumentCommand::underline},
                                                                 {"Strikethrough", DocumentCommand::strike},
                                                                 {"Spoiler", DocumentCommand::spoiler},
                                                                 {"Code", DocumentCommand::code},
                                                                 {"Task list", DocumentCommand::task},
                                                                 {"Undo", DocumentCommand::undo},
                                                                 {"Redo", DocumentCommand::redo}};
        const char *glyphs[]{"B", "I", "U", "S", "||", "</>", icon::check, icon::undo, icon::redo};
        if (options.modeSelector)
            ImGui::SameLine();
        for (std::size_t n = 0; n < std::size(buttons); ++n) {
            if (n)
                ImGui::SameLine(0, dp(2));
            if (iconButton(glyphs[n], tr(buttons[n].first).c_str()))
                command(buttons[n].second);
        }
        ImGui::SameLine(0, dp(2));
        if (iconButton(icon::more, tr("More formatting").c_str()))
            ImGui::OpenPopup("##formatMore");
        if (ImGui::BeginPopup("##formatMore")) {
            const std::pair<const char *, DocumentCommand> extra[]{
                {"Heading 1", DocumentCommand::heading1},     {"Heading 2", DocumentCommand::heading2},
                {"Heading 3", DocumentCommand::heading3},     {"Bullet list", DocumentCommand::bullet},
                {"Numbered list", DocumentCommand::numbered}, {"Quote", DocumentCommand::quote},
                {"Indent", DocumentCommand::indent},          {"Outdent", DocumentCommand::outdent},
                {"Insert table", DocumentCommand::table}};
            for (const auto &item : extra)
                if (ImGui::Selectable(tr(item.first).c_str()))
                    command(item.second);
            if (ImGui::Selectable(tr("Insert link").c_str()))
                linkRequested = true;
            ImGui::EndPopup();
        }
        ImGui::EndDisabled();
    }
    if (!s.issues.empty()) {
        if (ghostButton(trLabel("Spelling suggestions").c_str()))
            ImGui::OpenPopup("##spelling");
        if (ImGui::BeginPopup("##spelling")) {
            ImGui::BeginDisabled(options.readOnly);
            for (std::size_t n = 0; n < s.issues.size(); ++n) {
                ScopedID issueId{int(n)};
                const auto &issue = s.issues[n];
                if (ImGui::BeginMenu(issue.word.c_str())) {
                    for (std::size_t j = 0; j < std::min<std::size_t>(16, issue.suggestions.size()); ++j)
                        if (ImGui::Selectable(issue.suggestions[j].c_str())) {
                            s.replace(issue.begin, issue.end, issue.suggestions[j]);
                            s.reload();
                        }
                    ImGui::EndMenu();
                }
            }
            ImGui::EndDisabled();
            ImGui::EndPopup();
        }
    }
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows | ImGuiFocusedFlags_NoPopupHierarchy)) {
        auto &io = ImGui::GetIO();
        const bool mod = (io.KeyCtrl || io.KeySuper) && !io.KeyAlt; // AltGr is Ctrl+Alt
        const bool grid = s.mode == DocumentMode::live && s.gridFocused;
        if (mod && s.mode == DocumentMode::live && !(grid && GImGui->ActiveId)) {
            if (ImGui::IsKeyPressed(ImGuiKey_Y))
                command(DocumentCommand::redo);
            if (ImGui::IsKeyPressed(ImGuiKey_Z))
                command(io.KeyShift ? DocumentCommand::redo : DocumentCommand::undo);
        }
        if (mod && !grid) {
            if (ImGui::IsKeyPressed(ImGuiKey_B))
                command(DocumentCommand::bold);
            if (ImGui::IsKeyPressed(ImGuiKey_I))
                command(DocumentCommand::italic);
            if (ImGui::IsKeyPressed(ImGuiKey_U))
                command(DocumentCommand::underline);
            if (ImGui::IsKeyPressed(ImGuiKey_E))
                command(DocumentCommand::code);
            if (ImGui::IsKeyPressed(ImGuiKey_K))
                linkRequested = true;
            if (io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_X))
                command(DocumentCommand::strike);
            if (ImGui::IsKeyPressed(ImGuiKey_F))
                command(DocumentCommand::find);
            bool pasted = false;
            if (!options.readOnly && !io.KeyShift && ImGui::IsKeyPressed(ImGuiKey_V) && options.pasteRich) {
                const auto value = options.pasteRich();
                if (!value.empty()) {
                    ImGui::SetKeyOwner(ImGuiKey_V, ImGui::GetID("##richPaste"),
                                       ImGuiInputFlags_LockThisFrame);
                    insert(value);
                    if (s.mode == DocumentMode::live)
                        s.focusAt = s.first = s.last; // go on typing after the pasted text
                    s.reload();
                    pasted = true;
                }
            }
            if (!pasted && !options.readOnly && !io.KeyShift && s.first != s.last &&
                ImGui::IsKeyPressed(ImGuiKey_V)) {
                const char *clipboard = ImGui::GetClipboardText();
                const std::string url = clipboard ? clipboard : "";
                if ((url.rfind("https://", 0) == 0 || url.rfind("http://", 0) == 0) &&
                    url.find_first_of("\r\n<> ") == std::string::npos) {
                    ImGui::SetKeyOwner(ImGuiKey_V, ImGui::GetID("##urlPaste"), ImGuiInputFlags_LockThisFrame);
                    command(DocumentCommand::link, url);
                }
            }
            if (io.KeyShift) {
                if (ImGui::IsKeyPressed(ImGuiKey_1))
                    command(DocumentCommand::heading1);
                if (ImGui::IsKeyPressed(ImGuiKey_2))
                    command(DocumentCommand::heading2);
                if (ImGui::IsKeyPressed(ImGuiKey_3))
                    command(DocumentCommand::heading3);
                if (ImGui::IsKeyPressed(ImGuiKey_7))
                    command(DocumentCommand::numbered);
                if (ImGui::IsKeyPressed(ImGuiKey_8))
                    command(DocumentCommand::bullet);
                if (ImGui::IsKeyPressed(ImGuiKey_9))
                    command(DocumentCommand::task);
                if (ImGui::IsKeyPressed(ImGuiKey_Period))
                    command(DocumentCommand::quote);
            } else {
                if (ImGui::IsKeyPressed(ImGuiKey_1))
                    setMode(DocumentMode::live);
                if (ImGui::IsKeyPressed(ImGuiKey_2))
                    setMode(DocumentMode::split);
                if (ImGui::IsKeyPressed(ImGuiKey_3))
                    setMode(DocumentMode::source);
                if (ImGui::IsKeyPressed(ImGuiKey_4))
                    setMode(DocumentMode::reading);
            }
        }
    }
    if (linkRequested && !options.readOnly)
        ImGui::OpenPopup("##insertLink");
    if (ImGui::BeginPopup("##insertLink")) {
        ImGui::InputText(trLabel("URL").c_str(), s.link.data(), s.link.size());
        if (primaryButton(trLabel("Insert").c_str())) {
            command(DocumentCommand::link, s.link.data());
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
    auto room = ImGui::GetContentRegionAvail();
    s.refresh();
    auto docOptions = options.document;
    docOptions.tasks = !options.readOnly;
    docOptions.resizeImages = !options.readOnly;
    if (s.mode == DocumentMode::live)
        result.document = s.live("##live", room, docOptions);
    else if (s.mode == DocumentMode::reading)
        result.document = documentView("##read", s.view, s.doc, room, docOptions);
    else {
        s.source.native().SetShowLineNumbersEnabled(options.lineNumbers);
        const bool split = s.mode == DocumentMode::split;
        const auto before = s.source.native().GetTextRevision();
        s.source.draw("##source", {split ? room.x * .5f : room.x, room.y});
        const auto selection = s.source.native().GetMainCursorSelection();
        s.refresh();
        if (s.selectionRevision != s.parsedRevision || s.sourceSelection.start != selection.start ||
            s.sourceSelection.end != selection.end) {
            s.sourceFirst = s.offset(selection.start);
            s.sourceLast = selection.start == selection.end ? s.sourceFirst : s.offset(selection.end);
            s.sourceSelection = selection;
            s.selectionRevision = s.parsedRevision;
        }
        s.first = s.sourceFirst;
        s.last = s.sourceLast;
        if (before != s.parsedRevision)
            s.changed = true;
        if (split) {
            ImGui::SameLine();
            docOptions.scrollToSource =
                s.offset(s.source.native().VisPos2DocPos({s.source.native().GetFirstVisibleRow(), 0}));
            result.document = documentView(
                "##preview", s.view, s.doc,
                {std::max(dp(1), room.x * .5f - ImGui::GetStyle().ItemSpacing.x), room.y}, docOptions);
        }
    }
    if (result.document.taskOffset != std::string::npos && !options.readOnly) {
        const auto selection = std::make_pair(s.first, s.last);
        s.replace(result.document.taskOffset, result.document.taskOffset + 1,
                  result.document.taskChecked ? "x" : " ");
        std::tie(s.first, s.last) = selection;
    }
    if (options.drop && !options.readOnly) {
        auto *window = ImGui::GetCurrentWindow();
        if (ImGui::BeginDragDropTargetCustom(window->InnerRect, ImGui::GetID("##documentDrop"))) {
            if (const auto *payload = ImGui::AcceptDragDropPayload(options.dropType.c_str())) {
                const auto value = options.drop(
                    {static_cast<const unsigned char *>(payload->Data), std::size_t(payload->DataSize)});
                if (!value.empty())
                    insert(value);
            }
            ImGui::EndDragDropTarget();
        }
    }
    const auto formatName = "##documentFormat" + std::to_string(ImGui::GetID("##editor"));
    const auto *formatWindow = ImGui::FindWindowByName(formatName.c_str());
    const bool formatFocused =
        formatWindow && GImGui->NavWindow && formatWindow->RootWindow == GImGui->NavWindow->RootWindow;
    if (options.floatingToolbar && !options.readOnly && s.mode == DocumentMode::live && s.first != s.last &&
        (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) || formatFocused)) {
        const auto selection = std::make_pair(s.first, s.last);
        const auto *viewport = ImGui::GetMainViewport();
        if (selection != s.floatingSelection) {
            s.floatingSelection = selection;
            const auto mouse = ImGui::GetIO().MousePos;
            s.floatingPosition = {
                std::clamp(mouse.x, viewport->WorkPos.x,
                           viewport->WorkPos.x + std::max(0.f, viewport->WorkSize.x - dp(330))),
                std::clamp(mouse.y - dp(42), viewport->WorkPos.y,
                           viewport->WorkPos.y + std::max(0.f, viewport->WorkSize.y - dp(50)))};
        }
        ImGui::SetNextWindowPos(s.floatingPosition, ImGuiCond_Always);
        if (ImGui::Begin(formatName.c_str(), nullptr,
                         ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoSavedSettings |
                             ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing)) {
            ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
            const char *glyphs[]{"B", "I", "U", "S", "</>", "||", icon::connect};
            const char *tips[]{"Bold", "Italic",  "Underline",  "Strikethrough",
                               "Code", "Spoiler", "Insert link"};
            const DocumentCommand commands[]{DocumentCommand::bold,      DocumentCommand::italic,
                                             DocumentCommand::underline, DocumentCommand::strike,
                                             DocumentCommand::code,      DocumentCommand::spoiler,
                                             DocumentCommand::link};
            for (std::size_t n = 0; n < std::size(commands); ++n) {
                if (n)
                    ImGui::SameLine(0, dp(2));
                if (iconButton(glyphs[n], tr(tips[n]).c_str())) {
                    if (commands[n] == DocumentCommand::link) {
                        s.openLink = true;
                    } else
                        command(commands[n]);
                }
            }
        }
        ImGui::End();
    }
    result.changed = s.changed;
    s.changed = false;
    ImGui::EndChild();
    return result;
}
} // namespace cyui
