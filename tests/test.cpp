#include "controller.hpp"
#include <cassert>
#include <iostream>
using namespace rescue;
namespace fs=std::filesystem;

void regression(){
    UI ui;
    auto& g=ui.game;
    auto fly=[&](int k,int frames){
        if(k)ui.press(k);
        for(int i=0;i<frames;++i)g.advance(1./60);
        g.key(k,false);
    };
    auto shot=[&](std::string name){
        lake::Frame frame;
        draw(frame,g,ui.scores);
        std::ofstream out("build/rescue-"+name+".ppm",std::ios::binary);
        out<<"P6\n640 360\n255\n";
        for(int i=0;i<lake::W*lake::H;++i)for(int shift:{16,8,0})out.put(char(frame.pixels[i]>>shift));
        assert(out.good());
    };
    assert(g.stage==rescue::Stage::Select);
    shot("modes");
    ui.press(Enter);
    assert(g.mode==rescue::Mode::Free&&g.stage==rescue::Stage::Play);
    shot("base");
    fly(Up,12);
    assert(g.landed);
    fly('W',24);
    fly('A',84);
    fly(0,60);
    assert(!g.landed&&g.left&&std::abs(g.x-g.sites[0])<3);
    fly('S',28);
    fly(0,60);
    fly(' ',78);
    assert(g.hook==0&&g.aboard==0);
    assert(g.grabbedAt>0&&g.grabbedAt<=g.time);
    shot("lift");
    fly(0,30);
    assert(g.hook==0&&g.length>0&&g.aboard==0);
    shot("ride");
    double liftTime=g.time;
    ui.press(Escape);
    fly(0,30);
    assert(g.time==liftTime&&g.hook==0);
    ui.press(Enter);
    fly(0,42);
    assert(g.boardedAt>liftTime&&g.boardedAt<=g.time);
    shot("boarding");
    assert(g.aboard==1&&g.hook<0&&g.rescued[0]);
    fly('W',30);
    fly('D',84);
    fly(0,60);
    assert(!g.left&&std::abs(g.x-rescue::home)<3);
    fly('S',60);
    assert(g.unloading()&&g.saved==0);
    fly('W',24);
    assert(g.landed&&g.aboard==0&&g.saved==0);
    fly(0,90);
    assert(g.landed&&!g.unloading()&&g.saved==1);
    fly('W',25);
    g.key(' ',true);
    fly(0,90);
    fly('A',12);
    assert(g.angle>0&&g.basketX()>g.x);
    ui.press(Escape);
    double x=g.x;
    fly('D',90);
    assert(g.paused&&!g.lower&&g.x==x);
    ui.press(Enter);
    g.boost=true;
    fly('A',1800);
    assert(g.camera()==0&&g.x==46);
    shot("west");
    fly('D',1800);
    assert(g.camera()==rescue::width-lake::W);
    shot("east");
    fly(0,3700);
    assert(g.paused);
    ui.press(Escape);
    assert(ui.quit);

    rescue::Game full;
    full.landed=false;
    full.y=230;
    full.lower=true;
    for(int n=0;n<rescue::capacity;n++){
        full.x=full.sites[n];
        full.lower=true;
        for(int i=0;i<100;++i)full.advance(.02);
        assert(full.hook==n);
        full.lower=false;
        for(int i=0;i<60;++i)full.advance(.02);
        assert(full.aboard==n+1);
    }
    full.x=full.sites[6];
    full.lower=true;
    for(int i=0;i<100;++i)full.advance(.02);
    assert(!full.length&&full.hook<0&&full.aboard==6);
    ui.quit=false;
    g=full;
    g.lower=false;
    g.x=rescue::home;
    g.y=rescue::roof-2;
    g.rescued.fill(true);
    fly('S',1);
    fly('W',75);
    assert(g.unloading()&&g.aboard==2&&g.saved==0);
    shot("unloading");
    ui.press(Escape);
    auto positions=g.runners;
    fly(0,60);
    assert(g.runners==positions);
    ui.press(Enter);
    fly('W',60);
    assert(g.landed&&g.aboard==0&&g.saved>0&&g.saved<6&&g.rescued[0]);
    fly('W',80);
    assert(!g.landed&&g.saved==6&&!g.rescued[0]);
    g.boost=true;
    fly('A',90);
    assert(g.vx<-270&&g.pitch()<-.12);
    g.key('A',true);
    shot("boost");
    g.boost=false;
    fly('A',60);
    assert(std::abs(g.vx+rescue::cruise)<1&&std::abs(g.pitch())<.1);
    g.boost=true;
    fly('D',75);
    assert(g.vx>270&&g.pitch()>.12);
    fly(0,90);
    assert(std::abs(g.pitch())<.001);

    // Take the same pickup through a safe departure, a tap, and a full boost.
    g=rescue::Game{};
    g.x=g.sites[3];
    g.y=220;
    g.landed=false;
    fly(' ',100);
    assert(g.hook==3);
    auto pickup=g;
    for(int dir:{-1,1}){
        int forward=dir<0?'A':'D',reverse=dir<0?'D':'A';
        g=pickup;
        g.lower=true; // Keep the rider on the line through the whole maneuver.
        fly(forward,60);
        assert(g.braced()&&g.hook==3);
        g.boost=true;
        fly(forward,75);
        assert(g.hook==3&&g.vx*dir>270);
        g.boost=false;
        fly(forward,45);
        fly(reverse,1);
        assert(g.hook<0&&g.tosses[3].vx*dir>0&&!g.braced());

        g=pickup;
        fly(forward,6);
        assert(g.vx*dir>20&&g.vx*dir<100);
        fly(reverse,1);
        assert(g.hook<0&&g.tosses[3].vx*dir>0);

        g=pickup;
        g.lower=true;
        fly(forward,65);
        fly(0,35);
        assert(!g.braced());
        fly(reverse,45);
        assert(g.hook==3);
    }
    g=pickup;
    fly('A',80);
    assert(g.aboard==1&&g.rescued[3]);
    g=pickup;
    g.boost=true;
    fly('A',15);
    g.boost=false;
    fly('A',65);
    assert(g.aboard==1&&g.rescued[3]);
    g=pickup;
    g.boost=true;
    fly('A',40);
    assert(g.hook<0&&g.aboard==0&&g.saved==0&&!g.rescued[3]);
    const auto& arc=g.tosses[3];
    assert(g.time<arc.impact&&g.sites[3]<pickup.sites[3]);
    assert(std::abs(arc.vertical(arc.impact-arc.start)-rescue::water)<.01);
    shot("tumble");
    ui.press(Escape);
    double frozen=g.time;
    fly(0,60);
    assert(g.time==frozen);
    ui.press(Enter);
    // Hover with the basket at the splash site. No pickup until resurfacing.
    g.x=g.sites[3];
    g.vx=g.angle=g.omega=0;
    g.lower=true;
    while(g.time<arc.impact+.2)g.advance(.01);
    shot("splash");
    while(g.time<arc.impact+.98)g.advance(.01);
    assert(g.hook<0&&!arc.available(g.time));
    g.advance(.04);
    assert(g.hook==3&&g.aboard==0);
    g.lower=false;
    fly(0,75);
    assert(g.rescued[3]&&g.aboard==1&&g.saved==0);
    g.boost=true;
    fly('D',90);
    assert(g.aboard==1);
    for(int side:{-1,1}){
        rescue::Toss edge;
        int destination=edge.launch(0,side<0?50:rescue::home-120,110,side*330);
        assert(destination>=rescue::westPad+125&&destination<=rescue::home-125);
    }
    using rescue::Game;
    // A fixed hover can intercept the raft, but the basket must be centered.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.x=g.targetX(Game::raft)+17;
    double origin=g.targetX(Game::raft);
    fly(' ',90);
    assert(g.targetX(Game::raft)>origin+10&&g.hook==Game::raft);
    shot("raft");
    g.throwRider(-160);
    assert(g.survival[Game::raft].remaining<0);
    int splashSite=g.sites[Game::raft];
    fly(0,150);
    assert(g.vessel(Game::raft)<0&&g.targetX(Game::raft)==splashSite);
    g.x=splashSite;
    fly(' ',100);
    assert(g.hook==Game::raft);

    // The same contact fails from a hover and succeeds at deck speed.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.x=g.targetX(Game::trawler);
    g.length=70;
    g.lower=true;
    g.advance(.01);
    assert(g.hook<0);
    g.vx=g.deck(Game::trawler).vx;
    g.advance(.01);
    assert(g.hook==Game::trawler);
    shot("trawler");

    // A thrown swimmer is reachable at water level in front of the hull.
    g=Game{};
    g.landed=false;
    g.y=220;
    g.sites[3]=g.x=g.deck(Game::ferry).x;
    g.tosses[3].impact=0;
    fly(' ',90);
    assert(g.hook==3);

    // Only the first visible pixel starts the timer. It runs offscreen
    // and freezes on pause. A rider already aboard stays there.
    g=Game{};
    g.landed=false;
    auto ship=g.deck(Game::ferry);
    g.x=ship.x+ship.halfWidth+lake::W/2;
    fly(0,120);
    assert(g.ferrySeen<0&&g.sink()==0);
    g.x-=1;
    fly(0,1);
    assert(g.ferrySeen>0);
    g.x=g.targetX(Game::ferry);
    g.y=220;
    fly(' ',100);
    fly(0,72);
    assert(g.aboard==1&&g.rescued[Game::ferry]);
    g.x=rescue::home;
    double frozenDepth=g.sink();
    ui.press(Escape);
    fly(0,120);
    assert(g.sink()==frozenDepth);
    ui.press(Enter);
    fly(0,2400);
    assert(!g.awash()&&g.sink()>33);
    double passengerX=g.targetX(Game::ferry+1);
    fly(0,180);
    assert(g.awash()&&g.vessel(Game::ferry+1)<0);
    assert(g.targetX(Game::ferry+1)==passengerX&&g.surface(Game::ferry+1)==rescue::water);
    g.x=passengerX;
    fly(0,900);
    assert(g.sink()==60&&g.aboard==1&&g.waiting(Game::ferry,int(g.sites.size()))==7);
    shot("afloat");
    fly(' ',100);
    assert(g.hook==Game::ferry+1);
    fly(0,72);
    assert(g.aboard==2);

    // Eagle Harbor is open water, including at the former rooftop.
    g=Game{};
    g.landed=false;
    g.x=3420;
    g.y=rescue::roof-2;
    g.aboard=1;
    fly('S',60);
    assert(!g.landed&&g.y>rescue::roof&&g.aboard==1);
    assert(rescue::nearest(g.x).x==rescue::westPad);
    assert(rescue::nearest(rescue::width/2+1).x==rescue::home);
    assert(rescue::stations[0].exitDir==-1&&rescue::stations[1].exitDir==1);
    for(auto station:rescue::stations){
        g=Game{};
        g.landed=false;
        g.x=station.x-station.exitDir*150;
        g.y=260;
        g.aboard=1;
        int toward=station.exitDir>0?'D':'A';
        fly(toward,40);
        assert(g.x==station.approach());
        fly('W',45);
        fly(toward,41);
        fly(0,48);
        fly('S',30);
        assert(g.unloading()&&g.landed);
        fly(0,35);
        assert(g.saved==0&&g.runners[0]>0);
        assert((g.runners[0]-g.x)*station.exitDir>0);
        assert((station.door()-g.runners[0])*station.exitDir>0);
        fly(0,95);
        assert(g.saved==1&&!g.unloading());
        fly('W',30);
        assert(!g.landed&&g.y<rescue::roof);
    }

    // Rescue everyone and deliver in four trips, leaving two ferry
    // passengers waiting on the lower deck after the first trip.
    g=Game{};
    auto lift=[&](int i,double x){
        g.landed=false;
        g.y=220;
        g.x=x;
        fly(' ',100);
        assert(g.hook==i);
        fly(0,72);
        assert(g.rescued[i]);
    };
    auto deliver=[&](int station){
        g.x=rescue::stations[station].x;
        g.y=rescue::roof-2;
        fly('S',1);
        assert(g.unloading());
        fly(0,240);
        assert(g.landed&&!g.unloading());
    };
    shot("harbor");
    for(int i=Game::ferry;i<Game::ferry+6;++i)lift(i,g.targetX(i));
    assert(g.aboard==6&&g.sink()>12&&g.sink()<15);
    shot("ferry");
    deliver(1);
    assert(g.saved==6&&g.waiting(Game::ferry,int(g.sites.size()))==2);
    for(int i=Game::ferry+6;i<Game::raft2;++i)lift(i,g.targetX(i));
    for(int i=0;i<4;++i)lift(i,g.targetX(i));
    deliver(0);
    assert(g.saved==12&&g.sink()>0&&g.sink()<36);
    for(int i=4;i<10;++i)lift(i,g.targetX(i));
    deliver(1);
    assert(g.saved==18);
    for(int i=10;i<Game::raft;++i)lift(i,g.targetX(i));
    for(int i=Game::raft;i<Game::ferry;++i){
        // Intercept at a turning point where the boat slows down.
        double frequency=i<Game::trawler?.24:.32;
        double turn=1.57079632679/frequency;
        while(turn<g.time+1.25)turn+=3.14159265359/frequency;
        while(g.time<turn-1.25)g.advance(.02);
        auto future=g;
        future.time=turn;
        lift(i,future.targetX(i));
    }
    deliver(0);
    assert(g.saved==24&&g.sink()==0&&g.ferrySeen<0&&g.sites==Game::initial);
    assert(g.waiting(0,int(g.sites.size()))==24);
    using rescue::Stage;
    using rescue::Mode;
    using rescue::Impact;
    ui.press(Escape);
    ui.press('M');
    assert(g.stage==Stage::Select);
    ui.press('S');
    assert(g.mode==Mode::Arcade);
    ui.press('1');
    assert(g.mode==Mode::Free);
    ui.press('2');
    ui.press(Enter);
    assert(g.mode==Mode::Arcade&&g.saved==0&&g.landed);
    fly('W',30);
    fly('A',84);
    fly(0,60);
    fly('S',90);
    assert(g.impact==Impact::Water&&g.stage==Stage::Crash);
    shot("water");
    fly('W',120);
    assert(g.stage==Stage::Over&&!g.active());
    assert(!g.missionComplete());
    shot("over");
    ui.press(Enter);
    assert(g.active()&&g.mode==Mode::Arcade&&g.landed&&g.time==0);
    fly('W',30);
    fly('S',45);
    assert(g.impact==Impact::Landing);
    fly(0,120);
    ui.press('M');
    assert(g.stage==Stage::Select&&g.mode==Mode::Arcade);
    ui.press(Escape);
    assert(ui.quit);
    ui.quit=false;

    auto approach=[&](double x,double y){
        g.start(Mode::Arcade);
        g.level=17; g.plan=16; g.weatherPreview=0;
        g.landed=false;
        g.x=x;
        g.y=y;
    };
    for(auto station:rescue::stations){
        approach(station.x,209);
        g.aboard=1;
        fly('S',6);
        fly(0,18);
        assert(g.landed&&g.unloading());
        fly(0,120);
        assert(g.saved==1);
        fly('W',20);
        assert(!g.landed&&g.active());
        approach(station.approach()-station.exitDir*12,254);
        fly(station.exitDir<0?'A':'D',32);
        assert(g.impact==Impact::Wall);
        approach(station.x,213);
        g.vx=95;
        g.vy=65;
        fly(0,3);
        assert(g.impact==Impact::Landing);
    }
    for(int v:{Game::raft,Game::trawler,Game::ferry}){
        g.start(Mode::Arcade);
        g.level=17; g.plan=16; g.weatherPreview=0;
        auto boat=g.deck(v);
        approach(boat.x,boat.y-8);
        fly('S',12);
        assert(g.impact==Impact::Vessel);
    }
    approach(Game::wreck,293);
    fly('S',12);
    assert(g.impact==Impact::Vessel);
    // Cross the background roadway westbound, land, then fly east
    // through the truss. Keep bird traffic out of this flight.
    approach(1760,180);
    g.birds.cooldown=1000;
    g.aboard=1;
    g.rescued[0]=true;
    fly('A',600);
    fly(0,60);
    assert(g.impact==Impact::None&&std::abs(g.x-rescue::westPad)<2);
    fly('S',19);
    fly(0,150);
    assert(g.landed&&g.saved==1&&!g.unloading());
    fly('W',31);
    fly('D',600);
    assert(g.x>1600&&g.active()&&g.impact==Impact::None);
    // An arcade pickup below the bridge must remain possible.
    approach(630,225);
    fly(' ',90);
    assert(g.hook==11&&g.impact==Impact::None);
    fly(0,75);
    assert(g.aboard==1);
    // A fully submerged ferry has no residual collision surface.
    approach(g.deck(Game::ferry).x,284);
    g.ferrySeen=0;
    g.time=65;
    fly(0,1);
    assert(g.impact==Impact::None);
    g.start(Mode::Free);
    g.landed=false;
    g.x=900;
    fly('S',90);
    assert(g.impact==Impact::None&&g.active());
    // Force both species from both edges. Even the tips of the nearest
    // wings must be outside the viewport when the formation is created.
    for(int dir:{-1,1})for(bool geese:{false,true}){
        rescue::Flock flock;
        flock.spawn(2000,dir,geese);
        assert(flock.count==(geese?5:1));
        lake::Frame empty;
        auto untouched=std::vector<uint32_t>(empty.pixels,empty.pixels+lake::W*lake::H);
        rescue::drawBirds(empty,flock,2000);
        assert(std::equal(untouched.begin(),untouched.end(),empty.pixels));
        for(int i=0;i<flock.count;++i){
            double x=flock.position(i).x-2000;
            assert(dir>0?x+flock.span()<0:x-flock.span()>=lake::W);
        }
        bool entered=false;
        for(int tick=0;tick<7000&&flock.count;++tick){
            auto before=flock;
            flock.advance(.02);
            for(int i=0;i<before.count;++i){
                double x=before.position(i).x-2000;
                if(x+before.span()>=0&&x-before.span()<lake::W){
                    assert(flock.count==before.count);
                    entered=true;
                }
            }
        }
        assert(entered&&!flock.count);
        assert(dir>0?flock.lead>rescue::width:flock.lead<0);
    }
    for(int pos:{90,4500,rescue::home})for(int dir:{-1,1}){
        approach(pos,102);
        g.birds.cooldown=0;
        g.vx=dir*rescue::fast;
        g.boost=true;
        g.key(dir>0?'D':'A',true);
        g.advance(.1);
        assert(g.birds.flocks[0].count);
        for(int i=0;i<g.birds.flocks[0].count;++i){
            double x=g.birds.flocks[0].position(i).x-g.camera();
            assert(x+g.birds.flocks[0].span()<0||x-g.birds.flocks[0].span()>=lake::W);
        }
    }
    // Pass the same formation, leave it well behind, then turn and catch it.
    for(int dir:{-1,1}){
        g.start(Mode::Free);
        g.landed=false;
        g.x=4200;
        g.boost=true;
        auto& flock=g.birds.flocks[0];
        flock.spawn(g.camera(),dir,true);
        double start=flock.lead;
        g.y=flock.altitude+10;
        fly(dir>0?'A':'D',210);
        assert(flock.count==5&&flock.scatter>0);
        assert(dir*(flock.lead-g.x)>600);
        fly(dir>0?'D':'A',230);
        assert(flock.count==5&&std::abs(flock.lead-g.x)<180);
        assert(std::abs(flock.lead-start-dir*62*g.time)<.01);
        assert(g.birds.flocks[1].count>0);
    }
    for(auto mode:{Mode::Free,Mode::Arcade}){
        g.start(mode);
        g.x=4500;
        g.landed=false;
        g.birds.flocks[0].spawn(g.camera(),1,true);
        g.y=g.birds.flocks[0].altitude+10;
        fly(0,240);
        shot(mode==Mode::Free?"flock-free":"flock-arcade");
        auto before=g.birds.flocks[0].position(0);
        g.pause();
        fly(0,60);
        assert(g.birds.flocks[0].position(0).x==before.x&&g.birds.flocks[0].position(0).y==before.y);
        ui.press(Enter);
        fly(0,135);
        if(mode==Mode::Arcade){
            assert(g.impact==Impact::Bird&&g.birdHits.size()==1);
            auto& flock=g.birds.flocks[0];
            assert(flock.struck==1);
            auto survivor=flock.position(1);
            fly(0,15);
            assert(flock.position(1).x>survivor.x);
            assert(flock.struck==1);
            shot("feathers");
            fly(0,120);
            shot("bird-strike");
        }else assert(g.birds.flocks[0].scatter>0&&g.impact==Impact::None);
    }
    approach(4500,110);
    g.birds.flocks[0].spawn(g.camera(),-1,false);
    g.length=90;
    g.lower=true;
    g.birds.flocks[0].altitude=187;
    fly(0,360);
    assert(g.impact==Impact::None);

    // A real pickup locks the displayed seconds, but pays only at the door.
    approach(Game::initial[0],230);
    fly(' ',72);
    assert(g.hook==0);
    int seconds=int(std::ceil(g.survival[0].remaining));
    fly(0,75);
    assert(g.aboard==1&&g.score==0);
    g.landed=true;
    g.x=rescue::home;
    fly(0,45);
    assert(g.score==0&&g.unloading());
    fly(0,50);
    assert(g.score==100+seconds&&g.saved==1);
    shot("points");

    // The ferry bonus waits for the last runner, even across flights.
    g.start(Mode::Arcade);
    g.level=17; g.plan=16;
    for(int i=Game::ferry;i<24;++i){
        g.survival[i].remaining=12.2;
        g.passengers[g.aboard++]=i;
        g.rescued[i]=true;
        if(g.aboard==6)fly(0,240);
    }
    assert(g.score==6*113&&!g.groupBonus);
    fly(0,92);
    assert(g.score==7*113&&!g.groupBonus);
    fly(0,25);
    assert(g.score==8*113+250&&g.groupBonus);
    shot("group");
    g.crash(Impact::Water);
    fly(0,120);
    assert(g.entering(ui.scores));
    auto path=fs::path("build/rescue-test-scores");
    ui.scores.file=path;
    for(char c:std::string("MAX"))ui.press(c);
    ui.press(Erase);
    ui.press(Enter);
    assert(g.initials=="MA"&&!g.showScores);
    shot("initials");
    ui.press('C');
    ui.press(Enter);
    assert(g.showScores&&!ui.scores.saveFailed);
    rescue::HighScores reloaded;
    reloaded.load(path);
    assert(reloaded.rows[0].name=="MAC"&&reloaded.rows[0].points==g.score);
    assert(reloaded.insert("BAD!",10000)==-1&&reloaded.rank(0)==-1);
    for(int pts:{800,1300,200,900,100})reloaded.insert("ABC",pts);
    assert(reloaded.rows[4].points==200&&reloaded.rank(200)==-1);
    assert(reloaded.rank(900)==3);
    shot("scores");
    ui.press(Escape);
    assert(!g.showScores&&!g.entering(ui.scores));
    ui.press(Tab);
    ui.press(Enter);
    assert(g.score==0&&g.active()&&ui.scores.rows[0].points==1154);
    g.deliver(1);
    g.crash(Impact::Bird);
    fly(0,120);
    ui.press(Escape);
    assert(!g.entering(ui.scores)&&ui.scores.rows[1].points==0);
    ui.press('M');
    ui.press(Tab);
    assert(g.showScores&&g.stage==Stage::Select);
    ui.press(Escape);
    ui.press('1');
    ui.press(Enter);
    g.deliver(1);
    g.deliver(2);
    assert(g.saved==2&&g.score==0&&!g.groupBonus);

}

