#pragma once

#include <imgui.h>
#include <nlohmann/json.hpp>

#include <functional>
#include <string>

namespace kibo::menu {

struct CollectionControls {
    std::function<void(nlohmann::json)> command;
    std::function<void()> changed;
};

struct CollectionDetailSelection {
    int metric = 5;
    int area{};
    bool only_uncollected{};
    bool rare = false;
};

void DrawCollection(const nlohmann::json& collection, int& overview_scene,
    CollectionDetailSelection& detail, bool connected, const CollectionControls& controls);

}
