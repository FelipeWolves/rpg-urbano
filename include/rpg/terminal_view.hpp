#pragma once
#include "rpg/startup_presentation.hpp"
#include <algorithm>

namespace rpg::presentation {
// Progress is linear. The camera applies smoothstep once to position and aim.
inline double terminal_progress(double previous, double seconds, bool visiting, bool reduced) {
    if (reduced) return visiting ? 1.0 : 0.0;
    const double step = std::clamp(seconds, 0.0, 0.1) * 1.35;
    return std::clamp(previous + (visiting ? step : -step), 0.0, 1.0);
}
enum class TerminalView { Approach, Tickets, Labs };
inline TerminalView terminal_view(bool scene3d, double progress, bool labs) {
    if (labs) return TerminalView::Labs;
    return scene3d && progress < 1.0 ? TerminalView::Approach : TerminalView::Tickets;
}
inline Rect terminal_back_rect(Rect dock) {
    return {dock.x+2,dock.y,std::max(48.0,dock.width*0.13-4),48};
}
// The painted buttons are 274 units across in the 1675-unit crop.
// The last two ticket centers are 385 units apart; the smallest gap is 380.
inline bool terminal_art_fits(Rect scene) {
    return scene.width*274 >= 48*1675 && scene.height*380 >= 48*2545;
}
} // namespace rpg::presentation
