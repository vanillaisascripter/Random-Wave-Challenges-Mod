#pragma once
#include <hiimjasmine00.user_data_api/Events.hpp>
#define USER_DATA_API_EVENTS
#include <hiimjasmine00.user_data_api/UserDataAPI.hpp>
#include "Common.hpp"

// Uploads your points if sharing is on. If you turn it off, the old points get replaced.
inline void syncMyPoints() {
    if (Mod::get()->getSettingValue<bool>("share-points")) {
        Mod::get()->setSavedValue("uploaded", true);
        user_data::upload(matjson::makeObject({
            { "shared", true },
            { "regular", Mod::get()->getSavedValue<int>("regular-points") },
            { "wave", Mod::get()->getSavedValue<int>("wave-points") },
            { "spam", Mod::get()->getSavedValue<int>("spam-points") }
        }));
    } else if (Mod::get()->getSavedValue<bool>("uploaded")) {
        Mod::get()->setSavedValue("uploaded", false);
        user_data::upload(matjson::makeObject({ { "shared", false } }));
    }
}
