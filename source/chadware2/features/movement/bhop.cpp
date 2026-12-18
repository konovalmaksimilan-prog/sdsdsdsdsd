#include "bhop.h"
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
#include <cmath>
#include <algorithm>
#include <thread>
#include <chrono>

namespace Bhop {

    // ---- Config ----
    std::atomic<bool>  enabled{ false };
    std::atomic<bool>  autoStrafe{ false };
    std::atomic<bool>  ctrlJump{ false };
    std::atomic<int>   strafeMode{ 0 };
    std::atomic<float> strafeAngleDeg{ 30.0f };
    std::atomic<float> perfectWindow{ 2.0f };
    std::atomic<int>   cycleMs{ 15 };

    // ---- Callbacks ----
    static PlayerDataFn  g_getPlayer;
    static GroundTraceFn g_traceGround;
    static JumpPressFn   g_jumpPress;
    static StrafeSetFn   g_strafeSet;
    static MouseMoveFn   g_mouseMove;
    static FocusCheckFn  g_isFocused;
    static TypingCheckFn g_isTyping;

    // ---- Thread ----
    static std::thread         g_thread;
    static std::atomic<bool>   g_running{ false };

    // ---- Physics / timing state ----
    struct State {
        // трекинг наклона земли
        bool  hasPrevGround = false;
        float prevGX = 0, prevGY = 0, prevGZ = 0;
        float groundSlope = 0.0f;

        // takeoff (момент отрыва)
        bool  hasTakeoff = false;
        float takeoffX = 0, takeoffY = 0;
        float takeoffGroundZ = 0.0f;
        float takeoffSlope = 0.0f;

        // прыжок
        bool   cycleActive = false;
        bool   cyclePressed = false;
        double lastCycleMs = 0.0;

        // автостраф
        int prevStrafeDir = 0;
    };
    static State g_s;

    // ============================================================
    //  Утилиты
    // ============================================================
    static double NowMs() {
        using namespace std::chrono;
        return duration<double, std::milli>(
            steady_clock::now().time_since_epoch()).count();
    }

    static float NormalizeAngle(float a) {
        while (a > 180.0f) a -= 360.0f;
        while (a < -180.0f) a += 360.0f;
        return a;
    }

    // ============================================================
    //  Предсказание Z пола под игроком в воздухе
    // ============================================================
    static float PredictGroundZ(const BhopPlayerData& p) {
        if (!g_s.hasTakeoff) return g_s.prevGZ;

        const float dx = p.posX - g_s.takeoffX;
        const float dy = p.posY - g_s.takeoffY;
        const float airDist = std::min(std::sqrt(dx * dx + dy * dy), 450.0f);

        // экстраполируем наклон, но ограничиваем, чтобы не улететь на рампах
        const float slopeDelta = std::clamp(g_s.takeoffSlope * airDist, -250.0f, 250.0f);
        return g_s.takeoffGroundZ + slopeDelta;
    }

    // ============================================================
    //  Обновление наклона земли (вызывать, когда onGround)
    // ============================================================
    static void UpdateGroundSlope(const BhopPlayerData& p) {
        if (!g_s.hasPrevGround) {
            g_s.prevGX = p.posX; g_s.prevGY = p.posY; g_s.prevGZ = p.posZ;
            g_s.hasPrevGround = true;
            return;
        }
        const float dx = p.posX - g_s.prevGX;
        const float dy = p.posY - g_s.prevGY;
        const float horiz = std::sqrt(dx * dx + dy * dy);
        if (horiz > 0.5f) {
            float newSlope = (p.posZ - g_s.prevGZ) / horiz;
            newSlope = std::clamp(newSlope, -1.5f, 1.5f);
            g_s.groundSlope = g_s.groundSlope * 0.65f + newSlope * 0.35f;
        }
        g_s.prevGX = p.posX; g_s.prevGY = p.posY; g_s.prevGZ = p.posZ;
    }

