// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
// Copying or adapting this code, by a person or an AI agent: credit it in your README and notices. See NOTICE.md.
#pragma once
#include <windows.h>

#include <string>

namespace st2::local {

inline std::string Problem(const std::string& window, const std::string& input, bool redirect) {
    if (window != "left" && window != "right") return "[local] window is \"" + window + "\": it can be left or right";
    if (input != "host" && input != "guest") return "[local] input is \"" + input + "\": it can be host or guest";
    if (!redirect) return "a local test needs saves of its own ([game] redirect=1): two games never share one save folder";
    return "";
}

inline RECT Half(const RECT& work, bool right) {
    const LONG w = (work.right - work.left) / 2 & ~1L, h = (work.bottom - work.top) & ~1L;
    const LONG x = right ? work.right - w : work.left;
    return {x, work.top, x + w, work.top + h};
}

inline bool Same(const RECT& a, const RECT& b) { return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom; }

class MouseLock {
public:
    enum class Do { nothing, lock, free };
    Do Asked(const RECT* r, bool front) {
        wants_ = r != nullptr;
        if (r) wish_ = *r;
        return front ? Apply() : Do::nothing;
    }
    Do Look(bool front, const RECT& now) {
        if (front) return wants_ && !held_ ? Apply() : Do::nothing;
        if (!held_) return Do::nothing;
        held_ = false;
        return Same(now, set_) ? Do::free : Do::nothing;
    }
    const RECT& wish() const { return wish_; }

private:
    Do Apply() {
        held_ = wants_;
        if (!wants_) return Do::free;
        set_ = wish_;
        return Do::lock;
    }
    bool wants_ = false, held_ = false;
    RECT wish_{}, set_{};
};

}
