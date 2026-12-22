#pragma once
#include "lake.hpp"
#include "campaign.hpp"
#include <filesystem>
#include <fstream>
#include "effects.hpp"
#include "rescue_coast.hpp"

namespace rescue {
using amber8::Key;
constexpr int westPad=110, home=width-westPad, roof=216, water=310, capacity=6;
struct Station {
    int x,exitDir;
    const char* name;
    int door()const{return x+94*exitDir;}
    int approach()const{return x-112*exitDir;}
};
constexpr Station stations[]={{westPad,-1,"SUQUAMISH"},{home,1,"SEATTLE"}};
inline Station nearest(double x){
    Station best=stations[0];
    for(auto station:stations)if(std::abs(station.x-x)<std::abs(best.x-x))best=station;
    return best;
}
constexpr double cruise=165,fast=275;
// One independent arc per swimmer. Use simulation time so pause freezes
// tumbling, splash and recovery, even if another swimmer is already hooked.
struct Toss {
    static constexpr double gravity=500, submerged=1.;
    bool jumping=false;
    double start=0,impact=-10,x=0,y=0,vx=0,vy=0;
    double horizontal(double age)const{
        double pos=x+vx*age;
        // Keep both end stations clear of splash sites.
        if(pos<westPad+125)return westPad+125+(westPad+125-pos)*.65;
        if(pos>home-125)return home-125-(pos-(home-125))*.65;
        return pos;
    }
    double vertical(double age)const{return y+vy*age+gravity*age*age/2;}
    int launch(double now,double bx,double by,double speed){
        jumping=false;
        start=now;
        x=bx;
        y=by-3;
        vx=std::clamp(speed*.68,-245.,245.);
        vy=-std::min(155.,100+std::abs(vx)*.24);
        return landing();
    }
    int jump(double now,double from,double deckY,int direction){
        jumping=true;
        start=now;
        x=from;
        y=deckY-6;
        vx=direction*104;
        vy=-134;
        return landing();
    }
    int landing(){
        double duration=(sqrt(vy*vy+2*gravity*(water-y))-vy)/gravity;
        impact=start+duration;
        return int(round(horizontal(duration)));
    }
    bool available(double now)const{return now>=impact+submerged;}
};

enum class Mode {Free,Arcade};
enum class Stage {Title,Play,Crash,Complete,Over};
enum class Impact {None,Water,Vessel,Wall,Landing,Bird,Helicopter};

struct Flock {
    struct Bird {double x,y;};
    int count=0,dir=1;
    double lead=0,altitude=0,age=0,scatter=0;
    unsigned struck=0;
    int span()const{return count==1?9:11;}
    Bird position(int i)const{
        int row=(i+1)/2,side=i%2?-1:1;
        double x=lead-dir*row*31;
        double y=altitude+side*row*14+5*sin(age*1.9+i*.38);
        if(scatter>0){
            // Fan out and return to formation instead of climbing out of view.
            double spread=lake::smooth(scatter/.55)*(1-lake::smooth((scatter-1)/2));
            x+=dir*spread*(28-16*row);
            y+=spread*(row?side*(16+row*9):(altitude>140?-46:32));
        }
        return {x,std::max(49.,y)};
    }
    void spawn(int cam,int direction,bool geese,uint32_t seed=1984){
        dir=direction;
        count=geese?5:1;
        lead=cam+(dir>0?-64:lake::W+64);
        altitude=geese?90+seed%66:181+seed%67;
        age=scatter=0;
        struck=0;
    }
    void advance(double dt){
        age+=dt;
        lead+=dt*dir*(count==1?76:62);
        if(scatter>0){
            scatter+=dt;
            if(scatter>=3)scatter=0;
        }
        // Only retire after the last wing clears the destination edge.
        // Newly arriving flocks can start outside the opposite world edge.
        for(int i=0;i<count;++i){
            auto b=position(i);
            if(dir>0?b.x-span()<width:b.x+span()>=0)return;
        }
        count=0;
    }
    void avoid(double dt,double x,double y){
        if(scatter)return;
        for(int i=0;i<count;++i){
            auto b=position(i);
            if(std::abs(b.x-x)<85&&std::abs(b.y-y+10)<50){
                scatter=dt;
                return;
            }
        }
    }
};

struct BirdTraffic {
    // A crossing takes under 130 seconds, with at least nine seconds
    // between launches even on later levels.
    std::array<Flock,16> flocks{};
    double cooldown=7;
    uint32_t seed=1984;
    void update(double dt,int cam,double x,double y,double vx,bool flying,bool freePlay,Birds traffic){
        for(auto& flock:flocks)if(flock.count){
            flock.advance(dt);
            if(freePlay)flock.avoid(dt,x,y);
        }
        if(!flying||traffic==Birds::None)return;
        cooldown-=dt;
        if(cooldown>0)return;
        for(auto& flock:flocks)if(!flock.count){
            seed=effects::Event::hash(seed+1);
            int direction=std::abs(vx)>30?(vx<0?1:-1):(seed&1?1:-1);
            if(x-cam<205)direction=-1;
            if(x-cam>lake::W-205)direction=1;
            bool geese=traffic==Birds::Geese||(traffic!=Birds::Gull&&(seed&2));
            flock.spawn(cam,direction,geese,seed);
            cooldown=(freePlay?16:traffic==Birds::Frequent?9:traffic==Birds::Gull?28:13)+int((seed>>8)%10);
            return;
        }
    }
};

struct HighScores {
    struct Entry {std::string name; int points=0;};
    std::array<Entry,5> rows{};
    std::filesystem::path file;
    bool saveFailed=false;

