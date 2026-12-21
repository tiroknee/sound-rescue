#include "controller.hpp"
#include <SDL3/SDL.h>
#include <amber8/effects.hpp>
#include <iostream>

static int action(SDL_Keycode key){
    using namespace rescue;
    if(key>=SDLK_A&&key<=SDLK_Z)return 'A'+int(key-SDLK_A);
    if(key>=SDLK_0&&key<=SDLK_9)return int(key);
    switch(key){
        case SDLK_SPACE:return ' ';
        case SDLK_UP:return Up;
        case SDLK_DOWN:return Down;
        case SDLK_RETURN:case SDLK_KP_ENTER:return Enter;
        case SDLK_ESCAPE:return Escape;
        case SDLK_BACKSPACE:return Erase;
        case SDLK_TAB:return Tab;
        default:return 0;
    }
}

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
        ui.scores.load(std::filesystem::path(dir)/"scores.txt");
        SDL_free(dir);
    }
    lake::Frame frame;
    amber8::Effects display(frame.canvas);
    std::ifstream model("/proc/device-tree/model");
    std::string board;
    if(std::getline(model,board,'\0')&&board.find("Raspberry Pi Zero W")==0)plain=true;
    if(!plain)display.configure(amber8::Opacity{.16},amber8::Opacity{.14});
    auto last=SDL_GetTicksNS();
    do{
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_EVENT_QUIT)ui.quit=true;
            if(event.type==SDL_EVENT_WINDOW_FOCUS_LOST)ui.game.pause();
            if(event.type==SDL_EVENT_KEY_UP)ui.game.key(action(event.key.key),false);
            if(event.type==SDL_EVENT_KEY_DOWN&&!event.key.repeat){
                if(preview&&event.key.key==SDLK_R&&!ui.game.entering(ui.scores))ui.previewBell47();
                else ui.press(action(event.key.key));
            }
        }
        auto now=SDL_GetTicksNS();
        ui.game.boost=(SDL_GetModState()&SDL_KMOD_SHIFT)!=0;
        ui.game.advance((now-last)*1e-9);
        last=now;
        rescue::draw(frame,ui.game,ui.scores);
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
            std::cout<<"Sound Rescue 1.0.0-rc.1\n";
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
