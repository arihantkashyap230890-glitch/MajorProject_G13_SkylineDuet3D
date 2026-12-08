#pragma once

namespace skyline {
namespace movement {

struct KeyboardIntent {
    float moveX;
    float moveZ;
    bool jumpHeld;
    bool dashHeld;
    bool slideHeld;
    bool rightSlideHeld;
    bool grappleHeld;
};

// On-foot lane movement uses one world-Z mapping in every mode: W/up moves
// right (+Z), while S/down moves left (-Z). Ctrl+W requests the distinct
// right-slide action; W by itself stays on the smoothed lane-movement path.
static constexpr float RIGHT_SLIDE_WORLD_Z = 1.0f;

inline KeyboardIntent ResolveKeyboardIntent(bool a, bool d,
                                            bool left, bool right,
                                            bool w, bool s,
                                            bool up, bool down,
                                            bool control, bool space,
                                            bool shift, bool grapple) {
    KeyboardIntent result{};
    result.moveX = (d || right) ? 1.0f : ((a || left) ? -1.0f : 0.0f);
    result.rightSlideHeld = control && w;
    result.moveZ = result.rightSlideHeld ? 0.0f :
        ((w || up) ? 1.0f : ((s || down) ? -1.0f : 0.0f));
    result.jumpHeld = space;
    result.dashHeld = shift;
    result.slideHeld = control;
    result.grappleHeld = grapple;
    return result;
}

} // namespace movement
} // namespace skyline
