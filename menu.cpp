#include "menu.h"

void selectMainMenuOption(Game& game)
{
    switch (game.selectedMenu)
    {
    case 0:
        game = createGame();

        if (game.levelErrorMessage.empty())
            game.state = GameState::Playing;
        break;

    case 1:
        game.state = GameState::Controls;
        break;

    case 2:
        game.state = GameState::Credits;
        break;

    case 3:
        game.quitRequested = true;
        break;
    }

    game.menuKeyPressed = true;
}
void updateMainMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed) return;

    game.menuKeyPressed = true;

    if (up)
        game.selectedMenu = (game.selectedMenu + 3) % 4;
    else if (down)
        game.selectedMenu = (game.selectedMenu + 1) % 4;
    else if (confirm)
        selectMainMenuOption(game);
}
void updateInformationScreen(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    if (keys[SDL_SCANCODE_ESCAPE])
    {
        game.state = GameState::MainMenu;
        game.menuKeyPressed = true;
    }
}
bool isEscapePressed(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool pressed = keys[SDL_SCANCODE_ESCAPE];
    bool triggered = pressed && !game.escapeKeyPressed;

    game.escapeKeyPressed = pressed;
    return triggered;
}
void togglePause(Game& game)
{
    if (!isEscapePressed(game)) return;

    switch (game.state)
    {
    case GameState::Playing:
        game.state = GameState::Paused;
        game.selectedPause = 0;
        game.menuKeyPressed = true;
        break;

    case GameState::Paused:
        game.state = GameState::Playing;
        break;

    default:
        break;
    }
}
void updatePauseMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed) return;

    game.menuKeyPressed = true;

    if (up || down)
        game.selectedPause = 1 - game.selectedPause;
    else if (confirm)
        game.state = game.selectedPause == 0
        ? GameState::Playing : GameState::MainMenu;
}
void selectEndMenuOption(Game& game)
{
    switch (game.selectedEndMenu)
    {
    case 0:
        game = createGame();

        if (game.levelErrorMessage.empty())
            game.state = GameState::Playing;

        break;

    case 1:
        game.state = GameState::MainMenu;
        game.selectedMenu = 0;
        break;
    }

    game.menuKeyPressed = true;
}
void updateEndMenu(Game& game)
{
    const bool* keys = SDL_GetKeyboardState(nullptr);

    bool up = keys[SDL_SCANCODE_W];
    bool down = keys[SDL_SCANCODE_S];
    bool confirm = keys[SDL_SCANCODE_RETURN];

    if (!up && !down && !confirm)
    {
        game.menuKeyPressed = false;
        return;
    }

    if (game.menuKeyPressed)
        return;

    game.menuKeyPressed = true;

    if (up || down)
        game.selectedEndMenu = 1 - game.selectedEndMenu;

    if (confirm)
        selectEndMenuOption(game);
}