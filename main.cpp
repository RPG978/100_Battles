#define SDL_MAIN_HANDLED
#include "Enemy.h"
#include "DatabaseManager.h"
#include "GameEngine.h"

#include "GameInitializer.h"
#include "UIRouter.h"
#include "ui/ImGuiLayer.h"

#include <iostream>
#include <ctime>

#include <filesystem>

int main()
{
    try {

        std::cout << "Working directory: "
            << std::filesystem::current_path()
            << '\n';

        std::cout << "Database exists: "
            << std::boolalpha
            << std::filesystem::exists("data/game.db")
            << '\n';

        std::cout << "START\n";
        // Seeds random number generator
        srand(static_cast<unsigned>(time(nullptr)));

        // Initialize core systems
        DatabaseManager* db = nullptr;
        GameEngine* engine = nullptr;

        if (!GameInitializer::initialize(engine, db))
            return 1;

        std::cout << "INIT OK\n";

        ImGuiLayer ui;
        if (!ui.init())
            return 1;

        std::cout << "UI OK\n";

        UIState uiState = UIState::MainMenu;
        UIRouter router;

        while (engine->isRunning())
        {
            // Starts new ImGui frame
            if (!ui.beginFrame()) {
                break;
            }
            // Chooses an draws UI panels
            router.draw(*engine, uiState);
            // Per-frame game logic
            engine->update();
            // Renders UI
            ui.endFrame();
            
        }

        // Shut everything down cleanly
        ui.shutdown();
        return 0;
    }
    catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    }
    catch (...) {
        std::cerr << "An unknown error occurred.\n";
        return 1;
    }
}
