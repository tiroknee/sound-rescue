#pragma once
#include "rescue.hpp"
#include <iostream>

namespace rescue {
enum Key { Up=256,Down,Enter,Escape,Erase,Tab };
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
    UI(){game.start(Mode::Free,true);}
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
    void press(int k){
        if(game.stage==Stage::Complete){
            if(k==Enter)game.continueShift();
            else if(k==Escape)game.stage=Stage::Over;
        }else if(game.showScores){
            if(game.stage==Stage::Over&&k==Enter)game.start(game.mode);
            else if(game.stage==Stage::Over&&k=='M')game.start(game.mode,true);
            else if(k==Escape||k==Tab||k==Enter)game.showScores=false;
        }else if(game.entering(scores)){
            if(k>='A'&&k<='Z'&&game.initials.size()<3)game.initials+=char(k);
            else if(k==Erase&&!game.initials.empty())game.initials.pop_back();
            else if(k==Escape)game.entryDone=true;
            else if(k==Enter&&game.initials.size()==3){
                game.scoreRank=scores.insert(game.initials,game.score);
                scores.saveFailed=!scores.save();
                game.entryDone=game.showScores=true;
            }
        }else if(k==Tab&&(game.stage==Stage::Select||game.stage==Stage::Over)){
            game.showScores=true;
        }else if(k=='O'&&(game.stage==Stage::Select||game.paused)){
            oldSchool=!oldSchool;
            if(!displayPath.empty()){
                std::ofstream out(displayPath);
                out<<(oldSchool?"on":"off")<<'\n';
                out.close();
                if(!out)std::cerr<<"Could not save Old School setting\n";
            }
        }else if(game.stage==Stage::Select){
            if(k==Escape)quit=true;
            else if(k==Enter)game.start(game.mode);
            else if(k=='1')game.mode=Mode::Free;
            else if(k=='2')game.mode=Mode::Arcade;
            else if(k=='W'||k=='S'||k==Up||k==Down)
                game.mode=game.mode==Mode::Free?Mode::Arcade:Mode::Free;
        }else if(game.stage==Stage::Play&&k>='0'&&k<='6'){
            game.skyPreview=k-'0';
            if(k=='0')game.weatherPreview=-1;
        }else if(game.stage==Stage::Play&&k=='V'){
            game.cycleWeather();
        }else if(game.stage==Stage::Over||game.paused){
            if(k==Escape)quit=true;
            else if(k=='M')game.start(game.mode,true);
            else if(k==Enter){
                if(game.paused)game.paused=false;
                else game.start(game.mode);
            }
        }else if(k==Escape)game.pause();
        else game.key(k,true);
    }
};
}
