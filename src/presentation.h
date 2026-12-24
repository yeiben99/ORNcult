#pragma once
#include "guidance.h"
#include "popup.h"
#include "pickups.h"
#include "hud.h"
#include "pause.h"
#include "standby.h"
#include "journal.h"
#include "challenges_ui.h"
#include "tutorial.h"
#include "localized_screen.h"
struct Layout {
    SDL_Rect game, radar;
};
inline Layout layout(int width, int height, bool panel) {
    // The cabinet and its controls use the same grid at every pixel aspect.
    int side = std::max(1, std::min(height, panel ? width * 4 / 7 : width));
    int gap = std::max(2, side / 64);
    int w = panel ? (side - 2*gap) * radar::PW / radar::PH : 0;
    int x = (width - side - w - (panel ? gap : 0)) / 2, y = (height - side) / 2;
    return {{x,y,side,side}, {x + side + gap,y + gap,w,w * radar::PH / radar::PW}};
}
// Only the emulated video and overlays tied to world coordinates change shape.
inline SDL_Rect videoFrame(SDL_Rect slot, int outputWidth, bool panel, bool outside) {
    int a=prefs::aspect, n=prefs::aspectNum[a], d=prefs::aspectDen[a];
    if (a != prefs::Square) {
        if (!panel) {
            // Cinema, 1CC and centered play have no column to reserve.
            slot.x=0;
            slot.w=outputWidth;
        } else if (!outside) {
            // With the HUD inside the game, extend into the outer margin.
            // Keep the edge facing the radar and the gap beside it fixed.
            if (slot.x < outputWidth-slot.x-slot.w) {
                slot.w+=slot.x;
                slot.x=0;
            } else {
                slot.w=outputWidth-slot.x;
            }
        }
    }
    int h=std::min(slot.h,(slot.w*d+n/2)/n);
    int w=slot.w*d<=slot.h*n ? slot.w : (h*n+d/2)/d;
    return {slot.x+(slot.w-w)/2,slot.y+(slot.h-h)/2,w,h};
}
inline Layout screenLayout(int width, int height, bool menu) {
    // Always start on the left. Only an explicit GAME SIDE choice can move gameplay.
    int side = prefs::challenge ? 2 : prefs::inSession() || (nav.hudPresent && !rw(0x52686)) ? prefs::side : 0;
    auto r = layout(width, height, menu || side != 2);
    if (side == 1) {
        r.game.x = width - r.game.x - r.game.w;
        r.radar.x = width - r.radar.x - r.radar.w;
    }
    return r;
}
struct Display {
    bool standbyLoaded = false;
    crt::Screen tube;
    extras::TitleMenu titleMenu;
    cabinet::Frame bezel;
    radar::Guidance guidance;
    pickups::Overlay items;
    hitboxes::Overlay collisions;
    SDL_Texture *screen = nullptr, *hud = nullptr, *journal = nullptr;
    void init(SDL_Renderer *renderer) {
        screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, W, H);
        hud = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, radar::PW,
                                radar::PH);
        if (!screen || !hud)
            stop(SDL_GetError());
        SDL_SetTextureScaleMode(hud, SDL_ScaleModeLinear);
    }
    void render(SDL_Renderer *renderer, pauseui::Menu *menu = nullptr, int rewound = 0) {
        int w = 0, h = 0;
        SDL_GetRendererOutputSize(renderer, &w, &h);
        SDL_SetRenderDrawColor(renderer, 4, 8, 14, 255);
        SDL_RenderClear(renderer);
        bool cinema = extras::cinema::playing;
        if ((extras::reading && !cinema) || extras::loading || ranked::overlay()) {
            namespace book = extras::journal;
            if (!journal) {
                journal = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING,
                                            book::width, book::height);
                if (!journal)
                    stop(SDL_GetError());
                SDL_SetTextureScaleMode(journal, SDL_ScaleModeLinear);
            }
            if (ranked::overlay()) ranked::paint();
            else book::paint();
            if (extras::loading) {
                book::fill(418, 565, 326, 56, radar::cyan);
                book::text(466, 586, "LOADING ARENA", radar::deep);
            }
            SDL_UpdateTexture(journal, nullptr, book::surface, book::width * 4);
            int width = std::min(w, h * 16 / 9), height = width * 9 / 16;
            SDL_Rect dst{(w - width) / 2, (h - height) / 2, width, height};
            SDL_RenderCopy(renderer, journal, nullptr, &dst);
            SDL_RenderPresent(renderer);
            return;
        }
        bool separate = prefs::outside();
        bool overhead = radar::visible();
        auto scene = overhead ? radar::locate() : radar::Scene{};
        bool movie = extras::watching && tutorial::movie.image;
        if (movie) {
            memcpy(pixels, tutorial::movie.image, sizeof pixels);
            if (lang::index) localized::movie();
        } else {
            auto caption = localized::current();
            // The PC selector replaces only the two stock text rows.
            // Keep the artwork and its original fade until text VRAM clears.
            if (nav.titleLabels) caption = {0, 30*8, H, nullptr};
            draw(separate, {overhead ? prefs::zoneOverlay : 0, scene.x, scene.y, scene.bounded && prefs::barriers,
                            prefs::barriers ? scene.terrain : field::Terrain{}}, caption.top, caption.end);
            localized::screen(caption);
        }
        if (cinema && extras::cinema::entering)
            localized::fill(0,0,W,H,0);
        if (cinema && extras::cinema::paused) {
            localized::fill(66,8,124,21,radar::deep);
            localized::line(lang::get("PAUSED"),70,12,116,13,radar::cyan);
        }
        if (scene.bounded && scene.count && prefs::arrows)
            radar::coreHealth(scene.targets[0]);
        bool titleScreen = extras::title && !movie && !cinema;
        if (titleScreen)
            extras::titleArt();
        if (extras::fighting || (cheats::infinite && prefs::playing())) {
            // Replace the second reserve icon with an infinity sign in both native HUD layouts.
            constexpr B infinity[] = {0, 0, 0x66, 0x99, 0x99, 0x66, 0, 0};
            for (int j = 0; j < 8; ++j)
                for (int i = 0; i < 8; ++i)
                    (separate ? hudInk[8 + j] : pixels[8 + j])[16 + i] =
                        infinity[j] & (128 >> i) ? radar::cyan : 0;
        }
        bool idle = !prefs::playing();
        auto rect = cinema ? layout(w,h,false) : screenLayout(w, h, menu != nullptr || extras::fighting);
        if (rect.radar.w && (idle || menu || extras::fighting || radar::statusVisible())) {
            SDL_Rect src{0, 0, radar::PW, radar::PH};
            bool preview=titleScreen && (extras::titleRow()==extras::Start || extras::titleRow()==extras::Modes);
            if (boot::disk.active() || movie || preview || !idle || !standbyLoaded) {
                if (boot::disk.active())
                    radar::diskPanel();
                else if (movie)
                    tutorial::controls();
                else if (preview)
                    ranked::titlePanel(rect.radar.w<360);
                else if (idle)
                    radar::standby();
                else if (extras::fighting)
                    extras::combatPanel();
                else if (menu)
                    menu->compose();
                else
                    src.h = radar::compose(scene, rewound);
                radar::panelHeader(!idle && !menu && !extras::fighting && !movie && prefs::rewindAllowed());
                SDL_UpdateTexture(hud, &src, radar::panel, radar::PW * 4);
                standbyLoaded = idle && !movie && !preview && !boot::disk.active();
            }
            rect.radar.h = rect.radar.w * src.h / src.w;
            SDL_RenderCopy(renderer, hud, &src, &rect.radar);
        }
        if (separate && rect.game.w >= 64)
            rect.game = bezel.draw(renderer, rect.game);
        const auto &sample = hitboxes::current;
        bool showBoxes = prefs::hitboxView && nav.enabled && prefs::playing() && sample.stage &&
                         sample.section == nav.section && sample.side == nav.lateral && sample.stage == int(rw(0x704a));
        if (showBoxes)
            collisions.prepare(prefs::hitboxView, separate);
        auto cabinetSlot=rect.game;
        rect.game=videoFrame(cabinetSlot,w,rect.radar.w!=0,separate);
        SDL_Rect viewport=titleScreen?titleMenu.logo(cabinetSlot):rect.game;
        if ((!crt::active() && !showBoxes) ||
            !tube.drawScreen(renderer, viewport, showBoxes ? &collisions : nullptr)) {
            SDL_UpdateTexture(screen, nullptr, pixels, W * 4);
            SDL_RenderCopy(renderer, screen, nullptr, &viewport);
        }
        if(titleScreen)
            titleMenu.render(renderer,cabinetSlot);
        if (cinema || titleScreen) {
            SDL_RenderPresent(renderer);
            return;
        }
        auto gate = radar::gateHint(scene.terrain);
        guidance.render(renderer, rect.game, scene, gate);
        radar::shipProtection(renderer, rect.game);
        if (nav.enabled && prefs::playing() && !extras::fighting) {
            if (prefs::items || prefs::entryWarnings || gate.fade)
                items.draw(renderer, rect.game, guidance, gate);
            if (prefs::popup)
                radar::rankPopups(renderer, rect.game);
        }
        SDL_RenderPresent(renderer);
    }
    void close() {
        titleMenu.close();
        bezel.close();
        tube.release();
        items.close();
        guidance.close();
        if (screen)
            SDL_DestroyTexture(screen);
        if (hud)
            SDL_DestroyTexture(hud);
        if (journal)
            SDL_DestroyTexture(journal);
    }
};
void screenshotDisplay(const char *path, pauseui::Menu *menu = nullptr, int rewound = 0) {
    auto s = SDL_CreateRGBSurfaceWithFormat(0, 1280, 720, 32, SDL_PIXELFORMAT_RGB888);
    if (!s)
        stop(SDL_GetError());
    auto renderer = SDL_CreateSoftwareRenderer(s);
    if (!renderer)
        stop(SDL_GetError());
    Display display;
    display.init(renderer);
    display.render(renderer, menu, rewound);
    if (SDL_SaveBMP(s, path))
        stop(SDL_GetError());
    display.close();
    SDL_DestroyRenderer(renderer);
    SDL_FreeSurface(s);
}
