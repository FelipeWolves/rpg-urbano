#include "rpg/startup_presentation.hpp"
#include "rpg/terminal_view.hpp"
#include "rpg/hunt_qa.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace rpg::presentation;
void check(bool ok){if(!ok){throw std::runtime_error("Startup presentation contract failed");}}
bool near(double a,double b){return std::abs(a-b)<0.00001;}
template<class F>void invalid(F f){bool rejected=false;try{f();}catch(const std::invalid_argument&){rejected=true;}check(rejected);}
void landscape(){auto p=plan_video({1920,1080},{1280,720},Device::Desktop);check(near(p.content.width,1280) && near(p.content.height,720) && near(p.content.x,0) && p.request==Orientation::Keep && !p.use_side_art);}
void portrait_desktop(){auto p=plan_video({1080,1920},{1920,1080},Device::Desktop);check(near(p.content.width,607.5) && near(p.content.x,656.25) && near(p.content.height,1080) && p.use_side_art && near(p.left.width,656.25) && near(p.right.x,1263.75));}
void rotate(){auto p=plan_video({1920,1080},{1080,1920},Device::Mobile);check(p.request==Orientation::Landscape && near(p.content.height,607.5) && near(p.top.height,656.25));auto after=plan_video({1920,1080},{1920,1080},Device::Mobile);check(after.request==Orientation::Keep && near(after.content.height,1080));auto denied=plan_video({1920,1080},{1080,1920},Device::Mobile,false);check(denied.request==Orientation::Keep && near(denied.content.height,607.5));}
void portrait_mobile(){auto p=plan_video({1080,1920},{1080,1920},Device::Mobile);check(p.request==Orientation::Keep && near(p.content.width,1080) && !p.use_side_art);check(plan_video({1080,1920},{1920,1080},Device::Mobile).request==Orientation::Portrait);}
void hub_areas(){for(const auto area:{HubArea::Left,HubArea::Center,HubArea::Right}){auto p=plan_hub({3240,1920},{1080,1920},Device::Mobile,area);check(p.view==HubView::Focused && near(p.source_uv.width,1.0/3) && near(p.content.width,1080));double x=area==HubArea::Left?0:area==HubArea::Center?1.0/3:2.0/3;check(near(p.source_uv.x,x));}}
void hub_wide(){HubRegions custom;custom.center={0.25,0.1,0.5,0.8};auto region=plan_hub({4000,2000},{1000,1000},Device::Desktop,HubArea::Center,HubView::Focused,1.5,custom);check(near(region.source_uv.x,0.25) && near(region.content.height,800));auto p=plan_hub({3240,1920},{1920,1080},Device::Desktop);check(p.view==HubView::Panoramic && near(p.source_uv.width,1) && near(p.content.width,1822.5));auto focused=plan_hub({3240,1920},{1920,1080},Device::Desktop,HubArea::Center,HubView::Focused);check(focused.view==HubView::Focused && near(focused.content.width,607.5));check(plan_hub({3240,1920},{1200,1000},Device::Desktop).view==HubView::Focused);}
void resize(){auto a=plan_video({1080,1920},{1920,1080},Device::Desktop);auto b=plan_video({1080,1920},{1080,1920},Device::Desktop);check(a.use_side_art && !b.use_side_art && near(b.content.x,0));auto square=plan_video({100,100},{100,100},Device::Mobile);check(square.request==Orientation::Keep && near(square.content.width,100));}
void assets(){Variants v;check(!select_variant(v,Device::Mobile));v.desktop=Asset{"intro-pc","assets/video/intro.mp4",{1920,1080}};validate_asset(*v.desktop);check(select_variant(v,Device::Mobile)->id=="intro-pc");v.mobile=Asset{"intro-mobile","assets/video/intro-mobile.mp4",{1080,1920}};check(select_variant(v,Device::Mobile)->id=="intro-mobile" && select_variant(v,Device::Desktop)->id=="intro-pc");}
void paths(){for(const auto path:{"../x.png","C:/x.mp4","https://host/x","/x.png","assets//x.png","assets/../x.png","assets\\x.png","assets/x?.png","assets/a./x.png"}){check(!valid_asset_path(path));}check(valid_asset_path("assets/hub/panorama.png"));invalid([]{validate_asset({"x","../x",{1,1}});});}
void configuration(){validate_display({{1280,720},WindowMode::Windowed});validate_display({{1920,1080},WindowMode::Fullscreen});invalid([]{validate_display({{0,720},WindowMode::Windowed});});invalid([]{auto p=contain({0,1},{1,1});(void)p;});invalid([]{auto p=plan_hub({1,1},{1,1},Device::Desktop,HubArea::Center,HubView::Auto,std::numeric_limits<double>::quiet_NaN());(void)p;});}
void terminal_navigation(){
    for (int fps : {15,30,60,120}) {
        double progress=0;
        for (int i=0;i<fps;++i) {
            const double next=terminal_progress(progress,1.0/fps,true,false);
            check(next>=progress && next<=1);
            if (next<1) check(terminal_view(true,next,false)==TerminalView::Approach);
            progress=next;
        }
        check(progress==1 && terminal_view(true,progress,false)==TerminalView::Tickets);
        for (int i=0;i<fps;++i) progress=terminal_progress(progress,1.0/fps,false,false);
        check(progress==0);
    }
    check(terminal_progress(0,0,true,true)==1 && terminal_progress(1,0,false,true)==0);
    check(terminal_view(false,0,false)==TerminalView::Tickets && terminal_view(true,0,true)==TerminalView::Labs);
    check(terminal_progress(0,1,true,false)<0.2);
    for (int width : {260,320,360,450,680}) {
        const auto back=terminal_back_rect({12,650,double(width),48});
        check(back.width>=48 && back.height>=48 && back.x>=12 && back.x+back.width<=12+width);
    }
    check(terminal_art_fits({0,0,320,500}) && !terminal_art_fits({0,0,270,500}) &&
          !terminal_art_fits({0,0,720,260}));
    const auto& tickets=terminal_tickets();
    const std::array expected{TerminalDestination::LocalLabs,TerminalDestination::Story,
        TerminalDestination::EquipmentBosses,TerminalDestination::ResourcesAndTower,
        TerminalDestination::Reserved};
    TerminalNavigation terminal;
    ScreenFlow flow;
    check(flow.open_location());
    for(std::size_t i=0;i<tickets.size();++i){
        const auto& ticket=tickets[i];
        check(ticket.destination==expected[i] && ticket.available==(i==0));
        if(i!=0){check(!terminal_departure(ticket.route) && !terminal.embark(ticket.route));}
    }
    check(terminal_departure(TerminalRoute::Monorail)==TerminalDestination::LocalLabs);
    check(terminal.embark(TerminalRoute::Monorail));
    terminal.advance_lab_page();
    check(terminal.lab_page()==1 && !terminal.embark(TerminalRoute::Monorail));
    check(flow.enter_arena() && flow.finish() && flow.return_hub());
    check(terminal.return_to_labs(flow) && terminal.lab_page()==1 && flow.screen()==UiScreen::Location);
    terminal.open_tutorial();
    check(terminal.lab_page()==3);
    check(flow.enter_arena() && flow.pause() && flow.request_abandon() && flow.confirm_abandon());
    check(terminal.return_to_labs(flow) && terminal.lab_page()==3);
    terminal.close_labs();
    check(!terminal.return_to_labs(flow) && !terminal.labs_open());
    check(terminal.embark(TerminalRoute::Monorail) && terminal.lab_page()==0);
}
void story_pilot(){
    LiteraryCoverQa cover;
    check(!cover.unlock() && !cover.select_physical(true));
    cover.has_item=true;
    check(!cover.unlock() && cover.has_item);
    cover.has_item=false;cover.book_complete=true;
    check(!cover.unlock());
    cover.has_item=true;
    check(cover.unlock() && cover.unlocked() && !cover.has_item);
    check(!cover.unlock() && cover.select_physical(true) && cover.physical_selected());
    check(cover.select_physical(false) && cover.unlocked() && !cover.physical_selected() && !cover.has_item);
    const auto& books=story_books();
    check(books[0].entries==22u && books[0].multi_part_chapters==std::array<unsigned,3>{0,2,0});
    check(books[1].entries==22u && books[1].multi_part_chapters==std::array<unsigned,3>{3,0,1});
    check(books[2].entries==15u && books[2].multi_part_chapters==std::array<unsigned,3>{2,2,0});
    check(books[3].entries==20u && books[3].multi_part_chapters==std::array<unsigned,3>{1,0,2});
    check(books[4].book==5 && !books[4].finished && !books[4].entries);
    constexpr std::array<std::size_t,4> chapterCounts{18,16,9,12};
    for(std::size_t i=0;i<chapterCounts.size();++i){
        const auto chapters=story_chapters(books[i].book);
        check(chapters.size()==chapterCounts[i] && !books[i].title.empty());
        unsigned entries=0;
        for(const auto& chapter:chapters){
            check(!chapter.id.empty() && !chapter.title.empty());
            entries+=chapter.part_titles.empty()?1u:static_cast<unsigned>(chapter.part_titles.size());
        }
        check(books[i].entries==entries);
    }
    check(story_chapters(5).empty());
    check(story_chapters(1)[2].scene_division && story_chapters(1)[2].part_titles[0].empty());
    check(story_chapters(4)[6].part_titles[1]==u8"“Arduum”");
    constexpr std::array<std::string_view,5> phases{"a","b","c","d","e"};
    constexpr std::array<std::string_view,5> repeat{"a","b","c","c","extra"};
    const auto partial=chapter_completion(phases,repeat);
    check(partial.completed==3 && partial.total==5 && partial.percentage()==60 && !partial.complete());
    const auto full=chapter_completion(phases,phases);
    check(full.complete() && full.percentage()==100);
    check(!chapter_completion({},repeat).percentage() && !chapter_completion({},{}).complete());
    const auto& nodes=story_pilot_nodes();
    check(nodes.size()==7 && nodes[4].kind==StoryNodeKind::Hybrid && nodes[5].kind==StoryNodeKind::Boss);
    StoryProgress progress;
    const auto light=StoryLine::Luminous;
    const auto shadow=StoryLine::Shadow;
    check(story_node_available(progress,0,light) && !story_node_available(progress,1,light));
    check(!complete_story_node(progress,5,light,3) && !complete_story_node(progress,0,light,0));
    check(complete_story_node(progress,0,light,1));
    check(!story_node_available(progress,3,light) && story_node_available(progress,3,shadow));
    check(complete_story_node(progress,3,shadow,3) && !story_node_available(progress,4,light));
    check(complete_story_node(progress,4,shadow,2) && !complete_story_node(progress,4,shadow,1));
    check(complete_story_node(progress,5,shadow,3) && story_node_available(progress,6,shadow));
    check(decode_story_progress(encode_story_progress(progress))==progress);
    check(!decode_story_progress("story-qa-station-v1:0000030"));
    check(!decode_story_progress("story-qa-station-v1:4000000"));
    const auto initial=story_qa_volume_progress({});
    check(!initial.complete() && initial.chapters[0].total==2 && initial.chapters[1].total==3);
    const auto incomplete=story_qa_volume_progress(progress);
    check(incomplete.completed_chapters()==1 && !incomplete.complete());
    check(complete_story_node(progress,6,shadow,1));
    auto volume=story_qa_volume_progress(progress);
    check(volume.complete() && volume.completed_chapters()==2);
    check(complete_story_node(progress,1,light,3));
    check(story_qa_volume_progress(progress).chapters[0].completed==2);
    const auto saved=decode_story_progress(encode_story_progress(progress));
    check(saved && story_qa_volume_progress(*saved).complete());
    LiteraryCoverQa integration;
    check(!grant_story_qa_literary_item({},integration) && !integration.has_item);
    check(grant_story_qa_literary_item(progress,integration));
    check(!grant_story_qa_literary_item(progress,integration) && integration.has_item);
    integration.book_complete=incomplete.complete();
    check(!integration.unlock() && integration.has_item);
    integration.book_complete=volume.complete();
    check(integration.unlock() && !integration.has_item && !integration.unlock());
    check(!grant_story_qa_literary_item(*saved,integration) && !integration.has_item);
}
void hunt_board(){
    using namespace rpg::hunt;
    constexpr Profile profile{12,12};
    check(assess(qa_contracts[0],profile).team==Threat::Below);
    check(assess(qa_contracts[1],profile).account==Threat::Balanced);
    const auto blocked=assess(qa_contracts[2],profile);
    check(blocked.team==Threat::Risky && !blocked.account_met && !blocked.team_met);
    check(assess(qa_contracts[2],{20,15}).team==Threat::Risky && assess(qa_contracts[2],{20,15}).account_met);
    QaBoard board;
    check(!board.start(2,profile) && !board.start(99,profile) && !board.finish(true));
    check(board.start(0,profile) && !board.start(1,profile) && !board.finish(false) && !board.received(0));
    check(board.start(0,profile) && board.finish(true) && board.received(0));
    check(board.start(0,profile) && !board.finish(true) && !board.received(1));
    check(board.start(1,profile) && board.finish(true) && board.received(1));
    check(!QaBoard{}.received(0));
}
int main(){try{landscape();portrait_desktop();rotate();portrait_mobile();hub_areas();hub_wide();resize();assets();paths();configuration();terminal_navigation();story_pilot();hunt_board();std::cout<<"STARTUP_PRESENTATION_TESTS_RESULT passed=13 total=13\n";return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
