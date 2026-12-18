#pragma once
#include <atomic>
#include <functional>
#include <cstdint>

// ============================================================
//  Bhop module — идеальный бхоп в стиле Hugerein
//  Ключевая идея: тайминг прыжка по реальному расстоянию
//  до пола (distToGround <= 2.0), а не по таймеру.
// ============================================================

struct BhopPlayerData {
    bool  alive = false;
    bool  onGround = false;   // FL_ONGROUND
    bool  dataValid = false;
    float posX = 0.0f, posY = 0.0f, posZ = 0.0f;
    float velX = 0.0f, velY = 0.0f, velZ = 0.0f;
    float yaw = 0.0f;         // m_angEyeAngles.y (degrees)
};

namespace Bhop {

    // ---- Конфигурация (меняй из меню) ----
    extern std::atomic<bool>  enabled;       // вкл/выкл бхоп
    extern std::atomic<bool>  autoStrafe;    // автостраф (A/D)
    extern std::atomic<bool>  ctrlJump;      // прыжок по Ctrl (альт. клавиша)
    extern std::atomic<int>   strafeMode;    // 0 = клавиши A/D, 1 = мышь, 2 = оба
    extern std::atomic<float> strafeAngleDeg;// идеальный угол страйфа (по умолч. 30)
    extern std::atomic<float> perfectWindow; // distToGround <= N (по умолч. 2.0)
    extern std::atomic<int>   cycleMs;       // интервал press/release (по умолч. 15)

    // ---- Колбэки, которые ты заполняешь под свой проект ----
    using PlayerDataFn = std::function<BhopPlayerData()>;
    using GroundTraceFn = std::function<float(float x, float y, float fromZ)>;
    using JumpPressFn = std::function<void(bool down)>;   // down=true -> нажать
    using StrafeSetFn = std::function<void(int dir)>;     // -1=A, 0=release, +1=D
    using MouseMoveFn = std::function<void(float dx)>;
    using FocusCheckFn = std::function<bool()>;
    using TypingCheckFn = std::function<bool()>;

    void Initialize(PlayerDataFn  getPlayer,
        GroundTraceFn traceGround,
        JumpPressFn   jumpPress,
        StrafeSetFn   strafeSet,
        MouseMoveFn   mouseMove,
        FocusCheckFn  isFocused,
        TypingCheckFn isTyping);

    void Start();     // запустить фоновый поток (Sleep 1ms)
    void Stop();      // остановить поток
    void Shutdown();  // Stop + очистка

    // Ручной вызов (если не хочешь поток)
    void RunOnce();
}