#pragma once
#include <algorithm>
#include "slots.hpp"
#include <array>
#include <chrono>
#include <stdexcept>
#include <cctype>
#ifdef __APPLE__
#include <sys/clonefile.h>
#endif

namespace profile {
namespace fs = std::filesystem;
using Roots = std::array<fs::path,4>;
enum PathIndex { Saves, Config, Persistent, Resources };
inline Roots paths(fs::path const& base) {
    return {base/"mods",base/"config",base/"persistent",base/"resources"};
}
inline bool existsNoLink(fs::path const& path) {
    auto status = fs::symlink_status(path);
    if (!fs::exists(status)) return false;
    if (fs::is_symlink(status)) throw std::runtime_error("Unexpected link in profile");
    return true;
}
inline void ensureDirectory(fs::path const& path) {
    if (!existsNoLink(path)) fs::create_directory(path);
    if (!slots::directory(path)) throw std::runtime_error("Invalid profile directory");
}
inline bool copyEntry(fs::path const& relative, size_t kind) {
    auto id = relative.begin()->string();
    // Do not seed our own data or the old packages' stale directories.
    if (id=="ytlaw80.multi_profile" || id=="local.multi_profile" || id=="local.korean_text" ||
         (kind!=Resources && id=="geode.loader")) return false;
    if (kind==Resources) return true;
    if (id==".dankmeme.argon-data.json") return false;
    if (id=="tipp7.versus" && relative.has_parent_path()) {
        // Never clone saved.json, backup files or account caches into a new slot.
        return kind==Saves && relative=="tipp7.versus/settings.json";
    }
    auto u8 = relative.filename().u8string();
    std::string name(u8.begin(),u8.end());
    for (char& c : name) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (id=="dankmeme.argon" && name!="settings.json" && relative.has_parent_path()) return false;
    return name!=".ds_store" && name!=".data.bin" && name!="credentials.json" &&
        name!="tokens.json" && name!="auth.json" && name!="cookies.txt" &&
        name!="ccgamemanager.dat" && name!="cclocallevels.dat";
}
inline void seedTree(fs::path const& source,fs::path const& target,size_t kind) {
    ensureDirectory(target);
    if (!existsNoLink(source)) return;
    if (!slots::directory(source)) throw std::runtime_error("Invalid Main data directory");
    for (auto it=fs::recursive_directory_iterator(source);it!=fs::recursive_directory_iterator();++it) {
        auto rel=it->path().lexically_relative(source);
        auto st=it->symlink_status();
        if (fs::is_symlink(st) || !copyEntry(rel,kind)) {
            it.disable_recursion_pending();
            continue;
        }
        if (fs::is_directory(st)) {
            if (!slots::directory(it->path())) { it.disable_recursion_pending(); continue; }
            ensureDirectory(target/rel);
        } else if (fs::is_regular_file(st)) {
#ifdef __APPLE__
            // APFS clones remain independent on write and avoid duplicating large song packs.
            if (::clonefile(it->path().c_str(),(target/rel).c_str(),0)==0) continue;
#endif
#ifdef _WIN32
            // CopyFile2 used by the MSVC standard library is missing in Wine 7.
            if (!CopyFileW(it->path().c_str(),(target/rel).c_str(),TRUE))
                throw std::runtime_error("Unable to copy mod data");
#else
            if (!fs::copy_file(it->path(),target/rel)) throw std::runtime_error("Unable to copy mod data");
#endif
        }
    }
}
// Only publish a complete copy. Main and previously published slots are never
// rotated, deleted, synchronized or used as a destination.
using PreferenceWriter = void (*)(fs::path const&, fs::path const&);
inline Roots prepare(fs::path const& root,int slot,Roots const& main,PreferenceWriter writeVersus=nullptr) {
    if (!slot || !slots::ready(root,slot)) throw std::runtime_error("Missing profile");
    auto folder=root/slots::prefix(slot);
    auto dest=folder/"geode";
    if (!existsNoLink(dest)) {
        auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
        auto tmp=folder/(".geode-init-"+std::to_string(stamp));
        if (!fs::create_directory(tmp)) throw std::runtime_error("Profile copy already in progress");
        try {
            auto targets=paths(tmp);
            for(size_t i=0;i<targets.size();++i) seedTree(main[i],targets[i],i);
            auto versus=main[Saves]/"tipp7.versus";
            if (writeVersus && slots::directory(versus) &&
                fs::is_regular_file(fs::symlink_status(versus/"saved.json"))) {
                auto out=targets[Saves]/"tipp7.versus";
                ensureDirectory(out);
                writeVersus(versus/"saved.json",out/"saved.json");
            }
            std::ofstream mark(tmp/".initialized",std::ios::binary);
            mark<<"1";
            mark.close();
            if (!mark) throw std::runtime_error("Profile initialization failed");
            fs::rename(tmp,dest);
        } catch (...) {
            std::error_code ignored;
            fs::remove_all(tmp,ignored);
            throw;
        }
    }
    if (!slots::directory(dest) || !fs::is_regular_file(fs::symlink_status(dest/".initialized")))
        throw std::runtime_error("Incomplete profile data");
    auto result=paths(dest);
    for (auto const& dir:result) ensureDirectory(dir);
    return result;
}
inline std::string rebase(std::string value,Roots const& from,Roots const& to) {
    if (value.empty()) return value;
    for(size_t i=0;i<from.size();++i) {
        auto src=from[i].generic_u8string();
        if (src.empty() || value.size()<src.size()) continue;
        auto head=value.substr(0,src.size());
#ifdef _WIN32
        std::replace(head.begin(),head.end(),'\\','/');
#endif
        if (head!=std::string(src.begin(),src.end())) continue;
        if (value.size()>src.size() && value[src.size()]!='/' && value[src.size()]!='\\') continue;
        auto dst=to[i].generic_u8string();
        return std::string(dst.begin(),dst.end())+value.substr(src.size());
    }
    return value;
}
}
