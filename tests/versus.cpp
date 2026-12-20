// Standalone integration test. Link against the SDK's mat-json implementation.
#include "../src/profile-files.hpp"
#include "../src/versus-settings.hpp"
#undef NDEBUG
#include <cassert>
#include <iostream>

int main() {
    namespace fs = std::filesystem;
    auto root = fs::temp_directory_path() / ("MultiProfileVersus-" +
        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    if (!fs::create_directory(root)) return 1;
    auto main = profile::paths(root/"Main");
    auto prepare = [&](int slot) {
        fs::create_directories(root/slots::prefix(slot));
        return profile::prepare(root,slot,main,profile::seedVersusPreferences);
    };
    auto read = [](fs::path const& file) {
        std::ifstream input(file);
        return matjson::parse(input).unwrap();
    };
    auto dir = main[0]/"tipp7.versus";
    fs::create_directories(dir);
    fs::create_directories(main[2]/"tipp7.versus");
    fs::create_directories(main[3]/"tipp7.versus");
    std::ofstream(main[2]/"tipp7.versus"/"account-cache") << "old";
    std::ofstream(main[3]/"tipp7.versus"/"art.png") << "art";
    std::ofstream(main[0]/".dankmeme.argon-data.json") << "old";
    std::ofstream(dir/"settings.json") << "{}";
    std::ofstream(dir/"saved.json.bak") << "old";
    std::ofstream(dir/"saved.json") << R"({
        "firebase-uid":"main","firebase-refresh-token":"secret","known-titles-main":"1,2",
        "cosmetics-standard-v1":{"name":"main"},"emote-set":"main","debug-staff-accounts":"123",
        "s2-dodge-penalty-seen":123,"future-account-key":42,"profile-season":"cup",
        "hud-own-x":12,"ranked-music-volume":0.5,"room-ldm":false,
        "ranked-ldm":{"account":"secret"},"live-sort":"main"
    })";
    auto first = prepare(1);
    auto saved = first[0]/"tipp7.versus"/"saved.json";
    assert(read(saved)==matjson::parse(R"({"hud-own-x":12,"ranked-music-volume":0.5,"room-ldm":false})").unwrap());
    assert(fs::exists(saved.parent_path()/"settings.json"));
    assert(!fs::exists(saved.parent_path()/"saved.json.bak"));
    assert(!fs::exists(first[0]/".dankmeme.argon-data.json"));
    assert(!fs::exists(first[2]/"tipp7.versus"/"account-cache"));
    assert(fs::exists(first[3]/"tipp7.versus"/"art.png"));
    assert(read(dir/"saved.json").contains("firebase-refresh-token"));
    std::ofstream(saved) << R"({"firebase-uid":"slot"})";
    prepare(1);
    assert(read(saved)["firebase-uid"].asString().unwrap()=="slot");
    std::ofstream(dir/"saved.json") << "{invalid";
    assert(!fs::exists(prepare(2)[0]/"tipp7.versus"/"saved.json"));
    fs::remove(dir/"saved.json");
    assert(!fs::exists(prepare(3)[0]/"tipp7.versus"/"saved.json"));
    fs::remove_all(root);
    std::cout << "Passed VERSUS preference isolation, first launch, reactivation and malformed input tests\n";
}
