#include "BackendClient.hpp"

using namespace geode::prelude;

static std::string text(matjson::Value const& v, char const* key) {
    return v[key].asString().unwrapOr("");
}

static Result<SearchResponse> parse(web::WebResponse const& res) {
    auto json = res.json().unwrapOr(matjson::Value());
    if (!res.ok()) {
        auto message = text(json, "error");
        if (message.empty()) message = fmt::format("Cannot reach backend (code {})", res.code());
        return Err(message);
    }
    if (!json["results"].isArray()) return Err("Backend sent an invalid response");
    SearchResponse out;
    out.note = text(json, "note");
    for (auto const& item : json["results"]) {
        int id = static_cast<int>(item["id"].asInt().unwrapOr(0));
        if (id <= 0) continue;
        out.results.push_back({ id, text(item, "reason"), text(item, "gameplay"),
                                text(item, "decoration"), text(item, "source") });
    }
    return Ok(std::move(out));
}

void BackendClient::search(SearchRequest const& r, Callback callback) {
    auto body = matjson::makeObject({
        { "query", r.query }, { "difficulty", r.difficulty }, { "gamemode", r.gamemode },
        { "underrated", r.underrated }, { "similarTo", r.similarTo }
    });
    auto request = web::WebRequest();
    request.bodyJSON(body).timeout(asp::Duration::fromSecs(90));
    auto token = Mod::get()->getSettingValue<std::string>("access-token");
    if (!token.empty()) request.header("x-access-token", token);
    auto url = Mod::get()->getSettingValue<std::string>("backend-url") + "/search";
    m_task.spawn(request.post(url), [callback = std::move(callback)](web::WebResponse res) mutable {
        callback(parse(res));
    });
}
