// The level editor's window, worked by simulated clicks and keys.
#include "desktop/editor.hpp"
#include <cstdio>
#include <filesystem>
#include <initializer_list>
#include <random>
#include <string>
using namespace cow;
static bool ok = true;
#define CHECK(x)                                                                                   \
    if (!(x)) {                                                                                    \
        std::fprintf(stderr, "Failed line %d: %s\n", __LINE__, #x);                                \
        ok = false;                                                                                \
    }
static void key(SDL_Keycode code, SDL_Keymod mod = SDL_KMOD_NONE) {
    SDL_Event event{};
    event.type = SDL_EVENT_KEY_DOWN;
    event.key.key = code;
    event.key.mod = mod;
    event.key.down = true;
    SDL_PushEvent(&event);
}
static void words(const char *text) {
    SDL_Event event{};
    event.type = SDL_EVENT_TEXT_INPUT;
    event.text.text = text;
    SDL_PushEvent(&event);
}
// The window shows each pixel of the editor as 3 by 3.
static void button(bool down, int x, int y, Uint8 which = SDL_BUTTON_LEFT) {
    SDL_Event event{};
    event.type = down ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
    event.button.button = which;
    event.button.down = down;
    event.button.x = 3.f * x + 1;
    event.button.y = 3.f * (y + hud) + 1;
    SDL_PushEvent(&event);
}
static void moveTo(int x, int y) {
    SDL_Event event{};
    event.type = SDL_EVENT_MOUSE_MOTION;
    event.motion.x = 3.f * x + 1;
    event.motion.y = 3.f * (y + hud) + 1;
    SDL_PushEvent(&event);
}
static void click(int x, int y, Uint8 which = SDL_BUTTON_LEFT) {
    button(true, x, y, which);
    button(false, x, y, which);
}
int main() {
    const auto folder = std::filesystem::temp_directory_path() / ("cow-window-" + std::to_string(std::random_device{}()));
    std::filesystem::create_directory(folder);
    const std::string path = (folder / "levels.txt").string();
    SDL_Window *window = nullptr;
    SDL_Renderer *renderer = nullptr;
    if (!SDL_Init(SDL_INIT_VIDEO) ||
        !SDL_CreateWindowAndRenderer("Test", 3 * editorWidth, 3 * screenHeight, 0, &window, &renderer)) {
        std::fprintf(stderr, "%s\n", SDL_GetError());
        return 1;
    }
    {
        Editor editor;
        CHECK(editor.open(path));
        // Paint some mud, pick a calf and a dog and place them, then play for a moment.
        click(width + 104, 24);
        button(true, 100, 40);
        moveTo(150, 40);
        button(false, 150, 40);
        click(width + 60, thingsTop + 12);
        click(60, 60);
        click(width + 12, thingsTop + 50);
        click(250, 60);
        key(SDLK_P);
        key(SDLK_RETURN);
        key(SDLK_ESCAPE); // Back from playing
        // A letter typed in a name is not a command.
        key(SDLK_N);
        key(SDLK_P);
        for (int i = 0; i < 9; ++i)
            key(SDLK_BACKSPACE);
        words("Pond");
        key(SDLK_RETURN);
        key(SDLK_C);
        key(SDLK_F1);
        key(SDLK_P); // Only closes the help
        key(SDLK_ESCAPE); // Not saved
        key(SDLK_S, SDL_KMOD_LGUI);
        click(250, 60, SDL_BUTTON_RIGHT);
        key(SDLK_P); // There are no foes left to play against.
        key(SDLK_Z, SDL_KMOD_LCTRL);
        // Manage levels, then put things back as they were saved.
        key(SDLK_D);
        key(SDLK_D, SDL_KMOD_LGUI);
        key(SDLK_N, SDL_KMOD_LGUI);
        key(SDLK_PAGEUP, SDL_KMOD_LSHIFT);
        key(SDLK_BACKSPACE, SDL_KMOD_LGUI);
        key(SDLK_S);
        key(SDLK_S);
        for (int i = 0; i < 5; ++i)
            key(SDLK_Z, SDL_KMOD_LGUI);
        key(SDLK_E);
        key(SDLK_ESCAPE); // Only stops the estimate
        key(SDLK_ESCAPE);
        CHECK(EditorWindow(window, renderer, editor, 65536).run(false));
        CHECK(editor.pages() == 1);
        CHECK(!editor.unsaved() && editor.level().foes == 1 && editor.level().calves == 1);
        CHECK(editor.level().field.tiles[2 * tileColumns + 6] == Tile::Mud);
        CHECK(editor.level().field.tiles[2 * tileColumns + 9] == Tile::Mud);
        SDL_Event left;
        CHECK(!SDL_PollEvent(&left) || left.type < SDL_EVENT_KEY_DOWN || left.type > SDL_EVENT_MOUSE_WHEEL);
    }
    {
        // Closing the window while playing warns about unsaved changes too.
        Editor editor;
        CHECK(editor.open(path) && std::string(editor.level().name) == "Pond");
        CHECK(editor.level().threats[0].type == FoeType::Dog);
        click(100, 40);
        key(SDLK_P);
        SDL_Event close{};
        close.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&close);
        SDL_PushEvent(&close);
        CHECK(EditorWindow(window, renderer, editor, 16).run(false));
        CHECK(editor.unsaved());
    }
    {
        // Mix some tiles, and let an estimate finish.
        Editor editor;
        CHECK(editor.open(path));
        SDL_SetModState(SDL_KMOD_LSHIFT);
        click(width + 104, 24);
        click(width + 104, 24);
        click(width + 104, 24, SDL_BUTTON_RIGHT);
        key(SDLK_E);
        // Three seconds is plenty, and closing the window then stops the test.
        const SDL_TimerID timer = SDL_AddTimer(
            3000,
            [](void *, SDL_TimerID, Uint32) -> Uint32 {
                SDL_Event close{};
                close.type = SDL_EVENT_QUIT;
                SDL_PushEvent(&close);
                return 0;
            },
            nullptr);
        CHECK(timer);
        CHECK(EditorWindow(window, renderer, editor, 16).run(false));
        SDL_SetModState(SDL_KMOD_NONE);
        CHECK(editor.mix[int(Tile::Mud)] == 1 && !editor.unsaved());
        CHECK(editor.message.starts_with("Wins "));
    }
    {
        // Editing in between must not change how the same level looks when played.
        const auto look = [&] {
            Game game;
            CHECK(play<16>(renderer, game, true) == Ending::Tested);
            SDL_Surface *surface = SDL_RenderReadPixels(renderer, nullptr);
            CHECK(surface);
            std::string pixels;
            if (surface)
                pixels.assign(static_cast<char *>(surface->pixels), size_t(surface->pitch) * surface->h);
            SDL_DestroySurface(surface);
            return pixels;
        };
        const std::string first = look();
        Editor editor;
        CHECK(editor.open(path));
        static Canvas<16> canvas;
        static uint16_t memory[Surface<16>::words];
        EditorArt<16>(canvas).tools(memory, editor);
        CHECK(look() == first && !first.empty());
    }
    {
        // Quitting in the middle of a stroke gives the warning too.
        Editor editor;
        CHECK(editor.open(path));
        click(width + 8, 24);
        button(true, 100, 100);
        moveTo(140, 100);
        key(SDLK_ESCAPE);
        key(SDLK_N); // Still here
        words("s");
        key(SDLK_RETURN);
        key(SDLK_ESCAPE);
        key(SDLK_ESCAPE);
        CHECK(EditorWindow(window, renderer, editor, 16).run(false));
        CHECK(std::string(editor.level().name) == "Ponds");
        SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::filesystem::remove_all(folder);
    return ok ? 0 : 1;
}
