#include "rpg/arena_accessibility.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace rpg::presentation;
void check(bool ok){if(!ok){throw std::runtime_error("Arena accessibility contract failed");}}

void verify(int w,int h,bool stacked){
    for(int n=1;n<=5;++n){
        for(bool special:{false,true}){
            auto panels=classic_panels(w,h,n,stacked,special);
            std::vector<Rect> buttons{{double(w)-288,12,130,48},{double(w)-150,12,130,48},{20,double(h)-50,double(w)-40,48}};
            for(int i=0;i<n;++i){buttons.push_back(panels.member(i));}
            if(special){buttons.push_back({panels.commands.x+8,panels.commands.y+23,panels.commands.width-16,48});}
            for(int i=0;i<4;++i){buttons.push_back(panels.command(i));}
            for(const auto& r:buttons){
                check(r.width>=48 && r.height>=48 && r.x>=0 && r.y>=0 && r.x+r.width<=w && r.y+r.height<=h);
                for(const auto& other:buttons){
                    if(&r==&other){continue;}
                    check(r.x+r.width<=other.x || other.x+other.width<=r.x ||
                          r.y+r.height<=other.y || other.y+other.height<=r.y);
                }
            }
            const auto items=buttons.back();
            PointerFrame tap{};
            tap.tap=true; tap.x=tap.origin_x=items.x+1; tap.y=tap.origin_y=items.y+47;
            check(pointer_clicked(tap,items));
            tap.origin_y=items.y-2;
            check(!pointer_clicked(tap,items));
        }
    }
}

int main(){
    verify(434,752,true);
    verify(344,724,true);
    verify(1008,528,false);
    for(const auto dims:{std::pair{450,800},std::pair{360,772},std::pair{1024,576}}){
        const auto [w,h]=dims;
        const double aspect=double(w)/h;
        const double top=116.0/h,bottom=1-216.0/h;
        const auto frame=standard_framing(aspect,top,bottom);
        constexpr double radians=std::numbers::pi/180.0;
        const double scale=std::max(16.0/9.0,aspect)/(2*std::tan(frame.fov*radians/2));
        check(0.5+scale*std::tan((26-frame.pitch)*radians)>=top-0.0001);
        check(0.5+scale*std::tan((58.5-frame.pitch)*radians)<=bottom+0.0001);
    }
    const auto safe=arena_surface(1080,2316,{24,84,24,60},3);
    check(safe.width==344 && safe.height==724);
    const CanvasMapping original{5,7,1.25,0,0,1.25};
    const auto mapped=safe.mapping(original);
    const auto xy=canvas_to_viewport(120,525,mapped);
    check(xy.has_value());
    auto point=viewport_to_canvas(xy->x,xy->y,original);
    check(point.has_value());
    PointerFrame tap{};
    tap.x=tap.origin_x=point->x;tap.y=tap.origin_y=point->y;
    auto logical=safe.local(tap);
    check(std::abs(logical.x-120)<0.0001 && std::abs(logical.y-525)<0.0001 &&
          logical.x==logical.origin_x && logical.y==logical.origin_y);
    std::cout<<"ARENA_ACCESSIBILITY_TESTS_RESULT passed=5 total=5\n";
}
