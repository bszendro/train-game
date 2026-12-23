#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "track_draw.hpp"
#include "train/app.hpp"
#include "train/camera.hpp"
#include "train/drive_box.hpp"
#include "train/gamemap.hpp"
#include "train/locomotive.hpp"
#include "train/script.hpp"

namespace {

constexpr double kScriptedDt = 1.0 / 60.0;  // sim seconds per frame in a scripted run
constexpr int kScriptedWidth = 800;
constexpr int kScriptedHeight = 600;
constexpr int kExitBadUsage = 2;

struct Options {
    int width = train::kDefaultWindowWidth;
    int height = train::kDefaultWindowHeight;
    bool windowGiven = false;
    bool scripted = false;
    std::string script;
    std::string gamemap;  // empty = default.json beside the executable
    double fixedDt = 0;   // seconds per frame; 0 = measured
};

enum class Screen { Menu, Game, Error };

// Everything the state dump reports. Later tickets add fields.
struct State {
    Screen screen = Screen::Menu;
    long frame = 0;
    double time = 0.0;
    std::optional<train::GameMap> map;
    std::optional<train::Locomotive> loco;  // set when the game screen opens
    train::Camera camera;                   // set when the game screen opens
    std::string mapFile;
    std::string error;  // message shown by the error popup (Screen::Error)
    std::string display;  // display diagnostics, refreshed every frame (lines for the dump)
    std::string pieceImages;  // piece types drawn from an image, comma-separated
    bool overlay = true;  // the calibration overlay over image-drawn pieces (key O)
};

// A piece type's image file, beside the executable, and its hand-measured record (spec
// png-track-pieces, decision 3): image size, joint A's pixel, the heading it points out of the
// image (12 = left) and the scale, 2123 px between the rail ends for 250 mm.
struct PieceImageFile {
    const char* type;
    const char* file;
    train::PieceImage image;
};
const PieceImageFile kPieceImageFiles[] = {
    {"G250", "assets/track/G250.png", {{2241, 415}, {58.5, 199}, 12, 2123.0 / 250.0}},
};

// Loads each piece image into a texture. A file that is missing or won't load prints a warning
// and its piece type stays procedural.
TrackImages loadPieceImages(SDL_Renderer* renderer, const std::string& base,
                            std::vector<SDL_Texture*>& textures) {
    TrackImages images;
    for (const PieceImageFile& f : kPieceImageFiles) {
        const std::string path = base + f.file;
        SDL_Surface* surface = SDL_LoadPNG(path.c_str());
        SDL_Texture* texture = surface ? SDL_CreateTextureFromSurface(renderer, surface) : nullptr;
        if (surface) SDL_DestroySurface(surface);
        if (!texture) {
            std::fprintf(stderr, "warning: piece image '%s': %s; %s is drawn procedurally\n",
                         path.c_str(), SDL_GetError(), f.type);
            continue;
        }
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
        textures.push_back(texture);
        images[f.type] = {f.image, ImTextureID(reinterpret_cast<intptr_t>(texture))};
    }
    return images;
}

bool parseWindow(const char* text, int& w, int& h) {
    char* end = nullptr;
    long a = std::strtol(text, &end, 10);
    if (end == text || (*end != 'x' && *end != 'X')) return false;
    const char* rest = end + 1;
    long b = std::strtol(rest, &end, 10);
    if (end == rest || *end != '\0') return false;
    if (a < 1 || b < 1 || a > 16384 || b > 16384) return false;
    w = static_cast<int>(a);
    h = static_cast<int>(b);
    return true;
}

// Returns false (after printing why) on bad usage.
bool parseArgs(int argc, char** argv, Options& o) {
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--window" && i + 1 < argc) {
            if (!parseWindow(argv[++i], o.width, o.height)) {
                std::fprintf(stderr, "error: --window expects WxH, got '%s'\n", argv[i]);
                return false;
            }
            o.windowGiven = true;
        } else if (a == "--gamemap" && i + 1 < argc) {
            o.gamemap = argv[++i];
        } else if (a == "--fixed-dt" && i + 1 < argc) {
            char* end = nullptr;
            o.fixedDt = std::strtod(argv[++i], &end);
            if (end == argv[i] || *end != '\0' || !(o.fixedDt > 0)) {
                std::fprintf(stderr, "error: --fixed-dt expects a positive number of seconds, got '%s'\n",
                             argv[i]);
                return false;
            }
        } else if (a == "--script" && i + 1 < argc) {
            o.script = argv[++i];
            o.scripted = true;
        } else {
            std::fprintf(stderr, "error: unknown or incomplete argument '%s'\n", a.c_str());
            return false;
        }
    }
    if (o.scripted && o.fixedDt == 0) o.fixedDt = kScriptedDt;
    if (o.scripted && !o.windowGiven) {
        o.width = kScriptedWidth;
        o.height = kScriptedHeight;
    }
    return true;
}