    // ============================================================
    //  Сброс состояния (при потере цели/фокуса)
    // ============================================================
    static void ResetState(bool releaseJump) {
        if (releaseJump && g_s.cycleActive) {
            g_jumpPress(false);
        }
        g_s.cycleActive = false;
        g_s.cyclePressed = false;
        g_s.lastCycleMs = 0.0;
        g_s.hasTakeoff = false;
        g_s.hasPrevGround = false;
        g_s.prevStrafeDir = 0;
        g_strafeSet(0);
    }

    // ============================================================
    //  Автостраф (только в воздухе и только вне perfect-окна)
    // ============================================================
    static void DoAutoStrafe(const BhopPlayerData& p, float distToGround) {
        const int mode = strafeMode.load();

        // В perfect-окне никаких боковых вводов — иначе ломаем первый ввод
        if (distToGround <= perfectWindow.load() + 3.0f) {
            if (g_s.prevStrafeDir != 0) { g_strafeSet(0); g_s.prevStrafeDir = 0; }
            return;
        }

        const float speed = std::sqrt(p.velX * p.velX + p.velY * p.velY);
        if (speed < 15.0f) {
            if (g_s.prevStrafeDir != 0) { g_strafeSet(0); g_s.prevStrafeDir = 0; }
            return;
        }

        // идеальный угол страйфа: arcsin(V_ideal / speed)
        const float idealRad = strafeAngleDeg.load() * 3.14159265f / 180.0f;
        const float ratio = std::clamp(std::sin(idealRad) * 30.0f / speed, -1.0f, 1.0f);
        const float angleDeg = std::asin(ratio) * 180.0f / 3.14159265f;

        // направление скорости
        const float velYaw = std::atan2(p.velY, p.velX) * 180.0f / 3.14159265f;
        const float diff = NormalizeAngle(p.yaw - velYaw);

        int dir = 0;
        if (diff > angleDeg) dir = -1; // A (лево)
        else if (diff < -angleDeg) dir = +1; // D (право)

        // --- Режим "клавиши" ---
        if (mode == 0 || mode == 2) {
            if (dir != g_s.prevStrafeDir) {
                g_strafeSet(dir);
                g_s.prevStrafeDir = dir;
            }
        }

        // --- Режим "мышь" ---
        if (mode == 1 || mode == 2) {
            // Подруливаем мышью так, чтобы yaw догонял направление скорости ± ideal
            float targetYaw = velYaw + (dir > 0 ? angleDeg : -angleDeg);
            float delta = NormalizeAngle(targetYaw - p.yaw);
            // ограничиваем шаг мыши, чтобы не было рывков
            delta = std::clamp(delta, -6.0f, 6.0f);
            if (std::fabs(delta) > 0.3f) {
                g_mouseMove(delta);
            }
        }
    }

