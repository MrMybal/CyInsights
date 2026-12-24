#include "cyui/modules/DocumentIO.h"
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4668) // miniz tests optional configuration macros with #if.
#endif
#include "../../third_party/miniz/miniz_tinfl.h"
#if defined(_MSC_VER)
#pragma warning(pop)
#endif
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
namespace cyui {
namespace detail {
std::string decodeDocumentEntity(const std::string &);
}
namespace {
using Bytes = std::vector<unsigned char>;
[[noreturn]] void malformed() {
    throw std::invalid_argument("Malformed or unsupported document archive");
}
void utf8(std::string &s, unsigned cp) {
    if (cp < 128)
        s += char(cp);
    else if (cp < 2048) {
        s += char(0xc0 | (cp >> 6));
        s += char(0x80 | (cp & 63));
    } else if (cp < 65536) {
        s += char(0xe0 | (cp >> 12));
        s += char(0x80 | ((cp >> 6) & 63));
        s += char(0x80 | (cp & 63));
    } else {
        s += char(0xf0 | (cp >> 18));
        s += char(0x80 | ((cp >> 12) & 63));
        s += char(0x80 | ((cp >> 6) & 63));
        s += char(0x80 | (cp & 63));
    }
}
unsigned readChar(const std::string &s, std::size_t &at) {
    const unsigned char a = static_cast<unsigned char>(s[at++]);
    if (a < 128)
        return a;
    const unsigned n = a >= 0xf0 ? 3 : a >= 0xe0 ? 2 : a >= 0xc2 ? 1 : 0;
    if (!n || at + n > s.size())
        malformed();
    unsigned cp = a & ((1u << (6 - n)) - 1);
    for (unsigned i = 0; i < n; ++i) {
        const unsigned char c = static_cast<unsigned char>(s[at++]);
        if ((c & 0xc0) != 0x80)
            malformed();
        cp = (cp << 6) | (c & 63);
    }
    if (cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff) || (n == 1 && cp < 128) || (n == 2 && cp < 2048) ||
        (n == 3 && cp < 65536))
        malformed();
    return cp;
}
unsigned u16(ArrayView<unsigned char> b, std::size_t p) {
    if (p > b.count || b.count - p < 2)
        malformed();
    return b[p] | (unsigned(b[p + 1]) << 8);
}
std::uint32_t u32(ArrayView<unsigned char> b, std::size_t p) {
    return u16(b, p) | (std::uint32_t(u16(b, p + 2)) << 16);
}
void put16(Bytes &b, std::size_t n) {
    b.push_back(static_cast<unsigned char>(n & 255));
    b.push_back(static_cast<unsigned char>((n >> 8) & 255));
}
void put32(Bytes &b, std::uint32_t n) {
    put16(b, n & 65535);
    put16(b, n >> 16);
}
std::uint32_t crc(ArrayView<unsigned char> data) {
    std::uint32_t value = ~0u;
    for (std::size_t i = 0; i < data.count; ++i) {
        value ^= data[i];
        for (int n = 0; n < 8; ++n)
            value = (value >> 1) ^ (0xedb88320u & std::uint32_t(0 - int(value & 1)));
    }
    return ~value;
}
std::string lower(std::string value) {
    for (auto &c : value)
        c = char(std::tolower(static_cast<unsigned char>(c)));
    return value;
}
void checkSize(std::size_t value, std::size_t max) {
    if (value > max)
        throw std::length_error("Document resource budget exceeded");
}
std::string attr(const std::string &tag, const std::string &key) {
    const char *blanks = " \t\r\n\f";
    const auto skip = [&](std::size_t from) {
        return std::min(tag.find_first_not_of(blanks, from), tag.size());
    };
    for (auto at = std::min(tag.find_first_of(blanks), tag.size()); (at = skip(at)) < tag.size();) {
        const auto end = std::min(tag.find_first_of(" \t\r\n\f=", at + 1), tag.size());
        const auto name = lower(tag.substr(at, end - at));
        at = skip(end);
        if (at == tag.size() || tag[at] != '=')
            continue;
        at = skip(at + 1);
        const char quote = at < tag.size() && (tag[at] == '"' || tag[at] == '\'') ? tag[at++] : '\0';
        const auto close = std::min(quote ? tag.find(quote, at) : tag.find_first_of(blanks, at), tag.size());
        if (name == key)
            return tag.substr(at, close - at);
        at = std::min(close + (quote != 0), tag.size());
    }
    return {};
}
} // namespace
bool documentAssetPath(const std::string &path) {
    if (path.empty() || path.size() > 4096 || path[0] == '/' ||
        path.find_first_of("\\:\0", 0, 3) != std::string::npos)
        return false;
    std::size_t at = 0;
    while (at < path.size()) {
        auto end = path.find('/', at);
        if (end == std::string::npos)
            end = path.size();
        const auto piece = path.substr(at, end - at);
        if (piece.empty() || piece == "." || piece == ".." || piece.back() == '.' || piece.back() == ' ')
            return false;
        for (unsigned char c : piece)
            if (c < 32 || c == 127)
                return false;
        at = end + 1;
    }
    return true;
}
DocumentPackage decodeMarkdown(ArrayView<unsigned char> bytes) {
    checkSize(bytes.count, 32 * 1024 * 1024);
    DocumentPackage doc;
    std::size_t at = 0;
    if (bytes.count >= 3 && bytes[0] == 0xef && bytes[1] == 0xbb && bytes[2] == 0xbf) {
        doc.bom = true;
        at = 3;
    } else if (bytes.count >= 2 &&
               ((bytes[0] == 0xff && bytes[1] == 0xfe) || (bytes[0] == 0xfe && bytes[1] == 0xff))) {
        doc.bom = true;
        doc.encoding = bytes[0] == 0xff ? DocumentEncoding::utf16LE : DocumentEncoding::utf16BE;
        at = 2;
    }
    if (doc.encoding == DocumentEncoding::utf8) {
        if (bytes.count > at)
            doc.markdown.assign(reinterpret_cast<const char *>(bytes.data + at), bytes.count - at);
        std::size_t offset = 0;
        while (offset < doc.markdown.size())
            readChar(doc.markdown, offset);
    } else {
        if ((bytes.count - at) % 2)
            malformed();
        auto word = [&](std::size_t p) {
            return doc.encoding == DocumentEncoding::utf16LE ? u16(bytes, p)
                                                             : unsigned(bytes[p]) * 256 + bytes[p + 1];
        };
        while (at < bytes.count) {
            unsigned cp = word(at);
            at += 2;
            if (cp >= 0xd800 && cp <= 0xdbff) {
                if (at == bytes.count)
                    malformed();
                const auto lo = word(at);
                at += 2;
                if (lo < 0xdc00 || lo > 0xdfff)
                    malformed();
                cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
            } else if (cp >= 0xdc00 && cp <= 0xdfff)
                malformed();
            utf8(doc.markdown, cp);
        }
    }
    return doc;
}
std::vector<unsigned char> encodeMarkdown(const DocumentPackage &doc) {
    checkSize(doc.markdown.size(), 32 * 1024 * 1024);
    Bytes out;
    if (doc.encoding == DocumentEncoding::utf8) {
        if (doc.bom)
            out = {0xef, 0xbb, 0xbf};
        out.insert(out.end(), doc.markdown.begin(), doc.markdown.end());
        return out;
    }
    auto word = [&](unsigned value) {
        if (doc.encoding == DocumentEncoding::utf16LE)
            put16(out, value);
        else {
            out.push_back(static_cast<unsigned char>(value >> 8));
            out.push_back(static_cast<unsigned char>(value & 255));
        }
    };
    if (doc.bom)
        word(0xfeff);
    std::size_t at = 0;
    while (at < doc.markdown.size()) {
        auto cp = readChar(doc.markdown, at);
        if (cp < 0x10000)
            word(cp);
        else {
            cp -= 0x10000;
            word(0xd800 + (cp >> 10));
            word(0xdc00 + (cp & 1023));
        }
    }
    return out;
}
std::vector<DocumentAsset> readDocumentArchive(ArrayView<unsigned char> bytes,
                                               const DocumentIOLimits &limit) {
    checkSize(bytes.count, limit.archiveBytes);
    if (bytes.count < 22)
        malformed();
    std::size_t eocd = bytes.count - 22;
    for (;;) {
        if (u32(bytes, eocd) == 0x06054b50 && eocd + 22 + u16(bytes, eocd + 20) == bytes.count)
            break;
        if (eocd == 0 || bytes.count - eocd > 65557)
            malformed();
        --eocd;
    }
    if (u16(bytes, eocd + 4) || u16(bytes, eocd + 6) || u16(bytes, eocd + 8) != u16(bytes, eocd + 10))
        malformed();
    const auto count = u16(bytes, eocd + 10);
    checkSize(count, limit.entries);
    const auto central = u32(bytes, eocd + 16), centralSize = u32(bytes, eocd + 12);
    if (central > eocd || centralSize > eocd - central || central + centralSize != eocd)
        malformed();
    std::unordered_map<std::string, Bytes> files;
    std::unordered_set<std::string> names;
    std::size_t cursor = central, total = 0;
    for (unsigned entry = 0; entry < count; ++entry) {
        if (u32(bytes, cursor) != 0x02014b50)
            malformed();
        const auto flags = u16(bytes, cursor + 8), method = u16(bytes, cursor + 10);
        const auto compressed = u32(bytes, cursor + 20), expanded = u32(bytes, cursor + 24),
                   nameSize = u16(bytes, cursor + 28), extra = u16(bytes, cursor + 30),
                   comment = u16(bytes, cursor + 32), local = u32(bytes, cursor + 42);
        const auto mode = u32(bytes, cursor + 38) >> 16;
        if ((mode & 0170000) == 0120000)
            malformed();
        if (flags & 1 || method != 0 && method != 8 || cursor > eocd ||
            eocd - cursor < 46u + nameSize + extra + comment || u16(bytes, cursor + 34))
            malformed();
        std::string name(reinterpret_cast<const char *>(bytes.data + cursor + 46), nameSize);
        cursor += 46u + nameSize + extra + comment;
        if (!name.empty() && name.back() == '/') {
            if (!documentAssetPath(name.substr(0, name.size() - 1)))
                malformed();
            continue;
        }
        if (!documentAssetPath(name) || !names.insert(lower(name)).second)
            malformed();
        checkSize(expanded, limit.entryBytes);
        if (expanded > limit.expandedBytes - total)
            throw std::length_error("Archive expansion budget exceeded");
        total += expanded;
        if (local >= central || u32(bytes, local) != 0x04034b50 || u16(bytes, local + 6) != flags ||
            u16(bytes, local + 8) != method)
            malformed();
        const auto localName = u16(bytes, local + 26), localExtra = u16(bytes, local + 28);
        const std::size_t data = std::size_t(local) + 30 + localName + localExtra;
        if (data > central || compressed > central - data || localName != nameSize ||
            std::memcmp(bytes.data + local + 30, name.data(), nameSize))
            malformed();
        Bytes decoded(expanded);
        if (method == 0) {
            if (compressed != expanded)
                malformed();
            if (expanded)
                std::memcpy(decoded.data(), bytes.data + data, expanded);
        } else {
            unsigned char empty = 0;
            const auto got = tinfl_decompress_mem_to_mem(decoded.empty() ? &empty : decoded.data(),
                                                         std::max<std::size_t>(1, expanded),
                                                         bytes.data + data, compressed, 0);
            if (got != expanded)
                malformed();
        }
        if (crc(decoded) != u32(bytes, cursor - (46u + nameSize + extra + comment) + 16))
            malformed();
        files.emplace(std::move(name), std::move(decoded));
    }
    if (cursor != eocd)
        malformed();
    std::vector<DocumentAsset> entries;
    for (auto &file : files)
        entries.push_back({file.first, std::move(file.second)});
    std::sort(entries.begin(), entries.end(), [](const auto &a, const auto &b) { return a.path < b.path; });
    return entries;
}
DocumentPackage readCyMD(ArrayView<unsigned char> bytes, const DocumentIOLimits &limit) {
    std::unordered_map<std::string, Bytes> files;
    for (auto &entry : readDocumentArchive(bytes, limit))
        files.emplace(entry.path, std::move(entry.bytes));
    if (!files.count("document.md"))
        malformed();
    if (files.count("mimetype") &&
        std::string(files["mimetype"].begin(), files["mimetype"].end()) != "application/x-cymd")
        malformed();
    auto doc = decodeMarkdown(files["document.md"]);
    if (files.count("previews.json"))
        doc.previews.assign(files["previews.json"].begin(), files["previews.json"].end());
    if (files.count("manifest.json"))
        doc.manifest.assign(files["manifest.json"].begin(), files["manifest.json"].end());
    for (auto &entry : files)
        if (entry.first != "document.md" && entry.first != "manifest.json" && entry.first != "mimetype" &&
            entry.first != "previews.json")
            doc.assets.push_back({entry.first, std::move(entry.second)});
    std::sort(doc.assets.begin(), doc.assets.end(),
              [](const auto &a, const auto &b) { return a.path < b.path; });
    return doc;
}
std::vector<unsigned char> writeCyMD(const DocumentPackage &doc, const DocumentIOLimits &limit) {
    auto bytes = [](const std::string &s) { return Bytes(s.begin(), s.end()); };
    std::vector<DocumentAsset> entries{
        {"mimetype", bytes("application/x-cymd")},
        {"manifest.json",
         bytes(doc.manifest.empty()
                   ? "{\"format\":\"cymd\",\"version\":1,\"main\":\"document.md\",\"generator\":\"CyUI\"}"
                   : doc.manifest)},
        {"document.md", bytes(doc.markdown)},
        {"previews.json", bytes(doc.previews)}};
    entries.insert(entries.end(), doc.assets.begin(), doc.assets.end());
    return writeDocumentArchive(entries, limit);
}
std::vector<unsigned char> writeDocumentArchive(const std::vector<DocumentAsset> &entries,
                                                const DocumentIOLimits &limit) {
    checkSize(entries.size(), std::min<std::size_t>(65534, limit.entries));
    Bytes out, central;
    std::unordered_set<std::string> names;
    std::size_t total = 0;
    for (const auto &entry : entries) {
        if (!documentAssetPath(entry.path) || !names.insert(lower(entry.path)).second)
            malformed();
        checkSize(entry.path.size(), 65535);
        checkSize(entry.bytes.size(), std::min<std::size_t>(limit.entryBytes, 0xffffffffu));
        if (entry.bytes.size() > limit.expandedBytes - total)
            throw std::length_error("Archive expansion budget exceeded");
        total += entry.bytes.size();
        const auto offset = out.size(), size = entry.bytes.size();
        const auto checksum = crc(entry.bytes);
        put32(out, 0x04034b50);
        put16(out, 20);
        put16(out, 0x800);
        put16(out, 0);
        put32(out, 0);
        put32(out, checksum);
        put32(out, std::uint32_t(size));
        put32(out, std::uint32_t(size));
        put16(out, entry.path.size());
        put16(out, 0);
        out.insert(out.end(), entry.path.begin(), entry.path.end());
        out.insert(out.end(), entry.bytes.begin(), entry.bytes.end());
        put32(central, 0x02014b50);
        put16(central, 20);
        put16(central, 20);
        put16(central, 0x800);
        put16(central, 0);
        put32(central, 0);
        put32(central, checksum);
        put32(central, std::uint32_t(size));
        put32(central, std::uint32_t(size));
        put16(central, entry.path.size());
        put16(central, 0);
        put16(central, 0);
        put16(central, 0);
        put16(central, 0);
        put32(central, 0);
        put32(central, std::uint32_t(offset));
        central.insert(central.end(), entry.path.begin(), entry.path.end());
        checkSize(out.size() + central.size() + 22, limit.archiveBytes);
    }
    const auto offset = out.size();
    out.insert(out.end(), central.begin(), central.end());
    put32(out, 0x06054b50);
    put16(out, 0);
    put16(out, 0);
    put16(out, entries.size());
    put16(out, entries.size());
    put32(out, std::uint32_t(central.size()));
    put32(out, std::uint32_t(offset));
    put16(out, 0);
    return out;
}
std::string documentPackageHtml(const DocumentPackage &package, const std::string &title) {
    Document doc;
    doc.setMarkdown(package.markdown);
    std::string output = documentHtml(doc, title);
    constexpr char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    for (const auto &asset : package.assets) {
        if (!documentAssetPath(asset.path))
            malformed();
        checkSize(asset.bytes.size(), 32 * 1024 * 1024);
        std::string escapedPath;
        for (char c : asset.path) {
            if (c == '&')
                escapedPath += "&amp;";
            else if (c == '\"')
                escapedPath += "&quot;";
            else if (c == '<')
                escapedPath += "&lt;";
            else if (c == '>')
                escapedPath += "&gt;";
            else
                escapedPath += c;
        }
        const auto quoted = "\"" + escapedPath + "\"";
        if (output.find(quoted) == std::string::npos)
            continue;
        const auto dot = asset.path.rfind('.');
        const auto ext = dot == std::string::npos ? "" : lower(asset.path.substr(dot));
        static const std::unordered_map<std::string, std::string> types{
            {".png", "image/png"},   {".jpg", "image/jpeg"},      {".jpeg", "image/jpeg"},
            {".webp", "image/webp"}, {".svg", "image/svg+xml"},   {".gif", "image/gif"},
            {".bmp", "image/bmp"},   {".avif", "image/avif"},     {".mp4", "video/mp4"},
            {".webm", "video/webm"}, {".mov", "video/quicktime"}, {".mp3", "audio/mpeg"},
            {".wav", "audio/wav"},   {".ogg", "audio/ogg"},       {".flac", "audio/flac"}};
        const auto found = types.find(ext);
        std::string encoded =
            "\"data:" + (found == types.end() ? std::string("application/octet-stream") : found->second) +
            ";base64,";
        for (std::size_t i = 0; i < asset.bytes.size(); i += 3) {
            const unsigned a = asset.bytes[i], b = i + 1 < asset.bytes.size() ? asset.bytes[i + 1] : 0,
                           c = i + 2 < asset.bytes.size() ? asset.bytes[i + 2] : 0;
            const auto n = (std::uint32_t(a) << 16) | (std::uint32_t(b) << 8) | std::uint32_t(c);
            encoded += alphabet[(n >> 18) & 63];
            encoded += alphabet[(n >> 12) & 63];
            encoded += i + 1 < asset.bytes.size() ? alphabet[(n >> 6) & 63] : '=';
            encoded += i + 2 < asset.bytes.size() ? alphabet[n & 63] : '=';
        }
        encoded += '\"';
        std::size_t at = 0;
        while ((at = output.find(quoted, at)) != std::string::npos) {
            output.replace(at, quoted.size(), encoded);
            at += encoded.size();
            checkSize(output.size(), 256 * 1024 * 1024);
        }
    }
    return output;
}
std::string markdownFromHtml(const std::string &html,
                             const std::function<std::string(const std::string &)> &importImage) {
    checkSize(html.size(), 32 * 1024 * 1024);
    std::string out;
    // Everything up to here on the current line is a marker ("- ", "> ", "# "), not text.
    std::size_t start = 0;
    struct Style {
        std::string name, open, close;
    };
    std::vector<Style> styles;
    std::size_t opened = 0; // styles whose opening is written: it waits for text to touch
    struct List {
        unsigned number = 0; // of the next item; zero: bullets
        bool item = false;
        std::size_t outside = 0, inside = 0; // margins around the list, and in front of its markers
    };
    std::vector<List> lists;
    std::vector<std::string> margin; // of the lines inside quotes and list items
    bool gap = false, pre = false, code = false, heading = false;
    int breaks = 0;
    std::string verbatim, skip;
    bool tableHeader = false, tableCell = false;
    std::size_t tableColumns = 0;
    const auto margins = [&] {
        std::string text;
        for (const auto &part : margin)
            text += part;
        return text;
    };
    const auto closeStyles = [&](std::size_t from) {
        while (opened > from)
            out += styles[--opened].close;
    };
    const auto endLine = [&] {
        closeStyles(0);
        gap = false;
        breaks = 0;
        if (!out.empty() && out.back() != '\n')
            out += '\n';
        start = out.size();
    };
    // A block inside an item or a quote starts on the line of its marker.
    const auto newline = [&] {
        if (out.size() != start)
            endLine();
    };
    const auto marker = [&](const std::string &text) {
        if (out.empty() || out.back() == '\n')
            out += margins();
        out += text;
        start = out.size();
    };
    // Before any text: the blanks, line breaks and styles that were waiting for it.
    const auto flush = [&] {
        if (breaks && out.size() != start) {
            if (breaks > 1)
                closeStyles(0);
            out += breaks > 1 ? "\n\n" : "\n";
            start = out.size();
        }
        if (out.empty() || out.back() == '\n')
            marker("");
        else if (gap && out.size() != start)
            out += ' ';
        gap = false;
        breaks = 0;
        for (; opened < styles.size(); ++opened)
            out += styles[opened].open;
    };
    const auto endCode = [&](bool block) {
        std::size_t ticks = 0, longest = 0;
        for (const char c : verbatim)
            longest = std::max(longest, ticks = c == '`' ? ticks + 1 : 0);
        const std::string fence(std::max<std::size_t>(block ? 3 : 1, longest + 1), '`');
        if (block) {
            newline();
            marker(fence + "\n");
            for (std::size_t at = verbatim.compare(0, 1, "\n") == 0; at < verbatim.size();) {
                const auto end = std::min(verbatim.find('\n', at), verbatim.size());
                out += margins() + verbatim.substr(at, end - at) + "\n";
                at = end + 1;
            }
            out += margins() + fence + "\n";
            start = out.size();
        } else if (verbatim.find_first_not_of(' ') != std::string::npos) {
            flush();
            const char *pad = verbatim.front() == '`' || verbatim.back() == '`' ? " " : "";
            out += fence + pad;
            for (const char c : verbatim)
                if (c == '|' && tableCell)
                    out += "\\|";
                else
                    out += c == '\n' ? ' ' : c;
            out += pad + fence;
        }
        verbatim.clear();
    };
    for (std::size_t at = 0; at < html.size();) {
        if (html[at] != '<') {
            const auto end = html.find('<', at);
            if (skip.empty()) {
                const auto raw = html.substr(at, end == std::string::npos ? end : end - at);
                std::string text;
                for (std::size_t offset = 0; offset < raw.size();) {
                    const auto length =
                        raw[offset] == '&' ? raw.substr(offset, 50).find(';') : std::string::npos;
                    if (length != std::string::npos) {
                        text += detail::decodeDocumentEntity(raw.substr(offset, length + 1));
                        offset += length + 1;
                    } else
                        text += raw[offset++];
                }
                for (const char c : text) {
                    const bool space = c && std::strchr(" \t\r\n\f", c);
                    if (pre) {
                        if (c != '\r')
                            verbatim += c;
                    } else if (code) {
                        if (!space || verbatim.empty() || verbatim.back() != ' ')
                            verbatim += space ? ' ' : c;
                    } else if (space)
                        gap = true;
                    else {
                        flush();
                        if (c && std::strchr("\\`*_{}[]<>#~|", c))
                            out += '\\';
                        out += c;
                    }
                }
            }
            at = end == std::string::npos ? html.size() : end;
            continue;
        }
        if (html.compare(at, 4, "<!--") == 0) {
            auto end = html.find("-->", at + 4);
            at = end == std::string::npos ? html.size() : end + 3;
            continue;
        }
        auto end = at + 1;
        char quote = 0;
        for (; end < html.size(); ++end) {
            const char c = html[end];
            if (quote) {
                if (c == quote)
                    quote = 0;
            } else if (c == '\'' || c == '"')
                quote = c;
            else if (c == '>')
                break;
        }
        if (end == html.size())
            break;
        const auto tag = html.substr(at + 1, end - at - 1);
        at = end + 1;
        const bool close = !tag.empty() && tag[0] == '/';
        const auto from = std::size_t(close);
        const auto name = lower(tag.substr(from, tag.find_first_of(" \t\r\n/", from) - from));
        if (!skip.empty()) {
            if (close && name == skip)
                skip.clear();
            continue;
        }
        if (name == "script" || name == "style" || name == "head" || name == "iframe" || name == "object") {
            if (!close)
                skip = name;
            continue;
        }
        if (pre || code) {
            // Code has no markup of its own.
            if (name == "br")
                verbatim += pre ? '\n' : ' ';
            if (!close || name != (pre ? "pre" : "code"))
                continue;
            endCode(pre && !tableCell && !heading);
            pre = code = false;
            continue;
        }
        const auto style = [&](const std::string &open, const std::string &ending) {
            if (!close) {
                // Neither delimiters nor links work inside themselves.
                const bool again = std::any_of(styles.begin(), styles.end(),
                                               [&](const Style &known) { return known.open == open; });
                if (styles.size() < 64)
                    styles.push_back({name, again ? "" : open, again ? "" : ending});
                return;
            }
            const auto found = std::find_if(styles.rbegin(), styles.rend(),
                                            [&](const Style &known) { return known.name == name; });
            if (found == styles.rend())
                return;
            const auto index = std::size_t(styles.rend() - found) - 1;
            closeStyles(index);
            styles.erase(styles.begin() + std::ptrdiff_t(index));
        };
        const bool paragraph = name == "p" || name == "div" || name == "section",
                   title = name.size() == 2 && name[0] == 'h' && name[1] >= '1' && name[1] <= '6',
                   items = name == "ul" || name == "ol" || name == "li";
        if (tableCell && (paragraph || title || items || name == "br" || name == "blockquote"))
            gap = true; // a cell is one line
        else if (name == "br") {
            if (heading)
                gap = true;
            else
                ++breaks;
        } else if (paragraph) {
            newline();
            if (close && out.size() && (out.size() < 2 || out[out.size() - 2] != '\n')) {
                out += '\n';
                start = out.size();
            }
        } else if (title) {
            newline();
            heading = !close;
            if (heading)
                marker(std::string(std::size_t(name[1] - '0'), '#') + " ");
            else {
                out += '\n';
                start = out.size();
            }
        } else if (name == "strong" || name == "b") {
            // Some editors wrap everything they copy in a <b> that is not bold.
            const auto css = close ? std::string{} : lower(attr(tag, "style"));
            const bool plain = css.find("font-weight:normal") != std::string::npos ||
                               css.find("font-weight: normal") != std::string::npos;
            style(plain ? "" : "**", plain ? "" : "**");
        } else if (name == "em" || name == "i")
            style("*", "*");
        else if (name == "s" || name == "del" || name == "strike")
            style("~~", "~~");
        else if (name == "u" || name == "mark" || name == "kbd")
            style("<" + name + ">", "</" + name + ">");
        else if (name == "pre")
            pre = !close;
        else if (name == "code")
            code = !close;
        else if (name == "blockquote") {
            newline();
            if (!close && margin.size() < 256)
                margin.push_back("> ");
            else if (close && !margin.empty() && margin.back() == "> ")
                margin.pop_back();
        } else if (name == "ul" || name == "ol") {
            newline();
            if (!close) {
                if (lists.size() == 128)
                    continue;
                List list;
                list.outside = margin.size();
                if (name == "ol")
                    list.number = unsigned(std::clamp(std::atoi(attr(tag, "start").c_str()), 1, 999999999));
                if (!lists.empty() && !lists.back().item)
                    margin.push_back("  "); // a list right inside another one
                list.inside = margin.size();
                lists.push_back(list);
            } else if (!lists.empty()) {
                margin.resize(std::min(margin.size(), lists.back().outside));
                lists.pop_back();
                if (lists.empty() && !out.empty()) {
                    out += '\n';
                    start = out.size();
                }
            }
        } else if (name == "li") {
            if (lists.empty()) {
                lists.emplace_back();
                lists.back().outside = lists.back().inside = margin.size();
            }
            auto &list = lists.back();
            margin.resize(std::min(margin.size(), list.inside));
            list.item = !close;
            if (close)
                endLine();
            else {
                newline();
                const auto bullet = list.number ? std::to_string(list.number++) + ". " : "- ";
                marker(bullet);
                margin.push_back(std::string(bullet.size(), ' '));
            }
        } else if (name == "a") {
            auto target = close ? std::string{} : attr(tag, "href");
            target.erase(
                std::remove_if(target.begin(), target.end(),
                               [](char c) { return c == '\r' || c == '\n' || c == '<' || c == '>'; }),
                target.end());
            style(target.empty() ? "" : "[", target.empty() ? "" : "](<" + target + ">)");
        } else if (name == "img" && !close) {
            auto source = attr(tag, "src");
            if (importImage)
                source = importImage(source);
            else
                source.clear();
            if (!source.empty()) {
                flush();
                out += "![" + attr(tag, "alt") + "](<" + source + ">)";
            }
        } else if (name == "table") {
            newline();
            tableHeader = tableCell = false;
            if (close && !out.empty()) {
                out += '\n'; // the line below would be one more row
                start = out.size();
            }
        } else if (name == "tr") {
            newline();
            if (!close)
                tableColumns = 0;
            else if (!tableHeader && tableColumns) {
                marker("|");
                for (std::size_t column = 0; column < tableColumns; ++column)
                    out += " --- |";
                newline();
                tableHeader = true;
            }
        } else if (name == "td" || name == "th") {
            tableCell = !close;
            closeStyles(0);
            gap = false;
            if (close)
                out += " |";
            else if (!tableColumns++)
                marker("|");
        } else if (name == "input" && !close && lower(attr(tag, "type")) == "checkbox") {
            flush();
            const bool leading = out.size() == start;
            out += lower(tag).find("checked") != std::string::npos ? "[x] " : "[ ] ";
            if (leading)
                start = out.size();
        }
    }
    if (!verbatim.empty())
        endCode(pre && !tableCell && !heading);
    closeStyles(0);
    return out;
}
} // namespace cyui
