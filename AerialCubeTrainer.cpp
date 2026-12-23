#include "AerialCubeTrainer.h"

#include <algorithm>
#include <cmath>
#include <functional>

BAKKESMOD_PLUGIN(AerialCubeTrainer,
                 "Basic aerial control trainer: dodge obstacles inside a cube, with position/pose lock",
                 plugin_version,
                 PLUGINTYPE_FREEPLAY)

std::shared_ptr<CVarManagerWrapper> _globalCvarManager;

namespace
{
constexpr float kGravity = 650.0f;       // Rocket League gravity, uu/s^2
constexpr float kCarRadius = 95.0f;      // generous car hitbox radius for obstacle checks
constexpr float kSpawnDistance = 2800.0f;
constexpr float kDespawnBehind = 700.0f;

float ClampF(float v, float lo, float hi) { return std::max(lo, std::min(v, hi)); }
} // namespace

void AerialCubeTrainer::onLoad()
{
    _globalCvarManager = cvarManager;

    enabled              = std::make_shared<bool>(true);
    cubeHalfSize         = std::make_shared<float>(700.0f);
    obstacleSpeed        = std::make_shared<float>(900.0f);
    spawnInterval        = std::make_shared<float>(1.6f);
    speedGrowth          = std::make_shared<float>(12.0f);
    hoverAssist          = std::make_shared<bool>(true);
    resetOnHit           = std::make_shared<bool>(true);
    lockPausesObstacles  = std::make_shared<bool>(false);
    lockMode             = std::make_shared<int>(0);

    cvarManager->registerCvar("aerialcube_enabled", "1",
        "Enable the Aerial Cube Trainer", true, true, 0, true, 1).bindTo(enabled);
    cvarManager->registerCvar("aerialcube_cube_half_size", "700",
        "Half-size of the training cube in uu (cube side = 2x this)", true, true, 300, true, 1500).bindTo(cubeHalfSize);
    cvarManager->registerCvar("aerialcube_obstacle_speed", "900",
        "Starting obstacle speed in uu/s", true, true, 200, true, 3000).bindTo(obstacleSpeed);
    cvarManager->registerCvar("aerialcube_spawn_interval", "1.6",
        "Seconds between obstacles", true, true, 0.5f, true, 5).bindTo(spawnInterval);
    cvarManager->registerCvar("aerialcube_speed_growth", "12",
        "Extra obstacle speed (uu/s) gained per dodged obstacle", true, true, 0, true, 100).bindTo(speedGrowth);
    cvarManager->registerCvar("aerialcube_hover_assist", "1",
        "Cancel gravity so the car hovers while you learn aerial control", true, true, 0, true, 1).bindTo(hoverAssist);
    cvarManager->registerCvar("aerialcube_reset_on_hit", "1",
        "Reset the car to the cube center after hitting an obstacle", true, true, 0, true, 1).bindTo(resetOnHit);
    cvarManager->registerCvar("aerialcube_lock_pauses_obstacles", "0",
        "Pause obstacles while the car is locked in place", true, true, 0, true, 1).bindTo(lockPausesObstacles);
    cvarManager->registerCvar("aerialcube_lock_mode", "0",
        "0 = off, 1 = lock position (rotation free), 2 = lock position + rotation",
        true, true, 0, true, 2).bindTo(lockMode);

    cvarManager->registerNotifier("aerialcube_start", [this](std::vector<std::string>) { Start(); },
        "Start the aerial cube course (freeplay only)", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_stop", [this](std::vector<std::string>) { Stop(); },
        "Stop the aerial cube course", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_toggle", [this](std::vector<std::string>) {
        running ? Stop() : Start();
    }, "Start/stop the aerial cube course", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_reset", [this](std::vector<std::string>) { ResetRun(true); },
        "Reset score and put the car back in the cube center", PERMISSION_ALL);

    // Locking. "position" freezes XYZ but leaves rotation free, which is the
    // useful mode for learning aerial orientation. "pose" also freezes rotation.
    cvarManager->registerNotifier("aerialcube_lock_position", [this](std::vector<std::string>) {
        SetLockMode(*lockMode == 1 ? 0 : 1, true);
    }, "Toggle: lock the car at its current position (rotation stays free)", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_lock_pose", [this](std::vector<std::string>) {
        SetLockMode(*lockMode == 2 ? 0 : 2, true);
    }, "Toggle: lock the car at its current position AND rotation", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_lock_center", [this](std::vector<std::string>) {
        lockedLocation = cubeCenter;
        lockedRotation = Rotator{0, 16384, 0};
        hasSavedLock = true;
        SetLockMode(1, false);
    }, "Lock the car in the center of the cube (rotation stays free)", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_save_position", [this](std::vector<std::string>) {
        if (!gameWrapper->IsInFreeplay()) return;
        CarWrapper car = gameWrapper->GetLocalCar();
        if (!car) return;
        lockedLocation = car.GetLocation();
        lockedRotation = car.GetRotation();
        hasSavedLock = true;
        cvarManager->log("AerialCubeTrainer: lock position saved");
    }, "Save the car's current position/rotation as the lock target", PERMISSION_ALL);
    cvarManager->registerNotifier("aerialcube_unlock", [this](std::vector<std::string>) {
        SetLockMode(0, false);
    }, "Release the position/pose lock", PERMISSION_ALL);

    gameWrapper->RegisterDrawable(std::bind(&AerialCubeTrainer::Render, this, std::placeholders::_1));
    cvarManager->log("AerialCubeTrainer loaded. In freeplay run: aerialcube_start");
}

