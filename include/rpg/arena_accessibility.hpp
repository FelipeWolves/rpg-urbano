#pragma once
#include <algorithm>
#include <cmath>
#include <numbers>
#include "rpg/startup_presentation.hpp"

namespace rpg::presentation {
// One local coordinate system for drawing, picking and projected world anchors.
struct ArenaSurface {
    double x, y, scale;
    int width, height;
    [[nodiscard]] CanvasMapping mapping(CanvasMapping m) const {
        m.origin_x+=x*m.xx+y*m.xy;
        m.origin_y+=x*m.yx+y*m.yy;
        m.xx*=scale; m.xy*=scale; m.yx*=scale; m.yy*=scale;
        return m;
    }
    [[nodiscard]] PointerFrame local(PointerFrame f) const {
        f.x=(f.x-x)/scale; f.origin_x=(f.origin_x-x)/scale;
        f.y=(f.y-y)/scale; f.origin_y=(f.origin_y-y)/scale;
        return f;
    }
};

inline ArenaSurface arena_surface(int w,int h,SafeInsets safe,double density){
    const double scale=std::max(1.0,density);
    return {safe.left,safe.top,scale,
        std::max(1,static_cast<int>((w-safe.left-safe.right)/scale)),
        std::max(1,static_cast<int>((h-safe.top-safe.bottom)/scale))};
}

struct StandardFraming { double pitch,fov; };

// Bound the default depth formation from the camera at (0,-1200,1050).
// The extreme rays include the upper/lower corners of the 100-unit proxies.
// UE maintains its 16:9 vertical aperture on narrow viewports.
inline StandardFraming standard_framing(double aspect,double top,double bottom){
    constexpr double degrees=180.0/std::numbers::pi;
    const double base=std::max(aspect,16.0/9.0);
    const double aperture=std::max({1.0,0.53/std::max(0.1,aspect),aspect*9.0/16.0});
    const auto minPitch=[=](double t){return 58.5-degrees*std::atan((2*bottom-1)*t/base);};
    const auto maxPitch=[=](double t){return 26.0+degrees*std::atan((1-2*top)*t/base);};
    double lo=std::min(aperture,1.85),hi=1.85;
    if(minPitch(lo)>maxPitch(lo)){
        for(int i=0;i<12;++i){
            const double mid=(lo+hi)/2;
            if(minPitch(mid)>maxPitch(mid)){lo=mid;}else{hi=mid;}
        }
        lo=hi;
    }
    return {std::min(maxPitch(lo),std::max(40.0,minPitch(lo))),2*degrees*std::atan(lo)};
}

struct ClassicPanels {
    Rect commands,team;
    int columns;
    bool special;
    [[nodiscard]] Rect command(int index) const {
        const double step=(commands.width-12)/columns;
        return {commands.x+8+(index%columns)*step,
            commands.y+23+(index/columns+(special?1:0))*51,step-4,48};
    }
    [[nodiscard]] Rect member(int index) const {
        return {team.x,team.y+27+index*48.0,team.width,48};
    }
};

inline ClassicPanels classic_panels(int w,int h,int count,bool stacked,bool special){
    // Keep the menu vertical when possible. On crowded screens use two
    // columns instead of shrinking hit areas or overlapping combatants.
    const double inset=stacked?12:20;
    const double teamHeight=32+48*count;
    const double footer=h-52;
    const double available=footer-(stacked?teamHeight+6:0);
    const int cols=stacked && available-280<h*0.35?2:1;
    const double width=stacked?w-2*inset:std::min(260.0,w*0.28);
    const double height=25+51*(4/cols+(special?1:0));
    const double teamX=stacked?inset:inset+width+12;
    return {{inset,footer-height,width,height},
        {teamX,available-height + (stacked?0:height-teamHeight),w-teamX-inset,teamHeight},cols,special};
}
}