    int rank(int points)const{
        for(int i=0;i<int(rows.size());++i)if(points>rows[i].points)return i;
        return -1;
    }
    int insert(const std::string& name,int points){
        int place=rank(points);
        if(place<0||name.size()!=3||name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ")!=std::string::npos)return -1;
        std::move_backward(rows.begin()+place,rows.end()-1,rows.end());
        rows[place]={name,points};
        return place;
    }
    void load(const std::filesystem::path& path){
        file=path;
        rows={};
        saveFailed=false;
        std::ifstream in(file);
        std::string name;
        int points;
        while(in>>name>>points)insert(name,points);
    }
    bool save()const{
        if(file.empty())return false;
        std::error_code ec;
        std::filesystem::create_directories(file.parent_path(),ec);
        if(ec)return false;
        auto temp=file;
        temp+=".tmp";
        std::ofstream out(temp);
        for(const auto& row:rows)if(row.points)out<<row.name<<' '<<row.points<<'\n';
        out.close();
        if(!out)return false;
        std::filesystem::rename(temp,file,ec);
        return !ec;
    }
};

// Wind is signed eastward. Each preset supplies one value to flight,
// the winch, and the cloud and precipitation renderer.
struct Forecast {
    const char* label;
    effects::Air air;
};
inline constexpr Forecast forecasts[]={
    {"CLEAR",{}},
    {"RAIN",{effects::Rain,0,.72,195}},
    {"WIND EAST",{effects::Clouds,.75,.35,0}},
    {"FOG",{effects::Fog,0,.75,0}},
    {"RAIN   WIND WEST",{effects::Rain,-.85,.8,220}},
    {"STORM   WIND EAST",{effects::Storm,1,.95,275}},
    {"LIGHT WIND",{effects::Clouds,.32,.22,0}},
    {"STRONG WIND",{effects::Clouds,1,.68,0}},
};

struct Game {
    BirdTraffic birds;
    std::vector<Flock::Bird> birdHits;
    // World coordinates track the winch, two pixels above the belly.
    double x=home,y=roof-2,vx=0,vy=0,time=0,idle=0;
    double length=0,angle=0,omega=0;
    bool left=true,landed=true,paused=false;
    bool w=false,a=false,s=false,d=false,lower=false;
    bool boost=false;
    double exitDelay=0,grabbedAt=-1,boardedAt=-1;
    std::array<double,capacity> runners{}; // World x, zero for an unused slot.
    int aboard=0,saved=0,hook=-1;
    // Each passenger keeps the same slot when they start running.
    std::array<int,capacity> passengers{};
    int score=0,lastAward=0,scoreRank=-1;
    double awardAt=-10;
    bool groupBonus=false,showScores=false,entryDone=false;
    std::string initials;
    // Swimmers come first, including the pair beside the wreck.
    // Deck positions are relative to the center of each vessel.
    static constexpr int wreck=6990,raft=12,trawler=14,ferry=16,raft2=24,tourists=26;
    static bool isRaft(int v){return v==raft||v==raft2;}
    int raft2X=0;
    int plan=0;
    uint32_t campaignSeed=0;
    int planFor(int n)const{return n<=20?n-1:14+effects::Event::hash(campaignSeed+n)%6;}
    const Sortie& sortie()const{return campaign[plan];}
    bool has(int v)const{
        if(mode==Mode::Free)return v!=raft2&&v!=tourists;
        if(v==1)return sortie().wreck;
        if(v==raft)return sortie().rafts>0;
        if(v==raft2)return sortie().rafts==2;
        if(v==trawler)return sortie().trawler;
        return v==ferry&&sortie().ferry;
    }
    int swimmerCount()const{
        if(mode==Mode::Free)return 12;
        return sortie().people-2*sortie().rafts-2*sortie().trawler-8*sortie().ferry;
    }
    bool present(int i)const{
        if(i<raft)return i<swimmerCount();
        if(i>=tourists)return tour.impacted;
        return has(i>=raft2?raft2:i>=ferry?ferry:i>=trawler?trawler:raft);
    }
    int roster()const{return (mode==Mode::Free?24:sortie().people)+(tour.impacted?3:0);}
    int remaining()const{
        int n=0;
        for(int i=0;i<int(sites.size());++i)if(!resolved(i))++n;
        return n;
    }
    struct Tour {
        bool active=false,impacted=false,departed=false;
        double x=0,y=0,age=0,fall=0,approach=0;
        int dir=1;
    } tour;
    static constexpr std::array<int,tourists+3> initial={
        home-230,wreck+44,wreck-44,6260,5520,4930,4500,3050,2630,2120,1720,630,
        -11,11, -12,11, -77,-55,-33,-11,11,33,55,77, -11,11, 0,0,0
    };
    std::array<int,initial.size()> sites=initial;
    std::array<bool,initial.size()> rescued{},delivered{};
    std::array<Toss,initial.size()> tosses{};
    struct Survival {
        double remaining=-1, lostAt=-1, lostX=0;
        double hopeAt=-10;
        int hopeSeconds=0;
    };
    std::array<Survival,initial.size()> survival{};
    bool launched=false;
    int lost=0,level=1,savedBefore=0;
    int wreckX=wreck,raftX=6710,trawlerX=1200,ferryX=3970;
    static constexpr int perfectBonus=1000;
    int levelSaved()const{return saved-savedBefore;}
    bool perfect()const{return levelSaved()==roster();}
    int incidentLimit()const{return level<6?0:level<13?1:level<18?2:3;}
    bool nightLevel()const{return mode==Mode::Arcade&&sortie().light==Night;}
    // Round the accumulated bonus once per level, even across split loads.
    int nightBase=0;
    int award(int points){
        int total=points;
        if(nightLevel()){
            int previous=(nightBase+2)/4;
            nightBase+=points;
            total+=(nightBase+2)/4-previous;
        }
        score+=total;
        return total;
    }
    static constexpr int lossLimit=3;
    bool missionComplete()const{return stage==Stage::Over&&impact==Impact::None&&lost<lossLimit;}
    bool resolved(int i)const{return !present(i)||rescued[i]||survival[i].lostAt>=0;}
    double roundStart=0,ferrySeen=-1,trawlerSeen=-1;
    static constexpr double abandonAt=30;
    struct Flare {
        double start=-100,x=0,y=0;
        double xAt(double age)const{return x+15*age;}
        double yAt(double age)const{return y-(age<1?148*age*(2-age):148-24*(age-1));}
        double fade(double age)const{return age<0?0:std::clamp((3.6-age)*1.6,0.,1.);}
    };
    std::array<Flare,5> flares{};
    double boatAge()const{return trawlerSeen<0?0:time-trawlerSeen;}
    double boatMotion()const{return time-roundStart-std::max(0.,boatAge()-abandonAt);}
    int boatDirection()const{return cos(.32*boatMotion())>=0?1:-1;}
    double boatSink()const{return std::clamp((boatAge()-33)/7.,0.,1.);}
    static constexpr double sinkSeconds=60;
    // The deck goes awash first, then the wheelhouses and mast lights.
    double sink()const{
        if(ferrySeen<0)return 0;
        double progress=(time-ferrySeen)/sinkSeconds;
        return progress<.75?48*progress:std::min(60.,36+96*(progress-.75));
    }
    bool awash()const{return sink()>=36;}
    struct Deck {double x,y,vx; int halfWidth;};
    Deck deck(int vessel)const{
        double t=time-roundStart;
        double chop=std::abs(forecast().air.wind);
        if(vessel==raft2)return {raft2X+48*sin(.29*t+2),water-6+(1.5+2.5*chop)*sin(3*t+2),13.92*cos(.29*t+2),25};
        if(vessel==raft)return {raftX+55*sin(.24*t),water-6+(1.5+2.5*chop)*sin(3*t),13.2*cos(.24*t),25};
        if(vessel==trawler){
            double phase=.32*boatMotion();
            return {trawlerX+145*sin(phase),water-16+(1+2*chop)*sin(2*t)+53*boatSink(),
                    boatAge()>=abandonAt?0.:46.4*cos(phase),43};
        }
        return {double(ferryX),water-36+sink(),0,99};
    }
    int vessel(int i)const{
        // A thrown passenger returns as a swimmer, independent of their boat.
        if(i<raft||i>=tourists||tosses[i].impact>=0)return -1;
        if(i>=raft2)return raft2;
        if(i>=ferry&&awash())return -1;
        return i<ferry?(i<trawler?raft:trawler):ferry;
    }
    int waiting(int first,int end)const{
        int count=0;
        for(int i=first;i<end;++i)
            if(!resolved(i)&&hook!=i&&tosses[i].impact<0)++count;
        return count;
    }
    void updateVessels(){
        int cam=camera();
        for(int v:{raft,raft2,trawler,ferry}){
            if(!has(v))continue;
            auto boat=deck(v);
            if(boat.x+boat.halfWidth<=cam||boat.x-boat.halfWidth>=cam+lake::W)continue;
            if(v==ferry&&ferrySeen<0)ferrySeen=time;
            if(v==trawler&&trawlerSeen<0)trawlerSeen=time;
            if((v==ferry&&awash())||(v==trawler&&boatAge()>=abandonAt))continue;
            auto& flare=flares[v==raft2?3:(v-raft)/2];
            if(time-flare.start>=14&&waiting(v,incidentEnd(v)))
                flare={time,boat.x+(v==trawler?boatDirection()*22:0),boat.y-(v==trawler?34:14)};
        }
        // Crew abandon ship even if the pilot has flown out of sight.
        for(int i=trawler;i<ferry;++i){
            if(boatAge()<abandonAt+(i-trawler)*1.25||resolved(i)||hook==i||vessel(i)!=trawler)continue;
            sites[i]=tosses[i].jump(time,targetX(i),surface(i),i==trawler?-1:1);
        }
    }
    double targetX(int i)const{
        // Ferry offsets stay relative to the wreck after people start floating.
        if(i>=ferry&&i<raft2&&tosses[i].impact<0)return deck(ferry).x+sites[i];
        int v=vessel(i);
        return sites[i]+(v<0?0:deck(v).x);
    }
    double surface(int i)const{
        int v=vessel(i);
        return v<0?water:deck(v).y;
    }
    double basketFloor()const{
        // A fallen rider in front of a hull still has to be reachable.
        double bx=basketX();
        if(hook>=0){
            int v=vessel(hook);
            if(v<0)return water;
            auto boat=deck(v);
            return std::abs(bx-boat.x)<=boat.halfWidth?boat.y-3:water;
        }
        for(int i=0;i<int(sites.size());++i)
            if(!resolved(i)&&vessel(i)<0&&std::abs(bx-targetX(i))<=10)return water;
        for(int v:{raft,raft2,trawler,ferry}){
            if(!has(v))continue;
            auto boat=deck(v);
            if(std::abs(boat.x-bx)<=boat.halfWidth)return std::min(double(water),boat.y-3);
        }
        return water;
    }
    void pickup(double speed){
        for(int i=0;i<int(sites.size());++i){
            if(resolved(i)||!tosses[i].available(time))continue;
            int v=vessel(i);
            double reach=isRaft(v)?6:v==trawler?8:10;
            if(std::abs(targetX(i)-basketX())>reach||
               std::abs(basketY()-(surface(i)-5))>8)continue;
            if(v==trawler&&std::abs(speed-deck(v).vx)>30)continue;
            grabbedAt=time;
            hook=i;
            return;
        }
    }
    double strain=0,thrownAt=-10;
    // Signed seconds of steady travel with this rider. West is negative.
    double runUp=0;
    bool braced()const{return std::abs(runUp)>=1.-1e-9;}
    void throwRider(double speed){
        sites[hook]=tosses[hook].launch(time,basketX(),basketY(),speed);
        // ticking() waits for the splash and submerged recovery to finish.
        if(mode==Mode::Arcade&&incidentLimit()&&survival[hook].remaining>=0)survival[hook].remaining=60;
        thrownAt=time;
        hook=-1;
        strain=runUp=0;
    }
    double basketX()const{return x+length*sin(angle);}
    double basketY()const{return y+length*cos(angle);}
    int camera()const{return std::clamp(int(std::round(x))-320,0,width-lake::W);}
    bool unloading()const{
        return landed&&(aboard||std::any_of(runners.begin(),runners.end(),[](double pos){return pos>0;}));
    }
    void deliver(int i){
        ++saved;
        if(mode!=Mode::Arcade)return;
        delivered[i]=true;
        lastAward=100+std::max(0,int(std::ceil(survival[i].remaining)));
        groupBonus=false;
        for(int first:{1,raft,raft2,trawler,ferry,tourists}){
            if(first==1&&!has(1))continue;
            int end=incidentEnd(first);
            if(i<first||i>=end)continue;
            groupBonus=std::all_of(delivered.begin()+first,delivered.begin()+end,[](bool safe){return safe;});
            if(groupBonus)lastAward+=250;
            break;
        }
        lastAward=award(lastAward);
        awardAt=time;
    }
    void unload(double dt){
        exitDelay-=dt;
        if(aboard&&exitDelay<=0){
            runners[--aboard]=x;
            exitDelay=.34;
        }
        auto base=nearest(x);
        for(int slot=0;slot<capacity;++slot){
            double& pos=runners[slot];
            if(!pos)continue;
            pos+=base.exitDir*68*dt;
            if((pos-base.door())*base.exitDir>=0){pos=0;deliver(passengers[slot]);}
        }
        nextRound();
    }
    void nextRound(){
        if(aboard||unloading())return;
        for(int i=0;i<int(sites.size());++i)if(!resolved(i))return;
        if(mode==Mode::Arcade){
            if(stage!=Stage::Play)return;
            if(perfect())award(perfectBonus);
            stage=Stage::Complete;
            return;
        }
        survival={};
        rescued.fill(false);
        delivered.fill(false);
        sites=initial;
        tosses={};
        ferrySeen=trawlerSeen=-1;
        flares={};
        roundStart=time;
    }
    double pitch()const{
        if(landed)return 0;
        double speed=std::abs(vx);
        double lean=.04*vx/cruise+std::copysign(.14*std::max(0.,speed-cruise)/(fast-cruise),vx);
        return std::clamp(lean+.065*(int(d)-int(a)-vx/(boost?fast:cruise)),-.21,.21);
    }
    int skyPreview=0,weatherPreview=-1;
    int weatherIndex()const{
        if(weatherPreview>=0)return weatherPreview;
        return mode==Mode::Arcade?int(sortie().weather):0;
    }
    const Forecast& forecast()const{return forecasts[weatherIndex()];}
    double windDrift()const{return 16*forecast().air.wind;}
    void cycleWeather(){weatherPreview=(weatherIndex()+1)%int(std::size(forecasts));}
    Mode mode=Mode::Free;
    Stage stage=Stage::Play;
    Impact impact=Impact::None;
    double crashTime=0;
    static constexpr double crashDuration=1.85, landingSpeed=80;
    bool entering(const HighScores& scores)const{
        return stage==Stage::Over&&mode==Mode::Arcade&&!entryDone&&scores.rank(score)>=0;
    }
    bool active()const{return !paused&&(stage==Stage::Play||stage==Stage::Crash);}
    void start(Mode choice,bool select=false){
        *this=Game{};
        birds.seed=uint32_t(std::time(nullptr));
        mode=choice;
        campaignSeed=birds.seed;
        if(mode==Mode::Arcade)arrangeSites();
        stage=select?Stage::Title:Stage::Play;
    }
    void arrangeSites(){
        plan=planFor(level);
        if(level<=2){
            for(int i=0;i<swimmerCount();++i)sites[i]=home-230-i*145;
            raftX=home-1000;
            raft2X=home-1560;
            return;
        }
        // Reserve a full movement envelope for each vessel. The two
        // western slots under the bridge are for swimmers only.
        auto pick=[&](int count){
            birds.seed=effects::Event::hash(birds.seed+1);
            return int(birds.seed%count);
        };
        std::vector<int> centers;
        for(int i=0;i<15;++i)centers.push_back(410+480*i+pick(101)-50);
        auto take=[&](int skip){
            int slot=skip+pick(int(centers.size())-skip);
            int center=centers[slot];
            centers.erase(centers.begin()+slot);
            return center;
        };
        if(has(ferry))ferryX=take(2);
        if(has(trawler))trawlerX=take(2);
        if(has(raft))raftX=take(2);
        if(has(raft2))raft2X=take(2);
        if(has(1)){
            wreckX=take(2);
            sites[1]=wreckX+44;
            sites[2]=wreckX-44;
        }
        for(int i=0;i<swimmerCount();++i)
            if(!has(1)||i==0||i>2)sites[i]=take(0);
    }
    void continueShift(){
        if(stage!=Stage::Complete)return;
        Game next;
        next.mode=Mode::Arcade;
        next.level=level+1;
        next.savedBefore=next.saved=saved;
        next.score=score;
        next.lost=std::max(0,lost-1);
        next.x=nearest(x).x;
        next.left=next.x==home;
        next.birds.seed=birds.seed;
        next.campaignSeed=campaignSeed;
        next.arrangeSites();
        *this=std::move(next);
    }
    void crash(Impact cause){
        impact=cause;
        stage=Stage::Crash;
        w=a=s=d=lower=boost=false;
        aboard=0;
        hook=-1;
        length=0;
    }
    // Three silhouettes around the winch: cabin, tail and main rotor.
    // The hook and line are deliberately excluded from all contact tests.
    bool touches(double l,double top,double r,double bottom)const{
        auto overlaps=[&](int u,int v,int back,int front){
            double lo=x+(left?u:-v),hi=x+(left?v:-u);
            return hi>=l&&lo<=r&&y+front>=top&&y+back<=bottom;
        };
        return overlaps(-21,13,-15,2)||overlaps(13,43,-19,-7)||overlaps(-24,30,-22,-20);
    }
    Impact hazard(){
        if(tour.active&&!tour.impacted&&touches(tour.x-16,tour.y-12,tour.x+16,tour.y+6))
            return Impact::Helicopter;
        for(auto& flock:birds.flocks){
            for(int i=0;i<flock.count;++i){
                auto b=flock.position(i);
                // Leave the thin outer wing tips forgiving.
                if(touches(b.x-5,b.y-2,b.x+5,b.y+2)){
                    birdHits.push_back(b);
                    flock.struck|=1u<<i;
                }
            }
            if(flock.struck)flock.scatter=.001;
        }
        if(!birdHits.empty())return Impact::Bird;
        if(has(1)&&(touches(wreckX-29,water-10,wreckX+29,water)||
           touches(wreckX-10,water-17,wreckX-1,water)))return Impact::Vessel;
        for(int v:{raft,raft2,trawler,ferry}){
            if(!has(v))continue;
            auto boat=deck(v);
            double bx=boat.x,by=boat.y;
            auto hits=[&](double dx,double dy,double w){
                return by+dy<=water&&touches(bx+dx,by+dy,bx+dx+w,water);
            };
            if(hits(-boat.halfWidth,isRaft(v)?-2:0,boat.halfWidth*2))return Impact::Vessel;
            if(v==trawler){
                auto part=[&](int dx,int dy,int w){return hits(boatDirection()>0?dx:-dx-w,dy,w);};
                if(part(15,-17,23)||part(21,-33,3)||part(-30,-23,2)||part(-46,-15,16))
                    return Impact::Vessel;
            }
            if(v==ferry&&sink()<60)for(int sign:{-1,1})
                if(hits(sign*92-7,-14,14)||hits(sign*92-1,-24,4))return Impact::Vessel;
        }
        if(y+2>=water)return Impact::Water;
        return Impact::None;
    }
    void pause(){
        if(stage!=Stage::Play)return;
        paused=true;w=a=s=d=lower=boost=false;
    }
    void key(Key k,bool down){
        if(paused||stage!=Stage::Play)return;
        switch(k){
            case Key::w:w=down;break;
            case Key::a:a=down;break;
            case Key::s:s=down;break;
            case Key::d:d=down;break;
            case Key::space:lower=down;break;
            default:break;
        }
    }
    // A whole vessel (or the wreck pair) takes one slot, even if a rider
    // is temporarily on the line or has splashed down away from the group.
    int incidentEnd(int i)const{
        if(i==1&&has(1))return 3;
        if(isRaft(i)||i==trawler)return i+2;
        if(i==ferry)return raft2;
        if(i==tourists)return tourists+3;
        return i+1;
    }
    bool ticking(int i)const{
        return !resolved(i)&&survival[i].remaining>0&&hook!=i&&
               vessel(i)!=ferry&&tosses[i].available(time);
    }
    void giveHope(){
        // Only people with a running clock can witness a boarding.
        // Measure from the cabin, including people from other incidents.
        for(int i=0;i<int(sites.size());++i){
            if(!ticking(i)||std::abs(targetX(i)-x)>160)continue;
            auto& timer=survival[i];
            double extra=15;
            if(vessel(i)<0)extra=std::min(extra,90-timer.remaining);
            if(extra<=0)continue;
            int before=int(std::ceil(timer.remaining));
            timer.remaining+=extra;
            timer.hopeAt=time;
            timer.hopeSeconds=int(std::ceil(timer.remaining))-before;
        }
    }
    bool scouting()const{return !landed&&water-y>lake::H/2;}
    bool clearWater(double at)const{
        if(at<westPad+200||at>home-200)return false;
        if(has(1)&&std::abs(at-wreckX)<110)return false;
        for(int v:{raft,raft2,trawler,ferry})if(has(v)){
            auto boat=deck(v);
            if(std::abs(at-boat.x)<boat.halfWidth+75)return false;
        }
        for(int i=0;i<tourists;++i)
            if(!resolved(i)&&std::abs(at-targetX(i))<68)return false;
        return true;
    }
    void updateTour(double dt,int activeCount){
        auto& t=tour;
        bool strike=sortie().traffic==Traffic::Strike;
        if(sortie().traffic==Traffic::None||t.departed)return;
        if(t.impacted){
            t.fall+=dt;
            if(t.fall>1&&waitingTour()&&time-flares[4].start>=14)
                flares[4]={time,t.x,water-10};
            return;
        }
        int cam=camera();
        if(!t.active){
            if(landed||time<3||!remaining()||(strike&&activeCount>=incidentLimit()))return;
            t.active=true;
            t.dir=x-cam>320?1:-1;
            if(strike){
                for(int side:{t.dir,-t.dir}){
                    double at=x-side*135;
                    if(at>cam+65&&at<cam+575&&clearWater(at)){t.dir=side;break;}
                }
            }
            t.x=cam+(t.dir>0?-42:682);
            t.y=100;
        }
        t.age+=dt;
        if(!strike&&t.age>9){
            t.x+=t.dir*315*dt;
            if(t.x<cam-50||t.x>cam+690){t.departed=true;t.active=false;}
            return;
        }
        // Stay to one side during a hover. A pilot at cruise speed can
        // cross the tourist's path, or duck under the aircraft.
        double goal=std::clamp(x-t.dir*135,cam+75.,cam+565.);
        if(strike){
            // Avoid steering through a hovering pilot to reach clear water.
            double best=1e9,preferred=goal;
            for(int i=65;i<=575;i+=10){
                double at=cam+i;
                if(std::abs(at-x)<88||!clearWater(at))continue;
                if((at-x)*(t.x-x)<0&&std::abs(y-t.y)<50)continue;
                double cost=std::abs(at-preferred)+.18*std::abs(at-t.x);
                if(cost<best){best=cost;goal=at;}
            }
        }
        double speed=strike?335:195;
        t.x+=std::clamp((goal-t.x)*3.,-speed,speed)*dt;
        t.y+=std::clamp(y-92-t.y,-30.,30.)*dt;
        t.y=std::clamp(t.y,92.,154.);
        if(!strike||landed||activeCount>=incidentLimit()||!remaining()||
           t.x<cam+65||t.x>cam+575||std::abs(t.x-x)<76||!clearWater(t.x)){
            t.approach=0;
            return;
        }
        t.approach=std::min(1.,t.approach+dt);
        if(t.approach<1)return;
        t.impacted=true;
        for(int i=tourists;i<tourists+3;++i){
            auto& arc=tosses[i];
            arc.start=time;
            arc.x=t.x;
            arc.y=t.y;
            // Keep all three heads clear of the floating fuselage.
            constexpr int offset[]={-56,-27,40};
            arc.vx=offset[i-tourists];
            arc.vy=-32;
            sites[i]=arc.landing();
        }
    }
    bool waitingTour()const{
        for(int i=tourists;i<tourists+3;++i)if(!resolved(i))return true;
        return false;
    }
    void emergencies(double dt){
        int activeCount=0;
        bool expired=false;
        for(int first=0;first<int(sites.size());first=incidentEnd(first)){
            bool live=false;
            for(int i=first;i<incidentEnd(first);++i){
                auto& timer=survival[i];
                if(resolved(i)||timer.remaining<0)continue;
                if(ticking(i)){
                    timer.remaining-=dt;
                    if(timer.remaining<=1e-8){
                        timer={0,time,targetX(i)};
                        expired=true;
                        if(++lost==lossLimit){stage=Stage::Over;return;}
                        continue;
                    }
                }
                live=true;
            }
            if(live)++activeCount;
        }
        if(expired)nextRound();
        if(stage!=Stage::Play)return;
        updateTour(dt,activeCount);
        // Cruise high to scout. Only new calls depend on proximity.
        // Measure altitude from the water so deck height and bobbing don't
        // change the safe flight path over different vessels.
        if(landed||scouting())return;
        for(int first=0;first<int(sites.size());first=incidentEnd(first)){
            // A spill can start a single timer before the rest of a group.
            bool nearby=false,activeGroup=false;
            for(int i=first;i<incidentEnd(first);++i){
                if(resolved(i))continue;
                if(survival[i].remaining>=0)activeGroup=true;
                else if(tosses[i].available(time)&&std::abs(targetX(i)-x)<=lake::W/4)nearby=true;
            }
            // Keep a slot open during the fall and underwater recovery.
            bool falling=tour.impacted&&!tosses[tourists].available(time);
            if(!nearby||(!activeGroup&&activeCount+int(falling)>=incidentLimit()))continue;
            if(!activeGroup)++activeCount;
            for(int i=first;i<incidentEnd(first);++i){
                if(resolved(i)||survival[i].remaining>=0)continue;
                if(first==tourists&&(!tosses[i].available(time)||std::abs(targetX(i)-x)>lake::W/4))continue;
                int v=vessel(i);
                survival[i].remaining=first==tourists?90:isRaft(v)?120:v==trawler?90:60;
            }
        }
    }
    void step(double dt){
        if(stage==Stage::Crash){
            crashTime+=dt;
            for(auto& flock:birds.flocks)if(flock.count)flock.advance(dt);
            if(crashTime>=crashDuration)stage=Stage::Over;
            return;
        }
        time+=dt;
        if(w||a||s||d||lower)idle=0;
        else if((idle+=dt)>=60){pause();return;}
        birds.update(dt,camera(),x,y,vx,!landed,mode==Mode::Free,mode==Mode::Free?Birds::Mixed:sortie().birds);
        if(!landed||w||trawlerSeen>=0)updateVessels();
        if(mode==Mode::Arcade&&(!landed||w||launched)){
            launched=true;
            emergencies(dt);
            if(stage!=Stage::Play)return;
        }
        if(unloading()){unload(dt);return;}
        if(landed&&!w)return;
        landed=false;
        double oldV=vx,oldBasket=basketX();
        double wind=forecast().air.wind;
        double thrust=(boost?fast:cruise)*(int(d)-int(a));
        vx+=(thrust+windDrift()-vx)*(1-exp(-6*dt));
        vy+=(110*(int(s)-int(w))-vy)*(1-exp(-8*dt));
        if(std::abs(vx-windDrift())>10)left=vx-16*wind<0;
        double nx=x+vx*dt,ny=y+vy*dt;
        x=std::clamp(nx,46.,width-46.);
        if(nx!=x)vx=0;
        // A low approach meets the wall. Fly above it to reach the pad.
        auto base=nearest(x);
        bool over=(x-base.approach())*base.exitDir>0;
        if(mode==Mode::Free&&over&&y>roof-2){
            x=base.approach();
            vx=0;
            over=false;
        }
        if(mode==Mode::Arcade){
            y=std::max(62.,ny);
            if(y!=ny)vy=0;
            if(auto cause=hazard();cause!=Impact::None){crash(cause);return;}
            int wall=base.x-(base.exitDir<0?115:85);
            if(touches(base.door()-14,roof-30,base.door()+14,roof)){
                crash(Impact::Wall);return;
            }
            if(touches(wall,roof,wall+199,lake::H)){
                if(std::abs(x-base.x)>40||length>0){crash(Impact::Wall);return;}
                if(vy>landingSpeed||std::abs(vx)>=35){crash(Impact::Landing);return;}
                y=roof-2;
                landed=true;
                vx=vy=0;
                exitDelay=.2;
                return;
            }
        }else{
            double floor=over?roof-2:water-10;
            y=std::clamp(ny,62.,floor);
            if(ny!=y)vy=0;
        }

        // Damped pendulum driven by horizontal acceleration of the winch.
        // Short lines settle quickly instead of whipping through the cabin.
        length=std::clamp(length+(lower&&aboard<capacity?68:-85)*dt,0.,std::min(90.,water-y));
        if(length>0){
            double gravity=590*sin(angle),accel=(vx-oldV)/dt;
            omega-=dt*((gravity+(accel-86*wind)*cos(angle))/std::max(16.,length)+2.5*omega);
            angle+=omega*dt;
            if(std::abs(angle)>1.12){angle=std::copysign(1.12,angle);omega=0;}
            length=std::min(length,std::max(1.,(basketFloor()-y)/cos(angle)));
            if(hook>=0){
                int direction=int(d)-int(a);
                double speed=(basketX()-oldBasket)/dt;
                // Opposite thrust while still moving throws the rider forward.
                // Ignore residual drift once the helicopter has nearly stopped.
                if(direction*oldV < -20){
                    throwRider(oldV>0?std::max(speed,oldV):std::min(speed,oldV));
                }else{
                    if(vx==0||runUp*vx<0||(!direction&&std::abs(vx)<cruise/2))runUp=0;
                    if(direction&&!boost&&vx*direction>0){
                        runUp=direction*std::min(1.,std::abs(runUp)+dt);
                    }
                    // Sustain a prepared boost indefinitely, but keep the grace
                    // period for a short Shift tap from a hover.
                    if(!braced()&&boost&&std::abs(vx)>cruise&&std::abs(speed)>205){
                        strain+=dt;
                        if(strain>=.18)throwRider(speed);
                    }else strain=0;
                }
            }
            if(hook<0)pickup((basketX()-oldBasket)/dt);
        }else{
            angle=omega=strain=runUp=0;
            if(hook>=0){
                rescued[hook]=true;
                boardedAt=time;
                passengers[aboard++]=hook;
                hook=-1;
                if(mode==Mode::Arcade)giveHope();
            }
        }
        if(mode==Mode::Free&&std::abs(x-base.x)<=40&&y==roof-2&&s&&std::abs(vx)<35&&!length){
            landed=true;
            vx=vy=0;
            exitDelay=.2;
        }
    }
    void advance(double seconds){
        // Subdivide long display frames so the basket cannot skip a swimmer.
        double elapsed=std::min(.1,seconds);
        int steps=int(ceil(elapsed*120));
        for(int i=0;active()&&i<steps;++i)step(elapsed/steps);
    }
};

constexpr lake::Color white=0xc1ffdc, mint=0x77ffb3, teal=0x309972,
                      dark=0x105245, black=0x010907, amber=0xffad40;

// Span the panel join with one shoreline. Distances are panorama pixels.
inline void waterfront(lake::Frame& west,lake::Frame& east){
    constexpr int shore=268;
    auto paint=[&](int x,int y,int w,int h,lake::Color c){
        if(x<lake::W)west.box(x,y,w,h,1,c);
        if(x+w>lake::W)east.box(x-lake::W,y,w,h,1,c);
    };
    auto building=[&](int x,int w,int height,bool cottage){
        int top=shore-height;
        paint(x,top,w,height,0x092320);
        paint(x+w*2/3,top,w/3,height,0x041511);
        paint(x,top,w,1,0x635845);
        if(cottage){
            for(int j=1;j<=w/3;++j)paint(x+j,top-j,w-2*j,1,0x081a16);
            paint(x+w-3,top-5,2,5,0x081a16);
        }else{
            paint(x+2,top,1,height,0x28443a);
            paint(x+3,top-2,5,2,0x0c2924);
        }
        for(int y=top+3;y<shore-3;y+=5)for(int i=x+3;i<x+w-2;i+=4){
            int k=(i*13+y*7+i*y)%17;
            if(k<7||(cottage&&i==x+3&&y==top+3))paint(i,y,2,2,k<4?0xc4a775:0x5baf81);
        }
    };
    // Apartment blocks give way to a few homes and isolated dock lights.
    building(562,12,21,false);
    building(589,16,34,false);
    building(608,12,27,false);
    building(624,19,45,false);
    building(638,15,25,false);
    for(int x=344;x<686;x+=2){
        double town=lake::smooth((x-410)/275.);
        int h=int((8+4*sin(x*.053))*(1-town)+4*town);
        auto trees=lake::mix(0x102d29,0x04120f,lake::smooth((x-344)/100.));
        paint(x,shore-h,2,h,trees);
        if(x%8==0&&x%13>int(town*9)){
            int size=6+(x*17)%19;
            for(int j=0;j<size;++j)
                paint(x-j/5,shore-h-size+j,1+2*(j/5),1,trees);
        }
    }
    for(int x:{435,483,501,537,574,604,615,636,652})
        building(x,10+x%4,10+x%8,true);
    for(int x:{418,465,523,552,573,581,600,621,629,635,646,659,672})
        paint(x,shore-5-x%3,3,2,0xd3ad76);

    // Break up the reflections using the actual shore above each wave.
    uint32_t seed=73;
    auto roll=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%n);};
    for(int y=shore;y<lake::H;++y){
        int depth=y-shore;
        auto base=lake::mix(0x0b3534,lake::bg,.2+.007*depth);
        for(int x=0;x<700;){
            int len=2+roll(10);
            int ray=std::clamp(x+roll(8+depth/4)-depth/8,0,699);
            int source=shore-1-depth*2-roll(6);
            auto reflection=(ray<640?west:east).pixels[source*640+ray%640];
            auto color=lake::mix(base,reflection,(.28+roll(6)*.1)*(1-depth*.007));
            int gap=roll(4);
            for(int i=x;i<x+len+gap;++i){
                auto& pixel=(i<640?west:east).pixels[y*640+i%640];
                pixel=lake::mix(i<x+len?color:base,pixel,lake::smooth((i-640)/60.));
            }
            x+=len+gap;
        }
        for(int j=0;j<5;++j){
            int x=roll(640),len=4+roll(19);
            west.box(x,y,len,1,.13,0xff976c);
        }
    }
}