void AerialCubeTrainer::onUnload()
{
    running = false;
}

float AerialCubeTrainer::Rand(float lo, float hi)
{
    return std::uniform_real_distribution<float>(lo, hi)(rng);
}

void AerialCubeTrainer::Start()
{
    if (!*enabled) return;
    if (!gameWrapper->IsInFreeplay())
    {
        cvarManager->log("AerialCubeTrainer: enter Free Play first, then run aerialcube_start");
        return;
    }
    running = true;
    ResetRun(true);
}

void AerialCubeTrainer::Stop()
{
    running = false;
    obstacles.clear();
    SetLockMode(0, false);
}

void AerialCubeTrainer::ResetRun(bool teleportCar)
{
    obstacles.clear();
    spawnTimer = 0.8f; // short breather before the first obstacle
    currentSpeed = *obstacleSpeed;
    score = 0;
    streak = 0;
    hits = 0;
    hitFlash = 0.0f;
    invulnerableTimer = 0.0f;
    if (teleportCar) PlaceCarAtStart();
}

void AerialCubeTrainer::PlaceCarAtStart()
{
    if (!gameWrapper->IsInFreeplay()) return;
    CarWrapper car = gameWrapper->GetLocalCar();
    if (!car) return;
    car.SetLocation(cubeCenter);
    car.SetCarRotation(Rotator{0, 16384, 0}); // nose toward +Y, where obstacles come from
    car.SetVelocity(Vector{0.0f, 0.0f, 0.0f});
    car.SetAngularVelocity(Vector{0.0f, 0.0f, 0.0f}, false);
}

void AerialCubeTrainer::SetLockMode(int mode, bool saveCurrentPose)
{
    if (mode != 0 && saveCurrentPose && gameWrapper->IsInFreeplay())
    {
        CarWrapper car = gameWrapper->GetLocalCar();
        if (car)
        {
            lockedLocation = car.GetLocation();
            lockedRotation = car.GetRotation();
            hasSavedLock = true;
        }
    }
    *lockMode = mode;
    cvarManager->getCvar("aerialcube_lock_mode").setValue(mode);
}

void AerialCubeTrainer::ApplyLock(CarWrapper car)
{
    if (*lockMode == 0) return;
    car.SetLocation(lockedLocation);
    car.SetVelocity(Vector{0.0f, 0.0f, 0.0f});
    if (*lockMode == 2)
    {
        car.SetCarRotation(lockedRotation);
        car.SetAngularVelocity(Vector{0.0f, 0.0f, 0.0f}, false);
    }
}

void AerialCubeTrainer::ClampCarToCube(CarWrapper car)
{
    const float half = *cubeHalfSize;
    Vector loc = car.GetLocation();
    Vector vel = car.GetVelocity();
    bool changed = false;

    auto clampAxis = [&](float& pos, float& velocity, float center) {
        const float lo = center - half + kCarRadius;
        const float hi = center + half - kCarRadius;
        if (pos < lo) { pos = lo; if (velocity < 0.0f) velocity = 0.0f; changed = true; }
        if (pos > hi) { pos = hi; if (velocity > 0.0f) velocity = 0.0f; changed = true; }
    };

    clampAxis(loc.X, vel.X, cubeCenter.X);
    clampAxis(loc.Y, vel.Y, cubeCenter.Y);
    clampAxis(loc.Z, vel.Z, cubeCenter.Z);

    if (changed)
    {
        car.SetLocation(loc);
        car.SetVelocity(vel);
    }
}

