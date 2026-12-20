#pragma once
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif
#include "profile-name.hpp"
#include <algorithm>
#include <charconv>
#include <limits>
#include <map>
#include <vector>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
namespace slots {
namespace fs = std::filesystem;
inline std::string label(int n) { return n ? "Slot " + std::to_string(n) : "Main"; }
inline std::string prefix(int n) {
    return n ? "MultiProfile/slot-" + std::to_string(n) + "/" : "";
}
inline std::string writable(int n, std::string path) {
    if (!n || path.empty()) return path;
    auto suffix = prefix(n);
    if (path.back()!='/' && path.back()!='\\') path.push_back('/');
    if (!path.ends_with(suffix)) path += suffix;
    return path;
}
inline std::string route(int n, std::string name) {
    if (name == "CCGameManager.dat" || name == "CCLocalLevels.dat")
        return prefix(n) + name;
    return name;
}
// Mobile builds can pass a base name or an absolute save path. Preserve the
// launcher prefix and only route files directly inside a known save root.
inline std::string mobileRoute(int n, std::string name, fs::path const& root) {
    if (n <= 0 || root.empty()) return name;
    std::string_view view(name);
    auto sep = view.rfind('/');
    if (sep == view.npos) return route(n,name);
    auto base = view.substr(0,sep);
    if (base != root.generic_string() && base != "/data/data/com.robtopx.geometryjump" &&
        base != "/data/user/0/com.robtopx.geometryjump") return name;
    return name.substr(0,sep+1) + route(n,name.substr(sep+1));
}
inline bool matchesSlot(int n, std::string_view path, std::string_view file) {
    if (n <= 0) return false;
    auto expected = prefix(n) + std::string(file);
    return path == expected || path.ends_with("/" + expected);
}
inline int parseID(std::string_view text) {
    if (text.empty() || text.front() < '1' || text.front() > '9') return 0;
    int id = 0;
    auto end = text.data()+text.size();
    auto result = std::from_chars(text.data(),end,id);
    return result.ec == std::errc{} && result.ptr == end ? id : 0;
}
inline std::string readText(fs::path const& path) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(path,ec))) return {};
    std::ifstream in(path,std::ios::binary);
    char buf[3*nameLimit+1];
    in.read(buf,sizeof buf);
    if (!in.eof() || in.bad()) return {};
    return std::string(buf,in.gcount());
}
inline bool directory(fs::path const& path) {
#ifdef _WIN32
    auto attr = GetFileAttributesW(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) &&
        !(attr & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    std::error_code ec;
    return fs::is_directory(fs::symlink_status(path,ec));
#endif
}
inline bool ready(fs::path const& root, int n) {
    if (root.empty() || n < 0) return false;
    if (!n) return true;
    auto dir = root / "MultiProfile" / ("slot-" + std::to_string(n));
    return directory(dir.parent_path()) && directory(dir);
}
inline int read(fs::path const& root) {
    if (root.empty() || !directory(root/"MultiProfile")) return 0;
    return parseID(readText(root/"MultiProfile/next"));
}
// Unlike startup fallback, a visible Restart button requires an explicit,
// valid selection. Zero switches back to Main, -1 means no pending change.
inline int restartTarget(fs::path const& root,int active) {
    if (root.empty() || !directory(root/"MultiProfile")) return -1;
    auto text=readText(root/"MultiProfile/next");
    auto id=parseID(text);
    if ((!id && text!="0") || id==active || !ready(root,id)) return -1;
    return id;
}
inline bool ensureBase(fs::path const& root) {
    if (root.empty()) return false;
    std::error_code ec;
    fs::create_directory(root/"MultiProfile",ec);
    return !ec && directory(root/"MultiProfile");
}
inline bool writeText(fs::path const& dest, std::string const& text) {
    auto base = dest.parent_path();
#ifdef _WIN32
    auto tmp = base / ("tmp." + std::to_string(GetCurrentProcessId()) + "." +
        std::to_string(GetTickCount64()));
    auto file = CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,
                            FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    bool ok = WriteFile(file,text.data(),static_cast<DWORD>(text.size()),&written,nullptr) &&
        written==text.size() && FlushFileBuffers(file);
    if (CloseHandle(file) && ok && MoveFileExW(tmp.c_str(),dest.c_str(),
        MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(tmp.c_str());
#else
    auto tmp = (base / "tmp.XXXXXX").string();
    int fd = mkstemp(tmp.data());
    if (fd < 0) return false;
    bool ok = ::write(fd,text.data(),text.size())==static_cast<ssize_t>(text.size()) && fsync(fd)==0;
    if (::close(fd)==0 && ok && ::rename(tmp.c_str(),dest.c_str())==0) return true;
    ::unlink(tmp.c_str());
#endif
    return false;
}
inline bool select(fs::path const& root, int n) {
    return ensureBase(root) && ready(root,n) && writeText(root/"MultiProfile/next",std::to_string(n));
}

struct Profile { int id; std::string name; bool operator==(Profile const&) const = default; };
inline fs::path namePath(fs::path const& root,int id) {
    return id ? root/prefix(id)/"profile-name.txt" : root/"MultiProfile/main-name.txt";
}
inline std::string displayName(fs::path const& root,int id) {
    auto name=cleanName(readText(namePath(root,id)));
    return name.empty() ? label(id) : name;
}
// Only the display order changes. Ignore duplicate, missing and unknown IDs,
// and put profiles created since the last reorder at the end in ID order.
inline void applyOrder(fs::path const& file,std::vector<Profile>& rows) {
    std::map<int,size_t> rank;
    std::error_code ec;
    if (fs::is_regular_file(fs::symlink_status(file,ec))) {
        std::ifstream in(file,std::ios::binary);
        char line[16];
        while (in.getline(line,sizeof line)) {
            std::string_view text(line);
            auto id=parseID(text);
            if (id || text=="0") rank.try_emplace(id,rank.size());
        }
    }
    auto index=[&](int id) {
        auto it=rank.find(id);
        return it==rank.end() ? rank.size() : it->second;
    };
    std::sort(rows.begin(),rows.end(),[&](auto const& a,auto const& b) {
        auto left=index(a.id),right=index(b.id);
        return left==right ? a.id<b.id : left<right;
    });
}
// The old menu pre-created five directories. Only omit unused placeholders.
// Keep the actual directory ID stable regardless of display order or name.
inline std::vector<Profile> list(fs::path const& root,int active,std::error_code& ec,int next) {
    ec.clear();
    std::vector<Profile> rows{{0,"Main"}};
    auto base = root/"MultiProfile";
    if (!ensureBase(root)) {
        ec = std::make_error_code(std::errc::permission_denied);
        return rows;
    }
    rows.front().name=displayName(root,0);
    for (fs::directory_iterator it(base,ec),end; !ec && it!=end; it.increment(ec)) {
        auto const& dir=it->path();
        auto file=dir.filename().u8string();
        if (!file.starts_with(u8"slot-") || !directory(dir)) continue;
        auto id=parseID(std::string_view(reinterpret_cast<char const*>(file.data()+5),file.size()-5));
        if (!id) continue;
        // A named profile is nonempty. Only probe legacy placeholders
        // when no name was found. Never follow a slot symlink.
        auto name=cleanName(readText(dir/"profile-name.txt"));
        if (name.empty()) {
            if (id!=active && id!=next && fs::is_empty(dir,ec)) continue;
            if (ec) break;
            name=label(id);
        }
        rows.push_back({id,std::move(name)});
    }
    applyOrder(base/"order.txt",rows);
    return rows;
}
inline std::vector<Profile> list(fs::path const& root,int active,std::error_code& ec) {
    return list(root,active,ec,read(root));
}
inline bool reorder(fs::path const& root,int active,int id,int direction,
                    std::vector<Profile>* committed=nullptr) {
    if (direction!=-1 && direction!=1) return false;
    std::error_code ec;
    auto rows=list(root,active,ec);
    if (ec) return false;
    auto row=std::find_if(rows.begin(),rows.end(),[id](auto const& p){ return p.id==id; });
    if (row==rows.end() || (direction<0 && row==rows.begin()) ||
        (direction>0 && row+1==rows.end())) return false;
    std::iter_swap(row,row+direction);
    std::string order;
    for (auto const& item:rows) order+=std::to_string(item.id)+"\n";
    if (!writeText(root/"MultiProfile/order.txt",order)) return false;
    if (committed) *committed=std::move(rows);
    return true;
}
inline bool canDelete(int id,int active,int next) {
    return id>0 && id!=active && id!=next;
}
inline bool missing(fs::path const& path) {
    std::error_code ec;
    return fs::symlink_status(path,ec).type()==fs::file_type::not_found;
}
// Move the entire inactive folder on the same volume. No recursive removal
// and no renumbering. Verify the selection and name again after confirmation.
inline bool moveToTrash(fs::path const& root,int active,int id,std::string const& confirmedName) {
    if (!canDelete(id,active,read(root)) || !ready(root,id) ||
        displayName(root,id)!=confirmedName) return false;
    auto base=root/"MultiProfile";
    auto trash=base/"Trash";
    std::error_code ec;
    fs::create_directory(trash,ec);
    if (ec || !directory(trash)) return false;
    auto dir="slot-"+std::to_string(id);
    if (!missing(trash/dir)) return false;
    fs::rename(base/dir,trash/dir,ec);
    return !ec;
}
inline std::string lower(std::string s) {
    for (auto& c:s) if (c>='A' && c<='Z') c+='a'-'A';
    return s;
}
enum class SaveResult { ok, invalid, duplicate, failed };
// A negative ID is a new profile. Saving a name never changes the next launch.
inline SaveResult saveName(fs::path const& root,int active,int id,std::string name) {
    name=cleanName(name);
    if (name.empty()) return SaveResult::invalid;
    std::error_code ec;
    auto rows=list(root,active,ec);
    if (ec) return SaveResult::failed;
    auto key=lower(name);
    if (id!=0 && key=="main") return SaveResult::duplicate;
    bool found=false;
    for (auto const& row:rows) {
        if (row.id==id) found=true;
        else if (lower(row.name)==key) return SaveResult::duplicate;
    }
    if (id<0) {
        id=0;
        for (auto const& row:rows) id=std::max(id,row.id);
        auto trash=root/"MultiProfile/Trash";
        if (!missing(trash) && !directory(trash)) return SaveResult::failed;
        for (;;) {
            if (id==(std::numeric_limits<int>::max)()) return SaveResult::failed;
            ++id;
            auto dir=root/"MultiProfile"/("slot-"+std::to_string(id));
            // Reserve the old ID so a deleted folder can be restored.
            if (!missing(trash/dir.filename())) {
                if (!directory(trash/dir.filename())) return SaveResult::failed;
                continue;
            }
            if (fs::create_directory(dir,ec)) break;
            if (ec && ec!=std::errc::file_exists) return SaveResult::failed;
            ec.clear();
            if (directory(dir) && fs::is_empty(dir,ec)) break;
            if (ec) return SaveResult::failed;
        }
    } else if (!found) return SaveResult::failed;
    return ready(root,id) && writeText(namePath(root,id),name) ? SaveResult::ok : SaveResult::failed;
}
}
