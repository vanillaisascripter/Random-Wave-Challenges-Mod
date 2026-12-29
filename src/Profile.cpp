#include <Geode/modify/ProfilePage.hpp>
#include "Online.hpp"

class $modify(WaveProfile, ProfilePage) {
    void loadPageFromUserInfo(GJUserScore* score) {
        ProfilePage::loadPageFromUserInfo(score);

        if (score->m_accountID == GJAccountManager::get()->m_accountID) {
            this->showPoints(
                Mod::get()->getSavedValue<int>("regular-points"),
                Mod::get()->getSavedValue<int>("wave-points"),
                Mod::get()->getSavedValue<int>("spam-points"));
            return;
        }

        // the page might be closed before the data arrives
        WeakRef<WaveProfile> weakSelf = this;
        user_data::handleProfilePage(this, [weakSelf](GJUserScore* score) {
            queueInMainThread([weakSelf, score = Ref<GJUserScore>(score)]() {
                auto self = weakSelf.lock();
                if (!self) return;

                auto result = user_data::get<matjson::Value>(score);
                if (result.isErr()) return;
                auto data = result.unwrap();
                if (!data["shared"].asBool().unwrapOr(false)) return;

                self->showPoints(
                    data["regular"].asInt().unwrapOr(0),
                    data["wave"].asInt().unwrapOr(0),
                    data["spam"].asInt().unwrapOr(0));
            });
        });
    }

    void showPoints(int regular, int wave, int spam) {
        // the page can reload, so remove the old label first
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

// upload when the game starts and when the sharing setting changes
$on_mod(Loaded) {
    queueInMainThread([]() { syncMyPoints(); });
    listenForAllSettingChanges([](std::string_view key, std::shared_ptr<SettingV3>) {
        if (key == "share-points") syncMyPoints();
    });
}