std::string withTxtExtension(const std::string& file) {
    auto dot = file.find_last_of('.');
    auto slash = file.find_last_of("/\\");
    if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return file + ".txt";
    return file.substr(0, dot) + ".txt";
}

const char* screenName(Screen s) {
    switch (s) {
        case Screen::Menu: return "menu";
        case Screen::Game: return "game";
        case Screen::Error: return "error";
    }
    return "?";
}

bool writeDump(const std::string& file, const State& s) {
    std::ofstream out(file);
    if (!out) {
        std::fprintf(stderr, "error: cannot write dump '%s'\n", file.c_str());
        return false;
    }
    out << "screen=" << screenName(s.screen) << "\n";
    if (s.screen == Screen::Error) {
        std::string error = s.error;  // the dump is line-based: keep the message on one line
        std::replace_if(error.begin(), error.end(), [](char c) { return c == '\n' || c == '\r'; }, ' ');
        out << "error=" << error << "\n";
    }
    out << "gamemap=" << s.mapFile << "\n";
    if (s.map) out << "pieces=" << s.map->layout.pieces().size() << "\n";
    if (s.screen == Screen::Game && s.map) {
        out << train::describe(s.camera);
        out << train::describeSwitches(s.map->layout);
    }
    if (s.screen == Screen::Game && s.map && s.loco) {
        out << train::describe(s.map->layout, *s.loco);
    }
    out << "piece_images=" << (s.pieceImages.empty() ? "none" : s.pieceImages) << "\n";
    out << "overlay=" << (s.overlay ? "on" : "off") << "\n";
    out << s.display;
    out << "frame=" << s.frame << "\n";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", s.time);
    out << "time=" << buf << "\n";
    return static_cast<bool>(out);
}

bool saveShot(SDL_Renderer* renderer, const train::Shot& shot, const State& s) {
    SDL_Rect rect{};
    const SDL_Rect* rectPtr = nullptr;
    int ow = 0, oh = 0;
    SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
    if (shot.region) {
        rect = {shot.region->x, shot.region->y, shot.region->w, shot.region->h};
        if (rect.x < 0 || rect.y < 0 || rect.w < 1 || rect.h < 1 || rect.x + rect.w > ow ||
            rect.y + rect.h > oh) {
            std::fprintf(stderr, "error: shot region %d %d %d %d is outside the %dx%d frame\n",
                         rect.x, rect.y, rect.w, rect.h, ow, oh);
            return false;
        }
        rectPtr = &rect;
    }
    SDL_Surface* surface = SDL_RenderReadPixels(renderer, rectPtr);
    if (!surface) {
        std::fprintf(stderr, "error: SDL_RenderReadPixels: %s\n", SDL_GetError());
        return false;
    }
    bool ok = SDL_SavePNG(surface, shot.file.c_str());
    if (!ok) std::fprintf(stderr, "error: SDL_SavePNG '%s': %s\n", shot.file.c_str(), SDL_GetError());
    SDL_DestroySurface(surface);
    return ok && writeDump(withTxtExtension(shot.file), s);
}

