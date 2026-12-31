#include "FinderPopup.hpp"
#include "../data/History.hpp"
#include <array>

using namespace geode::prelude;

static constexpr std::array DIFFICULTIES { "Any", "Easy", "Medium", "Hard", "Insane", "Extreme" };
static constexpr std::array GAMEMODES { "Any", "Wave", "Ship", "Cube", "UFO", "Robot", "Spider", "Swing" };
static constexpr float CARD_W = 390.f, CARD_H = 92.f;

static std::string demonName(GJGameLevel* level) {
    if (static_cast<int>(level->m_demon) == 0)
        return fmt::format("{} stars", static_cast<int>(level->m_stars));
    switch (level->m_demonDifficulty) {
        case 3: return "Easy Demon";
        case 4: return "Medium Demon";
        case 5: return "Insane Demon";
        case 6: return "Extreme Demon";
        default: return "Hard Demon";
    }
}

static CCMenuItemSpriteExtra* textButton(std::string const& caption, float scale, Function<void()> fn) {
    auto sprite = ButtonSprite::create(caption.c_str(), "bigFont.fnt", "GJ_button_01.png", .8f);
    sprite->setScale(scale);
    return CCMenuItemExt::createSpriteExtra(sprite, [fn = std::move(fn)](auto) mutable { fn(); });
}

static void addLine(CCNode* card, std::string const& value, float y, float scale, ccColor3B color, float width) {
    auto label = CCLabelBMFont::create(value.c_str(), "bigFont.fnt");
    label->setAnchorPoint({ 0.f, .5f });
    label->setPosition({ 8.f, y });
    label->setColor(color);
    label->limitLabelWidth(width, scale, .1f);
    card->addChild(label);
}

