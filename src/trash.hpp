#pragma once
#include "slots.hpp"
#include <set>

namespace profileTrash {
namespace fs = std::filesystem;
using slots::Profile;
inline fs::path folder(fs::path const& root,int id) {
    return root/"MultiProfile/Trash"/("slot-"+std::to_string(id));
}
inline std::string nameIn(fs::path const& dir,int id) {
    auto name=slots::cleanName(slots::readText(dir/"profile-name.txt"));
    return name.empty() ? slots::label(id) : name;
}
inline std::vector<Profile> list(fs::path const& root,std::error_code& ec) {
    ec.clear();
    std::vector<Profile> rows;
    if (root.empty()) return rows;
    auto base=root/"MultiProfile";
    auto trash=base/"Trash";
    if (slots::missing(base)) return rows;
    if (!slots::directory(base) || (!slots::missing(trash) && !slots::directory(trash))) {
        ec=std::make_error_code(std::errc::not_a_directory);
        return rows;
    }
    if (slots::missing(trash)) return rows;
    for (fs::directory_iterator it(trash,ec),end; !ec && it!=end; it.increment(ec)) {
        auto const& dir=it->path();
        auto file=dir.filename().u8string();
        if (!file.starts_with(u8"slot-") || !slots::directory(dir)) continue;
        int id=slots::parseID(std::string_view(reinterpret_cast<char const*>(file.data()+5),file.size()-5));
        if (id>0) rows.push_back({id,nameIn(dir,id)});
    }
    std::sort(rows.begin(),rows.end(),[](auto const& a,auto const& b){return a.id<b.id;});
    return rows;
}
// Revalidate the item shown in the UI. Never derive a filesystem path from
// a display name or follow a replacement Trash directory or slot link.
inline bool matches(fs::path const& root,int active,Profile const& item) {
    auto dir=folder(root,item.id);
    return !root.empty() && slots::canDelete(item.id,active,slots::read(root)) &&
        slots::directory(root/"MultiProfile") && slots::directory(dir.parent_path()) &&
        slots::directory(dir) && nameIn(dir,item.id)==item.name;
}
enum class Restore { ok, renamed, occupied, failed };
inline Restore restore(fs::path const& root,int active,Profile const& item) {
    if (!matches(root,active,item)) return Restore::failed;
    auto from=folder(root,item.id);
    auto dest=root/"MultiProfile"/from.filename();
    if (!slots::missing(dest)) return Restore::occupied;
    std::error_code ec;
    auto rows=slots::list(root,active,ec);
    if (ec) return Restore::failed;
    std::set<std::string> names{"main"};
    for (auto const& row:rows) names.emplace(slots::lower(row.name));
    auto name=item.name;
    for (size_t i=2;names.contains(slots::lower(name));++i) {
        auto suffix="-"+std::to_string(i);
        name=slots::namePrefix(item.name,slots::nameLimit-suffix.size())+suffix;
    }
    if (!slots::missing(dest)) return Restore::occupied;
    fs::rename(from,dest,ec);
    if (ec) return Restore::failed;
    if (name!=item.name || fs::is_empty(dest,ec)) {
        if (!slots::writeText(dest/"profile-name.txt",name)) {
            if (slots::missing(from)) fs::rename(dest,from,ec);
            return Restore::failed;
        }
    }
    return name==item.name ? Restore::ok : Restore::renamed;
}
inline bool erase(fs::path const& root,int active,Profile const& item) {
    if (!matches(root,active,item)) return false;
    auto dir=folder(root,item.id);
    std::error_code ec;
#ifdef _WIN32
    // Reject junctions and other reparse points before deleting any files.
    for (fs::recursive_directory_iterator it(dir,ec),end; !ec && it!=end; it.increment(ec)) {
        auto attributes=GetFileAttributesW(it->path().c_str());
        if (attributes==INVALID_FILE_ATTRIBUTES || (attributes&FILE_ATTRIBUTE_REPARSE_POINT)) return false;
    }
    if (ec || !matches(root,active,item)) return false;
#endif
    // remove_all unlinks symbolic links without following their targets.
    auto removed=fs::remove_all(dir,ec);
    return !ec && removed>0 && slots::missing(dir);
}
}
