// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "scenario.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <stdexcept>

namespace te {
namespace {

using Type = Json::Type;

[[noreturn]] void Bad(const std::string& what) { throw std::runtime_error(what); }

bool Number(std::string_view s, double& v) {
    const auto r = std::from_chars(s.data(), s.data() + s.size(), v);
    return !s.empty() && r.ec == std::errc() && r.ptr == s.data() + s.size();
}

void OnlyKeys(const Json& j, const std::string& where, std::initializer_list<std::string_view> known) {
    if (!j.is(Type::object)) Bad(where + " must be an object");
    for (const auto& [k, v] : j.o)
        if (std::find(known.begin(), known.end(), k) == known.end()) Bad(where + ": unknown key \"" + k + "\"");
}

std::string Str(const Json& j, const std::string& key, std::string fallback = {}) {
    const Json& v = j[key];
    if (!v) return fallback;
    if (!v.is(Type::string)) Bad("\"" + key + "\" must be a text");
    return v.s;
}

double Num(const Json& j, const std::string& key, double fallback) {
    const Json& v = j[key];
    if (!v) return fallback;
    if (!v.is(Type::number) || v.n < 0) Bad("\"" + key + "\" must be a number, 0 or more");
    return v.n;
}

bool Bool(const Json& j, const std::string& key, bool fallback) {
    const Json& v = j[key];
    if (!v) return fallback;
    if (!v.is(Type::boolean)) Bad("\"" + key + "\" must be true or false");
    return v.b;
}

void PlainName(const std::string& s, const std::string& what) {
    if (s.empty() || s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_") != s.npos)
        Bad(what + " \"" + s + "\": only letters, digits, - and _");
}

void ReadSet(const Json& set, IniValues& out) {
    if (!set) return;
    if (!set.is(Type::object)) Bad("\"set\" must be {\"section\": {\"key\": value}}");
    for (const auto& [section, keys] : set.o) {
        if (!keys.is(Type::object)) Bad("\"set\" must be {\"section\": {\"key\": value}}");
        for (const auto& [key, v] : keys.o) {
            const std::string text = v.is(Type::boolean) ? (v.b ? "1" : "0") : v.is(Type::null) ? "" : v.text();
            if (text.find_first_of("\r\n") != text.npos) Bad("set." + section + "." + key + " has a line break");
            out.emplace_back(section + "." + key, text);
        }
    }
}

std::vector<Condition> Conditions(const Json& j) {
    std::vector<Condition> out;
    if (j.is(Type::string)) out.push_back(Condition::Parse(j.s));
    else if (j.is(Type::array) && !j.a.empty()) for (const Json& c : j.a) out.push_back(Condition::Parse(c.text()));
    else Bad("a condition must be a text or a list of texts");
    return out;
}

std::vector<std::string> Names(const Json& j) {
    if (!j || (j.is(Type::string) && j.s == "all")) return {};
    if (j.is(Type::string)) return {j.s};
    std::vector<std::string> out;
    if (!j.is(Type::array) || j.a.empty()) Bad("a game must be a name, a list of names or \"all\"");
    for (const Json& n : j.a) out.push_back(n.text());
    return out;
}

Step ReadStep(const Json& j, const Scenario& s) {
    static const std::pair<const char*, Step::Kind> kinds[] = {
        {"wait", Step::Kind::wait}, {"check", Step::Kind::check}, {"same", Step::Kind::same}, {"send", Step::Kind::send}, {"shot", Step::Kind::shot},
        {"sleep", Step::Kind::sleep}, {"kill", Step::Kind::kill}, {"quit", Step::Kind::quit}, {"start", Step::Kind::start}};
    Step st{};
    const Json* what = nullptr;
    std::string word;
    for (const auto& [name, kind] : kinds)
        if (const Json* v = j.find(name)) {
            if (what) Bad("one step, one thing: \"" + word + "\" and \"" + name + "\"");
            what = v, word = name, st.kind = kind;
        }
    if (!what) Bad("a step needs one of wait, check, same, send, shot, sleep, kill, quit, start");

    using K = Step::Kind;
    std::string shown = what->text();
    switch (st.kind) {
    case K::wait: case K::check:
        OnlyKeys(j, word, {word, "game", "timeout", "text"});
        st.conditions = Conditions(*what);
        st.seconds = Num(j, "timeout", st.kind == K::wait ? 60 : 10);
        if (what->is(Type::array)) { shown.clear(); for (const auto& c : st.conditions) shown += (shown.empty() ? "" : ", ") + c.text; }
        break;
    case K::same:
        OnlyKeys(j, word, {word, "game", "timeout", "tolerance", "text"});
        st.seconds = Num(j, "timeout", 10);
        st.tolerance = Num(j, "tolerance", 0);
        if (what->is(Type::string)) st.argument = what->s;
        else if (what->is(Type::array) && what->a.size() > 1) {
            if (j["game"]) Bad("\"same\" with a list names the games in it: \"host:path\"");
            for (const Json& v : what->a) {
                const auto colon = v.text().find(':');
                if (colon == std::string::npos) Bad("\"same\": \"game:path\" was expected, not \"" + v.text() + "\"");
                st.values.emplace_back(v.text().substr(0, colon), v.text().substr(colon + 1));
            }
        } else Bad("\"same\" must be a path or a list of \"game:path\"");
        break;
    case K::send:
        OnlyKeys(j, word, {word, "game", "timeout", "expect", "text"});
        st.argument = what->text();
        if (st.argument.empty() || st.argument.find('\n') != std::string::npos) Bad("\"send\" must be one line");
        st.conditions = j["expect"] ? Conditions(j["expect"]) : std::vector{Condition::Parse("ok == true")};
        st.seconds = Num(j, "timeout", 15);
        break;
    case K::shot:
        OnlyKeys(j, word, {word, "game", "timeout", "text"});
        st.argument = what->text();
        PlainName(st.argument, "shot");
        st.seconds = Num(j, "timeout", 20);
        break;
    case K::sleep:
        OnlyKeys(j, word, {word, "text"});
        st.seconds = Num(j, "sleep", 0);
        shown += " s";
        break;
    case K::kill: case K::quit: case K::start:
        OnlyKeys(j, word, {word, "timeout", "text"});
        st.games = Names(*what);
        st.seconds = Num(j, "timeout", s.quit_timeout);
        break;
    }
    if (j["game"]) st.games = Names(j["game"]);
    const auto known = [&](const std::string& n) {
        if (std::none_of(s.games.begin(), s.games.end(), [&](const GameDef& g) { return g.name == n; })) Bad("there is no game \"" + n + "\"");
    };
    for (const auto& n : st.games) known(n);
    for (const auto& [n, path] : st.values) known(n);
    st.text = Str(j, "text", word + " " + shown);
    return st;
}

}

std::vector<Json> Resolve(const Json& root, std::string_view path) {
    std::vector<Json> at{root};
    while (!path.empty()) {
        const auto dot = path.find('.');
        const std::string_view key = path.substr(0, dot);
        path = dot == path.npos ? std::string_view() : path.substr(dot + 1);
        std::vector<Json> next;
        for (const Json& j : at) {
            double i = 0;
            if (key == "#" && (j.is(Type::array) || j.is(Type::object))) next.push_back(Json(j.is(Type::array) ? j.a.size() : j.o.size()));
            else if (key == "*" && j.is(Type::array)) next.insert(next.end(), j.a.begin(), j.a.end());
            else if (key == "*" && j.is(Type::object)) for (const auto& [k, v] : j.o) next.push_back(v);
            else if (const Json* v = j.find(key)) next.push_back(*v);
            else if (j.is(Type::array) && Number(key, i) && i >= 0 && i < static_cast<double>(j.a.size())) next.push_back(j.a[static_cast<std::size_t>(i)]);
            else return {};
        }
        at = std::move(next);
    }
    return at;
}

Condition Condition::Parse(const std::string& text) {
    Condition c;
    c.text = std::string(Trim(text));
    const auto a = c.text.find(' ');
    c.path = c.text.substr(0, a);
    std::string rest(a == std::string::npos ? "" : Trim(std::string_view(c.text).substr(a)));
    const auto b = rest.find(' ');
    c.op = rest.substr(0, b);
    c.value = b == std::string::npos ? "" : std::string(Trim(std::string_view(rest).substr(b)));
    if (c.value.size() > 1 && c.value.front() == '"' && c.value.back() == '"') c.value = c.value.substr(1, c.value.size() - 2);
    else if (c.op != "exists" && c.op != "missing" && c.value.empty()) Bad("condition \"" + text + "\": <path> <op> <value> was expected");
    static const char* ops[] = {"==", "!=", "<", "<=", ">", ">=", "has", "exists", "missing"};
    if (std::find(std::begin(ops), std::end(ops), c.op) == std::end(ops)) Bad("condition \"" + text + "\": unknown comparison \"" + c.op + "\"");
    double v;
    if ((c.op[0] == '<' || c.op[0] == '>') && !Number(c.value, v)) Bad("condition \"" + text + "\": a number was expected");
    return c;
}

bool Condition::Test(const Json& status, std::string* seen) const {
    const std::vector<Json> found = Resolve(status, path);
    if (seen) {
        seen->clear();
        for (const Json& j : found) *seen += (seen->empty() ? "" : ", ") + j.text();
        if (found.empty()) *seen = "nothing";
    }
    if (op == "missing") return found.empty();
    const auto equal = [&](const Json& j) {
        double v;
        return j.is(Type::number) && Number(value, v) ? j.n == v : j.text() == value;
    };
    const auto one = [&](const Json& j) {
        if (op == "exists") return true;
        if (op == "==") return equal(j);
        if (op == "!=") return !equal(j);
        if (op == "has") return j.is(Type::array) ? std::any_of(j.a.begin(), j.a.end(), equal) : j.is(Type::object) ? j.find(value) != nullptr : j.text().find(value) != std::string::npos;
        double v = 0;
        if (!j.is(Type::number) || !Number(value, v)) return false;
        return op == "<" ? j.n < v : op == "<=" ? j.n <= v : op == ">" ? j.n > v : j.n >= v;
    };
    return !found.empty() && std::all_of(found.begin(), found.end(), one);
}

Scenario Scenario::Load(const fs::path& file) {
    const auto text = ReadText(file);
    if (!text) Bad("there is no scenario " + Utf8(file));
    Scenario s;
    try {
        const Json j = Json::parse(*text);
        OnlyKeys(j, "the scenario", {"text", "games", "steps", "set", "save", "user_settings", "timeout", "stagger", "start_timeout", "hang", "quit_timeout", "ram_gb", "disk_gb", "leave_cpus"});
        s.name = Utf8(file.stem());
        PlainName(s.name, "the file name");
        s.text = Str(j, "text");
        s.user_settings = Bool(j, "user_settings", false);
        s.timeout = Num(j, "timeout", s.timeout);
        s.stagger = Num(j, "stagger", s.stagger);
        s.start_timeout = Num(j, "start_timeout", s.start_timeout);
        s.hang = Num(j, "hang", s.hang);
        s.quit_timeout = Num(j, "quit_timeout", s.quit_timeout);
        s.ram_gb = Num(j, "ram_gb", s.ram_gb);
        s.disk_gb = Num(j, "disk_gb", s.disk_gb);
        s.leave_cpus = static_cast<int>(Num(j, "leave_cpus", 0));
        IniValues common;
        ReadSet(j["set"], common);
        for (const Json& g : j["games"].a) {
            OnlyKeys(g, "a game", {"name", "ini", "set", "save", "args", "autostart", "launcher"});
            GameDef d;
            d.name = Str(g, "name");
            PlainName(d.name, "game name");
            for (const char* taken : {"all", "shots", "bin"}) if (SameText(d.name, taken)) Bad("a game cannot be called \"" + d.name + "\"");
            for (const GameDef& other : s.games) if (SameText(other.name, d.name)) Bad("two games are called \"" + d.name + "\"");
            if (const std::string ini = Str(g, "ini"); !ini.empty()) d.ini = file.parent_path() / Wide(ini);
            d.set = common;
            ReadSet(g["set"], d.set);
            d.save = Str(g, "save", Str(j, "save"));
            if (!d.save.empty()) PlainName(d.save, "save");
            d.args = Str(g, "args");
            d.autostart = Bool(g, "autostart", true);
            d.launcher = Bool(g, "launcher", false);
            if (d.launcher && (d.ini.empty() || s.games.empty())) Bad("\"" + d.name + "\": \"launcher\" is for a guest with an \"ini\"");
            s.games.push_back(std::move(d));
        }
        if (s.games.empty()) Bad("no games");
        for (std::size_t i = 0; i < j["steps"].a.size(); ++i) {
            try {
                s.steps.push_back(ReadStep(j["steps"].a[i], s));
            } catch (const std::exception& e) {
                Bad("step " + std::to_string(i + 1) + ": " + e.what());
            }
        }
        if (s.steps.empty()) Bad("no steps");
    } catch (const std::exception& e) {
        Bad(Utf8(file.filename()) + ": " + e.what());
    }
    return s;
}

Step Scenario::ParseStep(const std::string& json) const { return ReadStep(Json::parse(json), *this); }

namespace {

std::string_view NoBom(std::string_view s) { return s.substr(0, 3) == "\xEF\xBB\xBF" ? s.substr(3) : s; }

bool IsSection(std::string_view line, std::string_view* name) {
    line = Trim(NoBom(line));
    const auto end = line.find(']');
    if (line.empty() || line[0] != '[' || end == line.npos) return false;
    *name = Trim(line.substr(1, end - 1));
    return true;
}

bool IsKey(std::string_view line, std::string_view key) {
    line = Trim(NoBom(line));
    const auto eq = line.find('=');
    return eq != line.npos && line[0] != ';' && SameText(Trim(line.substr(0, eq)), key);
}

std::string Join(const std::vector<std::string>& lines) {
    std::string out;
    for (const auto& l : lines) out += l + "\r\n";
    return out;
}

}

std::string IniGet(std::string_view ini, std::string_view section, std::string_view key) {
    std::string_view name;
    bool in = false;
    for (const std::string& l : Lines(ini)) {
        if (IsSection(l, &name)) in = SameText(name, section);
        else if (in && IsKey(l, key)) {
            std::string_view v = std::string_view(l).substr(l.find('=') + 1);
            if (const auto c = v.find(" ;"); c != v.npos) v = v.substr(0, c);
            return std::string(Trim(v));
        }
    }
    return {};
}

void IniSet(std::string& ini, const std::string& section, const std::string& key, const std::string& value) {
    std::vector<std::string> lines = Lines(ini);
    std::string_view name;
    std::size_t end = 0;
    bool in = false, done = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (IsSection(lines[i], &name)) in = SameText(name, section);
        else if (in && IsKey(lines[i], key)) lines[i] = key + "=" + value, done = true;
        if (in && !Trim(lines[i]).empty()) end = i + 1;
    }
    if (!done) {
        if (!end) lines.push_back("[" + section + "]"), end = lines.size();
        lines.insert(lines.begin() + static_cast<std::ptrdiff_t>(end), key + "=" + value);
    }
    ini = Join(lines);
}

void IniDropSection(std::string& ini, const std::string& section) {
    std::vector<std::string> keep;
    std::string_view name;
    bool in = false;
    for (std::string& l : Lines(ini)) {
        if (IsSection(l, &name)) in = SameText(name, section);
        if (!in) keep.push_back(std::move(l));
    }
    ini = Join(keep);
}

std::string BuildIni(const Scenario& s, std::size_t index, const IniFacts& facts, std::string* ignored) {
    const GameDef& g = s.games[index];
    const bool ready = !g.ini.empty();
    std::string ini;
    if (ready) {
        const auto text = ReadText(g.ini);
        if (!text) Bad("cannot read " + Utf8(g.ini));
        ini = *text;
        IniDropSection(ini, "test");
    } else {
        const bool alone = s.games.size() == 1;
        const std::pair<const char*, std::string> session[] = {
            {"role", alone ? "off" : index == 0 ? "host" : "guest"}, {"transport", "udp"}, {"secret", facts.secret}, {"port", "27020"}, {"loopback", "1"},
            {"name", g.name}, {"token", std::to_string(1000 + index)}, {"max_players", "8"}};
        for (const auto& [k, v] : session) IniSet(ini, "session", k, v);
        IniSet(ini, "game", "start", "menu");
        IniSet(ini, "game", "offline", "1");
    }
    for (const auto& [k, v] : std::initializer_list<std::pair<const char*, const char*>>{{"low", "1"}, {"width", "1280"}, {"height", "720"}, {"fps", "30"}})
        IniSet(ini, "test", k, v);
    for (const auto& [name, value] : g.set) {
        const std::string section = name.substr(0, name.find('.')), key = name.substr(name.find('.') + 1);
        if (!ready || SameText(section, "test")) IniSet(ini, section, key, value);
        else if (ignored) *ignored += (ignored->empty() ? "" : ", ") + name;
    }
    if (!ready && index > 0 && IniGet(ini, "session", "host").empty()) IniSet(ini, "session", "host", "127.0.0.1:" + IniGet(ini, "session", "port"));
    IniSet(ini, "game", "redirect", "1");
    const std::pair<const char*, std::string> fixed[] = {
        {"hidden", "1"}, {"mute", "1"}, {"pad", "1"}, {"pipe", facts.pipes + g.name}, {"shots", Utf8(facts.shots)}};
    for (const auto& [k, v] : fixed) IniSet(ini, "test", k, v);
    return ini;
}

std::string ForceGameSettings(std::string text) {
    for (const std::string key : {"PauseOnFocusLost", "SyncGameObject", "AutoLogin", "TelemetryEnabled"}) {
        const std::string line = "\"" + key + "\" \"0\"";
        std::vector<std::string> lines = Lines(text);
        bool found = false;
        for (std::string& l : lines)
            if (Trim(l).starts_with("\"" + key + "\"")) l = line, found = true;
        if (!found) lines.push_back(line);
        text = Join(lines);
    }
    return text;
}

}
