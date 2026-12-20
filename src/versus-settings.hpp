#pragma once
#include <filesystem>
#include <fstream>
#include <matjson.hpp>
#include <stdexcept>

namespace profile {
// VERSUS mixes device preferences, Firebase credentials and per-user state.
// Rebuild from known scalar preferences so new account fields stay private.
inline void seedVersusPreferences(std::filesystem::path const& source,
                                  std::filesystem::path const& target) {
    std::ifstream input(source, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot read VERSUS settings");
    auto parsed = matjson::parse(input);
    if (input.bad()) throw std::runtime_error("Cannot read VERSUS settings");
    if (parsed.isErr() || !parsed.unwrap().isObject()) return;
    auto const& saved = parsed.unwrap();
    auto clean = matjson::Value::object();
    for (auto key : {"hud-own-anchor", "hud-own-scale", "hud-own-x", "hud-own-y", "hud-own-opacity",
                     "hud-opponent-anchor", "hud-opponent-scale", "hud-opponent-x", "hud-opponent-y",
                     "hud-opponent-opacity", "hud-text-anchor", "hud-text-scale", "hud-text-x",
                     "hud-text-y", "hud-text-opacity", "s2-hud-own-opacity", "s2-hud-opponent-opacity",
                     "ranked-music-song", "ranked-music-volume", "live-sort"}) {
        if (saved[key].isNumber()) clean[key] = saved[key];
    }
    for (auto key : {"patch-notes-korean", "ranked-ldm", "room-ldm", "ranked-always-download-song"}) {
        if (saved[key].isBool()) clean[key] = saved[key];
    }
    std::ofstream output(target, std::ios::binary);
    output << clean.dump();
    output.close();
    if (!output) throw std::runtime_error("Cannot save VERSUS settings");
}
}
