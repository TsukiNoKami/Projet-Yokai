#include "runApplication.h"
#include "jeu.h"
#include "affichage.h"

bool processEvents()
{
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT) return false;
    }
    return true;
}
void updateMouse(Game& game, SDL_Renderer* renderer)
{
    float x, y;

    SDL_MouseButtonFlags buttons = SDL_GetMouseState(&x, &y);

    SDL_RenderCoordinatesFromWindow(
        renderer, x, y, &game.mouseX, &game.mouseY);

    game.mouseShooting = (buttons & SDL_BUTTON_LMASK) != 0;
}
void runGameLoop(SDL_Renderer* renderer)
{
    Game game = createGame();
    Uint64 previousTime = SDL_GetTicks();
    while (processEvents())
    {
        Uint64 currentTime = SDL_GetTicks();
        float deltaTime = (currentTime - previousTime) / 1000.0f;
        previousTime = currentTime;
        updateMouse(game, renderer);
        updateGame(game, deltaTime);
        renderFrame(renderer, game);
    }
}
int runApplication()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("%s", SDL_GetError());
        return 1;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Royaume des Yokai",
        WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_FULLSCREEN,
        &window, &renderer))
    {
        SDL_Log("%s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderLogicalPresentation(
        renderer,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );
    SDL_SetRenderVSync(renderer, 1);
    runGameLoop(renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
