#pragma once

namespace ds2coop {

struct DeltaPiece { uint32_t fresh, same, from; };
constexpr uint32_t kDeltaStep = 16, kDeltaBits = 20;

inline uint32_t DeltaHash(const BYTE* p) {
    uint64_t a, b;
    memcpy(&a, p, 8), memcpy(&b, p + 8, 8);
    a = (a ^ (b * 0x9E3779B97F4A7C15ull)) * 0xBF58476D1CE4E5B9ull;
    return static_cast<uint32_t>(a >> (64 - kDeltaBits));
}
inline size_t DeltaMake(const BYTE* old, uint32_t olds, const BYTE* now, uint32_t nows, uint32_t* table, BYTE* out, size_t room) {
    memset(table, 0xFF, sizeof(uint32_t) << kDeltaBits);
    for (uint32_t i = 0; i + kDeltaStep <= olds; i += kDeltaStep) {
        uint32_t& t = table[DeltaHash(old + i)];
        if (t == ~0u) t = i;
    }
    if (room < 8 + static_cast<size_t>(nows)) return 0;
    BYTE* const fresh = out + 8;
    size_t many = 0, pieces = 0;
    uint32_t from = 0, at = 0;
    int64_t shift = 0;
    const auto piece = [&](uint32_t start, uint32_t same, uint32_t where) {
        const DeltaPiece p = {start - from, same, where};
        if (8 + many + p.fresh + (pieces + 1) * sizeof(p) > room) return false;
        memcpy(fresh + many, now + from, p.fresh), many += p.fresh, ++pieces;
        memcpy(out + room - pieces * sizeof(p), &p, sizeof(p)), from = start + same;
        return true;
    };
    while (at + kDeltaStep <= nows) {
        int64_t where = at + shift;
        if (where < 0 || where + kDeltaStep > olds || memcmp(old + where, now + at, kDeltaStep)) {
            const uint32_t t = table[DeltaHash(now + at)];
            if (t == ~0u || memcmp(old + t, now + at, kDeltaStep)) { ++at; continue; }
            where = t;
        }
        uint32_t start = at, w = static_cast<uint32_t>(where), n = kDeltaStep;
        while (start > from && w > 0 && now[start - 1] == old[w - 1]) --start, --w, ++n;
        while (start + n < nows && w + n < olds && now[start + n] == old[w + n]) ++n;
        if (!piece(start, n, w)) return 0;
        shift = static_cast<int64_t>(w) - start, at = start + n;
    }
    if (from < nows && !piece(nows, 0, 0)) return 0;
    const uint32_t head[2] = {static_cast<uint32_t>(pieces), static_cast<uint32_t>(many)};
    memcpy(out, head, 8);
    BYTE* const to = fresh + many;
    memmove(to, out + room - pieces * sizeof(DeltaPiece), pieces * sizeof(DeltaPiece));
    return 8 + many + pieces * sizeof(DeltaPiece);
}
inline size_t DeltaTake(const BYTE* old, uint32_t olds, const BYTE* in, size_t bytes, BYTE* now, size_t room) {
    uint32_t head[2];
    if (bytes < 8) return 0;
    memcpy(head, in, 8);
    if (8 + static_cast<uint64_t>(head[1]) + static_cast<uint64_t>(head[0]) * sizeof(DeltaPiece) != bytes) return 0;
    const BYTE *fresh = in + 8, *const pieces = fresh + head[1];
    size_t left = head[1], n = 0;
    for (uint32_t i = head[0]; i-- > 0;) {
        DeltaPiece p;
        memcpy(&p, pieces + i * sizeof(p), sizeof(p));
        if (p.fresh > left || n + static_cast<size_t>(p.fresh) + p.same > room || static_cast<uint64_t>(p.from) + p.same > olds) return 0;
        memcpy(now + n, fresh, p.fresh), fresh += p.fresh, left -= p.fresh, n += p.fresh;
        memcpy(now + n, old + p.from, p.same), n += p.same;
    }
    return left ? 0 : n;
}

}