void AerialCubeTrainer::SpawnObstacle()
{
    const float half = *cubeHalfSize;
    Obstacle o;
    o.y = cubeCenter.Y + kSpawnDistance;
    o.prevY = o.y;

    // Three shapes: block, horizontal bar, vertical bar. Sizes always leave
    // a reachable gap inside the cube for a beginner.
    const int shape = std::uniform_int_distribution<int>(0, 2)(rng);
    if (shape == 0) // block
    {
        o.halfX = Rand(half * 0.28f, half * 0.45f);
        o.halfZ = Rand(half * 0.28f, half * 0.45f);
    }
    else if (shape == 1) // horizontal bar: dodge up or down
    {
        o.halfX = half;
        o.halfZ = Rand(half * 0.16f, half * 0.26f);
    }
    else // vertical bar: dodge left or right
    {
        o.halfX = Rand(half * 0.16f, half * 0.26f);
        o.halfZ = half;
    }

    o.centerX = (o.halfX >= half) ? 0.0f : Rand(-half + o.halfX, half - o.halfX);
    o.centerZ = (o.halfZ >= half) ? 0.0f : Rand(-half + o.halfZ, half - o.halfZ);
    obstacles.push_back(o);
}

void AerialCubeTrainer::OnHit()
{
    hits++;
    streak = 0;
    hitFlash = 0.45f;
    invulnerableTimer = 1.2f;
    currentSpeed = std::max(*obstacleSpeed, currentSpeed * 0.8f);
    obstacles.clear();
    spawnTimer = 1.2f;
    if (*resetOnHit && *lockMode == 0) PlaceCarAtStart();
}

void AerialCubeTrainer::Update(float dt)
{
    if (!running || !*enabled) return;
    if (!gameWrapper->IsInFreeplay()) { running = false; obstacles.clear(); return; }

    CarWrapper car = gameWrapper->GetLocalCar();
    if (!car) return;

    hitFlash = std::max(0.0f, hitFlash - dt);
    invulnerableTimer = std::max(0.0f, invulnerableTimer - dt);

    const bool locked = *lockMode != 0;
    if (locked)
    {
        ApplyLock(car);
        if (*lockPausesObstacles) return; // orientation practice: course waits
    }
    else
    {
        if (*hoverAssist)
        {
            Vector vel = car.GetVelocity();
            vel.Z += kGravity * dt; // cancel gravity, keep player input in charge
            car.SetVelocity(vel);
        }
        ClampCarToCube(car);
    }

    spawnTimer -= dt;
    if (spawnTimer <= 0.0f)
    {
        SpawnObstacle();
        spawnTimer = *spawnInterval;
    }

    const Vector carLoc = car.GetLocation();
    for (auto& o : obstacles)
    {
        o.prevY = o.y;
        o.y -= currentSpeed * dt;

        const bool crossedCarPlane = o.prevY > carLoc.Y && o.y <= carLoc.Y;
        if (crossedCarPlane && !o.counted)
        {
            o.counted = true;
            const bool overlapX = std::fabs((carLoc.X - cubeCenter.X) - o.centerX) < o.halfX + kCarRadius;
            const bool overlapZ = std::fabs((carLoc.Z - cubeCenter.Z) - o.centerZ) < o.halfZ + kCarRadius;
            if (overlapX && overlapZ && invulnerableTimer <= 0.0f)
            {
                OnHit();
                return; // obstacles were cleared
            }
            score++;
            streak++;
            bestStreak = std::max(bestStreak, streak);
            currentSpeed += *speedGrowth;
        }
    }

    obstacles.erase(std::remove_if(obstacles.begin(), obstacles.end(),
        [&](const Obstacle& o) { return o.y < cubeCenter.Y - kDespawnBehind; }),
        obstacles.end());
}

