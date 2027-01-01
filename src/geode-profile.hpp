#pragma once
#include "profile-files.hpp"
#include "versus-settings.hpp"
#include <Geode/loader/ModSettingsManager.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/addresser.hpp>
#include <loader/ModImpl.hpp>

// Geode 6.2.1 caches m_saveDirPath before any early mod runs. The non-Windows
// loaders export this SDK accessor; the Windows import library omits it.
#ifdef GEODE_IS_WINDOWS
geode::Mod::Impl* geode::ModImpl::getImpl(geode::Mod* mod) {
    return mod->m_impl.get();
}
#endif

namespace profile {
using namespace geode;
using Path=asp::fs::Path;
inline Path nativePath(fs::path const& p) {
#ifdef _WIN32
    return Path::fromWide(p.native());
#else
    return Path(p.native());
#endif
}
inline Path& base(size_t index) {
    static std::array<Path,4> bases;
    return bases[index];
}
inline Path saves() { return base(Saves); }
inline Path config() { return base(Config); }
inline Path persistent() { return base(Persistent); }
inline Path resources() { return base(Resources); }

struct Routes {
    std::vector<Hook*> pending;
    void bind(Path (*fn)(),Path (*replacement)(),char const* label) {
        auto address = reinterpret_cast<void*>(addresser::getNonVirtual(fn));
        auto result=Mod::get()->hook(address,replacement,label);
        if (result.isErr()) throw std::runtime_error(std::string("Cannot redirect ")+label);
        pending.push_back(result.unwrap());
    }
    ~Routes() {
        for (auto it=pending.rbegin(); it!=pending.rend(); ++it)
            (void)Mod::get()->disownHook(*it);
    }
};
inline matjson::Value readObject(fs::path const& f) {
    if (!existsNoLink(f)) return matjson::Value::object();
    if (!fs::is_regular_file(f)) throw std::runtime_error("Invalid mod data file");
    auto data=geode::utils::file::readJson(nativePath(f));
    if (data.isErr() || !data.unwrap().isObject()) throw std::runtime_error("Unreadable mod JSON");
    return std::move(data).unwrap();
}
inline void fixPaths(matjson::Value& value,Roots const& from,Roots const& to) {
    if (value.isString()) {
        auto text=value.asString().unwrap();
        auto mapped=rebase(text,from,to);
        if (mapped!=text) value=std::move(mapped);
    } else if (value.isObject() || value.isArray()) {
        for (auto& child:value) fixPaths(child,from,to);
    }
}
struct State {
    Mod* mod;
    Path folder;
    matjson::Value settings,values;
};
inline size_t activate(fs::path const& root,int slot,bool& committed) {
    auto loader=Loader::get();
    // ModImpl is private. Never write through an unverified SDK layout.
    auto const running=loader->getVersion();
    auto const target=Mod::get()->getMetadata().getGeodeVersion();
    if (target!=VersionInfo(6,2,1) || running!=target)
        throw std::runtime_error(fmt::format("Unsupported Geode {} (profile layout verified for 6.2.1)",running.toVString()));
    Roots main={dirs::getModsSaveDir().native(),dirs::getModConfigDir().native(),
                dirs::getModPersistentDir().native(),dirs::getGeodeResourcesDir().native()};
    auto mods=loader->getAllMods();
    std::vector<Mod*> targets;
    for(auto mod:mods) {
        if (mod==Mod::get() || mod->isInternal() || mod->getID().view().starts_with("geode_invalid")) continue;
        auto id=std::string(mod->getID().view());
        if (id.empty() || id=="." || id==".." || id.find_first_of("/\\:")!=std::string::npos)
            throw std::runtime_error("Unexpected mod ID");
        if (mod->isLoaded()) throw std::runtime_error("Already loaded mod: "+id);
        auto impl=ModImpl::getImpl(mod);
        // Confirm the SDK layout against public accessors before changing it.
        if (!impl || impl->m_self!=mod || impl->m_settings.get()!=ModSettingsManager::from(mod) ||
            !impl->m_settings || &impl->m_saved!=&mod->getSaveContainerConst() ||
            impl->m_saveDirPath!=mod->getSaveDir() || fs::path(mod->getSaveDir().native())!=main[Saves]/id)
            throw std::runtime_error("Mod save layout mismatch: "+id);
        targets.push_back(mod);
    }
    auto to=prepare(root,slot,main,seedVersusPreferences);
    std::vector<State> states;
    for(auto mod:targets) {
        auto id=std::string(mod->getID().view());
        auto dir=to[Saves]/id;
        ensureDirectory(dir);
        for(auto i:{Config,Persistent,Resources})
            if (existsNoLink(to[i]/id) && !slots::directory(to[i]/id))
                throw std::runtime_error("Invalid mod folder: "+id);
        auto settings=readObject(dir/"settings.json");
        auto values=readObject(dir/"saved.json");
        fixPaths(settings,main,to);
        fixPaths(values,main,to);
        states.push_back({mod,nativePath(dir),std::move(settings),std::move(values)});
    }
    for(size_t i=0;i<to.size();++i) base(i)=nativePath(to[i]);
    Routes routes;
    routes.pending.reserve(4);
    routes.bind(&dirs::getModConfigDir,&config,"Multi Profile config");
    routes.bind(&dirs::getModPersistentDir,&persistent,"Multi Profile persistent");
    routes.bind(&dirs::getModsSaveDir,&saves,"Multi Profile saves");
    routes.bind(&dirs::getGeodeResourcesDir,&resources,"Multi Profile resources");
    if(dirs::getModsSaveDir()!=saves() || dirs::getModConfigDir()!=config() ||
       dirs::getModPersistentDir()!=persistent() || dirs::getGeodeResourcesDir()!=resources())
        throw std::runtime_error("Geode directory hooks unavailable");
    for(auto mod:targets) {
        auto id=mod->getID();
        if(mod->getConfigDir(false)!=(config()/id) || mod->getPersistentDir(false)!=(persistent()/id) ||
           mod->getResourcesDir()!=(resources()/id))
            throw std::runtime_error("Directory verification failed for "+std::string(id.view()));
    }
    // Loader initialized all managers from Main before processing early mods.
    // Install every destination first so no later write goes to a Main file.
    for(auto& state:states) {
        auto impl=ModImpl::getImpl(state.mod);
        impl->m_saveDirPath=std::move(state.folder);
    }
    routes.pending.clear();
    committed=true;
    for(auto& state:states) {
        auto mod=state.mod;
        ModImpl::getImpl(mod)->m_saved=std::move(state.values);
        for(auto const& key:mod->getSettingKeys()) {
            if (!state.settings.contains(key)) {
                if (auto setting=mod->getSetting(key);setting && !setting->isDefaultValue()) setting->reset();
            }
        }
        if (auto result=ModSettingsManager::from(mod)->load(state.settings);result.isErr())
            log::warn("Cannot load settings for {}",mod->getID());
    }
    cocos2d::CCFileUtils::get()->addPriorityPath(base(Resources).c_str());
    return states.size();
}
}
