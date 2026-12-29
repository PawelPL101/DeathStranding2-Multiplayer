// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
// Bounded little-endian reader / writer. A read past the end sets `bad` and yields zeros: decoders check ok() once at the end.
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

namespace st2 {

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using Bytes = std::vector<u8>;

class Writer {
public:
    explicit Writer(Bytes& out) : out_(out) {}
    void Raw(const void* p, std::size_t n) {
        const u8* b = static_cast<const u8*>(p);
        out_.insert(out_.end(), b, b + n);
    }
    void U8(u8 v) { out_.push_back(v); }
    void U16(u16 v) { Raw(&v, 2); }
    void U32(u32 v) { Raw(&v, 4); }
    void U64(u64 v) { Raw(&v, 8); }
    void F32(float v) { Raw(&v, 4); }
    void F64(double v) { Raw(&v, 8); }
    void Var(u64 v) {
        while (v >= 0x80) { U8(static_cast<u8>(v) | 0x80); v >>= 7; }
        U8(static_cast<u8>(v));
    }
    void Blob(const void* p, std::size_t n) { Var(n); Raw(p, n); }
    void Blob(const Bytes& b) { Blob(b.data(), b.size()); }
    void Str(std::string_view s) { Blob(s.data(), s.size()); }
    std::size_t size() const { return out_.size(); }

private:
    Bytes& out_;
};

class Reader {
public:
    Reader(const u8* p, std::size_t n) : p_(p), end_(p + n) {}
    explicit Reader(const Bytes& b) : Reader(b.data(), b.size()) {}
    bool ok() const { return !bad_; }
    bool done() const { return !bad_ && p_ == end_; }
    std::size_t left() const { return static_cast<std::size_t>(end_ - p_); }
    const u8* Take(std::size_t n) {
        if (bad_ || left() < n) { bad_ = true; return nullptr; }
        const u8* r = p_;
        p_ += n;
        return r;
    }
    template <class T> T Pod() {
        T v{};
        if (const u8* b = Take(sizeof(T))) std::memcpy(&v, b, sizeof(T));
        return v;
    }
    u8 U8() { return Pod<u8>(); }
    u16 U16() { return Pod<u16>(); }
    u32 U32() { return Pod<u32>(); }
    u64 U64() { return Pod<u64>(); }
    float F32() { return Pod<float>(); }
    double F64() { return Pod<double>(); }
    u64 Var() {
        u64 v = 0;
        for (unsigned s = 0; s < 64; s += 7) {
            const u8 b = U8();
            if (bad_) return 0;
            v |= static_cast<u64>(b & 0x7F) << s;
            if (!(b & 0x80)) return v;
        }
        bad_ = true;
        return 0;
    }
    Bytes Blob(std::size_t max = 1u << 20) {
        const u64 n = Var();
        if (bad_ || n > max) { bad_ = true; return {}; }
        const u8* b = Take(static_cast<std::size_t>(n));
        return b ? Bytes(b, b + n) : Bytes{};
    }
    std::string Str(std::size_t max = 256) {
        const Bytes b = Blob(max);
        return std::string(b.begin(), b.end());
    }

private:
    const u8 *p_, *end_;
    bool bad_ = false;
};

} // namespace st2