static Game sortie(int level,uint32_t seed=42){
    Game g;
    g.mode=Mode::Arcade;
    g.birds.seed=g.campaignSeed=seed;
    g.level=level;
    g.arrangeSites();
    return g;
}

static void advance(Game& g,int frames){
    for(int i=0;i<frames;++i)g.advance(1./60);
}

static void snapshot(const Game& g,std::string name){
    lake::Frame frame;
    draw(frame,g,{});
    std::ofstream out("build/"+name+".ppm",std::ios::binary);
    out<<"P6\n640 360\n255\n";
    bool submitted=false;
    bool ok=frame.canvas.present([&](const uint32_t* pixels,const amber8::DirtyRegions& dirty){
        submitted=dirty.full();
        for(int i=0;i<lake::W*lake::H;++i)
            for(int shift:{16,8,0})out.put(char(pixels[i]>>shift));
        return out.good();
    });
    assert(ok&&submitted);
}

static void progression(){
    int counts[]={6,8,12,12,12,14,16,16,12,10,16,18,15,20,20,18,24,21,20,21};
    for(int n=1;n<=20;++n){
        for(int seed=0;seed<100;++seed){
            auto g=sortie(n,seed);
            assert(g.roster()==counts[n-1]&&g.remaining()==g.roster());
            assert(g.swimmerCount()<=Game::raft);
            assert(g.incidentLimit()==(n<=5?0:n<=12?1:n<=17?2:3));
            assert(g.nightLevel()==(n==10||n==20));
            for(int i=0;i<Game::tourists;++i)if(g.present(i)){
                assert(g.targetX(i)>westPad+120&&g.targetX(i)<home-120);
                for(int j=0;j<i;++j)if(g.present(j))assert(std::abs(g.targetX(i)-g.targetX(j))>=20);
            }
            if(seed)continue;
            g.landed=false;
            g.x=g.sites[0];
            g.y=223;
            advance(g,30);
            assert((g.survival[0].remaining>0)==(n>=6));
            snapshot(g,"sortie-"+std::to_string(n));
        }
    }
    // Fly the opening sortie entirely with the gameplay keys.
    Game g;
    g.start(Mode::Arcade);
    auto fly=[&](int key,int frames){
        g.key(key,true);
        advance(g,frames);
        g.key(key,false);
    };
    fly('W',24);
    fly('A',84);
    advance(g,60);
    fly('S',28);
    advance(g,60);
    for(int i=0;i<6;++i){
        if(i){
            fly('A',53);
            advance(g,60);
        }
        fly(' ',90);
        assert(g.hook==i);
        advance(g,75);
        assert(g.aboard==i+1&&g.survival[i].remaining<0);
    }
    fly('W',28);
    fly('D',347);
    advance(g,65);
    fly('S',25);
    advance(g,20);
    assert(g.unloading()&&g.saved==0);
    advance(g,240);
    assert(g.stage==Stage::Complete&&g.perfect()&&g.score==1600);
    snapshot(g,"perfect");
    g.continueShift();
    assert(g.level==2&&g.remaining()==8&&g.savedBefore==6);
    assert(g.deck(Game::raft).vx*g.deck(Game::raft2).vx<0);
    assert(g.vessel(24)==Game::raft2&&g.vessel(25)==Game::raft2);
    for(int i:{0,1,2,3,Game::raft,Game::raft+1})g.rescued[i]=true;
    g.nextRound();
    assert(g.remaining()==2&&g.stage==Stage::Play);
    for(int n=21;n<60;++n){
        g=sortie(n);
        assert(g.plan>=14&&g.plan<20);
    }
}