// One cycle per six Arcade levels. Free Play keeps the original dusk sky.
struct Lighting {
    const char* name;
    double hour,lights;
    lake::Color tint;
    double strength;
};
inline constexpr Lighting skies[]={
    {"AFTERNOON",15,0,0x258eb8,.28},
    {"LATE AFTERNOON",16.7,0,0xdd9d55,.16},
    {"SUNSET",17.5,0,0xe65436,.23},
    {"TWILIGHT",18.95,.6,0x593d98,.28},
    {"NIGHT",23,1,0x123277,.32},
    {"DAWN",6.4,.25,0xf48075,.25},
    {"DUSK",18+37./60,0,0,0},
    {"EARLY MORNING",7,.08,0xffbc73,.18},
    {"MORNING",9,0,0x56b8da,.18},
    {"MIDDAY",12,0,0x309ad1,.23},
    {"EARLY AFTERNOON",13.5,0,0x40abbf,.24},
    {"MIDMORNING",10.5,0,0x62bced,.21}
};
inline int skyIndex(const Game& g){
    if(g.skyPreview)return g.skyPreview-1;
    return g.mode==Mode::Arcade?int(g.sortie().light):int(Dusk);
}

inline amber8::Canvas panorama(const Lighting& sky){
    lake::Frame east,west;
    east.landscape(sky.hour,0,sky.lights>.5?2.35:.12);
    double stars=sky.strength==0?1:sky.lights;
    lake::Frame::wheel([&](int x,int y,int w,int h,double a,lake::Color c){
        east.box(x,y,w,h,a,c);
    },0,0x669d90,0xffd38d);
    for(int y=0;y<268;++y){
        int row=std::min(208,y);
        west.box(0,y,640,1,1,east.pixels[row*640+10]);
    }
    for(int i=1;i<96;++i)west.box(i*277%640,i*71%160,1,1,.5*stars,mint);
    for(int x=0;x<640;x+=2){
        int h=58+17*sin(x*.024)+8*sin(x*.083)+3*sin(x*.47);
        double town=lake::smooth((x-530)/110.);
        h+=int((42-h)*town);
        west.box(x,268-h,2,h,1,lake::mix(0x365451,0x233b35,town));
        int hill=(24+16*cos(x*.031)+3*cos(x*.56))*(1-.8*town);
        west.box(x,268-hill,2,hill,1,0x102d29);
        if(x%6==0){
            int size=4+(x*53)%9;
            for(int j=0;j<size;++j)
                west.box(x-j/4,268-hill-size+j,1+2*(j/4),2,1,0x102d29);
        }
    }
    // Lighthouse on the western headland.
    for(int j=0;j<37;++j){
        west.box(159-j/12,194+j,8+j/6,1,0x91baab);
        west.box(163,194+j,4+j/12,1,0x31564d);
    }
    west.box(156,191,14,3,1,black);
    west.box(159,185,8,6,1,0xffda90);
    west.box(157,183,12,2,1,black);
    west.box(161,180,4,3,1,black);
    waterfront(west,east);
    std::vector<lake::Color> result;
    result.reserve(1280*360);
    for(int y=0;y<360;y++)for(auto panel:{&west,&east}){
        auto row=panel->pixels+640*y;
        result.insert(result.end(),row,row+640);
    }
    auto panoramaCanvas=coast::extend(result,stars);
    // Grade the distant terrain once, leaving lamps, stars and bright
    // reflections intact. Foreground rescue targets keep their own palette.
    if(sky.strength)for(int y=0;y<lake::H;++y){
        double horizon=lake::smooth(y/220.);
        double wash=sky.strength*(y>=coast::shore?.32:.65+.35*horizon);
        for(int x=0;x<coast::stride;++x){
            auto& pixel=panoramaCanvas.data()[y*coast::stride+x];
            int peak=std::max({pixel>>16,(pixel>>8)&255,pixel&255});
            if(peak>180)continue;
            double shade=1-lake::smooth((peak-105)/75.);
            pixel=lake::mix(pixel,0x010718,sky.lights*.51*shade);
            pixel=lake::mix(pixel,sky.tint,wash*shade);
        }
    }
    return panoramaCanvas;
}

