// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// Writing JSON, nothing more.
#include <cstdio>
#include <string>

namespace st2 {
inline std::string Quote(const std::string& s) {
    std::string o = "\"";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += static_cast<char>(c); }
        else if (c < 0x20) { char b[8]; std::snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += static_cast<char>(c);
    }
    return o + '"';
}
class Json {
public:
    Json& Raw(const char* k, const std::string& v) { if (!s_.empty()) s_ += ','; s_ += Quote(k) + ':' + v; return *this; }
    Json& Str(const char* k, const std::string& v) { return Raw(k, Quote(v)); }
    Json& Int(const char* k, long long v) { return Raw(k, std::to_string(v)); }
    Json& Bool(const char* k, bool v) { return Raw(k, v ? "true" : "false"); }
    Json& Num(const char* k, double v, int digits = 2) { char b[64]; std::snprintf(b, sizeof b, "%.*f", digits, v); return Raw(k, b); }
    std::string Object() const { return '{' + s_ + '}'; }
    const std::string& Fields() const { return s_; }
private:
    std::string s_;
};
template <class C, class F> std::string JsonList(const C& c, F f) {
    std::string s = "[";
    for (const auto& x : c) { if (s.size() > 1) s += ','; s += f(x); }
    return s + ']';
}
} // namespace st2
