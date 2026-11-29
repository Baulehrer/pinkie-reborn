#include "display_change.hpp"
#include <cstdio>
int main(){
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER,"dummy");if(!SDL_Init(SDL_INIT_VIDEO))return 1;
    auto* window=SDL_CreateWindow("display transaction",640,512,SDL_WINDOW_RESIZABLE);if(!window)return 2;
    pinkie::Settings settings,candidate=settings;candidate.width=960;candidate.height=768;
    pinkie::DisplayChange change;
    bool ok=change.begin(window,candidate,0,1000)&&change.pending()&&settings.width==640&&change.seconds(1000)==15;
    ok &= !change.expire(window,15999);ok &= change.expire(window,16000)&&!change.pending();
    int w=0,h=0;SDL_GetWindowSize(window,&w,&h);ok &= w==640&&h==512&&settings.width==640;
    ok &= change.begin(window,candidate,0,20000);change.confirm(settings);ok &= settings.width==960&&!change.pending();
    candidate.width=1280;candidate.height=1024;ok &= change.begin(window,candidate,0,30000);ok &= change.revert(window);
    SDL_GetWindowSize(window,&w,&h);ok &= w==960&&h==768&&settings.width==960;
    SDL_DestroyWindow(window);SDL_Quit();std::puts(ok?"Display preview, confirm, cancel and 15s timeout passed":"Display transaction failed");return ok?0:3;
}
