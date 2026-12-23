#pragma once

#include "bakkesmod/plugin/bakkesmodplugin.h"
#include "bakkesmod/wrappers/canvaswrapper.h"

#include <chrono>
#include <memory>
#include <random>
#include <string>
#include <vector>

constexpr auto plugin_version = "1.1.1";

class AerialCubeTrainer : public BakkesMod::Plugin::BakkesModPlugin
{
public:
    void onLoad() override;
    void onUnload() override;

private:
    struct Obstacle
    {
        float y = 0.0f;          // world Y, moves toward the car (-Y)
        float prevY = 0.0f;
        float centerX = 0.0f;    // relative to cube center
        float centerZ = 0.0f;    // relative to cube center
        float halfX = 250.0f;
        float halfZ = 250.0f;
        bool counted = false;
    };

    // Settings (bound to cvars)
    std::shared_ptr<bool>  enabled;
    std::shared_ptr<float> cubeHalfSize;
    std::shared_ptr<float> obstacleSpeed;
    std::shared_ptr<float> spawnInterval;
    std::shared_ptr<float> speedGrowth;
    std::shared_ptr<bool>  hoverAssist;
    std::shared_ptr<bool>  resetOnHit;
    std::shared_ptr<bool>  lockPausesObstacles;
    std::shared_ptr<int>   lockMode; // 0=off, 1=position, 2=position+rotation

    // Runtime state
    bool running = false;
    Vector cubeCenter{0.0f, 0.0f, 900.0f};
    std::vector<Obstacle> obstacles;
    float spawnTimer = 0.0f;
    float currentSpeed = 900.0f;
    int score = 0;
    int streak = 0;
    int bestStreak = 0;
    int hits = 0;
    float hitFlash = 0.0f;
    float invulnerableTimer = 0.0f;

    Vector lockedLocation{0.0f, 0.0f, 900.0f};
    Rotator lockedRotation{0, 16384, 0};
    bool hasSavedLock = false;

    std::chrono::steady_clock::time_point lastFrame{};
    bool hasLastFrame = false;
    std::mt19937 rng{std::random_device{}()};

    void Render(CanvasWrapper canvas);
    void Update(float dt);
    void Start();
    void Stop();
    void ResetRun(bool teleportCar);
    void SpawnObstacle();
    void OnHit();
    void PlaceCarAtStart();
    void ApplyLock(CarWrapper car);
    void ClampCarToCube(CarWrapper car);
    void SetLockMode(int mode, bool saveCurrentPose);
    void DrawBox(CanvasWrapper canvas, const Vector& center, float halfX, float halfY, float halfZ);
    void DrawHud(CanvasWrapper canvas);
    float Rand(float lo, float hi);
};
