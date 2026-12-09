#include <SDL3/SDL.h>
#include "DriveQuest.h"
#include <iostream>
#include <algorithm> // Required for std::clamp
#include <vector>

struct QuizQuestion {
    SDL_Texture* texture;
    bool correctIsYes;
};

int main(int argc, char* argv[]) {
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;

    SDL_Window* window = SDL_CreateWindow("DriveQuest", 600, 900, 0);
    if (!window) return 1;

    SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
    if (!renderer) return 1;

    // --- LOAD BACKGROUND TEXTURE ---
    SDL_Surface* roadSurface = SDL_LoadBMP("assets/RoadTexture.bmp");
    if (roadSurface == nullptr) {
        std::cerr << "Failed to load background: " << SDL_GetError() << std::endl;
    }

    SDL_Texture* backgroundTexture = nullptr;
    if (roadSurface != nullptr) {
        backgroundTexture = SDL_CreateTextureFromSurface(renderer, roadSurface);
        SDL_DestroySurface(roadSurface);
    }

    // --- LOAD CAR TEXTURE ---
    SDL_Surface* carSurface = SDL_LoadPNG("assets/CarSprite.png");
    if (carSurface == nullptr) {
        std::cerr << "Failed to load car: " << SDL_GetError() << std::endl;
    }

    SDL_Texture* carTexture = nullptr;
    if (carSurface != nullptr) {
        carTexture = SDL_CreateTextureFromSurface(renderer, carSurface);
        SDL_DestroySurface(carSurface);
    }

    // --- LOAD YES GATE TEXTURE ---
    SDL_Surface* yesSurface = SDL_LoadPNG("assets/YesGate.png");
    if (yesSurface == nullptr) {
        std::cerr << "Failed to load yes gate: " << SDL_GetError() << std::endl;
    }
    SDL_Texture* yesTexture = nullptr;
    if (yesSurface != nullptr) {
        yesTexture = SDL_CreateTextureFromSurface(renderer, yesSurface);
        SDL_DestroySurface(yesSurface);
    }

    // --- LOAD NO GATE TEXTURE ---
    SDL_Surface* noSurface = SDL_LoadPNG("assets/NoGate.png");
    if (noSurface == nullptr) {
        std::cerr << "Failed to load no gate: " << SDL_GetError() << std::endl;
    }
    SDL_Texture* noTexture = nullptr;
    if (noSurface != nullptr) {
        noTexture = SDL_CreateTextureFromSurface(renderer, noSurface);
        SDL_DestroySurface(noSurface);
    }

    // --- GATE SETUP ---
    SDL_FRect yesGateRect = { 120.0f, -100.0f, 180.0f, 70.0f }; // Left side
    SDL_FRect noGateRect = { 300.0f, -100.0f, 180.0f, 70.0f }; // Right side

    // --- MOVEMENT SETUP ---
    SDL_FRect carRect = { 165.0f, 600.0f, 100.0f, 150.0f };
    float carSpeed = 400.0f; // Pixels per second
    Uint64 lastTime = SDL_GetPerformanceCounter();

    // SCROLLING BACKGROUND SETUP
    float backgroundY = 0.0f;
    float backgroundSpeed = 200.0f; // Pixels per second

    // --- QUIZ STATE SETUP ---
    bool isQuizActive = false;
    bool areGatesActive = false;
    bool gatesResolved = false;
    float questionHeadStart = 2.0f; // seconds before gates appear after question
    float timeUntilNextQuiz = 15.0f; // seconds until first pop-up

    // --- LOAD QUESTION BANNERS ---
    std::vector<QuizQuestion> questions;
    int currentQuestionIndex = 0;

    // Question 1: 30 mph (Correct = YES)
    SDL_Surface* q1Surface = SDL_LoadPNG("assets/Quiz1.png");
    if (q1Surface == nullptr) {
        std::cerr << "Failed to load Quiz1: " << SDL_GetError() << std::endl;
    }
    if (q1Surface != nullptr) {
        SDL_Texture* q1Texture = SDL_CreateTextureFromSurface(renderer, q1Surface);
        questions.push_back({ q1Texture, true });
        SDL_DestroySurface(q1Surface);
    }

    // Question 2: Double yellow lines (Correct = NO)
    SDL_Surface* q2Surface = SDL_LoadPNG("assets/Quiz2.png");
    if (q2Surface == nullptr) {
        std::cerr << "Failed to load Quiz2: " << SDL_GetError() << std::endl;
    }
    if (q2Surface != nullptr) {
        SDL_Texture* q2Texture = SDL_CreateTextureFromSurface(renderer, q2Surface);
        questions.push_back({ q2Texture, false });
        SDL_DestroySurface(q2Surface);
    }

    SDL_FRect questionRect = { 60.0f, 30.0f, 480.0f, 205.0f }; // Centered top banner (21:9)

    // --- GAME LOOP ---
    bool isRunning = true;
    SDL_Event event;

    while (isRunning) {
        // Delta Time Calculation
        Uint64 currentTime = SDL_GetPerformanceCounter();
        float deltaTime = (float)(currentTime - lastTime) / (float)SDL_GetPerformanceFrequency();
        lastTime = currentTime;

        // Event Polling
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT) {
                isRunning = false;
            }
        }

        // --- DRIVING STATE ---
        const bool* keys = SDL_GetKeyboardState(nullptr);
        if (keys[SDL_SCANCODE_LEFT]) {
            carRect.x -= carSpeed * deltaTime;
        }
        if (keys[SDL_SCANCODE_RIGHT]) {
            carRect.x += carSpeed * deltaTime;
        }

        // Boundary Clamping
        carRect.x = std::clamp(carRect.x, 120.0f, 380.0f);

        // Update Background Position
        backgroundY += backgroundSpeed * deltaTime;
        if (backgroundY >= 900.0f) {
            backgroundY -= 900.0f;
        }

        // --- QUIZ & GATE LOGIC ---
        if (!isQuizActive) {
            timeUntilNextQuiz -= deltaTime;
            if (timeUntilNextQuiz <= 0.0f) {
                isQuizActive = true;
                areGatesActive = false;
                gatesResolved = false;
                questionHeadStart = 2.0f;
            }
        }
        else {
            // Wait for reading head start before spawning gates
            if (!areGatesActive) {
                questionHeadStart -= deltaTime;
                if (questionHeadStart <= 0.0f) {
                    areGatesActive = true;
                    yesGateRect.y = -100.0f;
                    noGateRect.y = -100.0f;
                }
            }
            else {
                // Scroll gates down at road speed
                yesGateRect.y += backgroundSpeed * deltaTime;
                noGateRect.y += backgroundSpeed * deltaTime;

                // Grade answer when gates reach the front of the car
                if (!gatesResolved && !questions.empty() && (yesGateRect.y + yesGateRect.h >= carRect.y)) {
                    gatesResolved = true;
                    float carCenterX = carRect.x + (carRect.w / 2.0f);
                    bool pickedYes = (carCenterX < 300.0f); // Left of center line = YES

                    if (pickedYes == questions[currentQuestionIndex].correctIsYes) {
                        std::cout << "Correct!" << std::endl;
                    }
                    else {
                        std::cout << "Wrong Answer! Game Over!" << std::endl;
                        isRunning = false;
                    }
                }

                // Reset quiz and advance to the next question once gates scroll off bottom of screen
                if (yesGateRect.y > 900.0f) {
                    isQuizActive = false;
                    areGatesActive = false;
                    timeUntilNextQuiz = 15.0f;
                    if (!questions.empty()) {
                        currentQuestionIndex = (currentQuestionIndex + 1) % questions.size();
                    }
                }
            }
        }

        // --- RENDERING ---
        SDL_SetRenderDrawColor(renderer, 50, 50, 50, 255);
        SDL_RenderClear(renderer); // Clear canvas

        // Draw scrolling background
        if (backgroundTexture != nullptr) {
            SDL_FRect bgRect1 = { 0.0f, backgroundY - 900.0f, 600.0f, 900.0f };
            SDL_FRect bgRect2 = { 0.0f, backgroundY, 600.0f, 900.0f };
            SDL_RenderTexture(renderer, backgroundTexture, nullptr, &bgRect1);
            SDL_RenderTexture(renderer, backgroundTexture, nullptr, &bgRect2);
        }

        // Draw scrolling YES / NO gates
        if (isQuizActive && areGatesActive) {
            if (yesTexture != nullptr) SDL_RenderTexture(renderer, yesTexture, nullptr, &yesGateRect);
            if (noTexture != nullptr) SDL_RenderTexture(renderer, noTexture, nullptr, &noGateRect);
        }

        // Draw car on top of background and gates
        if (carTexture != nullptr) {
            SDL_RenderTexture(renderer, carTexture, nullptr, &carRect);
        }

        // --- RENDER QUIZ UI ---
        if (isQuizActive && !questions.empty()) {
            if (questions[currentQuestionIndex].texture != nullptr) {
                SDL_RenderTexture(renderer, questions[currentQuestionIndex].texture, nullptr, &questionRect);
            }
        }

        // Swap back buffer to screen
        SDL_RenderPresent(renderer);
    }

    // --- CLEANUP ---
    if (carTexture != nullptr) {
        SDL_DestroyTexture(carTexture);
    }

    if (backgroundTexture != nullptr) {
        SDL_DestroyTexture(backgroundTexture);
    }

    // --- QUIZ CLEANUP ---
    for (QuizQuestion& q : questions) {
        if (q.texture != nullptr) {
            SDL_DestroyTexture(q.texture);
        }
    }
    if (yesTexture != nullptr) SDL_DestroyTexture(yesTexture);
    if (noTexture != nullptr) SDL_DestroyTexture(noTexture);

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}