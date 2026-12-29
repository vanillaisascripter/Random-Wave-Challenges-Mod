#include <Geode/modify/PlayLayer.hpp>
#include "Online.hpp"

class $modify(PlayLayer) {
    void levelComplete() {
        bool legit = !m_isPracticeMode && !m_isTestMode;
        PlayLayer::levelComplete();

        auto level = m_level;
        if (!legit || !level) return;
        bool spam = isWaveSpam(level);
        if (!spam && !isWaveChallenge(level)) return;
        if (level->m_demon || level->m_autoLevel) return;

        int id = level->m_levelID.value();
        int difficulty = level->getAverageDifficulty();
        if (id <= 0 || difficulty < 1 || difficulty > 5) return;

        // each level only pays out once
        auto beatenKey = fmt::format("beaten-{}", id);
        if (Mod::get()->getSavedValue<bool>(beatenKey)) return;
        Mod::get()->setSavedValue(beatenKey, true);

        std::string kind = "regular";
        int earned = difficulty;
        if (spam) {
            kind = "spam";
        } else if (difficulty >= 4) {
            kind = "wave";
            earned = difficulty - 3;
        }

        auto key = kind + "-points";
        Mod::get()->setSavedValue(key, Mod::get()->getSavedValue<int>(key) + earned);

        Notification::create(
            fmt::format("+{} {} point(s)!", earned, kind),
            NotificationIcon::Success)->show();

        syncMyPoints();
    }
};
