#pragma once
#include "slots.hpp"
#include <optional>

// A small, non-authoritative display cache. Never deserialize a different
// profile's game save or store any login credentials.
namespace preview {
namespace fs = std::filesystem;
struct Info {
    std::string account; // Empty means signed out.
    int cube,primary,secondary,glow; // RGB, -1 for no glow
    int stars,moons,diamonds,demons;
    bool operator==(Info const&) const = default;
};
inline bool valid(Info const& p) {
    auto color=[](int rgb) { return rgb>=0 && rgb<=0xffffff; };
    return p.account.size()<=32 && p.account.find_first_not_of(slots::allowed)==std::string::npos &&
        p.cube>0 && p.cube<=65535 && color(p.primary) && color(p.secondary) &&
        (p.glow==-1 || color(p.glow)) && p.stars>=0 && p.moons>=0 && p.diamonds>=0 && p.demons>=0;
}
inline fs::path path(fs::path const& root,int id) {
    return id ? root/slots::prefix(id)/"preview-v1.txt" : root/"MultiProfile/main-preview-v1.txt";
}
inline std::optional<Info> parse(std::string_view text) {
    auto split=text.find('\n');
    if (split==text.npos || split>32) return {};
    Info p{};
    p.account=std::string(text.substr(0,split));
    text.remove_prefix(split+1);
    for (int* field:{&p.cube,&p.primary,&p.secondary,&p.glow,&p.stars,&p.moons,&p.diamonds,&p.demons}) {
        auto end=text.find('\n');
        if (end==text.npos) return {};
        auto num=std::from_chars(text.data(),text.data()+end,*field);
        if (num.ec!=std::errc{} || num.ptr!=text.data()+end) return {};
        text.remove_prefix(end+1);
    }
    if (!text.empty() || !valid(p)) return {};
    return p;
}
inline std::optional<Info> loadFile(fs::path const& file) {
    std::error_code ec;
    if (!fs::is_regular_file(fs::symlink_status(file,ec))) return {};
    std::ifstream stream(file,std::ios::binary);
    char buf[160];
    stream.read(buf,sizeof buf);
    if (stream.bad() || !stream.eof()) return {};
    return parse(std::string_view(buf,stream.gcount()));
}
inline std::optional<Info> load(fs::path const& root,int id) {
    if (!slots::ready(root,id) || !slots::directory(root/"MultiProfile")) return {};
    return loadFile(path(root,id));
}
inline bool save(fs::path const& root,int id,Info const& p) {
    if (!valid(p) || !slots::ensureBase(root) || !slots::ready(root,id)) return false;
    auto file=path(root,id);
    if (loadFile(file)==p) return true;
    std::string text=p.account+"\n";
    for (int value:{p.cube,p.primary,p.secondary,p.glow,p.stars,p.moons,p.diamonds,p.demons})
        text+=std::to_string(value)+"\n";
    return slots::writeText(file,text);
}
}
