#pragma once
#include <Geode/ui/Popup.hpp>
#include <vector>
#include "Common.hpp"

class WavePopup : public Popup, public LevelManagerDelegate {
public:
    static WavePopup* create();
    ~WavePopup();

protected:
    int m_difficulty = 1; // 1 = easy 5 = insane and all in between.
    bool m_spam = false;
    int m_maxPage = 0;
    int m_page = 0;
    int m_tries = 0;
    bool m_busy = false;
    std::vector<CCSprite*> m_choices;
    ButtonSprite* m_challengeSprite = nullptr;
    ButtonSprite* m_spamSprite = nullptr;
    CCLabelBMFont* m_status = nullptr;

    bool init();
    void highlight();
    void onDifficulty(CCObject* sender);
    void onMode(CCObject* sender);
    void onSearch(CCObject*);

    void requestPage(float);
    void tryAgain();
    void releaseDelegate();

    void loadLevelsFinished(CCArray* levels, char const*) override;
    void loadLevelsFailed(char const*) override;
    void onClose(CCObject* sender) override;
};
