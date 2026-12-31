#pragma once
#include <Geode/Geode.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/LoadingSpinner.hpp>
#include "../api/BackendClient.hpp"

// Backend picks the IDs; name, creator and difficulty always come from the GD servers.
class FinderPopup : public geode::Popup, public LevelManagerDelegate {
    BackendClient m_client;
    SearchResponse m_response;
    std::vector<geode::Ref<GJGameLevel>> m_levels;
    geode::TextInput* m_input = nullptr;
    geode::ScrollLayer* m_list = nullptr;
    geode::LoadingSpinner* m_spinner = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCMenu* m_filters = nullptr;
    int m_difficulty = 0, m_gamemode = 0;
    bool m_underrated = false, m_busy = false;

    bool init();
    ~FinderPopup() override;
    void buildFilters();
    void search(int similarTo = 0, std::string similarName = "");
    void onBackend(geode::Result<SearchResponse> result);
    void finish(std::string const& status);
    void showResults();
    void showHistory();
    void addCard(GJGameLevel* level, Recommendation const& rec);

    void loadLevelsFinished(cocos2d::CCArray* levels, char const* key, int type) override;
    void loadLevelsFailed(char const* key, int type) override;
public:
    static FinderPopup* create();
};