// Held pan keys (arrows and WASD) and Shift, from key events so scripted keydown/keyup work too.
struct Input {
    train::PanKeys pan;
    bool shift = false;
};

void trackKey(Input& in, SDL_Keycode key, bool down) {
    switch (key) {
        case SDLK_LEFT: case SDLK_A: in.pan.left = down; break;
        case SDLK_RIGHT: case SDLK_D: in.pan.right = down; break;
        case SDLK_UP: case SDLK_W: in.pan.up = down; break;
        case SDLK_DOWN: case SDLK_S: in.pan.down = down; break;
        case SDLK_LSHIFT: case SDLK_RSHIFT: in.shift = down; break;
        default: break;
    }
}

// SDL key names, plus one-word names for the Shift keys (SDL's "Left Shift" has a space, which a
// script can't hold).
SDL_Keycode keyFromName(const std::string& name) {
    if (name == "LShift") return SDLK_LSHIFT;
    if (name == "RShift") return SDLK_RSHIFT;
    return SDL_GetKeyFromName(name.c_str());
}

SDL_WindowID g_windowId = 0;  // injected key events must name our window, or ImGui drops them

void pushKey(SDL_Keycode key, bool down) {
    SDL_Event e{};
    e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    e.key.windowID = g_windowId;
    e.key.key = key;
    e.key.scancode = SDL_GetScancodeFromKey(key, nullptr);
    e.key.down = down;
    SDL_PushEvent(&e);
}

// A left click at a window point: the pointer moves there (ImGui takes the position from motion
// events), then the button goes down and up.
void pushClick(float x, float y) {
    SDL_Event move{};
    move.type = SDL_EVENT_MOUSE_MOTION;
    move.motion.windowID = g_windowId;
    move.motion.x = x;
    move.motion.y = y;
    SDL_PushEvent(&move);
    for (bool down : {true, false}) {
        SDL_Event e{};
        e.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = g_windowId;
        e.button.button = SDL_BUTTON_LEFT;
        e.button.down = down;
        e.button.clicks = 1;
        e.button.x = x;
        e.button.y = y;
        SDL_PushEvent(&e);
    }
}

// Loads the GameMap file. On failure the error popup opens over the menu.
bool loadMap(const std::string& file, State& state) {
    train::LoadResult r = train::loadGameMapFile(file);
    if (!r.ok()) {
        std::fprintf(stderr, "error: GameMap '%s': %s\n", file.c_str(), r.error.c_str());
        state.mapFile = file;
        state.map.reset();
        state.loco.reset();
        state.error = r.error;
        state.screen = Screen::Error;
        return false;
    }
    state.map = std::move(r.map);
    state.mapFile = file;
    return true;
}

constexpr float kMenuTitleSize = 44.0f;
constexpr float kMenuButtonWidth = 220.0f;

// Draws the centred menu. `focusStart` is true on the first frame after the menu opens.
void drawMenu(State& state, const std::string& mapFile, bool& focusStart, bool& running) {
    ImGuiIO& io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_AlwaysAutoResize;
    if (focusStart) ImGui::SetNextWindowFocus();
    if (ImGui::Begin("Menu", nullptr, flags)) {
        ImGui::PushFont(nullptr, kMenuTitleSize);
        const float titleW = ImGui::CalcTextSize(train::kWindowTitle).x;
        ImGui::SetCursorPosX((ImGui::GetWindowWidth() - titleW) * 0.5f);
        ImGui::TextUnformatted(train::kWindowTitle);
        ImGui::PopFont();
        ImGui::Spacing();
        const ImVec2 size(kMenuButtonWidth, 0.0f);
        if (focusStart) {
            ImGui::SetKeyboardFocusHere();
            focusStart = false;
        }
        const float indent = (ImGui::GetWindowWidth() - kMenuButtonWidth) * 0.5f;
        ImGui::SetCursorPosX(indent);
        if (ImGui::Button("Start", size) && loadMap(mapFile, state)) {
            state.screen = Screen::Game;
            state.loco.reset();  // Start always puts the locomotive back at its start
            if (state.map->train)
                // The loader checked that the rear bogie is on the track.
                state.loco = train::placeLocomotive(state.map->layout, state.map->train->start,
                                                    state.map->train->speed, train::kBogieSpacing);
            // The view starts on the front bogie's start point (or the GameMap's middle).
            train::Vec2 target{state.map->size.x * 0.5, state.map->size.y * 0.5};
            if (state.loco) target = train::poseAt(state.map->layout, state.loco->front).pos;
            const ImVec2 d = ImGui::GetIO().DisplaySize;
            state.camera =
                train::makeCamera(target, state.map->size, {d.x, d.y}, train::kPointsPerMm);
        }
        ImGui::SetCursorPosX(indent);
        if (ImGui::Button("Quit", size)) running = false;
    }
    ImGui::End();
}