FinderPopup* FinderPopup::create() {
    auto ret = new FinderPopup();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

FinderPopup::~FinderPopup() {
    auto glm = GameLevelManager::sharedState();
    if (glm->m_levelManagerDelegate == this) glm->m_levelManagerDelegate = nullptr;
}

bool FinderPopup::init() {
    if (!Popup::init(440.f, 300.f)) return false;
    this->setTitle("AI Level Finder");

    m_input = TextInput::create(320.f, "Describe a level...", "chatFont.fnt");
    m_input->setCommonFilter(CommonFilter::Any);
    m_input->setMaxCharCount(150);
    m_mainLayer->addChildAtPosition(m_input, Anchor::Top, { -35.f, -50.f });

    auto go = textButton("Search", .7f, [this] { this->search(); });
    m_buttonMenu->addChildAtPosition(go, Anchor::Top, { 168.f, -50.f });

    m_filters = CCMenu::create();
    m_filters->setContentSize({ 420.f, 24.f });
    m_filters->ignoreAnchorPointForPosition(false);
    m_filters->setLayout(RowLayout::create()->setGap(6.f)->setAutoScale(false));
    m_mainLayer->addChildAtPosition(m_filters, Anchor::Top, { 0.f, -80.f });
    this->buildFilters();

    m_list = ScrollLayer::create({ CARD_W, 180.f });
    m_list->m_contentLayer->setLayout(ScrollLayer::createDefaultListLayout(4.f));
    m_list->ignoreAnchorPointForPosition(false);
    m_mainLayer->addChildAtPosition(m_list, Anchor::Bottom, { 0.f, 105.f });

    m_status = CCLabelBMFont::create("Type a request and press Search", "goldFont.fnt");
    m_status->limitLabelWidth(400.f, .45f, .2f);
    m_mainLayer->addChildAtPosition(m_status, Anchor::Bottom, { 0.f, 9.f });

    m_spinner = LoadingSpinner::create(40.f);
    m_spinner->setVisible(false);
    m_mainLayer->addChildAtPosition(m_spinner, Anchor::Center, { 0.f, -30.f });
    return true;
}

void FinderPopup::buildFilters() {
    m_filters->removeAllChildren();
    m_filters->addChild(textButton(fmt::format("Demon: {}", DIFFICULTIES[m_difficulty]), .55f, [this] {
        m_difficulty = (m_difficulty + 1) % DIFFICULTIES.size();
        this->buildFilters();
    }));
    m_filters->addChild(textButton(fmt::format("Mode: {}", GAMEMODES[m_gamemode]), .55f, [this] {
        m_gamemode = (m_gamemode + 1) % GAMEMODES.size();
        this->buildFilters();
    }));
    m_filters->addChild(textButton(m_underrated ? "Underrated: On" : "Underrated: Off", .55f, [this] {
        m_underrated = !m_underrated;
        this->buildFilters();
    }));
    m_filters->addChild(textButton("History", .55f, [this] { this->showHistory(); }));
    m_filters->updateLayout();
}

void FinderPopup::search(int similarTo, std::string similarName) {
    if (m_busy) return;
    SearchRequest request;
    request.query = similarTo ? "Levels similar to " + similarName : std::string(m_input->getString());
    request.similarTo = similarTo;
    request.difficulty = m_difficulty ? DIFFICULTIES[m_difficulty] : "";
    request.gamemode = m_gamemode ? GAMEMODES[m_gamemode] : "";
    request.underrated = m_underrated;
    if (request.query.empty() && !m_underrated && !m_difficulty && !m_gamemode) {
        m_status->setString("Type something or pick a filter");
        return;
    }
    history::add(request.query);
    m_busy = true;
    m_spinner->setVisible(true);
    m_list->m_contentLayer->removeAllChildren();
    m_status->setString("Asking the AI...");
    m_client.search(request, [this](Result<SearchResponse> result) { this->onBackend(std::move(result)); });
}

void FinderPopup::finish(std::string const& status) {
    m_busy = false;
    m_spinner->setVisible(false);
    m_status->setString(status.c_str());
    m_status->limitLabelWidth(400.f, .45f, .2f);
}

void FinderPopup::onBackend(Result<SearchResponse> result) {
    if (result.isErr()) return this->finish(result.unwrapErr());
    m_response = std::move(result).unwrap();
    if (m_response.results.empty())
        return this->finish(m_response.note.empty() ? "No matching levels" : m_response.note);

    std::string ids;
    for (auto const& rec : m_response.results) {
        if (!ids.empty()) ids += ',';
        ids += std::to_string(rec.id);
    }
    m_status->setString("Checking levels on the GD servers...");
    auto glm = GameLevelManager::sharedState();
    glm->m_levelManagerDelegate = this;
    glm->getOnlineLevels(GJSearchObject::create(SearchType::Type19, ids + "&gameVersion=22"));
}

void FinderPopup::loadLevelsFinished(CCArray* levels, char const*, int) {
    GameLevelManager::sharedState()->m_levelManagerDelegate = nullptr;
    m_levels.clear();
    if (levels) {
        for (auto level : CCArrayExt<GJGameLevel*>(levels)) m_levels.push_back(level);
    }
    this->showResults();
}

void FinderPopup::loadLevelsFailed(char const*, int) {
    GameLevelManager::sharedState()->m_levelManagerDelegate = nullptr;
    this->finish("The GD servers did not return these levels. Try again shortly.");
}

void FinderPopup::showResults() {
    m_list->m_contentLayer->removeAllChildren();
    int shown = 0;
    // Keep the AI's ranking; drop anything GD doesn't confirm.
    for (auto const& rec : m_response.results) {
        for (auto const& level : m_levels) {
            if (static_cast<int>(level->m_levelID) != rec.id) continue;
            if (m_difficulty && demonName(level) != fmt::format("{} Demon", DIFFICULTIES[m_difficulty])) break;
            this->addCard(level, rec);
            ++shown;
            break;
        }
    }
    m_list->m_contentLayer->updateLayout();
    m_list->scrollToTop();
    this->finish(!shown ? "No results passed verification" :
        m_response.note.empty() ? fmt::format("{} levels found", shown) : m_response.note);
}

void FinderPopup::addCard(GJGameLevel* level, Recommendation const& rec) {
    auto card = CCNode::create();
    card->setContentSize({ CARD_W, CARD_H });
    auto bg = NineSlice::create("square02b_001.png");
    bg->setContentSize({ CARD_W, CARD_H });
    bg->setColor({ 0, 0, 0 });
    bg->setOpacity(90);
    card->addChildAtPosition(bg, Anchor::Center);

    std::string name = level->m_levelName;
    std::string creator = level->m_creatorName.empty() ? "unknown" : std::string(level->m_creatorName);
    int id = rec.id;
    addLine(card, name, 80.f, .5f, { 255, 255, 255 }, 290.f);
    addLine(card, fmt::format("by {} | {} | ID {}", creator, demonName(level), id), 64.f, .3f, { 255, 210, 90 }, 290.f);
    addLine(card, "Gameplay: " + rec.gameplay, 50.f, .28f, { 140, 230, 255 }, 290.f);
    addLine(card, "Deco: " + rec.decoration, 37.f, .28f, { 210, 170, 255 }, 290.f);
    addLine(card, "Data: " + rec.source, 25.f, .25f, { 170, 170, 170 }, 290.f);
    addLine(card, "Why: " + rec.reason, 11.f, .3f, { 190, 255, 160 }, 375.f);

    auto menu = CCMenu::create();
    menu->setPosition({ 0.f, 0.f });
    auto place = [menu](CCMenuItemSpriteExtra* button, float y) {
        button->setPosition({ 345.f, y });
        menu->addChild(button);
    };
    Ref<GJGameLevel> ref = level;
    place(textButton("Open", .5f, [ref] {
        CCDirector::get()->pushScene(CCTransitionFade::create(.5f, LevelInfoLayer::scene(ref, false)));
    }), 74.f);
    place(textButton("Copy ID", .5f, [id] {
        utils::clipboard::write(std::to_string(id));
        Notification::create("ID copied", NotificationIcon::Success)->show();
    }), 52.f);
    place(textButton("More Like This", .4f, [this, id, name] {
        // Deferred: searching removes the card (and this button) from the list.
        Loader::get()->queueInMainThread([self = Ref(this), id, name] { self->search(id, name); });
    }), 30.f);
    card->addChild(menu);
    m_list->m_contentLayer->addChild(card);
}

void FinderPopup::showHistory() {
    if (m_busy) return;
    m_list->m_contentLayer->removeAllChildren();
    for (auto const& query : history::get()) {
        auto row = CCNode::create();
        row->setContentSize({ CARD_W, 28.f });
        addLine(row, query, 14.f, .35f, { 255, 255, 255 }, 310.f);
        auto menu = CCMenu::create();
        menu->setPosition({ 0.f, 0.f });
        auto use = textButton("Use", .45f, [this, query] { m_input->setString(query); });
        use->setPosition({ 360.f, 14.f });
        menu->addChild(use);
        row->addChild(menu);
        m_list->m_contentLayer->addChild(row);
    }
    m_list->m_contentLayer->updateLayout();
    m_list->scrollToTop();
    m_status->setString(history::get().empty() ? "No history yet" : "Recent searches");
}
