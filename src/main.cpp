#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <random>

using namespace geode::prelude;

static bool isWaveChallenge(GJGameLevel* level) {
    auto name = utils::string::toLower(std::string(level->m_levelName));
    return name.find("wave challenge") != std::string::npos;
}

static int randomInt(int min, int max) {
    static std::mt19937 rng(std::random_device{}());
    return std::uniform_int_distribution<int>(min, max)(rng);
}

class WavePopup : public Popup, public LevelManagerDelegate {
protected:
    int m_difficulty = 1; // 1 = easy 5 = insane and all in between.
    int m_maxPage = 9;
    bool m_busy = false;
    std::vector<CCSprite*> m_choices;
    CCLabelBMFont* m_status = nullptr;

    bool init() {
        if (!Popup::init(380.f, 230.f)) return false;
        this->setTitle("Random Wave Challenge");

        // to use difficulty faces
        // im way to lazy to add more difficulty mod support, maybe will do in future
        for (int i = 0; i < 5; i++) {
            auto frame = fmt::format("difficulty_0{}_btn_001.png", i + 1);
            auto sprite = CCSprite::createWithSpriteFrameName(frame.c_str());
            auto button = CCMenuItemSpriteExtra::create(
                sprite, this, menu_selector(WavePopup::onDifficulty));
            button->setTag(i + 1);
            button->setPosition({ 70.f + i * 60.f, 150.f });
            m_buttonMenu->addChild(button);
            m_choices.push_back(sprite);
        }
        this->highlight();

        auto search = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Search"), this, menu_selector(WavePopup::onSearch));
        search->setPosition({ 190.f, 88.f });
        m_buttonMenu->addChild(search);

        m_status = CCLabelBMFont::create("Pick a difficulty", "bigFont.fnt");
        m_status->setScale(.35f);
        m_status->setPosition({ 190.f, 46.f });
        m_mainLayer->addChild(m_status);

        auto points = fmt::format("Regular points: {}    Wave points: {}",
            Mod::get()->getSavedValue<int>("regular-points"),
            Mod::get()->getSavedValue<int>("wave-points"));
        auto label = CCLabelBMFont::create(points.c_str(), "goldFont.fnt");
        label->setScale(.5f);
        label->setPosition({ 190.f, 22.f });
        m_mainLayer->addChild(label);
        return true;
    }

    void highlight() {
        for (int i = 0; i < 5; i++) {
            m_choices[i]->setColor(i + 1 == m_difficulty
                ? ccColor3B{ 255, 255, 255 } : ccColor3B{ 100, 100, 100 });
        }
    }

    void onDifficulty(CCObject* sender) {
        if (m_busy) return;
        m_difficulty = sender->getTag();
        this->highlight();
    }

    void onSearch(CCObject*) {
        if (m_busy) return;
        m_busy = true;
        m_maxPage = 9;
        m_status->setString("Searching...");
        this->requestPage();
    }
    // searches for "wave challenge" of the difficulty picked for reference for tommorow me if i pull an all nighter and need as much context as possible
    // pretty good system, probably won't change in the future
    void requestPage() {
        auto search = GJSearchObject::create(SearchType::Search, "wave challenge");
        search->m_difficulty = std::to_string(m_difficulty);
        search->m_page = randomInt(0, m_maxPage);

        auto manager = GameLevelManager::get();
        manager->m_levelManagerDelegate = this;
        manager->getOnlineLevels(search);
    }

    // empty page means no result so we try earlier page
    // future me please have it wait a while and go for higher pages
    // while playtesting half the challenges id played before i even touched the mod
    void retry() {
        if (m_maxPage > 0) {
            m_maxPage /= 2;
            this->requestPage();
            return;
        }
        m_busy = false;
        m_status->setString("Nothing found. Try again or change difficulty.");
    }
// future me, tomorrow please fix up indentation and whatevr im really tired and im gonna sleep now
        void loadLevelsFinished(CCArray* levels, char const*) override {
        std::vector<GJGameLevel*> matches;
        if (levels) {
            for (unsigned int i = 0; i < levels->count(); i++) {
                auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
                if (isWaveChallenge(level)) matches.push_back(level);
            }
        }
        if (matches.empty()) return this->retry();

        auto level = matches[randomInt(0, static_cast<int>(matches.size()) - 1)];
        auto scene = LevelInfoLayer::scene(level, false);
        this->onClose(nullptr);
        CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
    }

    void loadLevelsFailed(char const*) override {
        this->retry();
    }

    void releaseDelegate() {
        auto manager = GameLevelManager::get();
        if (manager->m_levelManagerDelegate == this) {
            manager->m_levelManagerDelegate = nullptr;
        }
    }

    void onClose(CCObject* sender) override {
        this->releaseDelegate();
        Popup::onClose(sender);
    }

public:
    ~WavePopup() {
        this->releaseDelegate();
    }

    static WavePopup* create() {
        auto popup = new WavePopup();
        if (popup->init()) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

// button on search screen
class $modify(WaveSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;

        // stuff with image
        // i couldn't find a good image so for reference for future me the image is just some dices
        // image is up for change in future
        // sizing
        CCNode* sprite = CCSprite::create("tab-icon.png"_spr);
        if (sprite) {
            auto size = sprite->getContentSize();
            sprite->setScale(130.f / std::max(size.width, size.height));
        } else {
            sprite = ButtonSprite::create("Wave\nChallenge");
            sprite->setScale(1.2f);
        }
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WaveSearchLayer::onWaveChallenge));

        auto menu = CCMenu::create();
        menu->setID("wave-challenge-menu"_spr);
        menu->setPosition({ 30.f, CCDirector::get()->getWinSize().height / 2 });
        menu->addChild(button);
        this->addChild(menu, 10);
        return true;
    }

    void onWaveChallenge(CCObject*) {
        WavePopup::create()->show();
    }
};

// points
class $modify(PlayLayer) {
    void levelComplete() {
    bool legit = !m_isPracticeMode && !m_isTestMode;
        PlayLayer::levelComplete();

        auto level = m_level;
        if (!legit || !level || !isWaveChallenge(level)) return;
        if (level->m_demon || level->m_autoLevel) return;

        int id = level->m_levelID.value();
        int difficulty = level->getAverageDifficulty();
        if (id <= 0 || difficulty < 1 || difficulty > 5) return;

        // makes it so you can only get the amount of points you are susposed to
        // kind of stupid to add easier difficulties but theres no reason not to 
        auto beatenKey = fmt::format("beaten-{}", id);
        if (Mod::get()->getSavedValue<bool>(beatenKey)) return;
        Mod::get()->setSavedValue(beatenKey, true);

        bool wave = difficulty >= 4;
        int earned = wave ? difficulty - 3 : difficulty;
        std::string key = wave ? "wave-points" : "regular-points";
        Mod::get()->setSavedValue(key, Mod::get()->getSavedValue<int>(key) + earned);
        // make the (earned (points)) notification show up when the level is completed
        Notification::create(
        fmt::format("+{} {} point(s)!", earned, wave ? "wave" : "regular"),
        NotificationIcon::Success)->show();
    }
};