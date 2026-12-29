// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#pragma once
// A small JSON value: enough for scenarios, status.json and pipe answers. Objects keep their order; numbers keep their text,
// so that a 64-bit id survives being read and written again.
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace te {

class Json {
public:
    enum class Type { null, boolean, number, string, array, object };
    Type type = Type::null;
    bool b = false;
    double n = 0;
    std::string s;                                  // the string, or the number as text
    std::vector<Json> a;
    std::vector<std::pair<std::string, Json>> o;

    Json() = default;
    Json(bool v) : type(Type::boolean), b(v) {}
    Json(const char* v) : type(Type::string), s(v) {}
    Json(std::string v) : type(Type::string), s(std::move(v)) {}
    Json(int v) : Json(static_cast<std::int64_t>(v)) {}
    Json(unsigned long v) : Json(static_cast<std::int64_t>(v)) {}
    Json(std::size_t v) : Json(static_cast<std::int64_t>(v)) {}
    Json(std::int64_t v) : type(Type::number), n(static_cast<double>(v)), s(std::to_string(v)) {}
    Json(double v) : type(Type::number), n(v) {
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%.10g", v);
        s = buf;
    }
    static Json Array() { Json j; j.type = Type::array; return j; }
    static Json Object() { Json j; j.type = Type::object; return j; }

    bool is(Type t) const { return type == t; }
    explicit operator bool() const { return type != Type::null; }

    const Json* find(std::string_view key) const {
        for (const auto& [k, v] : o) if (k == key) return &v;
        return nullptr;
    }
    const Json& operator[](std::string_view key) const {  // null when missing
        static const Json none;
        const Json* v = find(key);
        return v ? *v : none;
    }
    Json& set(std::string key, Json v) {
        type = Type::object;
        for (auto& [k, old] : o) if (k == key) return old = std::move(v), *this;
        o.emplace_back(std::move(key), std::move(v));
        return *this;
    }
    Json& push(Json v) { type = Type::array; a.push_back(std::move(v)); return *this; }

    // A scalar as plain text (for messages and comparisons); the rest as JSON.
    std::string text() const { return type == Type::string ? s : dump(); }

    std::string dump(int indent = 0) const {
        std::string out;
        write(out, indent, 0);
        return out;
    }

    static Json parse(std::string_view text) {  // throws std::runtime_error
        if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
        Parser p{text};
        Json v = p.value(0);
        p.skip();
        if (p.i != text.size()) p.fail("text after the end");
        return v;
    }

private:
    static void quote(std::string& out, std::string_view v) {
        out += '"';
        for (const char c : v) {
            if (c == '"' || c == '\\') out += '\\', out += c;
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else if (static_cast<unsigned char>(c) < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                out += buf;
            } else out += c;
        }
        out += '"';
    }

    void write(std::string& out, int indent, int depth) const {
        const auto line = [&](int d) { if (indent) out += '\n', out.append(static_cast<std::size_t>(indent) * d, ' '); };
        switch (type) {
        case Type::null: out += "null"; break;
        case Type::boolean: out += b ? "true" : "false"; break;
        case Type::number: out += s; break;
        case Type::string: quote(out, s); break;
        case Type::array:
            out += '[';
            for (std::size_t i = 0; i < a.size(); ++i) {
                if (i) out += ',';
                line(depth + 1);
                a[i].write(out, indent, depth + 1);
            }
            if (!a.empty()) line(depth);
            out += ']';
            break;
        case Type::object:
            out += '{';
            for (std::size_t i = 0; i < o.size(); ++i) {
                if (i) out += ',';
                line(depth + 1);
                quote(out, o[i].first);
                out += indent ? ": " : ":";
                o[i].second.write(out, indent, depth + 1);
            }
            if (!o.empty()) line(depth);
            out += '}';
            break;
        }
    }

    struct Parser {
        std::string_view t;
        std::size_t i = 0;

        [[noreturn]] void fail(const char* what) const {
            std::size_t line = 1;
            for (std::size_t k = 0; k < i && k < t.size(); ++k) line += t[k] == '\n';
            throw std::runtime_error("bad JSON in line " + std::to_string(line) + ": " + what);
        }
        void skip() { while (i < t.size() && (t[i] == ' ' || t[i] == '\n' || t[i] == '\r' || t[i] == '\t')) ++i; }
        bool eat(char c) {
            skip();
            if (i < t.size() && t[i] == c) return ++i, true;
            return false;
        }
        bool word(std::string_view w) { return t.substr(i, w.size()) == w ? (i += w.size(), true) : false; }

        unsigned hex4() {
            unsigned v = 0;
            if (i + 4 > t.size() || std::from_chars(t.data() + i, t.data() + i + 4, v, 16).ptr != t.data() + i + 4) fail("bad \\u");
            i += 4;
            return v;
        }
        std::string str() {
            if (!eat('"')) fail("a string was expected");
            std::string out;
            for (;;) {
                if (i >= t.size()) fail("a string without an end");
                const char c = t[i++];
                if (c == '"') return out;
                if (c != '\\') { out += c; continue; }
                if (i >= t.size()) fail("a string without an end");
                const char e = t[i++];
                switch (e) {
                case 'n': out += '\n'; break;
                case 't': out += '\t'; break;
                case 'r': out += '\r'; break;
                case 'b': out += '\b'; break;
                case 'f': out += '\f'; break;
                case 'u': {
                    unsigned v = hex4();
                    if (v >= 0xD800 && v < 0xDC00 && word("\\u")) v = 0x10000 + ((v - 0xD800) << 10) + ((hex4() - 0xDC00) & 0x3FF);
                    if (v < 0x80) out += static_cast<char>(v);
                    else if (v < 0x800) out += static_cast<char>(0xC0 | v >> 6), out += static_cast<char>(0x80 | (v & 63));
                    else if (v < 0x10000) out += static_cast<char>(0xE0 | v >> 12), out += static_cast<char>(0x80 | (v >> 6 & 63)), out += static_cast<char>(0x80 | (v & 63));
                    else out += static_cast<char>(0xF0 | (v >> 18 & 7)), out += static_cast<char>(0x80 | (v >> 12 & 63)), out += static_cast<char>(0x80 | (v >> 6 & 63)), out += static_cast<char>(0x80 | (v & 63));
                    break;
                }
                default: out += e;
                }
            }
        }
        Json value(int depth) {
            if (depth > 60) fail("too deep");
            skip();
            if (i >= t.size()) fail("something is missing");
            if (t[i] == '"') return Json(str());
            if (eat('{')) {
                Json v = Object();
                if (eat('}')) return v;
                do {
                    std::string k = str();
                    if (!eat(':')) fail("':' was expected");
                    v.o.emplace_back(std::move(k), value(depth + 1));
                } while (eat(','));
                if (!eat('}')) fail("',' or '}' was expected");
                return v;
            }
            if (eat('[')) {
                Json v = Array();
                if (eat(']')) return v;
                do v.a.push_back(value(depth + 1)); while (eat(','));
                if (!eat(']')) fail("',' or ']' was expected");
                return v;
            }
            if (word("true")) return Json(true);
            if (word("false")) return Json(false);
            if (word("null")) return Json();
            Json v;
            v.type = Type::number;
            const auto r = std::from_chars(t.data() + i, t.data() + t.size(), v.n);
            if (r.ec != std::errc()) fail("not a value");
            v.s = std::string(t.data() + i, r.ptr);
            if (v.s.find_first_not_of("0123456789+-.eE") != std::string::npos) fail("not a number");
            i = static_cast<std::size_t>(r.ptr - t.data());
            return v;
        }
    };
};

} // namespace te