static void returnFlight(Game g){
    // Seed an already full cabin, then fly, unload and return at cruise
    // speed without other bird traffic. The tourist clocks keep running.
    for(int i=0;i<capacity;++i){g.passengers[i]=i;g.rescued[i]=true;}
    auto fly=[&](int key,int frames){
        g.key(key,true);
        advance(g,frames);
        g.key(key,false);
        advance(g,60);
    };
    fly('W',25);
    fly('D',int(round((home-g.x)*60/cruise)));
    fly('S',25);
    advance(g,240);
    assert(g.landed&&g.saved==6&&!g.unloading());
    fly('W',25);
    fly('A',int(round((g.x-g.tour.x)*60/cruise)));
    assert(g.active()&&std::abs(g.x-g.tour.x)<4);
    for(int i=Game::tourists;i<Game::tourists+3;++i)
        assert(g.ticking(i)&&g.survival[i].remaining>25);
}

static void tourists(){
    UI ui;
    ui.previewBell47();
    auto& preview=ui.game;
    assert(preview.level==5&&preview.paused&&preview.tour.active);
    assert(preview.tour.x-preview.camera()>45&&preview.tour.x-preview.camera()<595);
    snapshot(preview,"bell47-preview");
    double frozen=preview.time;
    advance(preview,60);
    assert(preview.time==frozen);
    ui.press(Enter);
    advance(preview,540);
    assert(preview.active()&&preview.tour.departed);
    ui.previewBell47();
    assert(preview.paused&&preview.time==frozen&&preview.tour.active);
    for(int n:{5,8,19}){
        auto g=sortie(n);
        g.landed=false;g.x=3800;g.y=215;
        advance(g,300);
        assert(g.tour.active&&!g.tour.impacted);
        auto hit=g;
        hit.x=g.tour.x;hit.y=g.tour.y;
        assert(hit.hazard()==Impact::Helicopter);
        advance(g,670);
        assert(g.tour.departed&&g.remaining()==g.roster()&&g.active());
    }
    for(int n:{13,16,18,20}){
        auto g=sortie(n);
        g.landed=false;g.x=3900;g.y=110;
        g.aboard=6;
        g.birds.cooldown=1000;
        int before=g.remaining();
        for(int i=0;i<900&&!g.tour.impacted;++i){
            if(n==13&&i==230)snapshot(g,"tour");
            advance(g,1);
        }
        assert(g.active()&&g.tour.impacted&&g.remaining()==before+3);
        assert(g.clearWater(g.tour.x));
        assert((g.roster()+5)/6==(n==13?3:4));
        advance(g,18);
        snapshot(g,"strike-"+std::to_string(n));
        for(int i=Game::tourists;i<Game::tourists+3;++i){
            assert(!g.tosses[i].available(g.time));
            assert(g.survival[i].remaining<0);
        }
        advance(g,150);
        assert(g.survival[Game::tourists].remaining<0);
        g.x=g.tour.x;g.y=215;
        advance(g,1);
        for(int i=Game::tourists;i<Game::tourists+3;++i)assert(g.ticking(i));
        snapshot(g,"wreck-"+std::to_string(n));
        if(n==13)returnFlight(g);
        auto loss=g;
        for(int i=Game::tourists;i<Game::tourists+3;++i)loss.survival[i].remaining=.001;
        advance(loss,1);
        assert(loss.stage==Stage::Over&&loss.lost==3);
        g.aboard=0;
        for(int i=0;i<Game::tourists;++i)if(g.present(i)){g.rescued[i]=true;g.deliver(i);}
        g.nextRound();
        assert(g.stage==Stage::Play&&!g.perfect());
        for(int i=Game::tourists;i<Game::tourists+3;++i){g.rescued[i]=true;g.deliver(i);}
        assert(g.groupBonus);
        int score=g.score;
        g.nextRound();
        assert(g.stage==Stage::Complete&&g.perfect()&&g.score-score==(n==20?1250:1000));
    }
    auto g=sortie(13);
    g.landed=false;g.y=110;g.x=3900;
    g.survival[0].remaining=g.survival[1].remaining=60;
    advance(g,360);
    assert(!g.tour.active);
    g.rescued[0]=true;
    advance(g,300);
    assert(g.tour.impacted);
}

void oldSchoolSetting(){
    const fs::path path="build/test-old-school.txt";
    fs::remove(path);
    UI ui;
    ui.loadDisplay(path);
    assert(!ui.oldSchool);
    ui.press('O');
    ui.press(Enter);
    ui.press('O');
    assert(ui.oldSchool);
    UI next;
    next.loadDisplay(path);
    assert(next.oldSchool);
    ui.press(Escape);
    ui.press('O');
    assert(ui.game.paused&&!ui.oldSchool);
    next.loadDisplay(path);
    assert(!next.oldSchool);
    fs::remove(path);
}

int main(){
    oldSchoolSetting();
    regression();
    progression();
    tourists();
    std::cout<<"Sound Rescue tests passed\n";
}