// The modal "Can't load GameMap" popup. OK, Return or Esc close it and return to the menu.
void drawErrorPopup(State& state, bool& focusStart) {
    ImGuiIO& io = ImGui::GetIO();
    if (!ImGui::IsPopupOpen("Can't load GameMap")) ImGui::OpenPopup("Can't load GameMap");
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(io.DisplaySize.x * 0.8f, FLT_MAX));
    if (ImGui::BeginPopupModal("Can't load GameMap", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        ImGui::PushTextWrapPos(io.DisplaySize.x * 0.7f);
        ImGui::TextWrapped("File: %s", state.mapFile.c_str());
        ImGui::Spacing();
        ImGui::TextWrapped("%s", state.error.c_str());
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        // The Return that pressed Start is still down in the frame the popup opens: ignore keys then.
        const bool appearing = ImGui::IsWindowAppearing();
        if (appearing) ImGui::SetKeyboardFocusHere();
        bool close = ImGui::Button("OK", ImVec2(kMenuButtonWidth * 0.5f, 0.0f));
        close |= !appearing && (ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
                                ImGui::IsKeyPressed(ImGuiKey_Enter, false) ||
                                ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false));
        if (close) {
            ImGui::CloseCurrentPopup();
            state.screen = Screen::Menu;
            focusStart = true;
        }
        ImGui::EndPopup();
    }
}

// Runs the parsed script one frame at a time.
class ScriptRunner {
public:
    explicit ScriptRunner(std::vector<train::Command> commands) : commands_(std::move(commands)) {}

    bool finished() const { return next_ >= commands_.size() && remaining_ == 0; }

    // Called once per frame after drawing, before present. Returns false on failure.
    bool step(SDL_Renderer* renderer, const State& state) {
        if (remaining_ > 0 && --remaining_ > 0) return true;
        while (next_ < commands_.size()) {
            const train::Command& c = commands_[next_++];
            if (const auto* w = std::get_if<train::Wait>(&c)) {
                if (w->frames > 0) {
                    remaining_ = w->frames;
                    return true;
                }
            } else if (const auto* k = std::get_if<train::Key>(&c)) {
                pushKey(keyFromName(k->name), true);
                pushKey(keyFromName(k->name), false);
            } else if (const auto* kd = std::get_if<train::KeyDown>(&c)) {
                pushKey(keyFromName(kd->name), true);
            } else if (const auto* ku = std::get_if<train::KeyUp>(&c)) {
                pushKey(keyFromName(ku->name), false);
            } else if (const auto* sc = std::get_if<train::Scroll>(&c)) {
                SDL_Event e{};
                e.type = SDL_EVENT_MOUSE_WHEEL;
                e.wheel.x = static_cast<float>(sc->dx);
                e.wheel.y = static_cast<float>(sc->dy);
                SDL_PushEvent(&e);
            } else if (const auto* cl = std::get_if<train::Click>(&c)) {
                pushClick(static_cast<float>(cl->x), static_cast<float>(cl->y));
            } else if (const auto* shot = std::get_if<train::Shot>(&c)) {
                if (!saveShot(renderer, *shot, state)) return false;
            } else if (const auto* d = std::get_if<train::Dump>(&c)) {
                if (!writeDump(d->file, state)) return false;
            }
        }
        return true;
    }

private:
    std::vector<train::Command> commands_;
    std::size_t next_ = 0;
    int remaining_ = 0;
};

