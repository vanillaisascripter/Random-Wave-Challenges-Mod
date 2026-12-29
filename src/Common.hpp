#pragma once
#include <Geode/Geode.hpp>
#include <string>

using namespace geode::prelude;

inline std::string lowerName(GJGameLevel* level) {
    return utils::string::toLower(std::string(level->m_levelName));
}

inline bool isWaveSpam(GJGameLevel* level) {
    return lowerName(level).find("wave spam") != std::string::npos;
}

inline bool isWaveChallenge(GJGameLevel* level) {
    return lowerName(level).find("wave challenge") != std::string::npos;
}
