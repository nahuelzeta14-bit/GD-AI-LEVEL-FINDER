#pragma once
#include <Geode/Geode.hpp>
#include <matjson/std.hpp>
#include <algorithm>

namespace history {
    inline std::vector<std::string> get() {
        return geode::Mod::get()->getSavedValue<std::vector<std::string>>("history", {});
    }
    inline void add(std::string const& query) {
        if (query.empty()) return;
        auto list = get();
        std::erase(list, query);
        list.insert(list.begin(), query);
        if (list.size() > 20) list.resize(20);
        geode::Mod::get()->setSavedValue("history", list);
    }
}