// Key names are the game's business, so they are checked here, before any window opens.
bool checkKeyNames(const std::vector<train::Command>& commands) {
    auto check = [](const std::string& name) {
        if (keyFromName(name) != SDLK_UNKNOWN) return true;
        std::fprintf(stderr, "error: unknown key name '%s'\n", name.c_str());
        return false;
    };
    for (const auto& c : commands) {
        if (const auto* k = std::get_if<train::Key>(&c); k && !check(k->name)) return false;
        if (const auto* k = std::get_if<train::KeyDown>(&c); k && !check(k->name)) return false;
        if (const auto* k = std::get_if<train::KeyUp>(&c); k && !check(k->name)) return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Options opts;
    if (!parseArgs(argc, argv, opts)) return kExitBadUsage;

    std::vector<train::Command> commands;
    if (opts.scripted) {
        train::ParseResult parsed = train::parseScript(opts.script);
        if (!parsed.ok()) {
            std::fprintf(stderr, "error: bad --script: %s\n", parsed.error.c_str());
            return kExitBadUsage;
        }
        if (!checkKeyNames(parsed.commands)) return kExitBadUsage;
        commands = std::move(parsed.commands);
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow(train::kWindowTitle, opts.width, opts.height,
                                          SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    SDL_Renderer* renderer = window ? SDL_CreateRenderer(window, nullptr) : nullptr;
    if (!renderer) {
        std::fprintf(stderr, "Window/renderer creation failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    g_windowId = SDL_GetWindowID(window);
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigNavCursorVisibleAlways = true;  // Start shows as focused from the first frame
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);

    const char* basePath = SDL_GetBasePath();
    const std::string base = basePath ? basePath : "";
    std::string mapFile = opts.gamemap;
    if (mapFile.empty()) mapFile = base + "gamemaps/default.json";
    std::vector<SDL_Texture*> textures;
    const TrackImages pieceImages = loadPieceImages(renderer, base, textures);
    bool focusStart = true;
    ScriptRunner runner(std::move(commands));
    State state;
    for (const auto& [type, image] : pieceImages)
        state.pieceImages += (state.pieceImages.empty() ? "" : ",") + type;
    int exitCode = 0;
    bool running = true;
    Input input;
    Screen lastScreen = state.screen;
    const train::CameraSettings cameraSettings;  // 1000 pt/s keys, 40 pt per wheel unit
    Uint64 last = SDL_GetTicksNS();
    while (running) {
        // Measure the step first, so key panning is applied before this frame is drawn.
        // The fixed step when given (always with --script), measured otherwise.
        Uint64 now = SDL_GetTicksNS();
        double dt = opts.fixedDt > 0
                        ? opts.fixedDt
                        : std::min(static_cast<double>(now - last) * 1e-9, train::kMaxDt);
        last = now;
        // A screen change (Start, back to the menu) drops held keys, so a key-up that went to
        // another screen can't leave the camera panning.
        if (state.screen != lastScreen) {
            input = Input{};
            lastScreen = state.screen;
        }
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT) running = false;
            if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP)
                trackKey(input, event.key.key, event.key.down);
            if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) input = Input{};
            if (state.screen == Screen::Game && state.map) {
                // The window size, as io.DisplaySize is only refreshed by NewFrame below.
                int ww = 0, wh = 0;
                SDL_GetWindowSize(window, &ww, &wh);
                const train::Vec2 view{double(ww), double(wh)};
                if (event.type == SDL_EVENT_MOUSE_WHEEL) {
                    // Shift from key events (scripted keydown LShift) or the live modifier state
                    // (right whatever the event order, or a Shift key-up lost with the focus).
                    const bool shift = input.shift || (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
                    train::panByWheel(state.camera, event.wheel.x, event.wheel.y, shift,
                                      cameraSettings, state.map->size, view);
                }
                if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                    event.button.button == SDL_BUTTON_LEFT) {
                    const train::Vec2 world = train::screenToWorld(
                        state.camera, {event.button.x, event.button.y}, view);
                    train::Layout& layout = state.map->layout;
                    if (const auto box = train::driveBoxAt(layout, world, train::kDriveBoxSlack))
                        train::requestThrow(layout, *box, state.loco);
                }
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
                !event.key.repeat && state.screen == Screen::Game) {
                state.screen = Screen::Menu;
                input = Input{};
                focusStart = true;
            }
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_O && !event.key.repeat &&
                state.screen == Screen::Game)
                state.overlay = !state.overlay;
        }
        if (state.screen == Screen::Game && state.map) {
            // On resize the same world point stays at the centre, then clamps again.
            int ww = 0, wh = 0;
            SDL_GetWindowSize(window, &ww, &wh);
            const train::Vec2 view{double(ww), double(wh)};
            train::resizeView(state.camera, state.map->size, view);
            train::panByKeys(state.camera, input.pan, dt, cameraSettings, state.map->size, view);
        }
        SDL_SetRenderDrawColor(renderer, train::kFeltGreen.r, train::kFeltGreen.g,
                               train::kFeltGreen.b, 255);
        SDL_RenderClear(renderer);

        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        {
            int ow = 0, oh = 0, ww = 0, wh = 0;
            SDL_GetCurrentRenderOutputSize(renderer, &ow, &oh);
            SDL_GetWindowSize(window, &ww, &wh);
            float rsx = 1.f, rsy = 1.f;
            SDL_GetRenderScale(renderer, &rsx, &rsy);
            char buf[512];
            std::snprintf(buf, sizeof buf,
                          "window_pt=%dx%d\nrender_output_px=%dx%d\npixel_density=%.3f\n"
                          "render_scale=%.3fx%.3f\nimgui_display_size=%.1fx%.1f\n"
                          "imgui_framebuffer_scale=%.3fx%.3f\nimgui_font_tex=%s\n",
                          ww, wh, ow, oh, SDL_GetWindowPixelDensity(window), rsx, rsy,
                          io.DisplaySize.x, io.DisplaySize.y, io.DisplayFramebufferScale.x,
                          io.DisplayFramebufferScale.y,
                          io.Fonts->TexData && io.Fonts->TexData->Status == ImTextureStatus_OK
                              ? "ok" : "not-uploaded");
            state.display = buf;
        }
        if (state.screen == Screen::Menu || state.screen == Screen::Error)
            drawMenu(state, mapFile, focusStart, running);
        if (state.screen == Screen::Error) drawErrorPopup(state, focusStart);
        if (state.screen == Screen::Game && state.map) {
            const DrawTarget target{ImGui::GetBackgroundDrawList(), state.camera.centre,
                                    io.DisplaySize, SDL_GetWindowPixelDensity(window),
                                    state.camera.pointsPerMm};
            drawTrack(target, state.map->layout, pieceImages, state.overlay);
            drawDriveBoxes(target, state.map->layout);
            if (state.loco)
                drawLocomotive(target, state.map->layout, *state.loco);
        }
        ImGui::Render();
        // On a HiDPI display the renderer works in pixels and ImGui in points: the backend
        // expects the app to scale (as in Dear ImGui's SDL3 renderer example). Back to 1
        // afterwards, so screenshots and the scripted shot regions stay in pixels.
        SDL_SetRenderScale(renderer, io.DisplayFramebufferScale.x, io.DisplayFramebufferScale.y);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);

        if (opts.scripted) {
            if (!runner.step(renderer, state)) {
                exitCode = 1;
                running = false;
            } else if (runner.finished()) {
                running = false;
            }
        }
        SDL_RenderPresent(renderer);

        // Advance sim time.
        if (state.screen == Screen::Game && state.map && state.loco)
            train::step(state.map->layout, *state.loco, dt);
        state.time += dt;
        ++state.frame;
    }

    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    for (SDL_Texture* texture : textures) SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exitCode;
}
