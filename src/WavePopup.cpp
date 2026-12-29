#include "WavePopup.hpp"
#include <random>

// Higher = more variety, but it can take longer to find a page with levels
static constexpr int LAST_PAGE = 199;
static constexpr int MAX_TRIES = 15;
static constexpr float WAIT_SECONDS = 1.f;

static int randomInt(int min, int max) {
    static std::mt19937 rng(std::random_device{}());
    return std::uniform_int_distribution<int>(min, max)(rng);
}

WavePopup* WavePopup::create() {
    auto popup = new WavePopup();
    if (popup->init()) {
        popup->autorelease();
        return popup;
    }
    delete popup;
    return nullptr;
}

WavePopup::~WavePopup() {
    this->releaseDelegate();
}

bool WavePopup::init() {
    if (!Popup::init(380.f, 260.f)) return false;
    this->setTitle("Random Wave Challenge");

    // challenge or spam
    m_challengeSprite = ButtonSprite::create("Challenge");
    m_challengeSprite->setScale(.7f);
    auto challenge = CCMenuItemSpriteExtra::create(
        m_challengeSprite, this, menu_selector(WavePopup::onMode));
    challenge->setTag(0);
    challenge->setPosition({ 130.f, 195.f });
    m_buttonMenu->addChild(challenge);

    m_spamSprite = ButtonSprite::create("Spam");
    m_spamSprite->setScale(.7f);
    auto spam = CCMenuItemSpriteExtra::create(
        m_spamSprite, this, menu_selector(WavePopup::onMode));
    spam->setTag(1);
    spam->setPosition({ 250.f, 195.f });
    m_buttonMenu->addChild(spam);

    // to use difficulty faces
    // im way to lazy to add more difficulty mod support, maybe will do in future
    for (int i = 0; i < 5; i++) {
        auto frame = fmt::format("difficulty_0{}_btn_001.png", i + 1);
        auto sprite = CCSprite::createWithSpriteFrameName(frame.c_str());
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WavePopup::onDifficulty));
        button->setTag(i + 1);
        button->setPosition({ 70.f + i * 60.f, 145.f });
        m_buttonMenu->addChild(button);
        m_choices.push_back(sprite);
    }
    this->highlight();

    auto search = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Search"), this, menu_selector(WavePopup::onSearch));
    search->setPosition({ 190.f, 92.f });
    m_buttonMenu->addChild(search);

    m_status = CCLabelBMFont::create("Pick a difficulty", "bigFont.fnt");
    m_status->setScale(.35f);
    m_status->setPosition({ 190.f, 55.f });
    m_mainLayer->addChild(m_status);

    auto points = fmt::format("Regular: {}   Wave: {}   Spam: {}",
        Mod::get()->getSavedValue<int>("regular-points"),
        Mod::get()->getSavedValue<int>("wave-points"),
        Mod::get()->getSavedValue<int>("spam-points"));
    auto label = CCLabelBMFont::create(points.c_str(), "goldFont.fnt");
    label->setScale(.5f);
    label->setPosition({ 190.f, 25.f });
    m_mainLayer->addChild(label);
    return true;
}

void WavePopup::highlight() {
    ccColor3B on{ 255, 255, 255 };
    ccColor3B off{ 100, 100, 100 };
    for (int i = 0; i < 5; i++) {
        m_choices[i]->setColor(i + 1 == m_difficulty ? on : off);
    }
    m_challengeSprite->setColor(m_spam ? off : on);
    m_spamSprite->setColor(m_spam ? on : off);
}

void WavePopup::onDifficulty(CCObject* sender) {
    if (m_busy) return;
    m_difficulty = sender->getTag();
    this->highlight();
}

void WavePopup::onMode(CCObject* sender) {
    if (m_busy) return;
    m_spam = sender->getTag() == 1;
    this->highlight();
}

void WavePopup::onSearch(CCObject*) {
    if (m_busy) return;
    m_busy = true;
    m_maxPage = LAST_PAGE;
    m_tries = 0;
    m_status->setString("Searching...");
    this->requestPage(0.f);
}

void WavePopup::requestPage(float) {
    m_tries++;
    m_page = randomInt(0, m_maxPage);

    auto search = GJSearchObject::create(
        SearchType::Search, m_spam ? "wave spam" : "wave challenge");
    search->m_difficulty = std::to_string(m_difficulty);
    search->m_page = m_page;

    auto manager = GameLevelManager::get();
    manager->m_levelManagerDelegate = this;
    manager->getOnlineLevels(search);
}

// waits a moment before asking the servers again
void WavePopup::tryAgain() {
    if (m_tries < MAX_TRIES) {
        this->scheduleOnce(schedule_selector(WavePopup::requestPage), WAIT_SECONDS);
        return;
    }
    m_busy = false;
    m_status->setString("No new level found. Try again.");
}

void WavePopup::loadLevelsFinished(CCArray* levels, char const*) {
    std::vector<GJGameLevel*> matches;
    if (levels) {
        for (unsigned int i = 0; i < levels->count(); i++) {
            auto level = static_cast<GJGameLevel*>(levels->objectAtIndex(i));
            bool rightKind = m_spam
                ? isWaveSpam(level)
                : isWaveChallenge(level) && !isWaveSpam(level);
            // GD keeps a saved copy of levels you have played before
            bool played = GameLevelManager::get()->getSavedLevel(level->m_levelID.value()) != nullptr;
            if (rightKind && !played) matches.push_back(level);
        }
    }
    if (matches.empty()) return this->tryAgain();

    auto level = matches[randomInt(0, static_cast<int>(matches.size()) - 1)];
    auto scene = LevelInfoLayer::scene(level, false);
    this->onClose(nullptr);
    CCDirector::get()->pushScene(CCTransitionFade::create(.5f, scene));
}

// an empty page means we went too far, so only look at earlier pages
void WavePopup::loadLevelsFailed(char const*) {
    m_maxPage = m_page > 0 ? m_page - 1 : 0;
    this->tryAgain();
}

void WavePopup::releaseDelegate() {
    auto manager = GameLevelManager::get();
    if (manager->m_levelManagerDelegate == this) {
        manager->m_levelManagerDelegate = nullptr;
    }
}

void WavePopup::onClose(CCObject* sender) {
    this->releaseDelegate();
    Popup::onClose(sender);
}
