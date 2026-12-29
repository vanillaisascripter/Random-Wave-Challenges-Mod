#include <Geode/modify/ProfilePage.hpp>
#include <cstdio>
#include "Common.hpp"

// Points are shared as a normal profile post, like: WAVEPTS 5-2-3
class $modify(WaveProfile, ProfilePage) {
    struct Fields {
        int m_bestTotal = -1;
    };

    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);
        if (score->m_accountID != GJAccountManager::get()->m_accountID) return;

        // the page can reload, so remove the old button first
        m_mainLayer->removeChildByID("copy-menu"_spr);
        auto sprite = ButtonSprite::create("Copy Points");
        sprite->setScale(.45f);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(WaveProfile::onCopyPoints));

        auto size = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("copy-menu"_spr);
        menu->setPosition({ size.width / 2 + 150.f, size.height / 2 - 132.f });
        menu->addChild(button);
        m_mainLayer->addChild(menu, 20);
    }

    void onCopyPoints(CCObject*) {
        auto text = fmt::format("WAVEPTS {}-{}-{}",
            Mod::get()->getSavedValue<int>("regular-points"),
            Mod::get()->getSavedValue<int>("wave-points"),
            Mod::get()->getSavedValue<int>("spam-points"));
        utils::clipboard::write(text);
        Notification::create("Copied! Paste it in a new profile post",
            NotificationIcon::Success)->show();
    }

    // GD calls this when the profile posts arrive
    void loadCommentsFinished(CCArray* comments, char const* key) {
        ProfilePage::loadCommentsFinished(comments, key);
        if (!comments) return;

        for (unsigned int i = 0; i < comments->count(); i++) {
            auto comment = static_cast<GJComment*>(comments->objectAtIndex(i));
            auto text = std::string(comment->m_commentString);
            int regular = 0, wave = 0, spam = 0;
            if (std::sscanf(text.c_str(), "WAVEPTS %d-%d-%d", &regular, &wave, &spam) != 3) continue;

            // points only go up, so keep the highest post
            int total = regular + wave + spam;
            if (total <= m_fields->m_bestTotal) continue;
            m_fields->m_bestTotal = total;
            this->showPoints(regular, wave, spam);
        }
    }

    void showPoints(int regular, int wave, int spam) {
        m_mainLayer->removeChildByID("points-label"_spr);
        auto text = fmt::format("Regular: {}   Wave: {}   Spam: {}", regular, wave, spam);
        auto size = CCDirector::get()->getWinSize();
        auto label = CCLabelBMFont::create(text.c_str(), "goldFont.fnt");
        label->setScale(.45f);
        label->setPosition({ size.width / 2, size.height / 2 - 132.f });
        label->setID("points-label"_spr);
        m_mainLayer->addChild(label, 20);
    }
};