// The same bright head and life vest identify a survivor from water to shelter.
// Positions are relative to the top of the head, in logical pixels.
struct Survivor {
    lake::Frame& f;
    int x,y;
    double opacity=1;
    void limb(int ax,int ay,int bx,int by,lake::Color color)const{
        f.canvas.line({x+ax,y+ay},{x+bx,y+by},amber8::Color{color},
                      amber8::StrokeWidth{1},amber8::Opacity{opacity});
    }
    void body()const{
        f.box(x-2,y-1,5,8,.95*opacity,black);
        f.box(x-1,y,3,2,opacity,white);
        f.box(x,y+2,1,1,opacity,mint);
        f.box(x-2,y+3,5,3,opacity,amber);
        f.box(x,y+3,1,3,opacity,black);
        f.box(x-1,y+6,3,1,opacity,mint);
    }
    void arm(int side,int elbowX,int elbowY,int handX,int handY)const{
        limb(side*2,3,elbowX,elbowY,mint);
        limb(elbowX,elbowY,handX,handY,white);
        f.box(x+handX,y+handY,2,1,opacity,white);
    }
};

inline void tumble(lake::Frame& f,const Toss& arc,double now,int cam){
    double age=now-arc.start;
    int x=int(round(arc.horizontal(age)))-cam,y=int(round(arc.vertical(age)));
    if(x<-10||x>lake::W+10)return;
    if(arc.jumping){
        Survivor p{f,x,y-5};
        int kick=age<.32?4:1;
        for(int side:{-1,1}){
            p.arm(side,side*4,1,side*5,age<.32?-2:3);
            p.limb(side,7,side*kick,10,mint);
        }
        p.body();
        return;
    }
    double angle=std::copysign(age*10,arc.vx),c=cos(angle),s=sin(angle);
    auto dot=[&](int u,int v,lake::Color color){
        f.box(x+round(u*c-v*s),y+round(u*s+v*c),2,2,1,color);
    };
    int kick=int(round(2*sin(age*27)));
    for(int side:{-1,1}){
        for(int j=1;j<=5;++j){
            dot(side*j,-1+(side*kick-2)*j/5,j==5?white:mint);
            dot(side*(1+j*(2+side*kick)/5),j+1,j==5?mint:teal);
        }
    }
    for(int u=-2;u<=1;++u)for(int v=-2;v<=1;++v)dot(u,v,black);
    for(int u=-1;u<=1;++u)dot(u,0,amber);
    dot(0,-2,mint);
    dot(-1,-4,white);
    dot(0,-4,white);
}

inline void splash(lake::Frame& f,int x,double age){
    for(int side:{-1,1}){
        // Stagger the spray so the crown breaks into individual droplets.
        for(int i=0;i<9;++i){
            double u=(age-.008*i)/(.4+.021*i);
            if(u<0||u>1)continue;
            double h=4*u*(1-u)*(9+(i*7)%18);
            double dx=side*(1+u*(5+i*4));
            f.box(x+dx,water-h,2,2,1-u*.45,white);
            f.box(x+dx,water-h+2,2,int(h*(1-u)*.8),1-u,mint);
        }
        for(int i=0;i<3;++i){
            double u=age-i*.13;
            if(u>=0&&u<1)f.box(x+side*(5+31*u)-6,water+i*2,12,1,1-u,mint);
        }
    }
    if(age<.35)f.box(x-9,water-1,19,3,1-age/.35,white);
}