    // ============================================================
    //  Основной тик (вызывается каждую ~1ms)
    // ============================================================
    void RunOnce() {
        BhopPlayerData p = g_getPlayer();
        if (!p.alive || !p.dataValid) {
            ResetState(true);
            return;
        }

        // проверка клавиши прыжка
        const bool spaceHeld = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        const bool ctrlHeld = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool jumpHeld = spaceHeld || (ctrlJump.load() && ctrlHeld);

        if (!enabled.load() || !jumpHeld || !g_isFocused() || g_isTyping()) {
            ResetState(true);
            return;
        }

        // ============================================================
        //  1) На земле — сбрасываем и запоминаем точку отрыва
        // ============================================================
        if (p.onGround) {
            UpdateGroundSlope(p);

            // фиксируем takeoff только при первом тике на земле
            if (!g_s.hasTakeoff || g_s.cycleActive) {
                g_s.takeoffX = p.posX;
                g_s.takeoffY = p.posY;
                g_s.takeoffGroundZ = p.posZ;
                g_s.takeoffSlope = g_s.groundSlope;
                g_s.hasTakeoff = true;
            }

            // на земле прыжок должен быть "свежим"
            if (g_s.cycleActive) {
                // отпускаем, чтобы следующий press был первым вводом
                g_jumpPress(false);
                g_s.cycleActive = false;
                g_s.cyclePressed = false;
            }
            g_strafeSet(0);
            g_s.prevStrafeDir = 0;
            return;
        }

        // ============================================================
        //  2) В воздухе — считаем distToGround
        // ============================================================
        // если takeoff не зафиксирован (например, после телепорта) — берём текущий Z
        if (!g_s.hasTakeoff) {
            g_s.takeoffX = p.posX;
            g_s.takeoffY = p.posY;
            g_s.takeoffGroundZ = g_s.prevGZ != 0.0f ? g_s.prevGZ : p.posZ - 64.0f;
            g_s.takeoffSlope = g_s.groundSlope;
            g_s.hasTakeoff = true;
        }

        const float predGroundZ = PredictGroundZ(p);
        const float distToGround = p.posZ - predGroundZ;

        // ============================================================
        //  3) Perfect-окно: distToGround <= N и падаем (velZ < 0)
        // ============================================================
        const float window = perfectWindow.load();
        const bool inWindow = (distToGround <= window) && (distToGround > -window)
            && (p.velZ < 0.0f);

        if (inWindow) {
            // в окне: циклический press/release с шагом cycleMs
            // это создаёт "свежий" press, который игра видит как первый ввод
            if (!g_s.cycleActive) {
                g_s.cycleActive = true;
                g_s.cyclePressed = true;
                g_s.lastCycleMs = NowMs();
                g_jumpPress(true);
            }
            else {
                const double elapsed = NowMs() - g_s.lastCycleMs;
                if (elapsed >= (double)cycleMs.load()) {
                    g_s.cyclePressed = !g_s.cyclePressed;
                    g_jumpPress(g_s.cyclePressed);
                    g_s.lastCycleMs = NowMs();
                }
            }

            // в perfect-окне никаких страйфов — иначе ломаем первый ввод
            if (g_s.prevStrafeDir != 0) {
                g_strafeSet(0);
                g_s.prevStrafeDir = 0;
            }
            return;
        }

        // ============================================================
        //  4) Вне окна — отпускаем прыжок, если циклили
        // ============================================================
        if (g_s.cycleActive) {
            // Мы вышли из окна (например, игрок подпрыгнул или ещё высоко).
            // Отпускаем, чтобы следующий press снова был "свежим".
            g_jumpPress(false);
            g_s.cycleActive = false;
            g_s.cyclePressed = false;
        }

        // ============================================================
        //  5) Автостраф (если включён)
        // ============================================================
        if (autoStrafe.load()) {
            DoAutoStrafe(p, distToGround);
        }
        else {
            if (g_s.prevStrafeDir != 0) {
                g_strafeSet(0);
                g_s.prevStrafeDir = 0;
            }
        }
    }

    // ============================================================
    //  Фоновый поток
    // ============================================================
    static void ThreadFunc() {
        timeBeginPeriod(1); // точность Sleep(1) ~1ms
        while (g_running.load(std::memory_order_relaxed)) {
            RunOnce();
            Sleep(1);
        }
        timeEndPeriod(1);
    }

    // ============================================================
    //  Public API
    // ============================================================
    void Initialize(PlayerDataFn  getPlayer,
        GroundTraceFn traceGround,
        JumpPressFn   jumpPress,
        StrafeSetFn   strafeSet,
        MouseMoveFn   mouseMove,
        FocusCheckFn  isFocused,
        TypingCheckFn isTyping)
    {
        g_getPlayer = std::move(getPlayer);
        g_traceGround = std::move(traceGround);
        g_jumpPress = std::move(jumpPress);
        g_strafeSet = std::move(strafeSet);
        g_mouseMove = std::move(mouseMove);
        g_isFocused = std::move(isFocused);
        g_isTyping = std::move(isTyping);
    }

    void Start() {
        if (g_running.exchange(true)) return;
        g_thread = std::thread(ThreadFunc);
    }

    void Stop() {
        g_running.store(false);
        if (g_thread.joinable()) g_thread.join();
        ResetState(true);
    }

    void Shutdown() {
        Stop();
    }

} // namespace Bhop