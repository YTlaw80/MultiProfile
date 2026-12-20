#pragma once
#include "../src/profile-files.hpp"
#include <iostream>

inline void testModProfiles(std::filesystem::path const& root) {
    namespace fs = std::filesystem;
    for (auto kind : {profile::Saves,profile::Config,profile::Persistent,profile::Resources}) {
        for (auto id : {"ytlaw80.multi_profile","local.multi_profile","local.korean_text"})
            assert(!profile::copyEntry(fs::path(id)/"file",kind));
        assert(profile::copyEntry(fs::path("ytlaw80.korean_text")/"file",kind));
    }
    // Account-bearing files must never reach the generic byte-for-byte copy path.
    for (auto kind : {profile::Saves,profile::Config,profile::Persistent}) {
        for (auto name : {"saved.json","saved.json.bak","cache/player.json","auth.json"}) {
            assert(!profile::copyEntry(fs::path("tipp7.versus")/name,kind));
        }
        assert(!profile::copyEntry(".dankmeme.argon-data.json",kind));
    }
    assert(profile::copyEntry("tipp7.versus/settings.json",profile::Saves));
    assert(profile::copyEntry("tipp7.versus/icon.png",profile::Resources));
    auto main=profile::paths(root/"MainMods");
    for(auto const& folder:main) {
        fs::create_directories(folder/"demo.example");
        std::ofstream(folder/"demo.example"/"user.txt")<<"original";
    }
    fs::create_directories(main[0]/"geode.loader");
    fs::create_directories(main[0]/"dankmeme.argon");
    std::ofstream(main[0]/"geode.loader"/"saved.json")<<"{}";
    std::ofstream(main[0]/"dankmeme.argon"/".data.bin")<<"skip";
    std::ofstream(main[0]/"demo.example"/"settings.json")<<"{}";
    std::ofstream(main[0]/"demo.example"/"saved.json")<<"{}";
    fs::create_directories(main[1]/"demo.example"/"packs");
    std::ofstream(main[1]/"demo.example"/"packs"/"blue.png")<<"blue";
    std::error_code ec;
    fs::create_directory_symlink(main[0],main[1]/"demo.example"/"link",ec);
    auto first=profile::prepare(root,1,main);
    assert(!fs::exists(first[0]/"geode.loader"));
    assert(!fs::exists(first[0]/"dankmeme.argon"/".data.bin"));
    assert(!fs::exists(first[1]/"demo.example"/"link"));
    assert(fs::exists(first[0]/"demo.example"/"settings.json"));
    assert(fs::exists(first[0]/"demo.example"/"saved.json"));
    auto texture=fs::path("demo.example")/"packs"/"blue.png";
    assert(fs::exists(first[1]/texture));
    assert(profile::rebase((main[1]/texture).generic_string(),main,first)==(first[1]/texture).generic_string());
    auto external=main[1].generic_string()+"-other/file";
    assert(profile::rebase(external,main,first)==external);
    for (int i=0;i<4;i++) {
        auto rel=fs::path("demo.example")/"user.txt";
        std::ofstream(first[i]/rel)<<"first";
        std::ofstream(main[i]/rel)<<"second";
    }
    fs::remove(first[1]/texture);
    auto next=profile::prepare(root,2,main);
    auto again=profile::prepare(root,1,main);
    assert(!fs::exists(again[1]/texture) && fs::exists(next[1]/texture));
    for (int i=0;i<4;i++) {
        auto rel=fs::path("demo.example")/"user.txt";
        assert(std::ifstream(again[i]/rel).get()=='f');
        assert(std::ifstream(next[i]/rel).get()=='s');
        assert(std::ifstream(main[i]/rel).get()=='s');
        assert(fs::exists(root/"CCGameManager.dat"));
    }
    auto bad=main;
    bad[3]=main[3]/"demo.example"/"user.txt";
    bool failed=false;
    try { profile::prepare(root,3,bad); } catch(std::exception const&) { failed=true; }
    assert(failed && !fs::exists(root/slots::prefix(3)/"geode"));
    assert(fs::exists(profile::prepare(root,3,main)[1]/texture));
    fs::create_directories(root/slots::prefix(4)/"geode");
    failed=false;
    try { profile::prepare(root,4,main); } catch(std::exception const&) { failed=true; }
    assert(failed);
    std::cout<<"Passed independent mod saves, config, persistent and resources, path rebasing, single copy, failure and retry checks\n";
}