// Use the same cone for the visible beam and for spotting people.
struct Beam {
    int source,top,floor;
    double slope;
    Beam(const Game& g,int cam):source(int(round(g.x))-cam),top(int(round(g.y))+2),
        floor(water),slope(std::clamp(std::tan(g.angle),-.45,.45)){
        auto base=nearest(g.x);
        if((g.x-base.approach())*base.exitDir>0)floor=roof;
        if(g.landed||g.stage!=Stage::Play)floor=top;
    }
    int center(int d)const{return source+int(round(slope*d));}
    int radius(int d)const{return 3+d/5;}
    double reveal(int x,int y)const{
        if(y>floor||y<=top)return 0;
        int d=y-top;
        return lake::smooth((radius(d)+3-std::abs(x-center(d)))/8.);
    }
};

inline void swimmers(lake::Frame& f,const Game& g,int cam){
    const Beam beam(g,cam);
    double dark=lake::smooth(skies[skyIndex(g)].lights*1.25);

    for(int i=0;i<int(g.rescued.size());++i){
        if(!g.present(i)||g.rescued[i])continue;
        const auto& timer=g.survival[i];
        if(timer.lostAt>=0){
            double age=g.time-timer.lostAt;
            for(int j=0;j<6;++j){
                double u=age-j*.13;
                if(u<0||u>=1)continue;
                int bx=int(timer.lostX)-cam+(j%3-1)*5+int(2*sin(u*8+j));
                f.box(bx,water-int(19*u),2,2,1-u,mint);
            }
            continue;
        }
        const auto& arc=g.tosses[i];
        double sinceSplash=g.time-arc.impact;
        if(sinceSplash<0){tumble(f,arc,g.time,cam);continue;}
        int sx=int(round(g.targetX(i)))-cam;
        if(sx<-40||sx>=lake::W+40)continue;
        if(sinceSplash<1.3)splash(f,sx,sinceSplash);
        if(!arc.available(g.time))continue;
        bool caught=g.hook==i;
        double age=g.time-g.grabbedAt;
        if(caught&&age>=.55)continue;
        double t=g.time+i*.73;
        bool onDeck=g.vessel(i)>=0;
        if(onDeck&&caught)continue;
        int surface=onDeck?int(round(g.surface(i))):water+int(round(1.3*sin(t*4)));
        // Fade the entire signal, including ripples and urgency flashes.
        double visibility=caught||!dark?1:1-.97*dark*(1-beam.reveal(sx,std::min(surface,water)));
        if(!caught&&g.forecast().air.sky==effects::Fog)
            visibility*=1-.97*lake::smooth((std::abs(g.targetX(i)-g.x)-35)/185.);
        if(!caught){
            double dx=g.basketX()-g.targetX(i);
            bool reach=g.hook<0&&g.length>0&&std::abs(dx)<21&&g.basketY()>surface-36;
            int side=reach?(dx<0?-1:1):(i%2?1:-1);
            int bob=int(round(sin(t*6)));
            double back=sinceSplash-Toss::submerged;
            if(back<.4)bob-=int(round(5*sin(back*7.854)));
            Survivor p{f,sx,onDeck?surface-11:surface-8+bob,visibility};
            if(onDeck)for(int leg:{-1,1})p.limb(leg,7,leg*2,10,mint);
            p.body();
            double hopeAge=g.time-timer.hopeAt;
            if(timer.hopeSeconds>0&&hopeAge<1.35){
                int top=p.y-19-int(16*hopeAge);
                double alpha=visibility*(1-lake::smooth((hopeAge-.85)/.5));
                std::string bonus="+"+std::to_string(timer.hopeSeconds);
                f.box(sx-10,top-1,21,9,alpha*.8,black);
                f.text(bonus,sx,top,1,alpha,true,0x60ff80);
            }
            bool urgent=g.ticking(i)&&timer.remaining<=30;
            if(urgent&&timer.remaining<=10&&int(g.time*5)%2){
                f.box(sx-1,p.y-10,3,5,visibility,amber);
                f.box(sx-1,p.y-4,3,2,visibility,amber);
            }
            if(reach){
                // Both hands go up before contact, tilted toward the cable.
                p.arm(side,side*4,1,side*5,-2);
                p.arm(-side,-side*3,1,-side*2,-2);
            }else if(urgent){
                for(int hand:{-1,1}){
                    int wave=int(round(3*sin(t*19+hand)));
                    p.arm(hand,hand*4,1,hand*(5+wave/2),-2+wave);
                }
            }else if(back<1.35){
                int fist=int(round(2*sin(back*21)));
                p.arm(side,side*4,3,side*4,-1+fist);
                f.box(sx+side*4-1,p.y-2+fist,3,3,visibility,white);
                p.arm(-side,-side*3,5,-side*2,6);
            }else{
                int wave=int(round(2*sin(t*10)));
                p.arm(side,side*4,1,side*(4+wave),-2+std::abs(wave)/2);
                p.arm(-side,-side*4,5,-side*5,6-bob);
            }
        }
        if(onDeck)continue;
        for(int side:{-1,1}){
            for(int j=0;j<3;++j){
                double ripple=fmod(t*1.7+j,3.);
                f.box(sx+side*(5+ripple*5)-2,surface+1+j%2,5,1,(.8-ripple*.25)*visibility,mint);
            }
            if(caught){
                double u=age/.55;
                f.box(sx+side*(3+u*16),surface-24*u*(1-u),2,2,1-u,white);
                f.box(sx+side*(4+u*22),surface-14*u*(1-u),2,1,1-u,mint);
            }
        }
        f.box(sx-4,surface,9,1,caught?1-age/.55:visibility,white);
    }
}

inline void passenger(lake::Frame& f,const Game& g,int bx,int by,int cam){
    // Pull across the last few pixels from the pickup site, then hold the rail.
    double age=g.time-g.grabbedAt;
    double pull=1-lake::smooth(age/.24);
    int offset=int(round(std::clamp(g.targetX(g.hook)-cam-bx,-9.,9.)*pull));
    int drop=int(round(std::clamp(g.surface(g.hook)-by,0.,7.)*pull));
    Survivor p{f,bx+offset,by-7+drop};
    p.body();
    for(int side:{-1,1}){
        int grip=side*3-offset;
        p.arm(side,(side*3+grip)/2,3-drop/2,grip,6-drop);
        int kick=int(round(1.5*sin(age*12)));
        p.limb(side,7,side*2+kick,10,side>0?mint:teal);
    }
}

inline void runner(lake::Frame& f,int x,double distance){
    // Each foot alternates between ground contact and a tucked recovery.
    int dir=distance<0?-1:1;
    double step=std::abs(distance)*6.283185307/22;
    int bounce=int(round(std::abs(sin(step))));
    Survivor p{f,x,roof-11-bounce};
    for(int side:{-1,1}){
        double stride=side*sin(step),lift=std::max(0.,side*cos(step));
        int foot=dir*int(round(4*stride)),height=10+bounce-int(round(3*lift));
        int knee=dir*int(round(2*stride+2*lift));
        auto color=side>0?mint:teal;
        p.limb(0,6,knee,8,color);
        p.limb(knee,8,foot,height,color);
        f.box(x+foot,p.y+height,2,1,1,color);
        int swing=int(round(-3*stride));
        p.limb(0,3,dir*swing,5,color);
        p.limb(dir*swing,5,dir*(swing+2),4-swing/2,white);
    }
    p.body();
}

// Emit smoke from the engine amidships. Older puffs stay behind as the
// fishing boat changes course, while the flames stay on the deck.
inline void glow(lake::Frame& f,int x,int y,int radius,lake::Color color,double intensity){
    for(int j=-radius;j<=radius;++j){
        int half=int(sqrt(radius*radius-j*j));
        for(int i=-half;i<=half;++i){
            double falloff=1.-double(i*i+j*j)/(radius*radius);
            f.box(x+i,y+j,1,1,intensity*falloff*falloff,color);
        }
    }
}

inline void distressFlare(lake::Frame& f,const Game::Flare& flare,double time,int cam,double light){
    double age=time-flare.start;
    double fade=flare.fade(age);
    if(!fade)return;
    double x=flare.xAt(age)-cam,y=flare.yAt(age);
    if(x<-50||x>lake::W+50)return;
    for(int i=1;i<=16;++i){
        double t=age-i*.035;
        if(t<0)break;
        f.box(flare.xAt(t)-cam+sin(12*t)*i*.18,flare.yAt(t),2,2,
              fade*(17-i)/19,i<5?amber:0xff6442);
    }
    for(int i=0;i<10;++i){
        double u=fmod(age*1.9+i*.37,1.);
        f.box(x+sin(i*11)*u*13,y+u*u*24,1,2,fade*(1-u),amber);
    }
    if(light>0)glow(f,int(x),int(y),21,0xff5020,fade*.52*light);
    for(int r=8;r>1;r-=2)f.box(x-r,y-r,r*2+1,r*2+1,fade*.12,0xff4824);
    f.box(x-4,y-1,9,3,fade,0xff562b);
    f.box(x-1,y-4,3,9,fade,amber);
    f.box(x-1,y-1,3,3,fade,0xfff9d8);
}

inline void engineFire(lake::Frame& f,int x,int y,double t,double stopped){
    for(int i=0;i<14;++i){
        double age=fmod(t+i*.14,1.96);
        int px=x+int(145*(sin(.32*(t-std::max(age,stopped)))-sin(.32*(t-stopped)))+4*sin(6*age+i));
        int py=y-12-int(31*age);
        int radius=3+int(5*age);
        for(int j=-radius;j<=radius;j+=2){
            int w=int(sqrt(radius*radius-j*j));
            f.box(px-w,py+j,2*w+1,2,.82*(1-age/2),j<-radius/2?0x52615b:0x101b19);
        }
    }
    int tick=int(t*13);
    for(int i=-7;i<=7;++i){
        int height=4+(7-std::abs(i))*2+int(4*sin(tick*1.3+i*.9)+3*sin(tick*.7-i*.5));
        for(int j=0;j<height;++j){
            int sway=int(j*.17*sin(tick*.9+j*.35));
            auto color=j<height*.32?0xfff2aa:j<height*.7?amber:0xff5327;
            f.box(x+i+sway,y-j-1,2,1,1,color);
        }
    }
    for(int i=0;i<6;++i){
        double age=fmod(t*1.8+i*.17,1.);
        f.box(x+7*sin(i*3+age*5),y-9-29*age,1,2,1-age,amber);
        f.box(x-7+5*sin(tick+i),water+2+2*i,13-i,1,.72-i*.1,amber);
    }
}

