#pragma once
#include <SDL2/SDL.h>
#include "audio.h"
#include "presentation.h"
#include "audio_output.h"
#include "rewind.h"

void runFrame();
struct Window {
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    Display display;
    bool blockReturn = false, blockAction = false, portable = true, vsync = false;
    int stick = 0;
    bool trigger[2]{};
    timeline::Buffer timeline;
    int rewound = 0;
    void zoom(int step) {
        if (ranked::screen!=ranked::Closed || paused || extras::simulation() || !prefs::playing() || !nav.lateral || !nav.enabled || !prefs::sideMap ||
            prefs::side == 2)
            return;
        int next = 1 + (prefs::sideMap + step + 2) % 3;
        if (prefs::sideMap != next) {
            prefs::sideMap = next;
            applyOptions();
        }
    }
    pauseui::Menu menu;
    AudioOutput output;
    U journalHeld = 0;
    bool combatSuspended = false;
    void clearAudio() {
        if (device)
            output.endPreview(device);
        deadline = SDL_GetPerformanceCounter();
    }
    void leaveTutorial(bool failed = false) {
        tutorial::movie.close();
        extras::watching = false;
        buttons = 0;
        blockAction = true;
        clearAudio();
        if (failed)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, lang::tr("HOW TO PLAY").c_str(),
                                     lang::tr("Could not read how-to-play.webp.").c_str(), window);
    }
    void tutorialInput(bool move, bool confirm, bool back) {
        auto &clip = tutorial::movie;
        if (back && clip.choosing) {
            leaveTutorial();
            return;
        }
        bool ok = true;
        if (back)
            ok = clip.show(true);
        else if (clip.choosing && move) {
            clip.side = !clip.side;
            ok = clip.show(true);
        } else if (confirm) {
            if (clip.choosing)
                ok = clip.show(false);
            else
                clip.pause(!clip.paused);
        }
        if (!ok || !clip.update(SDL_GetTicks64())) {
            leaveTutorial(true);
            return;
        }
        display.render(renderer);
        pace();
    }
    void endCombat(extras::Result result) {
        combatSuspended = false;
        extras::finish(result);
        blockAction = true;
        journalHeld = 111;
        clearAudio();
    }
    void journalInput() {
        U edge = buttons & ~journalHeld;
        journalHeld = buttons;
        buttons = 0;
        if (extras::journal::photoInput(edge) || extras::guide::input(edge))
            return;
        if (edge & 64) {
            extras::reading = false;
            blockAction = true;
            clearAudio();
        } else if (extras::tab == extras::Controls) {
            if(edge & 35)controls::cycle(edge&1?-1:1);
        } else if (extras::tab == extras::Manual) {
            constexpr int n = extras::manual::count;
            if (edge & 3)
                extras::manualPage = (extras::manualPage + (edge & 1 ? n - 1 : 1)) % n;
        } else if (extras::tab == extras::Cinema) {
            if (edge & 3)
                extras::cinema::ending = !extras::cinema::ending;
            else if (edge & 32) {
                extras::cinema::start();
                clearAudio();
            }
        } else if (extras::tab == extras::History) {
            int n = int(std::size(extras::journal::stories));
            if (edge & 3)
                extras::historyPage = (extras::historyPage + (edge & 1 ? n - 1 : 1)) % n;
        } else if (edge & 3) {
            int n = extras::count;
            extras::page = (extras::page + (edge & 1 ? n - 1 : 1)) % n;
        } else if ((edge & 32) && !extras::page) {
            extras::begin();
            blockAction = true;
            clearAudio();
        }
    }
    void applyOptions(bool save = true) {
        prefs::apply();
        if (prefs::fullscreen != int(fullscreen)) {
            if (SDL_SetWindowFullscreen(window, prefs::fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) == 0)
                fullscreen = !fullscreen;
            else {
                prefs::fullscreen = fullscreen;
                menu.warning = "FULLSCREEN UNAVAILABLE";
            }
        }
        if (prefs::vsync != int(vsync)) {
            if (SDL_RenderSetVSync(renderer, prefs::vsync) == 0)
                vsync = !vsync;
            else {
                prefs::vsync = vsync;
                menu.warning = "V-SYNC UNAVAILABLE";
            }
        }
        if (save && portable && !prefs::save())
            menu.warning = "COULD NOT SAVE SETTINGS";
    }
    void pause(bool on) {
        if (prefs::challenge) {
            if (on && ranked::screen==ranked::Play) challengeAction(ranked::Start);
            return;
        }
        if (on && extras::simulation()) {
            endCombat(extras::Left);
            return;
        }
        if (on && (!prefs::playing() || cheats::destination >= 0))
            return;
        if (!on)
            blockAction = true;
        paused = on;
        menu.prompt = menu.yes = false;
        menu.focusMissingMD = false;
        if (on && menu.tab == prefs::Cheats)
            cheats::stage = field::stageNumber() - 1;
        menu.peek = false;
        menu.warning = nullptr;
        audio.listen(false);
        if (device)
            output.endPreview(device);
        deadline = SDL_GetPerformanceCounter();
    }
    void navigate(SDL_Keycode key) {
        if (menu.prompt) {
            if (key == SDLK_LEFT || key == SDLK_RIGHT)
                menu.yes = key == SDLK_RIGHT;
            if (key == SDLK_x || key == SDLK_ESCAPE || key == SDLK_p)
                menu.prompt = false;
            if (key == SDLK_z || key == SDLK_RETURN || key == SDLK_KP_ENTER) {
                menu.prompt = false;
                if (menu.yes) {
                    cheats::destination = menu.leave() ? cheats::toTitle : cheats::stage;
                    if (menu.leave()) {
                        menu.selected = menu.tab = 0;
                        clearAudio();
                    }
                    timeline = {};
                    pause(false);
                }
            }
            return;
        }
        bool listening = audio.listening;
        switch (key) {
        case SDLK_p:
        case SDLK_ESCAPE:
        case SDLK_x:
            pause(false);
            return;
        case SDLK_q:
            menu.page(-1);
            break;
        case SDLK_e:
            menu.page(1);
            break;
        case SDLK_UP:
            menu.move(-1);
            break;
        case SDLK_DOWN:
            menu.move(1);
            break;
        case SDLK_TAB:
            menu.peek = true;
            break;
        case SDLK_LEFT:
        case SDLK_RIGHT:
        case SDLK_z:
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
            menu.adjust(key == SDLK_LEFT ? -1 : key == SDLK_RIGHT ? 1 : 0);
            if (portable && menu.row().value == &audio.soundtrack && audio.music.cart.region &&
                audio.music.cart.enabled != bool(audio.soundtrack)) {
                audio.music.cart.enabled = audio.soundtrack != 0;
                if (!audio.music.cart.remember()) {
                    audio.music.cart.enabled = !audio.music.cart.enabled;
                    menu.warning = "COULD NOT SAVE SETTINGS";
                }
            }
            if (menu.row().key && !menu.locked(menu.row()))
                applyOptions();
            break;
        }
        if (device && listening && !audio.listening)
            output.endPreview(device);
    }
    SDL_GameController *pad = nullptr;
    SDL_AudioDeviceID device = 0;
    uint64_t deadline = 0;
    bool wasPaused = false, fullscreen = false, paused = false;
    void open(bool hidden) {
        SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON, "101");
        SDL_SetHint(SDL_HINT_WINDOWS_INTRESOURCE_ICON_SMALL, "101");
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER))
            stop(SDL_GetError());
        window =
            SDL_CreateWindow("Thunder Force II  |  X68000", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                             1152, 648, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | (hidden ? SDL_WINDOW_HIDDEN : 0));
        if (!window)
            stop(SDL_GetError());
        renderer = SDL_CreateRenderer(window, -1, 0);
        if (!renderer)
            stop(SDL_GetError());
        portable = !hidden;
        if (portable) {
            prefs::load();
            audio.soundtrack = audio.music.cart.configured() && audio.music.cart.enabled;
        }
        applyOptions(false);
        display.init(renderer);
        SDL_SetWindowMinimumSize(window, 512, 288);
        SDL_AudioSpec want{};
        want.freq = 48000;
        want.format = AUDIO_S16SYS;
        want.channels = 2;
        want.samples = 512;
        SDL_AudioSpec actual{};
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
            device = SDL_OpenAudioDevice(nullptr, 0, &want, &actual, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
        if (device) {
            output.configure(actual.freq);
            audio.enablePreview();
        } else
            fprintf(logFile, "No audio output: %s\n", SDL_GetError());
        deadline = SDL_GetPerformanceCounter();
    }
    void challengeAction(ranked::Action action) {
        auto before=ranked::screen;
        ranked::input(action);
        if (before!=ranked::screen) {
            blockAction=true;
            buttons=0;
            clearAudio();
            if (ranked::starting) timeline={};
        }
    }
    bool challengeKey(SDL_Keycode k,bool enter) {
        namespace r=ranked;
        if (r::screen==r::Closed) return false;
        if (r::screen==r::Play) {
            if (k==SDLK_ESCAPE || k==SDLK_p) challengeAction(r::Start);
            else if (k==SDLK_m) nav.request();
            else if (k==SDLK_z || enter || k==SDLK_x || k==SDLK_SPACE) return false;
            return true;
        }
        if (r::screen==r::Name && ((k>=SDLK_a && k<=SDLK_z) || (k>=SDLK_0 && k<=SDLK_9) ||
                                  k==SDLK_MINUS || k==SDLK_PERIOD)) {
            r::type(char(k>=SDLK_a?k-SDLK_a+'A':k));
            return true;
        }
        if (enter) challengeAction(r::screen==r::Name?r::Start:r::Confirm);
        else if (k==SDLK_ESCAPE || k==SDLK_x) challengeAction(r::Back);
        else if (k==SDLK_SPACE || k==SDLK_z) challengeAction(r::Confirm);
        else if (k==SDLK_BACKSPACE) challengeAction(r::Erase);
        else if (k==SDLK_UP) challengeAction(r::Up);
        else if (k==SDLK_DOWN) challengeAction(r::Down);
        else if (k==SDLK_LEFT || k==SDLK_q) challengeAction(r::Left);
        else if (k==SDLK_RIGHT || k==SDLK_e) challengeAction(r::Right);
        else if (k==SDLK_p && (r::screen==r::Pause || r::screen==r::Quit)) challengeAction(r::Start);
        return true;
    }
    bool challengeButton(int b) {
        namespace r=ranked;
        if(r::screen==r::Closed) return false;
        if(r::screen==r::Play && b!=SDL_CONTROLLER_BUTTON_START)
            return b!=SDL_CONTROLLER_BUTTON_X && b!=SDL_CONTROLLER_BUTTON_A &&
                   b!=SDL_CONTROLLER_BUTTON_B && b!=SDL_CONTROLLER_BUTTON_BACK;
        switch(b){
        case SDL_CONTROLLER_BUTTON_DPAD_UP: challengeAction(r::Up); break;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: challengeAction(r::Down); break;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: challengeAction(r::Left); break;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: challengeAction(r::Right); break;
        case SDL_CONTROLLER_BUTTON_A: challengeAction(r::Confirm); break;
        case SDL_CONTROLLER_BUTTON_B: challengeAction(r::Back); break;
        case SDL_CONTROLLER_BUTTON_X: challengeAction(r::Erase); break;
        case SDL_CONTROLLER_BUTTON_START: challengeAction(r::Start); break;
        }
        return true;
    }
    void inputDevice(bool controller) {
        menu.pad=extras::pad=controller;
        auto next=controller ? controls::identify(pad?SDL_GameControllerGetType(pad):SDL_CONTROLLER_TYPE_UNKNOWN)
                             : controls::Keyboard;
        if(next!=controls::current) controls::preview=-1;
        controls::current=next;
    }
    bool poll() {
        SDL_Event ev;
        U pressed = 0;
        bool padA = false, padX = false;
        bool moveMovie = false, confirmMovie = false, leaveMovie = false;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT)
                return false;
            if (ev.type == SDL_CONTROLLERDEVICEADDED && !pad) {
                pad = SDL_GameControllerOpen(ev.cdevice.which);
                if(pad) inputDevice(true);
            }
            if(pad){
                auto id=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
                if((ev.type==SDL_CONTROLLERBUTTONDOWN || ev.type==SDL_CONTROLLERBUTTONUP) && ev.cbutton.which!=id) continue;
                if(ev.type==SDL_CONTROLLERAXISMOTION && ev.caxis.which!=id) continue;
                if(ev.type==SDL_CONTROLLERDEVICEREMOVED && ev.cdevice.which!=id) continue;
            }
            if (ev.type == SDL_CONTROLLERDEVICEREMOVED && pad && !SDL_GameControllerGetAttached(pad)) {
                SDL_GameControllerClose(pad);
                pad = nullptr;
                trigger[0] = trigger[1] = false;
                stick=0;
                for(int i=0;i<SDL_NumJoysticks() && !pad;++i)
                    if(SDL_IsGameController(i))pad=SDL_GameControllerOpen(i);
                inputDevice(pad!=nullptr);
                controls::preview=-1;
            }
            if(ev.type==SDL_CONTROLLERAXISMOTION && ev.caxis.axis<=SDL_CONTROLLER_AXIS_LEFTY &&
               abs(int(ev.caxis.value))>=18000)inputDevice(true);
            if (ev.type == SDL_CONTROLLERAXISMOTION && (ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT ||
                                                        ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)) {
                int i = ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
                if (!trigger[i] && ev.caxis.value > 16000) {
                    inputDevice(true);
                    if (i)
                        zoom(1);
                    trigger[i] = true;
                } else if (ev.caxis.value < 8000)
                    trigger[i] = false;
            }
            if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
                if (extras::cinema::playing) {
                    extras::cinema::paused = true;
                    clearAudio();
                } else if (extras::watching)
                    tutorial::movie.pause(true);
                else if (extras::simulation()) {
                    combatSuspended = true;
                    clearAudio();
                } else
                    pause(true);
            }
            if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED)
                combatSuspended = false;
            if (ev.type == SDL_KEYUP && ev.key.keysym.sym == SDLK_TAB)
                menu.peek = false;
            if (ev.type == SDL_CONTROLLERBUTTONUP && ev.cbutton.button == SDL_CONTROLLER_BUTTON_BACK)
                menu.peek = false;
            if (ev.type == SDL_CONTROLLERDEVICEREMOVED)
                menu.peek = false;
            if (ev.type == SDL_KEYUP &&
                (ev.key.keysym.sym == SDLK_RETURN || ev.key.keysym.sym == SDLK_KP_ENTER))
                blockReturn = false;
            if (ev.type == SDL_KEYDOWN) {
                auto key = ev.key.keysym.sym;
                if (ev.key.repeat &&
                    (!paused || (key != SDLK_UP && key != SDLK_DOWN &&
                                 !((key == SDLK_LEFT || key == SDLK_RIGHT) && menu.row().slider()))))
                    continue;
                inputDevice(false);
                bool enter = key == SDLK_RETURN || key == SDLK_KP_ENTER;
                if (key == SDLK_F11 || (enter && (ev.key.keysym.mod & KMOD_ALT))) {
                    if (enter)
                        blockReturn = true;
                    prefs::fullscreen = !fullscreen;
                    applyOptions();
                    continue;
                }
                if (challengeKey(key,enter)) continue;
                if (extras::watching || extras::cinema::playing) {
                    if (key == SDLK_UP || key == SDLK_DOWN || key == SDLK_LEFT || key == SDLK_RIGHT)
                        moveMovie = true;
                    if (key == SDLK_ESCAPE || key == SDLK_x)
                        leaveMovie = true;
                    if (enter || key == SDLK_z || key == SDLK_SPACE || key == SDLK_p)
                        confirmMovie = true;
                    continue;
                }
                if (key == SDLK_F2) {
                    prefs::aids = !nav.enabled;
                    applyOptions();
                    continue;
                }
                if (key == SDLK_F3) {
                    prefs::hitboxView = (prefs::hitboxView + 1) % 3;
                    applyOptions();
                    continue;
                }
                if (key == SDLK_F4) {
                    prefs::hud = (prefs::hud + 1) % 3;
                    applyOptions();
                    continue;
                }
                if (key == SDLK_MINUS || key == SDLK_EQUALS || key == SDLK_PLUS || key == SDLK_KP_PLUS ||
                    key == SDLK_KP_MINUS) {
                    audio.volume = std::clamp(
                        audio.volume + ((key == SDLK_MINUS || key == SDLK_KP_MINUS) ? -5 : 5), 0, 100);
                    applyOptions();
                    continue;
                }
                if (paused) {
                    navigate(key);
                    continue;
                }
                if (extras::title || extras::reading) {
                    if (key == SDLK_UP)
                        pressed |= 1;
                    if (key == SDLK_DOWN)
                        pressed |= 2;
                    if (key == SDLK_LEFT)
                        pressed |= 4;
                    if (key == SDLK_RIGHT)
                        pressed |= 8;
                }
                if (extras::reading) {
                    if (key == SDLK_q || key == SDLK_e)
                        pressed |= key == SDLK_q ? 4 : 8;
                    if (key == SDLK_ESCAPE || key == SDLK_x)
                        pressed |= 64;
                    if (key == SDLK_z || enter)
                        pressed |= 32;
                    continue;
                }
                if (extras::simulation() && key == SDLK_ESCAPE) {
                    endCombat(extras::Left);
                    continue;
                }
                if (key == SDLK_p) {
                    pause(true);
                    continue;
                }
                if (key == SDLK_ESCAPE)
                    return false;
                if (key == SDLK_m)
                    nav.request();
                if (key == SDLK_q || key == SDLK_e)
                    zoom(key == SDLK_q ? -1 : 1);
                if (key == SDLK_TAB)
                    radar::selectBase();
                if (key >= SDLK_1 && key <= SDLK_4)
                    radar::selectBase(key - SDLK_1);
                if (key==SDLK_SPACE && (prefs::playing() || extras::fighting))
                    pressed |= 32 | autoFireButton;
                if (key == SDLK_z || enter)
                    pressed |= 32;
                if (key == SDLK_x)
                    pressed |= 64;
            }
            if (ev.type == SDL_CONTROLLERBUTTONDOWN) {
                int b = ev.cbutton.button;
                inputDevice(true);
                if (challengeButton(b)) continue;
                if (extras::watching || extras::cinema::playing) {
                    if (b == SDL_CONTROLLER_BUTTON_DPAD_UP || b == SDL_CONTROLLER_BUTTON_DPAD_DOWN ||
                        b == SDL_CONTROLLER_BUTTON_DPAD_LEFT || b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT)
                        moveMovie = true;
                    if (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_START)
                        leaveMovie = true;
                    if (b == SDL_CONTROLLER_BUTTON_A)
                        confirmMovie = true;
                    continue;
                }
                if (extras::title || extras::reading) {
                    switch (b) {
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        pressed |= 1;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        pressed |= 2;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        pressed |= 4;
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        pressed |= 8;
                        break;
                    }
                }
                if (extras::reading) {
                    if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER || b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
                        pressed |= b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER ? 4 : 8;
                    if (b == SDL_CONTROLLER_BUTTON_A)
                        pressed |= 32;
                    if (b == SDL_CONTROLLER_BUTTON_B)
                        pressed |= 64;
                    continue;
                }
                if (b == SDL_CONTROLLER_BUTTON_START) {
                    if (boot::disk.enabled)
                        boot::disk.enabled = false;
                    else if (paused)
                        navigate(SDLK_p);
                    else
                        pause(true);
                    continue;
                }
                if (b == SDL_CONTROLLER_BUTTON_Y) {
                    prefs::hud = (prefs::hud + 1) % 3;
                    applyOptions();
                    continue;
                }
                if (paused) {
                    switch (b) {
                    case SDL_CONTROLLER_BUTTON_BACK:
                        menu.peek = !menu.prompt;
                        break;
                    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
                        navigate(SDLK_q);
                        break;
                    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
                        navigate(SDLK_e);
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_UP:
                        navigate(SDLK_UP);
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
                        navigate(SDLK_DOWN);
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
                        navigate(SDLK_LEFT);
                        break;
                    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
                        navigate(SDLK_RIGHT);
                        break;
                    case SDL_CONTROLLER_BUTTON_A:
                        navigate(SDLK_RETURN);
                        break;
                    case SDL_CONTROLLER_BUTTON_B:
                        navigate(SDLK_x);
                        break;
                    }
                    continue;
                }
                if (b == SDL_CONTROLLER_BUTTON_BACK)
                    nav.request();
                if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)
                    radar::selectBase();
                if (b == SDL_CONTROLLER_BUTTON_A)
                    padA = true;
                if (b == SDL_CONTROLLER_BUTTON_X)
                    padX = true;
                if (b == SDL_CONTROLLER_BUTTON_B)
                    pressed |= 64;
            }
        }
        if (paused != wasPaused)
            SDL_SetWindowTitle(window,
                               paused ? ("Thunder Force II  |  "+lang::tr("PAUSED")+" (P)").c_str() : "Thunder Force II  |  X68000");
        wasPaused = paused;
        auto k = SDL_GetKeyboardState(nullptr);
        auto held = [&](SDL_GameControllerButton b) { return pad && SDL_GameControllerGetButton(pad, b); };
        int x = pad ? SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) : 0;
        int y = pad ? SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) : 0;
        // Dominant axis with hysteresis for menus. Gameplay keeps both axes.
        bool digital=paused || extras::reading || extras::watching || ranked::overlay() ||
                     ((extras::title || nav.config) && !extras::simulation());
        int direction=0;
        if(digital){
            bool vertical=stick==SDLK_UP || stick==SDLK_DOWN;
            int axis=vertical?y:x;
            if(stick && ((stick==SDLK_UP || stick==SDLK_LEFT)?axis<=-8500:axis>=8500))
                direction=stick;
            else if(std::max(abs(x),abs(y))>=18000)
                direction=abs(y)>=abs(x)?(y<0?SDLK_UP:SDLK_DOWN):(x<0?SDLK_LEFT:SDLK_RIGHT);
            if(direction!=stick)stick=0;
        }
        if (ranked::overlay()) {
            if (!stick && direction) {
                extras::pad = true;
                challengeKey(direction,false);
            }
            stick=direction;
            buttons=0;
            display.render(renderer);
            pace();
            return true;
        }
        if (ranked::screen==ranked::Credits || ranked::starting) {
            buttons=0;
            return true;
        }
        if (extras::cinema::playing) {
            namespace film = extras::cinema;
            if (confirmMovie && !leaveMovie) {
                film::paused = !film::paused;
                clearAudio();
            }
            if (!leaveMovie && !film::paused && !film::done) {
                buttons = 0;
                runFrame();
                ++frame;
                if (device && !film::done)
                    output.queue(device, false, deadline, SDL_GetPerformanceFrequency());
            }
            if (leaveMovie || film::done || frame - extras::checkpoint.clock > 14000) {
                film::close();
                blockAction = true;
                journalHeld = 111;
                clearAudio();
            }
            display.render(renderer);
            pace();
            return true;
        }
        if (extras::watching) {
            if (!stick && direction) {
                extras::pad = true;
                moveMovie = true;
            }
            stick = direction;
            tutorialInput(moveMovie, confirmMovie, leaveMovie);
            return true;
        }
        if (paused && !stick && direction) {
            menu.pad = true;
            navigate(direction);
        }
        stick = direction;
        buttons = pressed;
        if (k[SDL_SCANCODE_UP] || held(SDL_CONTROLLER_BUTTON_DPAD_UP) || (!digital && y < -12000))
            buttons |= 1;
        if (k[SDL_SCANCODE_DOWN] || held(SDL_CONTROLLER_BUTTON_DPAD_DOWN) || (!digital && y > 12000))
            buttons |= 2;
        if (k[SDL_SCANCODE_LEFT] || held(SDL_CONTROLLER_BUTTON_DPAD_LEFT) || (!digital && x < -12000))
            buttons |= 4;
        if (k[SDL_SCANCODE_RIGHT] || held(SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || (!digital && x > 12000))
            buttons |= 8;
        if(digital && !(buttons&15) && direction)
            buttons |= direction==SDLK_UP?1:direction==SDLK_DOWN?2:direction==SDLK_LEFT?4:8;
        bool enter = k[SDL_SCANCODE_RETURN] || k[SDL_SCANCODE_KP_ENTER];
        if (!enter)
            blockReturn = false;
        bool combat = prefs::playing() || extras::fighting;
        if (prefs::playing() && nav.enabled && prefs::focusMove && !prefs::challenge &&
            !extras::simulation() && !paused &&
            (held(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || k[SDL_SCANCODE_LSHIFT] || k[SDL_SCANCODE_RSHIFT]))
            buttons |= focusButton;
        if (k[SDL_SCANCODE_Z] || (enter && !blockReturn && !(SDL_GetModState() & KMOD_ALT)) ||
            (combat && (padX || held(SDL_CONTROLLER_BUTTON_X))))
            buttons |= 32;
        if (padA || held(SDL_CONTROLLER_BUTTON_A) || (combat && k[SDL_SCANCODE_SPACE]))
            buttons |= 32 | (combat ? autoFireButton : 0);
        if (k[SDL_SCANCODE_X] || held(SDL_CONTROLLER_BUTTON_B))
            buttons |= 64;
        if (boot::disk.enabled && (buttons & 32)) {
            boot::disk.enabled = false;
            blockAction = true;
        }
        if (blockAction) {
            if (!(buttons & 96))
                blockAction = false;
            buttons &= ~(96u | autoFireButton);
        }
        if (extras::reading) {
            journalInput();
            if (extras::reading) {
                display.render(renderer);
                pace();
            }
            return true;
        }
        if (extras::simulation()) {
            if (extras::loading)
                buttons = 0;
            if (combatSuspended)
                pace();
            return true;
        }
        if (prefs::rewindAllowed() && !paused && cheats::destination < 0 && prefs::playing() && (trigger[0] || k[SDL_SCANCODE_R]) &&
            (timeline.depth() || rewound)) {
            if (!rewound && device)
                output.endPreview(device);
            if (timeline.stepBack())
                ++rewound;
            display.render(renderer, nullptr, rewound);
            pace();
            return true;
        }
        rewound = 0;
        if (paused) {
            buttons = 0;
            if (device && audio.listening) {
                audio.audition();
                output.queue(device, false, deadline, SDL_GetPerformanceFrequency());
            }
            display.render(renderer, menu.peek ? nullptr : &menu);
            pace();
        }
        return true;
    }
    void present() {
        if (lang::changed || prefs::presetChanged) {
            prefs::presetChanged = false;
            lang::changed = false;
            display.standbyLoaded = false;
            if (portable && !prefs::save())
                SDL_Log("Could not save settings");
        }
        if (prefs::challenge)
            ranked::present();
        if (extras::simulation() && extras::result != extras::None)
            endCombat(extras::result);
        if (ranked::overlay()) {
            blockAction=true;
            clearAudio();
        } else if (extras::watching) {
            clearAudio();
            if (!tutorial::movie.open())
                leaveTutorial(true);
        } else if (extras::reading) {
            journalHeld = 111;
            blockAction = true;
            clearAudio();
        } else if (device && !extras::loading)
            output.queue(device, false, deadline, SDL_GetPerformanceFrequency());
        display.render(renderer);
        pace();
    }
    void pace() {
        auto freq = SDL_GetPerformanceFrequency();
        deadline += freq * ticks / clockHz;
        auto now = SDL_GetPerformanceCounter();
        if (deadline > now)
            SDL_Delay((deadline - now) * 1000 / freq);
        else if (now - deadline > freq / 8)
            deadline = now;
    }
    ~Window() {
        if (device)
            SDL_CloseAudioDevice(device);
        if (pad)
            SDL_GameControllerClose(pad);
        display.close();
        if (renderer)
            SDL_DestroyRenderer(renderer);
        if (window)
            SDL_DestroyWindow(window);
        SDL_Quit();
    }
};
