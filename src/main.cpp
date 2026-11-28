#include <Geode/Geode.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/web.hpp>
#include <map>

using namespace geode::prelude;

namespace {
struct Act {
    std::string modId, on, menu, sprite, text;
    std::string kind, userId, title, message, url;
};
std::vector<Act> g_acts;
std::map<std::string, int64_t> g_settings; // "modId/settingId" -> default value
bool g_loaded = false;

std::string S(matjson::Value v, char const* key, std::string def = "") {
    return v[key].asString().unwrapOr(def);
}

int64_t resolveId(Act const& a) {
    if (!a.userId.empty() && a.userId[0] == '@') {
        auto key = a.modId + "/" + a.userId.substr(1);
        auto def = g_settings.count(key) ? g_settings[key] : 0;
        return Mod::get()->getSavedValue<int64_t>(key, def);
    }
    try { return std::stoll(a.userId); } catch (...) { return 0; }
}

void loadFile(auto const& p) {
    auto pathStr = p.string();
    auto txt = file::readString(p);
    if (!txt.isOk()) { log::warn("ModTS: cannot read {}", pathStr); return; }
    auto parsed = matjson::parse(txt.unwrap());
    if (!parsed.isOk()) { log::warn("ModTS: invalid JSON in {}", pathStr); return; }
    auto root = parsed.unwrap();
    if (root["modts"].asInt().unwrapOr(0) != 1) { log::warn("ModTS: {} is not modts v1", pathStr); return; }
    auto modId = S(root, "id", "unknown.mod");

    auto settingsArr = root["settings"].asArray();
    if (settingsArr.isOk()) {
        for (auto const& s : settingsArr.unwrap()) {
            g_settings[modId + "/" + S(s, "id")] = s["default"].asInt().unwrapOr(0);
        }
    }
    auto actionsArr = root["actions"].asArray();
    if (!actionsArr.isOk()) return;
    for (auto const& a : actionsArr.unwrap()) {
        if (S(a, "do") != "addButton") continue;
        Act x;
        x.modId = modId;
        x.on = S(a, "on");
        x.menu = S(a, "menu");
        x.sprite = S(a, "sprite", "GJ_button_01.png");
        x.text = S(a, "text", "Mod");
        auto c = a["onClick"];
        x.kind = S(c, "do");
        x.userId = c["userId"].isString() ? S(c, "userId") : std::to_string(c["userId"].asInt().unwrapOr(0));
        x.title = S(c, "title", "ModTS");
        x.message = S(c, "message");
        x.url = S(c, "url");
        g_acts.push_back(x);
    }
    log::info("ModTS: loaded {}", pathStr);
}

void loadDir(auto const& d) {
    auto list = file::readDirectory(d);
    if (!list.isOk()) return;
    auto entries = list.unwrap();
    for (auto const& e : entries) {
        auto name = e.string();
        if (name.size() > 6 && name.substr(name.size() - 6) == ".modts") loadFile(e);
    }
}

void loadAll() {
    if (g_loaded) return;
    g_loaded = true;
    auto d1 = dirs::getGameDir() / "modts";
    auto d2 = Mod::get()->getSaveDir() / "modts";
    loadDir(d1);
    loadDir(d2);
}

void runClick(int i) {
    if (i < 0 || i >= (int)g_acts.size()) return;
    auto& a = g_acts[i];
    if (a.kind == "openUserLevels") {
        auto obj = GJSearchObject::create(SearchType::UsersLevels, std::to_string(resolveId(a)));
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, LevelBrowserLayer::scene(obj)));
    } else if (a.kind == "openProfile") {
        ProfilePage::create((int)resolveId(a), false)->show();
    } else if (a.kind == "showPopup") {
        FLAlertLayer::create(a.title.c_str(), a.message, "OK")->show();
    } else if (a.kind == "openURL") {
        if (a.url.rfind("https://", 0) == 0) web::openLinkInBrowser(a.url);
    }
}

void addButtons(CCNode* layer, std::string const& trigger, SEL_MenuHandler cb, CCObject* target) {
    for (int i = 0; i < (int)g_acts.size(); i++) {
        auto& a = g_acts[i];
        if (a.on != trigger) continue;
        auto menu = layer->getChildByID(a.menu);
        if (!menu) continue;
        auto spr = ButtonSprite::create(a.text.c_str(), 120, true, "goldFont.fnt", a.sprite.c_str(), 30.f, 0.8f);
        auto btn = CCMenuItemSpriteExtra::create(spr, target, cb);
        btn->setTag(i);
        btn->setID(fmt::format("{}/btn-{}", a.modId, i));
        menu->addChild(btn);
        menu->updateLayout();
    }
}
}

class $modify(ModtsCreator, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        loadAll();
        addButtons(this, "CreatorLayer.init", menu_selector(ModtsCreator::onModts), this);
        return true;
    }
    void onModts(CCObject* s) { runClick(static_cast<CCNode*>(s)->getTag()); }
};

class $modify(ModtsMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        loadAll();
        addButtons(this, "MenuLayer.init", menu_selector(ModtsMenu::onModts), this);
        return true;
    }
    void onModts(CCObject* s) { runClick(static_cast<CCNode*>(s)->getTag()); }
};
