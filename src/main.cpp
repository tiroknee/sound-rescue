#include "controller.hpp"
#include <sdl3/input.hpp>
#include <amber8/effects.hpp>
#include <iostream>
#ifdef _WIN32
#include <SDL3/SDL_main.h>
#endif

static bool run(bool smoke,bool plain,bool preview){
    SDL_Window* window=nullptr;
    SDL_Renderer* renderer=nullptr;
    if(!SDL_CreateWindowAndRenderer("Sound Rescue",1280,720,SDL_WINDOW_RESIZABLE,&window,&renderer))return false;
    SDL_Texture* texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_XRGB8888,SDL_TEXTUREACCESS_STREAMING,lake::W,lake::H);
    if(!texture||!SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST)||
       !SDL_SetRenderLogicalPresentation(renderer,lake::W,lake::H,SDL_LOGICAL_PRESENTATION_LETTERBOX))return false;
    rescue::UI ui;
    if(preview){
        SDL_SetWindowTitle(window,"Sound Rescue — Bell 47 playtest · R resets the encounter");
        ui.previewBell47();
    }
    if(!smoke&&!preview)if(auto dir=SDL_GetPrefPath("tiroknee","Sound Rescue")){
        ui.scores.load(std::filesystem::u8path(dir)/"scores.txt");
        if(!plain)ui.loadDisplay(std::filesystem::u8path(dir)/"old-school.txt");
        SDL_free(dir);
    }
    lake::Frame frame;
    amber8::Effects display(frame.canvas);
    auto last=SDL_GetTicksNS();
    do{
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_EVENT_QUIT)ui.quit=true;
            if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST)ui.game.pause();
            if(event.type==SDL_EVENT_KEY_UP||event.type==SDL_EVENT_KEY_DOWN){
                // Shift boosts flight but never changes the score shortcut.
                auto key=amber8::sdl::translate(event.key.key,SDL_KMOD_NONE);
                if(!key)continue;
                if(event.type==SDL_EVENT_KEY_UP)ui.game.key(*key,false);
                else if(!event.key.repeat){
                    if(preview&&*key==amber8::Key::r&&!ui.game.entering(ui.scores))ui.previewBell47();
                    else ui.press(*key,amber8::sdl::modifiers(event.key.mod));
                }
            }
        }
        auto now=SDL_GetTicksNS();
        ui.game.boost=(SDL_GetModState()&SDL_KMOD_SHIFT)!=0;
        ui.advance((now-last)*1e-9);
        last=now;
        display.configure(amber8::Opacity{ui.oldSchool?.16:0},amber8::Opacity{ui.oldSchool?.14:0});
        ui.render(frame);
        if(!display.present([&](const uint32_t* pixels,const amber8::DirtyRegions&){
            return SDL_UpdateTexture(texture,nullptr,pixels,lake::W*4)&&SDL_RenderClear(renderer)&&
                   SDL_RenderTexture(renderer,texture,nullptr,nullptr)&&SDL_RenderPresent(renderer);
        }))return false;
        auto elapsed=SDL_GetTicksNS()-now;
        if(elapsed<16666667)SDL_DelayNS(16666667-elapsed);
    }while(!ui.quit&&!smoke);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    return true;
}

int main(int argc,char** argv){
    bool smoke=false,plain=false,preview=false;
    for(int i=1;i<argc;++i){
        std::string_view arg=argv[i];
        if(arg=="--version"){
            std::cout<<"Sound Rescue " SOUND_RESCUE_VERSION "\n";
            return 0;
        }
        if(arg=="--smoke")smoke=true;
        if(arg=="--bell47")preview=true;
        if(arg=="--plain")plain=true;
    }
    bool ok=SDL_Init(SDL_INIT_VIDEO)&&run(smoke,plain,preview);
    if(!ok)std::cerr<<SDL_GetError()<<'\n';
    SDL_Quit();
    return ok?0:1;
}
