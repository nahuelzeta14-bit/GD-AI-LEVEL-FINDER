#pragma once
#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>
#include <string>
#include <vector>

struct SearchRequest {
    std::string query;
    std::string difficulty;   // "" = any
    std::string gamemode;     // "" = any
    bool underrated = false;
    int similarTo = 0;        // level ID, 0 = none
};

struct Recommendation {
    int id = 0;
    std::string reason, gameplay, decoration, source;
};

struct SearchResponse {
    std::vector<Recommendation> results;
    std::string note;
};

class BackendClient {
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_task;
public:
    using Callback = geode::Function<void(geode::Result<SearchResponse>)>;
    void search(SearchRequest const& request, Callback callback);
};