// All vessel art uses the same deck coordinates as the winch and passengers.
inline void vessels(lake::Frame& f,const Game& g,int cam){
    int wreck=g.has(1)?g.wreckX-cam:-100;
    // Inverted keel and a broken mast trailing into the water.
    for(int j=0;j<11;++j){
        int r=12+int(17*sqrt(j/10.));
        f.box(wreck-r,water-10+j,2*r,1,1,j<2?white:j==7?amber:dark);
    }
    f.box(wreck-10,water-17,9,7,1,teal);
    for(int j=0;j<25;j++)f.box(wreck+8+j,water+1+j/4,2,1,1,mint);
    f.box(wreck-34,water+1,64,1,1,mint);
    f.box(wreck-19,water+4,22,1,.65,teal);

    for(int v:{Game::raft,Game::raft2,Game::trawler,Game::ferry}){
        if(!g.has(v))continue;
        auto deck=g.deck(v);
        int x=int(round(deck.x))-cam,y=int(round(deck.y)),r=deck.halfWidth;
        if(x+r<-40||x-r>680)continue;
        // Clip hulls and fittings to the waterline as vessels sink.
        auto paint=[&](int dx,int dy,int w,int h,lake::Color color){
            int top=y+dy;
            if(top<=water)f.box(x+dx,top,w,std::min(h,water+1-top),1,color);
        };
        if(Game::isRaft(v)){
            paint(-r+3,-2,2*r-6,8,black);
            paint(-r,0,2*r,4,amber);
            paint(-r+2,4,2*r-4,2,dark);
            for(int dx:{-21,-6,4,19})paint(dx,0,2,4,black);
            paint(-19,0,38,1,white);
            paint(-1,-5,2,5,amber);
        }else if(v==Game::trawler){
            if(g.boatSink()>=1)continue;
            int dir=g.boatDirection();
            auto boat=[&](int dx,int dy,int w,int h,lake::Color c){
                paint(dir>0?dx:-dx-w,dy,w,h,c);
            };
            for(int j=0;j<17;j++)
                boat(-r+j/3,j,2*r-j,1,j<2?white:j<9?dark:j<11?amber:black);
            boat(17,-15,19,15,teal);
            boat(15,-17,23,2,white);
            for(int k=0;k<3;k++)boat(19+k*5,-13,4,6,black);
            boat(22,-29,2,12,mint);
            boat(19,-30,8,1,white);
            boat(21,-33,3,2,fmod(g.time,1)<.4?amber:dark);
            boat(-30,-23,2,23,teal);
            for(int j=0;j<17;++j)boat(-30-j,-23+j/2,2,1,mint);
            boat(-46,-15,1,10,mint);
            boat(-47,-5,3,3,amber);
            if(y<water)engineFire(f,x,y,g.time-g.roundStart,std::max(0.,g.boatAge()-Game::abandonAt));
            if(g.boatAge()<Game::abandonAt)for(int j=0;j<8;j++)
                f.box(x-dir*(39+j*4+int(fmod(g.time*36,4))),water+1+j%3,5,1,.85-j*.09,mint);
        }else{
            if(g.sink()>=60)continue;
            for(int j=0;j<38;++j){
                int cut=std::max(0,j-21);
                paint(-r+cut,j,2*(r-cut),1,j<2?white:j<17?0x508f80:j<22?mint:black);
            }
            for(int j=-91;j<=89;j+=9){
                paint(j,5,7,9,black);
                paint(j+1,6,5,6,(j+int(g.time*2))%5==0?dark:0xffd38d);
                paint(j+1,24,4,4,teal);
            }
            for(int sign:{-1,1}){
                paint(sign*92-5,-12,12,12,teal);
                paint(sign*92-7,-14,14,2,white);
                paint(sign*92-3,-10,8,5,black);
                paint(sign*92,-22,2,8,teal);
                paint(sign*92-1,-24,4,3,fmod(g.time,1)<.5?amber:white);
            }
            for(int j=-85;j<86;j+=17)
                f.box(x+j,water+2+int(sin(g.time*4+j)*2),13,1,.8,mint);
        }
        f.box(x-r+4,water+1,2*r-8,1,.66,teal);
    }
}

inline const char* localHint(const Game& g){
    if(g.tour.active&&!g.tour.impacted)return "TOUR FLIGHT   KEEP CLEAR";
    if(g.has(1)&&std::abs(g.x-g.wreckX)<105&&g.waiting(1,3))
        return "CAPSIZED SAILBOAT   CHECK BOTH SIDES";
    for(int v:{Game::raft,Game::raft2})if(std::abs(g.x-g.deck(v).x)<105&&g.waiting(v,v+2))
        return "DRIFTING RAFT   CENTER THE BASKET ON ONE PERSON";
    if(std::abs(g.x-g.deck(Game::trawler).x)<155){
        if(g.waiting(Game::trawler,Game::ferry))
            return g.boatAge()>=Game::abandonAt-4?"ABANDON SHIP   WATCH FOR THE SPLASH":
                "BOAT ON FIRE   MATCH SPEED OR WAIT FOR THE TURN";
        for(int i=Game::trawler;i<Game::ferry;++i)
            if(!g.resolved(i)&&g.tosses[i].jumping)
                return g.time<g.tosses[i].impact?"ABANDON SHIP   WATCH FOR THE SPLASH":"FISHING CREW IN THE WATER";
    }
    if(std::abs(g.x-g.deck(Game::ferry).x)<180&&g.waiting(Game::ferry,Game::raft2))
        return g.awash()?"FERRY PASSENGERS IN THE WATER":"SINKING FERRY   RETURN FOR EVERY PASSENGER";
    return "HOLD SPACE TO LOWER   RELEASE TO LIFT";
}

inline void panel(lake::Frame& f){
    f.box(0,0,640,360,.38,black);
    auto panel=f.canvas.region({96,48,448,236});
    panel.clear(amber8::Color{black});
    panel.outline(panel.bounds(),amber8::Color{teal},amber8::StrokeWidth{2});
    for(int y:{59,189})panel.rect({22,y,404,1},amber8::Color{dark});
}

#ifdef __APPLE__
constexpr const char* quitHint="CMD+Q QUIT";
constexpr bool quitModifier(amber8::Modifiers mods){return mods.meta;}
#else
constexpr const char* quitHint="CTRL+Q QUIT";
constexpr bool quitModifier(amber8::Modifiers mods){return mods.control;}
#endif
inline const char* displayHint(bool oldSchool){
    return oldSchool?"[O] OLD SCHOOL ON":"[O] OLD SCHOOL OFF";
}

inline void splash(lake::Frame& f,bool oldSchool){
    f.box(0,24,640,100,.86,black);
    f.box(46,32,548,2,1,teal);
    f.box(46,114,548,2,1,teal);
    f.text("SOUND RESCUE",323,57,7,1,true,dark);
    f.text("SOUND RESCUE",320,53,7,1,true,white);
    f.box(0,306,640,24,.88,black);
    f.text(std::string("TAB HIGH SCORES     ")+displayHint(oldSchool)+"     "+quitHint,320,315,1,1,true,mint);
}

inline void leaderboard(lake::Frame& f,const Game& g,const HighScores& scores){
    panel(f);
    f.text("HIGH SCORES",320,66,4,1,true);
    for(int i=0;i<int(scores.rows.size());++i){
        const auto& row=scores.rows[i];
        int y=118+i*23;
        auto ink=i==g.scoreRank?amber:mint;
        f.text(std::to_string(i+1),159,y,2,1,false,ink);
        f.text(row.points?row.name:"---",225,y,2,1,false,ink);
        std::string value=row.points?std::to_string(row.points):"---";
        f.rightText(value,479,y,2,ink);
        if(i==g.scoreRank)f.text(">",130,y,2,1,false,amber);
    }
    f.text(scores.saveFailed?"SAVE FAILED   SESSION ONLY      ESC BACK":
           g.stage==Stage::Over?"ENTER RETRY    M TITLE    ESC BACK":"TAB OR ESC BACK",320,254,1,1,true);
}

inline void completeShift(lake::Frame& f,const Game& g){
    panel(f);
    f.text("SORTIE COMPLETE",320,66,4,1,true);
    int sortieLost=g.roster()-g.levelSaved();
    f.text("SORTIE "+std::to_string(g.level)+"   RESCUED "+std::to_string(g.levelSaved())+
           "   LOST "+std::to_string(sortieLost),320,118,2,1,true);
    if(g.perfect()){
        int bonus=g.nightLevel()?Game::perfectBonus*5/4:Game::perfectBonus;
        f.text("PERFECT SORTIE   +"+std::to_string(bonus)+" BONUS",320,142,2,1,true,amber);
    }
    f.text("SCORE "+std::to_string(g.score),320,166,3,1,true);
    if(g.lost)f.text("1 LOSS FORGIVEN    LOST "+std::to_string(g.lost-1)+"/3",320,196,1,1,true,amber);
    int next=g.level+1;
    const auto& upcoming=campaign[g.planFor(next)];
    const char* challenge=upcoming.briefing;
    f.text(std::string("NEXT SORTIE ")+(next<10?"0":"")+std::to_string(next)+
           (*challenge?std::string("   ")+challenge:""),320,218,1,1,true);
    f.text(std::string(skies[upcoming.light].name)+"   "+forecasts[upcoming.weather].label,320,245,1,1,true,amber);
    f.text("ENTER NEXT SORTIE    ESC END MISSION",320,264,1,1,true);
}

inline void endShift(lake::Frame& f,const Game& g,const HighScores& scores){
    panel(f);
    bool complete=g.missionComplete();
    f.text(complete?"MISSION COMPLETE":"MISSION OVER",320,66,4,1,true);
    std::string cause=complete?"SORTIES COMPLETED "+std::to_string(g.level):g.lost==Game::lossLimit?"3 SURVIVORS LOST":g.impact==Impact::Bird?"BIRD STRIKE":
        g.impact==Impact::Helicopter?"AIRCRAFT COLLISION":
        g.impact==Impact::Water?"WATER IMPACT":
        g.impact==Impact::Vessel?"VESSEL COLLISION":
        g.impact==Impact::Wall?"ROOFTOP COLLISION":"HARD LANDING";
    f.text(cause,320,125,2,1,true,amber);
    f.text("RESCUED "+std::to_string(g.saved)+"  LOST "+std::to_string(g.lost),320,151,2,1,true);
    f.text("SCORE "+std::to_string(g.score),320,177,3,1,true);
    if(g.entering(scores)){
        f.text("HIGH SCORE   "+g.initials+std::string(3-g.initials.size(),'-'),320,211,2,1,true,amber);
        f.text("TYPE INITIALS    BACKSPACE EDIT    ENTER SAVE    ESC SKIP",320,254,1,1,true);
        return;
    }
    f.text(complete?"CHOPPER BACK AT BASE":
           g.lost==Game::lossLimit?"GET THEM IN THE BASKET TO STOP THE TIMER":
           g.impact==Impact::Bird?"CHANGE ALTITUDE TO PASS THE FLOCK":
           g.impact==Impact::Landing?"TAP S AND LET THE CHOPPER SETTLE":
           g.impact==Impact::Wall?"RETRACT THE BASKET AND CENTER OVER H":
           "KEEP THE CHOPPER CLEAR AND LOWER THE BASKET",320,209,1,1,true);
    f.text("ENTER RETRY    M OR ESC TITLE    TAB SCORES",320,254,1,1,true);
}

inline void crashEffect(lake::Frame& f,const Game& g,int x,int y){
    double t=g.crashTime;
    bool wet=g.impact==Impact::Water;
    int dir=g.left?1:-1;
    auto puff=[&](double u,double v,int radius,double alpha,lake::Color color){
        f.canvas.circle({int(std::lround(u)),int(std::lround(v))},radius,
                        amber8::Color{color},amber8::Opacity{alpha});
    };
    // Expanding flash and separate smoke plumes, all on the crash clock.
    for(int i=0;i<12;++i){
        double age=t-.045*i;
        if(age<0||age>1.3)continue;
        double u=x+cos(2.4*i)*(9+age*19)+age*g.vx*.15;
        double v=y-10+sin(2.4*i)*9-age*(40+i*3);
        puff(u,v,6+int(age*10),.83*(1-age/1.3),wet?teal:0x263732);
        if(age<.38)puff(u,v,3+int(9*sin(age*8)),1-age/.38,wet?white:amber);
    }
    if(t<.25)puff(x,y-8,6+int(22*sin(t*12)),1-t*4,0xfffbd6);
    // Independent ballistic paths for the rotor and fragments.
    for(int i=0;i<24;++i){
        double dx=i==0?dir*62:130*cos(i*2.4);
        double dy=i==0?-164:-45-(i*53)%120;
        double u=x+(g.vx*.32+dx)*t;
        double v=y-15+dy*t+155*t*t;
        if(v>=water)continue;
        if(!i){
            for(int j=-23;j<=23;++j)
                f.box(u+j*cos(t*13),v+j*sin(t*13),2,2,1,std::abs(j)>18?white:teal);
            f.box(u-2,v-2,5,5,1,mint);
        }else f.box(u,v,2+i%4,2+i%3,1,i%3?mint:amber);
    }
    if(wet)splash(f,x,t);
    if(g.impact==Impact::Vessel||wet)
        for(int side:{-1,1})if(t>.18)splash(f,x+side*26,t-.18);
}

inline void feathers(lake::Frame& f,const Game& g,int cam){
    double t=g.crashTime;
    for(auto hit:g.birdHits){
        double x=hit.x-cam,y=hit.y;
        // A brief starburst at the bird, then slower fluttering feathers.
        for(int i=0;i<18;++i){
            double a=i*2.4;
            if(t<.18)for(int j=0;j<8;++j)
                f.box(x+(j+120*t)*cos(a),y+(j+120*t)*sin(a),2,2,1-t/.18,white);
            double travel=(1-exp(-4*t))*(32+i*3);
            double u=x+travel*cos(a)+sin(9*t+i)*t*9;
            double v=y+travel*sin(a)*.65+42*t*t;
            if(v>=water)continue;
            double tilt=a+2*sin(t*6+i);
            for(int j=-3;j<=3;++j)
                f.box(u+j*cos(tilt),v+j*sin(tilt),1,std::abs(j)<2?3:1,
                      1-lake::smooth((t-1)/.8),j<0?mint:white);
        }
    }
}

