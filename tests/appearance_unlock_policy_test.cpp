#include "kibo/features/appearance_unlock_policy.hpp"

int main() {
    if (kibo::appearance::ShouldUnlockPlayerWardrobe(false, false)) return 1;
    if (!kibo::appearance::ShouldUnlockPlayerWardrobe(true, false)) return 2;
    if (!kibo::appearance::ShouldUnlockPlayerWardrobe(false, true)) return 3;
    if (!kibo::appearance::ShouldUnlockPlayerWardrobe(true, true)) return 4;
    return 0;
}