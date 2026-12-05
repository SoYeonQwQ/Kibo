#pragma once

namespace kibo::appearance {

constexpr bool ShouldUnlockPlayerWardrobe(bool hero_skins_enabled, bool wardrobe_enabled) noexcept {
    return hero_skins_enabled || wardrobe_enabled;
}

} // namespace kibo::appearance