void AerialCubeTrainer::DrawBox(CanvasWrapper canvas, const Vector& center,
                                float halfX, float halfY, float halfZ)
{
    Vector corners[8];
    int i = 0;
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sy = -1; sy <= 1; sy += 2)
            for (int sz = -1; sz <= 1; sz += 2)
                corners[i++] = Vector{center.X + sx * halfX,
                                      center.Y + sy * halfY,
                                      center.Z + sz * halfZ};

    static const int edges[12][2] = {
        {0,1},{0,2},{0,4},{1,3},{1,5},{2,3},
        {2,6},{3,7},{4,5},{4,6},{5,7},{6,7}
    };
    for (const auto& e : edges)
        canvas.DrawLine(canvas.Project(corners[e[0]]), canvas.Project(corners[e[1]]), 2.0f);
}

void AerialCubeTrainer::DrawHud(CanvasWrapper canvas)
{
    canvas.SetColor(0, 0, 0, 140);
    canvas.SetPosition(Vector2{18, 18});
    canvas.FillBox(Vector2{430, 118});

    canvas.SetColor(255, 255, 255, 255);
    canvas.SetPosition(Vector2{30, 28});
    canvas.DrawString("AERIAL CUBE TRAINER", 2.0f, 2.0f);
    canvas.SetPosition(Vector2{30, 58});
    canvas.DrawString("Dodged: " + std::to_string(score) +
                      "   Streak: " + std::to_string(streak) +
                      "   Best: " + std::to_string(bestStreak) +
                      "   Hits: " + std::to_string(hits), 1.6f, 1.6f);
    canvas.SetPosition(Vector2{30, 86});
    std::string status = "Speed: " + std::to_string(static_cast<int>(currentSpeed)) + " uu/s";
    if (*lockMode == 1) status += "   |   POSITION LOCKED (rotation free)";
    if (*lockMode == 2) status += "   |   POSE LOCKED";
    canvas.DrawString(status, 1.6f, 1.6f);
    canvas.SetPosition(Vector2{30, 112});
    canvas.DrawString("aerialcube_lock_position / aerialcube_lock_pose / aerialcube_stop", 1.2f, 1.2f);
}

void AerialCubeTrainer::Render(CanvasWrapper canvas)
{
    const auto now = std::chrono::steady_clock::now();
    float dt = hasLastFrame
        ? std::chrono::duration<float>(now - lastFrame).count()
        : 0.0f;
    lastFrame = now;
    hasLastFrame = true;
    dt = ClampF(dt, 0.0f, 0.05f); // avoid physics jumps after alt-tab

    if (!*enabled) return;
    Update(dt);
    if (!running || !gameWrapper->IsInFreeplay()) return;

    const float half = *cubeHalfSize;

    // The cube the car lives in.
    if (hitFlash > 0.0f) canvas.SetColor(255, 60, 60, 255);
    else                 canvas.SetColor(80, 200, 255, 220);
    DrawBox(canvas, cubeCenter, half, half, half);

    // Crosshair on the far face, so you can judge the center while dodging.
    canvas.SetColor(80, 200, 255, 110);
    const float farY = cubeCenter.Y + half;
    canvas.DrawLine(canvas.Project(Vector{cubeCenter.X - half, farY, cubeCenter.Z}),
                    canvas.Project(Vector{cubeCenter.X + half, farY, cubeCenter.Z}), 1.0f);
    canvas.DrawLine(canvas.Project(Vector{cubeCenter.X, farY, cubeCenter.Z - half}),
                    canvas.Project(Vector{cubeCenter.X, farY, cubeCenter.Z + half}), 1.0f);

    // Incoming obstacles.
    for (const auto& o : obstacles)
    {
        const float depth = 60.0f;
        const Vector center{cubeCenter.X + o.centerX, o.y, cubeCenter.Z + o.centerZ};
        canvas.SetColor(255, 120, 40, 255);
        DrawBox(canvas, center, o.halfX, depth, o.halfZ);
        // Diagonal cross on the face so the blocked area reads at a glance.
        canvas.SetColor(255, 60, 60, 200);
        canvas.DrawLine(canvas.Project(Vector{center.X - o.halfX, o.y - depth, center.Z - o.halfZ}),
                        canvas.Project(Vector{center.X + o.halfX, o.y - depth, center.Z + o.halfZ}), 2.0f);
        canvas.DrawLine(canvas.Project(Vector{center.X - o.halfX, o.y - depth, center.Z + o.halfZ}),
                        canvas.Project(Vector{center.X + o.halfX, o.y - depth, center.Z - o.halfZ}), 2.0f);
    }

    DrawHud(canvas);
}