inline void drawBirds(lake::Frame& f,const Flock& flock,int cam){
    for(int i=0;i<flock.count;++i){
        if(flock.struck&(1u<<i))continue;
        auto bird=flock.position(i);
        int x=int(round(bird.x))-cam,y=int(round(bird.y));
        int span=flock.span(),dir=flock.dir;
        if(x+span<0||x-span>=lake::W)continue;
        double phase=flock.age*(flock.scatter?1.7:1.)+.19*i;
        double wing=effects::wingSlope(phase,false);
        // Bright leading edge and dark outline keep birds readable over trees.
        for(int side:{-1,1})for(int j=1;j<=span;++j){
            int v=y-effects::wingRise(j,span,wing);
            f.box(x+j*side,v-1,1,4,1,black);
            f.box(x+j*side,v,1,j<span*.75?2:1,1,j<span*.6?white:mint);
        }
        int neck=flock.count==1?3:6;
        f.box(x-3,y,7,3,1,black);
        f.box(x-3,y,7,2,1,white);
        for(int j=1;j<=neck;++j)f.box(x+dir*j,y-j/3,1,2,1,mint);
        f.box(x+dir*neck-1,y-neck/3-1,3,2,1,white);
        f.box(x+dir*(neck+2),y-neck/3,1,1,1,amber);
    }
}

// Compile readable artwork into Amber8's LSB-first color and opacity planes.
template<unsigned W,unsigned H>
constexpr auto artwork(const std::array<std::string_view,H>& rows,std::string_view shades){
    amber8::Sprite<W,H,3,true> image;
    for(unsigned y=0;y<H;++y){
        if(rows[y].size()>W)throw "Sprite row too wide";
        for(unsigned x=0;x<rows[y].size();++x){
            if(rows[y][x]==' ')continue;
            auto index=shades.find(rows[y][x]);
            if(index>=8)throw "Unknown sprite color";
            unsigned i=y*W+x;
            image.data[image.bytes+i/8]|=1u<<(i%8);
            for(unsigned bit=0;bit<3;++bit)if(index&(1u<<bit)){
                unsigned pos=i*3+bit;
                image.data[pos/8]|=1u<<(pos%8);
            }
        }
    }
    return image;
}

inline void drawTour(lake::Frame& f,const Game& g,int cam){
    const auto& t=g.tour;
    if(!t.active)return;
    int x=int(round(t.x))-cam;
    int y=int(round(t.y));
    if(t.approach>0&&!t.impacted){
        Flock gull;
        gull.count=1;
        gull.dir=-t.dir;
        gull.age=t.age;
        gull.lead=t.x+t.dir*120*(1-t.approach);
        gull.altitude=y-11;
        drawBirds(f,gull,cam);
    }
    if(t.impacted){
        y=std::min(water-3,y+int(330*std::min(t.fall,1.)*std::min(t.fall,1.)));
        for(int i=0;i<7;++i){
            double u=fmod(t.fall*2+i*.14,1.);
            f.box(x+sin(i+u*4)*6,y-35*u,5,5,.65*(1-u),i%2?amber:black);
        }
        if(y==water-3){
            f.box(x-17,y,34,4,1,black);
            f.box(x-12,y-2,19,4,1,amber);
            f.box(x+8,y-8,4,9,1,white);
            f.box(x-20,y+4,42,1,1,mint);
            return;
        }
    }
    // Side elevation facing left, origin at the transmission.
    auto p=[&](int u,int v,int w,int h,lake::Color c){
        f.box(x+(t.dir<0?u:-u-w+1),y+v,w,h,1,c);
    };
    constexpr unsigned lemon=0xffce21, sun=0xfff69d, gold=0xe98913, red=0xff4534,
        ice=0xc9ffff, rim=0x72d5ef, steel=0x678e9a, shade=0x071925;
    // Skids, struts and the open tail truss.
    p(-14,11,28,1,ice);p(-15,10,2,1,ice);p(-16,9,1,1,ice);
    p(-12,10,24,1,steel);
    for(int j=0;j<4;j++){
        p(-7-j/2,7+j,2,1,lemon);p(6+j/2,7+j,2,1,lemon);
    }
    for(int i=0;i<29;++i){
        int top=-4-i/14,base=4-i/3;
        int u=8+i;
        p(u,top,1,1,sun);
        p(u,base,1,1,gold);
        int phase=std::abs((i%10)-5);
        p(u,top+(base-top)*phase/5,1,1,lemon);
    }
    p(26,-7,7,1,red);p(27,-6,4,1,lemon);
    p(33,-10,2,6,red);p(34,-11,2,3,lemon);p(32,-4,2,3,gold);
    double spin=g.time*26;
    for(int i=-5;i<=5;++i)p(36+round(i*cos(spin)),-5+round(i*sin(spin)),1,1,std::abs(i)>=4?red:ice);
    p(35,-6,3,3,shade);p(36,-5,1,1,lemon);
    // Exposed engine, saddle tank and two-blade rotor.
    p(-1,-6,9,13,shade);p(7,-3,3,8,shade);
    for(int j=0;j<3;++j)p(3,1+j*2,5,1,steel);
    p(1,-7,7,1,sun);p(0,-6,9,5,lemon);p(1,-1,7,1,gold);
    p(0,-3,9,1,red);p(1,-6,5,1,sun);
    p(-1,-12,2,6,steel);p(0,-12,1,5,ice);
    p(-3,-12,7,1,gold);p(-2,-14,5,2,lemon);
    int r=8+int(20*std::abs(cos(g.time*31)));
    p(-r,-13,r*2+1,1,ice);
    p(-r,-13,3,1,red);p(r-2,-13,3,1,red);
    // Bubble canopy and three headsets.
    static constexpr auto canopy=artwork<17,12>({
        "      iiiiii     ",
        "    iiCCCCCCii   ",
        "   iCCcbbaaaaci  ",
        "  iCiibbaaaaaaci ",
        " iCibbaaaaaaaabc ",
        " iCbaaaaaaaaaabc ",
        "iCbaaaaaaaaaaaabc",
        "iCaaaaaaaaaaaaabc",
        "cbaaaaaaaaaaaaabc",
        "cbaaaaaaaaaaaaabc",
        " cbaaaaaaaaaaabc ",
        " caaaaaaaaaaaabc "},"iCcba");
    static constexpr amber8::Ramp colors{amber8::Color{ice},amber8::Color{rim},
        amber8::Color{0x3d9dc4},amber8::Color{0x186085},amber8::Color{0x0a334d}};
    amber8::SpriteStyle style;
    if(t.dir>=0)style.flip=amber8::Flip::Horizontal;
    canopy.draw(f.canvas,{t.dir<0?x-16:x,y-8},colors,style);
    p(-14,4,13,1,sun);p(-13,5,11,1,lemon);
    p(-12,6,10,1,red);p(-10,7,7,1,gold);
    for(int i=0;i<3;++i){
        int u=-12+4*i,v=i==1?-3:-2;
        p(u,v,3,4,shade);p(u,v,2,1,ice);p(u,v+1,2,2,0xffbc77);
        p(u+2,v+1,1,2,steel);p(u,v+4,3,2,i==0?ice:i==1?red:lemon);
    }
    p(-10,7,16,1,gold);
}

inline void searchlight(lake::Frame& f,const Game& g,int cam,double light){
    const Beam beam(g,cam);
    int drop=beam.floor-beam.top;
    if(drop<=0)return;
    for(int d=0;d<drop;++d){
        int center=beam.center(d),r=beam.radius(d);
        double a=light*(.21-.10*d/drop);
        for(int band=1;band<=4;++band){
            int half=r*band/4;
            f.box(center-half,beam.top+d,2*half+1,1,a*.43,0xccfff3);
        }
    }
    int center=beam.center(drop),r=beam.radius(drop);
    for(int j=-5;j<=5;++j){
        int half=int(r*sqrt(1-j*j/30.));
        int shimmer=beam.floor==water?int(3*sin(g.time*6+j*3)):0;
        f.box(center-half+shimmer,beam.floor+j,2*half+1,1,light*(.4-.045*std::abs(j)),mint);
    }
}

inline void weatherLayer(lake::Frame& f,const Game& g,int cam){
    auto air=g.forecast().air;
    if(air.sky==effects::Clear)return;
    // Veil shore and vessels before drawing flares, birds and the aircraft.
    if(air.sky==effects::Fog){
        for(int x=0;x<lake::W;x+=4){
            double distance=lake::smooth((std::abs(x+cam-g.x)-42)/240.);
            double u=(x+cam*.33)*.025+g.time*.24;
            int bank=198+int(12*sin(u)+9*sin(.41*u));
            for(int y=36;y<339;y+=4){
                double density=(.41+.29*distance)*lake::smooth((y-58)/106.)+
                               (.13+.13*distance)*lake::smooth((y-bank)/65.);
                f.box(x,y,4,4,density,0x9abdb7);
            }
        }
    }else if(air.count){
        f.box(0,37,lake::W,302,air.sky==effects::Storm?.48:.29,0x071926);
        if(air.sky==effects::Storm){
            double phase=fmod(g.time,31.)-1.5;
            if(phase>=0&&phase<.85)
                f.box(0,37,lake::W,302,.42*std::min(1.,phase*8)*(1-phase/.85),0xd8f7ff);
        }
    }
    effects::Layer layer;
    f.skyline.fill(174);
    f.rippleStart=water;
    layer.compose(f,air,g.time);
    if(air.wind){
        for(int i=0;i<55;++i){
            double t=fmod(g.time*.85+i*.381,1.);
            int x=(i*137-cam+width)%lake::W+int(air.wind*t*26);
            int y=water+4+(i*11)%23;
            f.box(x,y,4+int(9*t),1,.52*sin(t*3.14),white);
        }
    }
}

