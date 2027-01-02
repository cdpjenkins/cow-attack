#pragma once
#include "desktop/play.hpp"
#include "editor/draw.hpp"
#include "editor/trial.hpp"
#include <cmath>
#include <optional>

namespace cow {
constexpr int editorWidth = width + toolsWidth;

// The level editor's window
class EditorWindow {
    SDL_Window *window;
    SDL_Renderer *renderer;
    Editor &editor;
    int colours;
    int x = -1, y = -1; // Where the mouse is on the field
    bool help = false, danger = false, leaving = false, stale = true;
    std::optional<Trial> trial; // While estimating
    Estimate last;              // The one before, and the level it was for
    std::string lastName;

    template <int Colours> bool draw() {
        static Picture<Colours> field, tools;
        if (!field.texture && !(field.init(renderer) && tools.init(renderer)))
            return false;
        EditorArt<Colours>(field.canvas).field(field.memory, editor, x, y, help, danger);
        EditorArt<Colours>(tools.canvas).tools(tools.memory, editor);
        const SDL_FRect left{0, 0, width, screenHeight}, part{0, 0, toolsWidth, screenHeight},
            right{width, 0, toolsWidth, screenHeight};
        return field.update() && tools.update() && SDL_RenderClear(renderer) &&
               SDL_RenderTexture(renderer, field.texture, nullptr, &left) &&
               SDL_RenderTexture(renderer, tools.texture, &part, &right) && SDL_RenderPresent(renderer);
    }
    bool layOut() {
        stale = true;
        SDL_ShowCursor();
        return SDL_SetRenderLogicalPresentation(renderer, editorWidth, screenHeight,
                                                SDL_LOGICAL_PRESENTATION_LETTERBOX);
    }
    void point(float across, float down) {
        SDL_RenderCoordinatesFromWindow(renderer, across, down, &across, &down);
        x = int(std::floor(across));
        y = int(std::floor(down)) - hud;
    }
    void enter(Editor::Entry what) {
        editor.enter(what);
        if (editor.entry != Editor::Entry::None)
            SDL_StartTextInput(window);
    }
    // Finish typing, if that is what is going on.
    void finish(bool keep) {
        if (editor.entry == Editor::Entry::None)
            return;
        editor.finish(keep);
        SDL_StopTextInput(window);
    }
    // Leave at once if everything is saved, or the second time.
    bool leave() {
        editor.release(); // Count a stroke that is still going on.
        if (!editor.unsaved() || leaving)
            return true;
        leaving = true;
        editor.message = "Not saved   Do that again to quit without saving";
        return false;
    }
    void estimate() {
        if (const char *problem = flaw(editor.level()))
            editor.message = std::string("Not yet   ") + problem;
        else
            trial.emplace(editor.level());
    }
    // Play for a moment, then let the window catch up.
    void goOn() {
        const Uint64 stop = SDL_GetTicks() + 30;
        while (!trial->done() && SDL_GetTicks() < stop)
            trial->play();
        stale = true;
        if (!trial->done()) {
            editor.message = "Trying it out   " + std::to_string(trial->result.games) + " of " +
                             std::to_string(Trial::games);
            return;
        }
        const std::string name = editor.level().name;
        editor.message = describe(trial->result, name == lastName ? last : Estimate{});
        last = trial->result;
        lastName = name;
        trial.reset();
    }
    // Anything the user does stops an estimate, as the level may be about to change.
    bool interrupt() {
        if (!trial)
            return false;
        trial.reset();
        editor.message = "Stopped";
        return true;
    }
    bool tryOut(Ending &ending, bool smoke = false) {
        editor.release();
        if (const char *problem = flaw(editor.level())) {
            editor.message = std::string("Not yet   ") + problem;
            return true;
        }
        const std::string text = editor.alone();
        if (choose(text.data(), long(text.size()))) {
            editor.message = "This level cannot be played";
            return true;
        }
        Game game(SDL_GetTicksNS());
        SDL_HideCursor();
        ending = colours == 16    ? play<16>(renderer, game, smoke)
                 : colours == 256 ? play<256>(renderer, game, smoke)
                                  : play<65536>(renderer, game, smoke);
        return ending != Ending::Error && layOut();
    }
    // Returns false to quit.
    bool key(const SDL_KeyboardEvent &press, Ending &ending) {
        const bool command = press.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI);
        const bool shifted = press.mod & SDL_KMOD_SHIFT;
        if (interrupt() && press.key == SDLK_ESCAPE)
            return true;
        if (editor.entry != Editor::Entry::None) {
            if (press.key == SDLK_RETURN || press.key == SDLK_KP_ENTER)
                finish(true);
            else if (press.key == SDLK_ESCAPE)
                finish(false);
            else if (press.key == SDLK_BACKSPACE)
                editor.rubOut();
            else if (command && press.key == SDLK_S) {
                finish(true);
                editor.save();
            }
            return true;
        }
        if (help) {
            help = false;
            return true;
        }
        if (press.key != SDLK_ESCAPE)
            leaving = false;
        if (command) {
            if (press.key == SDLK_Z)
                shifted ? editor.redo() : editor.undo();
            else if (press.key == SDLK_Y)
                editor.redo();
            else if (press.key == SDLK_S)
                editor.save();
            else if (press.key == SDLK_N)
                editor.insert(false);
            else if (press.key == SDLK_D)
                editor.insert(true);
            else if (press.key == SDLK_BACKSPACE || press.key == SDLK_DELETE)
                editor.discard();
            return true;
        }
        switch (press.key) {
        case SDLK_ESCAPE:
            return !leave();
        case SDLK_P:
            return tryOut(ending);
        case SDLK_N:
            enter(Editor::Entry::Name);
            break;
        case SDLK_H:
            enter(Editor::Entry::Hint);
            break;
        case SDLK_K:
            editor.recolourHint();
            break;
        case SDLK_R:
            editor.turn(x, y);
            break;
        case SDLK_MINUS:
        case SDLK_KP_MINUS:
            editor.bury(-1);
            break;
        case SDLK_EQUALS:
        case SDLK_PLUS:
        case SDLK_KP_PLUS:
            editor.bury(1);
            break;
        case SDLK_PAGEUP:
            shifted ? editor.shift(-1) : editor.go(-1);
            break;
        case SDLK_PAGEDOWN:
            shifted ? editor.shift(1) : editor.go(1);
            break;
        case SDLK_E:
            estimate();
            break;
        case SDLK_D:
            danger = !danger;
            editor.message = danger ? "Mr Cow is hit if his middle crosses a red circle   Snakes strike to gold" : "";
            break;
        case SDLK_X:
            editor.launch();
            break;
        case SDLK_O:
            editor.shine();
            break;
        case SDLK_S:
            editor.scatter();
            break;
        case SDLK_C:
            colours = colours == 16 ? 65536 : 16;
            break;
        case SDLK_F1:
        case SDLK_SLASH:
        case SDLK_QUESTION:
            help = true;
            break;
        }
        return true;
    }
    // Returns false to quit.
    bool handle(const SDL_Event &event, Ending &ending) {
        stale = true;
        switch (event.type) {
        case SDL_EVENT_QUIT:
            interrupt();
            finish(true);
            return !leave();
        case SDL_EVENT_KEY_DOWN:
            // Holding a key down only repeats what makes sense to repeat.
            if (event.key.repeat && editor.entry == Editor::Entry::None && event.key.key != SDLK_MINUS &&
                event.key.key != SDLK_EQUALS)
                return true;
            return key(event.key, ending);
        case SDL_EVENT_TEXT_INPUT:
            editor.type(event.text.text);
            break;
        case SDL_EVENT_MOUSE_MOTION:
            point(event.motion.x, event.motion.y);
            editor.drag(x, y);
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            point(event.button.x, event.button.y);
            leaving = false;
            interrupt();
            finish(true);
            if (help)
                help = false;
            else if (x >= width && (SDL_GetModState() & SDL_KMOD_SHIFT)) {
                const Tile tile = paletteTile(editor.level(), x - width, y);
                if (tile != Tile::Count)
                    editor.stir(tile, event.button.button == SDL_BUTTON_RIGHT ||
                                              (SDL_GetModState() & SDL_KMOD_CTRL)
                                          ? -1
                                          : 1);
            } else if (x >= width)
                pickTool(editor, x - width, y);
            else if (event.button.button == SDL_BUTTON_LEFT || event.button.button == SDL_BUTTON_RIGHT)
                // One button on its own is all that some trackpads have.
                editor.press(x, y, event.button.button == SDL_BUTTON_RIGHT ||
                                       (SDL_GetModState() & SDL_KMOD_CTRL));
            break;
        case SDL_EVENT_MOUSE_BUTTON_UP:
            if (event.button.button == SDL_BUTTON_LEFT)
                editor.release();
            break;
        }
        return true;
    }

  public:
    EditorWindow(SDL_Window *where, SDL_Renderer *with, Editor &what, int depth)
        : window(where), renderer(with), editor(what), colours(depth) {}
    // Returns false if something went wrong with the window.
    bool run(bool smoke) {
        SDL_SetWindowTitle(window, "Cow Attack Level Editor");
        if (!layOut())
            return false;
        editor.luck = uint32_t(SDL_GetTicksNS());
        Ending ending = Ending::Escape;
        for (;;) {
            if (stale) {
                stale = false;
                if (!(colours == 16 ? draw<16>() : colours == 256 ? draw<256>() : draw<65536>()))
                    return false;
            }
            if (smoke)
                return tryOut(ending, true) && ending == Ending::Tested;
            SDL_Event event;
            if (trial) {
                goOn();
                if (!SDL_PollEvent(&event))
                    continue;
            } else if (!SDL_WaitEvent(&event)) {
                return false;
            }
            do {
                if (!handle(event, ending))
                    return ending != Ending::Error;
                // Closing the window during play closes the editor too.
                if (ending == Ending::Close) {
                    ending = Ending::Escape;
                    if (leave())
                        return true;
                }
            } while (SDL_PollEvent(&event));
        }
    }
};
} // namespace cow
