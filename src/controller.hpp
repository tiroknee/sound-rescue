#pragma once
#include "rescue.hpp"
#include <iostream>

namespace rescue {
struct UI {
    HighScores scores;
    Game game;
    bool quit=false,oldSchool=false;
    std::filesystem::path displayPath;
    void loadDisplay(const std::filesystem::path& path){
        displayPath=path;
        std::ifstream in(path);
        std::string value;
        oldSchool=(in>>value)&&value=="on";
    }
    // Replay the first rescue at 60 Hz, independent of display refresh and player input.
    Game demo;
    static constexpr int demoStart=6*60, scoresStart=demoStart+24*60, cycle=scoresStart+6*60;
    struct Conditions {Light light; Weather weather;};
    static constexpr Conditions rotation[]={
        {Early,Clear},{Day,Rain},{Sunset,Breeze},{Night,Storm},
        {Dawn,Fog},{Noon,Wind},{Twilight,WetWind},{Late,Gale}
    };
    size_t nextFlight=0;
    int tick=0;
    double fraction=0;
    UI(){title();}
    void title(){
        game.start(Mode::Arcade,true);
        game.skyPreview=Dusk+1;
        game.x=home-210;
        game.landed=false;
        tick=0;
        fraction=0;
        game.y=182;
    }
    bool showingDemo()const{return game.stage==Stage::Title&&tick>=demoStart&&tick<scoresStart;}
    void flyDemo(int t){
        if(t==0){
            demo.start(Mode::Arcade);
            auto conditions=rotation[nextFlight];
            nextFlight=(nextFlight+1)%std::size(rotation);
            demo.skyPreview=conditions.light+1;
            demo.weatherPreview=conditions.weather;
            demo.birds.seed=demo.campaignSeed=42;
            // Stage the outer three swimmers six seconds offshore at boost speed.
            for(int i=0;i<3;++i)demo.sites[5-i]=home-6*fast+i*cruise;
        }
        auto held=[t](int start,int frames){return t>=start&&t<start+frames;};
        // Climb clear of the roof, boost west, then descend into a hover.
        demo.w=held(0,36)||held(860,50);
        // Offset each leg for the drift expected by the next pickup or touchdown.
        // Include the downwind swing of the extended basket on the first approach.
        double drift=demo.windDrift();
        auto correction=[&](int frames,double speed){return int(std::round(frames*drift/speed));};
        demo.a=held(20,360+correction(494,fast));
        demo.s=held(352,60)||held(1180,25)||held(1230,5);
        // Reel in each swimmer before moving east to the next one.
        demo.lower=held(425,50)||held(605,50)||held(785,50);
        bool returning=held(875,288-correction(381,fast));
        int hop=60-correction(180,cruise);
        demo.d=held(510,hop)||held(690,hop)||returning;
        demo.boost=demo.a||returning;
        demo.advance(1./60);
    }
    void advance(double seconds){
        if(game.stage!=Stage::Title){game.advance(seconds);return;}
        // Skip whole loops after sleep, replaying one to rebuild the demo state.
        fraction+=seconds*60;
        if(fraction>=2*cycle)fraction=cycle+std::fmod(fraction,cycle);
        while(fraction>=1){
            fraction-=1;
            tick=(tick+1)%cycle;
            if(showingDemo())flyDemo(tick-demoStart);
        }
        game.showScores=tick>=scoresStart;
        game.time=tick/60.;
        game.y=182+3*sin(game.time*2);
    }
    void render(lake::Frame& frame)const{
        draw(frame,showingDemo()?demo:game,scores,oldSchool,showingDemo());
        if(game.stage!=Stage::Title)return;
        frame.box(0,330,640,30,1,black);
        if(tick%60<40)frame.text("PRESS RETURN TO START",320,338,2,1,true,amber);
    }
    void previewBell47(){
        game=Game{};
        game.mode=Mode::Arcade;
        game.level=5;
        game.birds.seed=game.campaignSeed=42;
        game.arrangeSites();
        game.landed=false;
        game.x=7080;
        game.y=222;
        // Run the normal approach to the same frame as the Seattle mockup.
        for(int i=0;i<341;++i)game.advance(1./60);
        game.pause();
    }
    void press(Key k,amber8::Modifiers mods={}){
        if(k==Key::q&&quitModifier(mods)){
            quit=true;
            return;
        }
        if(game.stage==Stage::Title&&k==Key::escape&&showingDemo()){
            title();
        }else if(game.stage==Stage::Title&&(k==Key::tab||(game.showScores&&k==Key::escape))){
            tick=game.showScores?0:scoresStart;
            game.showScores=!game.showScores;
        }else if(game.stage==Stage::Title&&k==Key::enter){
            game.start(Mode::Arcade);
        }else if(game.stage==Stage::Complete){
            if(k==Key::enter)game.continueShift();
            else if(k==Key::escape)game.stage=Stage::Over;
        }else if(game.showScores){
            if(game.stage==Stage::Over&&k==Key::enter)game.start(Mode::Arcade);
            else if(game.stage==Stage::Over&&k==Key::m)title();
            else if(k==Key::escape||k==Key::tab||k==Key::enter)game.showScores=false;
        }else if(game.entering(scores)){
            if(k>=Key::a&&k<=Key::z&&game.initials.size()<3)game.initials+=char('A'+int(k)-int(Key::a));
            else if(k==Key::backspace&&!game.initials.empty())game.initials.pop_back();
            else if(k==Key::escape)game.entryDone=true;
            else if(k==Key::enter&&game.initials.size()==3){
                game.scoreRank=scores.insert(game.initials,game.score);
                scores.saveFailed=!scores.save();
                game.entryDone=game.showScores=true;
            }
        }else if(k==Key::tab&&game.stage==Stage::Over){
            game.showScores=true;
        }else if(k==Key::o&&(game.stage==Stage::Title||game.paused)){
            oldSchool=!oldSchool;
            if(!displayPath.empty()){
                std::ofstream out(displayPath);
                out<<(oldSchool?"on":"off")<<'\n';
                out.close();
                if(!out)std::cerr<<"Could not save Old School setting\n";
            }
        }else if(game.stage==Stage::Title){
            return;
        }else if(game.stage==Stage::Play&&k>=Key::digit0&&k<=Key::digit6){
            game.skyPreview=int(k)-int(Key::digit0);
            if(k==Key::digit0)game.weatherPreview=-1;
        }else if(game.stage==Stage::Play&&k==Key::v){
            game.cycleWeather();
        }else if(game.stage==Stage::Over||game.paused){
            if(k==Key::m||(k==Key::escape&&game.stage==Stage::Over))title();
            else if(k==Key::enter||k==Key::escape){
                if(game.paused)game.paused=false;
                else game.start(Mode::Arcade);
            }
        }else if(k==Key::escape)game.pause();
        else game.key(k,true);
    }
};
}
