#pragma once
#include <cstdint>

namespace rescue {
enum class Traffic { None, Watch, Strike };
enum class Birds { None, Gull, Geese, Mixed, Frequent };
enum Light { Day, Late, Sunset, Twilight, Night, Dawn, Dusk, Early, Morning, Noon, EarlyPM, MidMorning };
enum Weather { Clear, Rain, Wind, Fog, WetWind, Storm, Breeze, Gale };
struct Sortie {
    int people,rafts;
    bool wreck,trawler,ferry;
    Light light;
    Weather weather;
    Birds birds;
    Traffic traffic;
    const char* briefing;
};
inline constexpr Sortie campaign[]={
    {6,0,false,false,false,Early,Clear,Birds::None,Traffic::None,"SIX SWIMMERS"},
    {8,2,false,false,false,Morning,Clear,Birds::None,Traffic::None,"TWO DRIFTING RAFTS"},
    {12,2,false,false,false,Noon,Clear,Birds::Gull,Traffic::None,"WATCH FOR GULLS"},
    {12,1,true,false,false,EarlyPM,Clear,Birds::None,Traffic::None,"CAPSIZED SAILBOAT"},
    {12,1,true,false,false,Day,Clear,Birds::None,Traffic::Watch,"TOURIST FLIGHT"},
    {14,1,true,false,false,Day,Clear,Birds::None,Traffic::None,"FIRST COUNTDOWNS"},
    {16,1,true,true,false,Late,Clear,Birds::Gull,Traffic::None,"BURNING FISHING BOAT"},
    {16,2,true,false,false,Sunset,Breeze,Birds::None,Traffic::Watch,"TOURIST FLIGHT"},
    {12,2,false,false,false,Twilight,Clear,Birds::None,Traffic::None,"FADING LIGHT"},
    {10,1,false,false,false,Night,Clear,Birds::None,Traffic::None,"SEARCHLIGHT   25% BONUS"},
    {16,1,true,true,false,Dawn,Fog,Birds::None,Traffic::None,"FOLLOW THE FLARES"},
    {18,2,true,true,false,Early,Clear,Birds::Geese,Traffic::None,"GOOSE FORMATIONS"},
    {15,1,true,true,false,Morning,Clear,Birds::Gull,Traffic::Strike,"TWO EMERGENCIES   AIR TRAFFIC"},
    {20,1,true,false,true,MidMorning,Clear,Birds::Mixed,Traffic::None,"SINKING FERRY"},
    {20,1,true,true,true,Noon,Gale,Birds::Mixed,Traffic::None,"ROUGH WATER"},
    {18,2,true,true,false,Day,Clear,Birds::Frequent,Traffic::Strike,"HEAVY BIRD TRAFFIC"},
    {24,1,true,true,true,Late,Storm,Birds::Mixed,Traffic::None,"THUNDERSTORM"},
    {21,1,true,true,true,Sunset,Clear,Birds::Mixed,Traffic::Strike,"THREE EMERGENCIES"},
    {20,1,true,true,true,Twilight,WetWind,Birds::None,Traffic::Watch,"TOURIST FLIGHT"},
    {21,1,true,true,true,Night,Storm,Birds::Mixed,Traffic::Strike,"NIGHT STORM   25% BONUS"}
};
}
