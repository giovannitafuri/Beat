#include "Assets.h"
#include <SDL3/SDL.h>

namespace Assets {
    BeatMap<Atlas> Atlases(32);
    SDL_Renderer* g_renderer = nullptr;

    void init(SDL_Renderer* renderer) {
        g_renderer = renderer;
        load_atlas("assets/particles_16.xpm");
        load_atlas("assets/particles_32.xpm");
        load_atlas("assets/particles_64.xpm");
        load_atlas("assets/ship_32.xpm");
        load_atlas("assets/tiles_32.xpm");
    }

    void shutdown() {
        BeatMap<Atlas>::Item* items = Atlases.raw_data();
        for (size_t i = 0; i < Atlases.capacity_(); i++) {
            if (items[i].hash != 0 && items[i].value.texture) {
                SDL_DestroyTexture(items[i].value.texture);
                items[i].value.texture = nullptr;
            }
        }
        Atlases.clear();
        g_renderer = nullptr;
    }
}