inline void draw(lake::Frame& f,const Game& g,const HighScores& scores,bool oldSchool=false,bool demo=false){
    f.canvas.invalidate();
    f.canvas.consumeRepaint();
    // Keep only the current panorama resident on the Pi.
    static int cached=-1;
    static amber8::Canvas background{0,0};
    int index=skyIndex(g);
    const auto& sky=skies[index];
    double light=sky.lights;
    if(cached!=index){
        background=panorama(sky);
        cached=index;
    }
    int cam=g.camera();
    for(int y=0;y<360;++y)
        std::copy_n(background.data()+coast::stride*y+cam/3,640,f.pixels+640*y);
    coast::activity(f,cam/3,g.time);
    vessels(f,g,cam);
    weatherLayer(f,g,cam);
    bool fog=g.forecast().air.sky==effects::Fog;
    for(const auto& flare:g.flares)distressFlare(f,flare,g.time,cam,fog?1.6:light);
    // Foreground buoys give a reading of speed even over open water.
    for(int i=170;i<width;i+=390){
        int y=332+int(2*sin(g.time*3+i));
        f.box(i-cam-5,y,11,3,1,teal);
        f.box(i-cam-1,y-7,3,7,1,black);
        f.box(i-cam-1,y-8,3,2,1,amber);
    }
    for(auto station:stations){
        int pad=station.x-cam;
        int wall=pad-(station.exitDir<0?115:85);
        if(wall+200<=0||wall>=lake::W)continue;
        f.box(wall,roof,200,144,1,0x051614);
        f.box(wall,roof,200,4,1,teal);
        f.box(pad-56,roof,112,2,1,white);
        for(int dx:{-57,55})f.box(pad+dx,roof-4,3,4,1,amber);
        if(light>0){
            for(int dx:{-56,-28,0,28,56}){
                glow(f,pad+dx,roof-2,12,mint,.52*light);
                f.box(pad+dx-2,roof-3,5,3,1,white);
            }
            glow(f,pad,roof+19,22,mint,.28*light);
        }
        f.text("H",pad,roof+10,3,1,true);
        f.text(station.name,pad,roof+35,1,1,true);
        for(int j=0;j<4;++j)for(int i=0;i<13;++i)
            f.box(wall+8+i*15,roof+48+j*22,9,12,1,(i+j*3)%5?dark:0xf2c47d);

        int door=station.door()-cam;
        f.box(door-13,roof-29,28,29,1,black);
        f.box(door-14,roof-30,30,2,1,teal);
        f.box(door-7,roof-16,15,16,1,mint);
        f.box(door-5,roof-14,11,14,1,g.unloading()?dark:black);
        f.box(door-1,roof-26,3,8,1,white);
        f.box(door-4,roof-24,9,3,1,white);
    }

    if(g.stage==Stage::Complete){completeShift(f,g);return;}
    if(g.showScores){leaderboard(f,g,scores);return;}
    if(light>0&&!g.landed&&g.stage==Stage::Play)searchlight(f,g,cam,light);
    drawTour(f,g,cam);
    for(const auto& flock:g.birds.flocks)drawBirds(f,flock,cam);
    if(g.stage==Stage::Crash||g.stage==Stage::Over){
        swimmers(f,g,cam);
        if(g.stage==Stage::Crash){
            crashEffect(f,g,int(round(g.x))-cam,int(round(g.y)));
            if(g.impact==Impact::Bird)feathers(f,g,cam);
        }
        else endShift(f,g,scores);
        return;
    }
    double pitch=g.pitch();
    int cx=int(std::round(g.x))-cam,cy=int(std::round(g.y));
    auto aircraft=[&](int x,int y,int w,int h,lake::Color color){
        auto edge=[](int n){return (5*n+2)/4;};
        int dx=g.left?edge(x)-25:25-edge(x+w);
        // A horizontal run only needs a new rectangle where the pitch steps.
        int end=dx+edge(x+w)-edge(x);
        while(dx<end){
            int rise=int(round(dx*pitch)),next=dx+1;
            while(next<end&&int(round(next*pitch))==rise)++next;
            f.canvas.rect({cx+dx,cy-25+edge(y)+rise,next-dx,edge(y+h)-edge(y)},amber8::Color{color});
            dx=next;
        }
    };
    // The moving aircraft needs fractional scaling and per-column pitch.
    auto airframe=[&](int x,int y,std::initializer_list<std::string_view> rows){
        constexpr lake::Color palette[]={black,dark,teal,mint,white};
        for(auto row:rows){
            for(int i=0;i<int(row.size());){
                int end=i+1;
                while(end<int(row.size())&&row[end]==row[i])++end;
                if(row[i]!=' ')aircraft(x+i,y,end-i,1,palette[row[i]-'0']);
                i=end;
            }
            ++y;
        }
    };
    swimmers(f,g,cam);
    if(g.length>0){
        int bx=int(std::round(g.basketX()))-cam,by=int(std::round(g.basketY()));
        int n=int(ceil(g.length));
        for(int border:{1,0})for(int i=0;i<=n;++i)
            f.box(cx+(bx-cx)*i/n-border,cy+(by-cy)*i/n-border,
                  1+2*border,1+2*border,1,border?black:white);
    }
    int radius=5+int(17*std::abs(cos(g.time*27)));
    aircraft(22-radius,3,2*radius+1,1,white);
    aircraft(20,2,5,3,teal);
    aircraft(22,4,1,4,mint);
    if(fmod(g.time,1.)<.35)aircraft(21,0,2,2,amber);
    airframe(44,2,{
        "       44444",
        "      33332",
        "     33332",
        "     22221",
        "    22221",
        "   344443",
        "  43002003",
        " 3202020203",
        " 3200222003",
        " 3244244223",
        " 3200222003",
        "  30202023",
        "   300203",
        "    3333"});
    airframe(0,6,{
        "                  34444444",
        "                33221111223",
        "             3444443333333333",
        "          344444444444444444444444444444444443",
        "         3400000300002000033344443333333333332",
        "       344000020300202002033444433222222222222",
        "      3430000200300002000334444222111111111111",
        "    34330000200032222222234444221100000000000",
        "   3433000020000322222223444422110",
        "  3444444444444432222223444422110",
        "  322222222222222222223444422110",
        "   3111111111111111113444422110",
        "     222222222222222344442110",
        "        1111111111111111110",
        "           00000003444300",
        "                   232"});
    // Spin the enclosed tail fan.
    for(int i=-3;i<=3;++i)aircraft(49+int(round(i*cos(g.time*24))),
                                  12+int(round(i*sin(g.time*24))),1,1,white);
    if(light>0){
        int side=g.left?1:-1;
        auto beacon=[&](int offset,int height,lake::Color color){
            int x=cx+side*offset,y=cy+height+int(round(side*offset*pitch));
            glow(f,x,y,9,color,.7*light);
            f.box(x-1,y-1,3,3,1,color);
        };
        if(fmod(g.time,1.2)<.28)beacon(39,-21,0xff4638);
        if(fmod(g.time+.6,1.2)<.28)beacon(-18,-5,0x52ff96);
        if(!g.landed)beacon(0,1,white);
    }
    double boarding=g.time-g.boardedAt;
    if(g.unloading()||(g.hook>=0&&g.length<18)||boarding<.42){
        f.box(cx-4,cy-14,9,15,1,black);
        f.box(cx-4,cy-14,9,1,1,mint);
        if(boarding<.42){
            int rise=int(round(6*lake::smooth(boarding/.32)));
            Survivor{f,cx,cy-7-rise}.body();
            int shutter=int(round(14*lake::smooth((boarding-.22)/.2)));
            f.box(cx-4,cy-14,9,shutter,1,teal);
        }
    }
    // Draw the rider over the open cabin for the last few pixels of travel.
    if(g.length>0){
        int bx=int(std::round(g.basketX()))-cam,by=int(std::round(g.basketY()));
        f.box(bx-4,by-3,8,6,1,black);
        static constexpr auto basket=artwork<8,4>({"WWWWWWWW","M      M"," M    M","  WWWW"},"MW");
        static constexpr auto handle=artwork<8,2>({"   WW","  M  M"},"MW");
        static constexpr amber8::Ramp colors{amber8::Color{mint},amber8::Color{white}};
        if(g.hook>=0)passenger(f,g,bx,by,cam);
        else handle.draw(f.canvas,{bx-4,by-3},colors,{});
        basket.draw(f.canvas,{bx-4,by-1},colors,{});
    }
    for(double pos:g.runners)if(pos)runner(f,int(round(pos))-cam,pos-g.x);
    if(g.stage==Stage::Title){splash(f,oldSchool);return;}
    f.box(0,0,640,37,.82,black);
    f.text("RESCUED "+std::to_string(g.saved),14,12,2);
    if(g.weatherPreview>=0||g.forecast().air.sky!=effects::Clear){
        std::string label;
        if(demo)label=std::string(sky.name)+"   ";
        else if(g.weatherPreview>=0)label="TEST   ";
        label+=g.forecast().label;
        int width=amber8::font::width(label)+15;
        f.box(632-width,54,width,14,.75,black);
        f.rightText(label,624,57,1,white);
    }
    if(demo)f.text(g.boost?(g.a?"DEMO  << BOOST":"DEMO  BOOST >>"):"DEMO",320,12,2,1,true,amber);
    else if(g.skyPreview)f.text(std::string("TEST ")+sky.name,320,12,2,1,true,amber);
    else f.text(g.landed?(g.mode==Mode::Arcade?sky.name:"SOUND RESCUE"):coast::location(g.x),320,12,2,1,true);
    f.text("ABOARD "+std::to_string(g.aboard)+"/6",502,12,2);
    auto base=nearest(g.x);
    if(g.mode==Mode::Arcade){
        if(g.forecast().air.sky==effects::Storm)f.box(0,37,640,15,.5,black);
        int remaining=g.remaining();
        f.text("SORTIE "+std::to_string(g.level)+"   LOST "+std::to_string(g.lost)+"/3   LEFT "+
               std::to_string(remaining),14,42,1,1,false,amber);
        f.text("SCORE "+std::to_string(g.score),14,56,2,1,false,mint);
        if(g.scouting())f.text("SCOUTING",14,77,1,1,false,mint);
        if(g.nightLevel())f.text("25% NIGHT BONUS",14,g.scouting()?89:77,1,1,false,amber);
        if(g.tour.impacted&&g.tour.fall<4){
            f.box(219,74,202,15,.84,black);
            f.text("TOUR DOWN   THREE MORE TO RESCUE",320,78,1,1,true,amber);
        }else if(g.time-g.awardAt<1.8){
            f.text(std::to_string(g.lastAward)+" PTS",320,80,2,1,true,amber);
            if(g.groupBonus)f.text(g.nightLevel()?"INCLUDES GROUP AND NIGHT BONUSES":"INCLUDES 250 GROUP BONUS",320,101,1,1,true,amber);
        }
        int right=626;
        for(int first=0;first<int(g.sites.size());first=g.incidentEnd(first)){
            int soonest=-1;
            for(int i=first;i<g.incidentEnd(first);++i)
                if(g.ticking(i)&&(soonest<0||g.survival[i].remaining<g.survival[soonest].remaining))soonest=i;
            if(soonest<0)continue;
            double left=g.survival[soonest].remaining;
            std::string label=first==Game::tourists?"TOUR":Game::isRaft(first)?"RAFT":first==Game::trawler?"BOAT":
                              first==Game::ferry?"FERRY":first==1&&g.has(1)?"WRECK":"SWIM";
            label+=" "+std::to_string(int(ceil(left)))+"S";
            right-=amber8::font::width(label)+1;
            f.text(label,right,42,1,1,false,left<=30?amber:mint);
            right-=14;
        }
        if(!g.landed&&std::abs(g.x-base.x)<165){
            bool aligned=std::abs(g.x-base.x)<=40&&!g.length;
            bool gentle=g.vy<=Game::landingSpeed&&std::abs(g.vx)<35;
            f.text(!aligned?"ALIGN OVER H":gentle?"SPEED OK":"SLOW DOWN",320,59,2,1,true,
                   aligned&&gentle?mint:amber);
        }
    }
    std::string guide=std::string(g.aboard==capacity?"FULL   ":"")+base.name+
        (g.x<base.x?" TO THE EAST   D":" TO THE WEST   A");
    const char* hint=g.unloading()?"DISEMBARKING   WAIT FOR ALL PASSENGERS TO REACH SAFETY":
        g.landed?"W LIFT OFF   WASD FLY   SHIFT BOOST   HOLD SPACE TO LOWER   ESC PAUSE":
        g.strain>0?"LOSING GRIP   RELEASE SHIFT":
        g.hook>=0&&g.braced()?"STEADY   BOOST SAFE IN THIS DIRECTION":
        g.hook>=0?"RELEASE SPACE TO LIFT   FLY STEADY BEFORE BOOST":
        g.time-g.thrownAt<1.8?"OVERBOARD   WATCH FOR THE SPLASH":
        g.lower&&g.length>=90&&g.y<g.basketFloor()-103?"TOO HIGH   DESCEND WITH S":
        std::abs(g.x-base.x)<150?"RETRACT BASKET   TAP S TO LAND ON H":
        g.aboard==capacity?guide.c_str():
        localHint(g);
    f.box(0,339,640,21,.88,black);
    f.text(hint,320,346,1,1,true);
    if(g.aboard&&!g.landed&&std::abs(g.x-base.x)>=150&&g.aboard<capacity)
        f.text(guide,320,g.mode==Mode::Arcade?58:42,1,1,true);
    if(g.paused&&g.tour.active&&!g.tour.impacted){
        // Leave both aircraft visible while inspecting the encounter.
        f.box(0,339,640,21,1,black);
        f.text(std::string("PAUSED    ENTER OR ESC RESUME   M TITLE    ")+displayHint(oldSchool),320,346,1,1,true,amber);
    }else if(g.paused){
        f.box(124,126,392,90,.97,black);
        f.text("PAUSED",320,144,3,1,true);
        f.text("ENTER OR ESC RESUME   M TITLE",320,178,1,1,true);
        f.text(displayHint(oldSchool),320,196,1,1,true,amber);
    }
}
} // namespace rescue
