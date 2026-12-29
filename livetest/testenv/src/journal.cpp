// Copyright (C) 2026 TrollTaylor and contributors, GPL-3.0. Stranded Together 2.
// Includes code from Stranded Together 2 by TrollTaylor, https://github.com/TrollTaylor/stranded-together-2 (changed for Death Stranding 2: Multiplayer).
#include "journal.hpp"

#include <stdexcept>

#include "json.hpp"

namespace te {
namespace {

void Flush(const fs::path& p) {
    const Handle f = CreateFileW(p.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (!f || !FlushFileBuffers(f)) throw std::runtime_error("cannot write " + Utf8(p) + ": " + ErrorText());
}

void Put(const fs::path& from, const fs::path& to) {
    fs::path tmp = to;
    tmp += L".st2tmp";
    if (!CopyFileW(from.c_str(), tmp.c_str(), FALSE)) throw std::runtime_error("cannot write " + Utf8(tmp) + ": " + ErrorText());
    Flush(tmp);
    if (!MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        const std::string why = ErrorText();
        DeleteFileW(tmp.c_str());
        throw std::runtime_error("cannot replace " + Utf8(to) + ": " + why);
    }
}

}

void Journal::Install(const fs::path& dll, const fs::path& game_dir, const std::string& run_id) {
    if (open()) throw std::runtime_error("the game folder still has to be put back from an earlier run: st2-testenv restore");
    const fs::path file = game_dir / "winhttp.dll", backup = dir_ / "winhttp.original.dll";
    const std::string ours = FileHash(dll);
    if (ours.empty()) throw std::runtime_error("there is no " + Utf8(dll));
    fs::create_directories(dir_);
    const std::string original = FileHash(file);
    if (!original.empty()) {
        Put(file, backup);
        if (FileHash(backup) != original) throw std::runtime_error("the copy of " + Utf8(file) + " is not the same file");
    }
    Json j = Json::Object();
    j.set("run", run_id).set("file", Utf8(file)).set("backup", Utf8(backup)).set("original", original).set("ours", ours);
    WriteAtomic(dir_ / "journal.json", j.dump(1));
    try {
        Put(dll, file);
    } catch (...) {
        Restore();
        throw;
    }
}

Restored Journal::Restore() {
    if (!open()) return {};
    try {
        const Json j = Json::parse(ReadText(dir_ / "journal.json").value_or(""));
        const fs::path file = Wide(j["file"].s), backup = Wide(j["backup"].s);
        const std::string original = j["original"].s, ours = j["ours"].s;
        if (file.filename() != "winhttp.dll" || ours.empty()) throw std::runtime_error("the journal is damaged");
        std::string note;
        for (int tries = 0;; ++tries) {
            try {
                const std::string now = FileHash(file);
                fs::path tmp = file;
                tmp += L".st2tmp";
                DeleteFileW(tmp.c_str());
                if (now == original) note = "the game folder is as it was";
                else if (!now.empty() && now != ours) note = "winhttp.dll in the game folder was changed by somebody else meanwhile: left alone (the earlier one: " + Utf8(backup) + ")";
                else if (original.empty()) {
                    if (!DeleteFileW(file.c_str())) throw std::runtime_error("cannot delete " + Utf8(file) + ": " + ErrorText());
                    note = "winhttp.dll removed from the game folder";
                } else {
                    if (FileHash(backup) != original) return {false, "the copy of the original winhttp.dll is damaged: " + Utf8(backup)};
                    Put(backup, file);
                    if (FileHash(file) != original) throw std::runtime_error("winhttp.dll is not the original after copying");
                    note = "the original winhttp.dll is back in the game folder";
                }
                break;
            } catch (const std::exception& e) {
                if (tries == 30) return {false, e.what()};
                Sleep(100);
            }
        }
        if (!DeleteFileW((dir_ / "journal.json").c_str())) return {false, "cannot delete the journal: " + ErrorText()};
        return {true, note};
    } catch (const std::exception& e) {
        return {false, e.what()};
    }
}

}
