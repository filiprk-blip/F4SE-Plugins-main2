// AimAssist.cpp - bezpieczna, kompilowalna wersja bez odniesieñ do g_playerCamera
#include "AimAssist.h"

#include <cmath>
#include <algorithm>

struct Vec3 { float x, y, z; };
struct CamRot { float yawDeg; float pitchDeg; };

namespace AimAssist {
    static Settings s_settings;

    inline float DegToRad(float d) { return d * 3.14159265358979323846f / 180.0f; }
    inline float RadToDeg(float r) { return r * 180.0f / 3.14159265358979323846f; }

    static float SmoothAlpha(float smoothing, float dt) {
        float k = smoothing;
        if (k <= 0.0f) return 1.0f;
        return 1.0f - std::exp(-k * dt);
    }

    static inline float clampf(float v, float a, float b) {
        if (v < a) return a;
        if (v > b) return b;
        return v;
    }

    // FALLBACK: nie u¿ywamy ¿adnych symboli z SDK które mog¹ nie byæ zdefiniowane.
    // W ten sposób plik kompiluje/linkuje, ale funkcje zale¿ne od gry s¹ "puste" i bezpieczne.

    // Czy gracz u¿ywa kontrolera? (fallback: true dla testów)
    static bool IsUsingController() {
        return true;
    }

    // Czy gracz celuje? (fallback: true)
    static bool IsPlayerAiming() {
        return true;
    }

    // Pobierz pozycjê kamery (fallback: 0,0,0)
    static Vec3 GetCameraPosition() {
        return { 0.0f, 0.0f, 0.0f };
    }

    // Pobierz orientacjê kamery (fallback: 0,0)
    static CamRot GetCameraRotation() {
        return { 0.0f, 0.0f };
    }

    // Wynik wyszukania celu
    struct TargetResult { bool found; Vec3 worldPos; float distance; };

    // FindBestTarget: BRAK implementacji (fallback: nie znaleziono celu)
    static TargetResult FindBestTarget(const Vec3& camPos, const CamRot& camRot) {
        TargetResult t; t.found = false; t.worldPos = { 0,0,0 }; t.distance = 0.0f;
        return t;
    }

    // Oblicz ró¿nice yaw/pitch potrzebne do trafienia celu (zadzia³a na wektorach)
    static void WorldPosToAimDeltas(const Vec3& camPos, const CamRot& camRot, const Vec3& targetWorld, float& outDeltaYawDeg, float& outDeltaPitchDeg) {
        float dx = targetWorld.x - camPos.x;
        float dy = targetWorld.y - camPos.y;
        float dz = targetWorld.z - camPos.z;

        float desiredYaw = std::atan2f(dy, dx);
        float desiredPitch = std::atan2f(dz, std::sqrt(dx * dx + dy * dy));

        desiredYaw = RadToDeg(desiredYaw);
        desiredPitch = RadToDeg(desiredPitch);

        float dyaw = desiredYaw - camRot.yawDeg;
        while (dyaw > 180.0f) dyaw -= 360.0f;
        while (dyaw < -180.0f) dyaw += 360.0f;
        float dpitch = desiredPitch - camRot.pitchDeg;

        outDeltaYawDeg = dyaw;
        outDeltaPitchDeg = dpitch;
    }

    // ApplyViewDelta: fallback - nic nie robi (bezpieczne)
    static void ApplyViewDelta(float deltaYawDeg, float deltaPitchDeg) {
        (void)deltaYawDeg;
        (void)deltaPitchDeg;
    }

    // Init/get settings
    void Init() {
        s_settings = Settings();
    }

    Settings& GetSettings() { return s_settings; }

    // G³ówna funkcja Update - bezpieczna; jeœli nie ma targetów, nie robi nic
    void Update(float dt) {
        if (s_settings.requireController && !IsUsingController()) return;
        if (s_settings.onlyWhileAiming && !IsPlayerAiming()) return;

        Vec3 camPos = GetCameraPosition();
        CamRot camRot = GetCameraRotation();

        TargetResult tr = FindBestTarget(camPos, camRot);
        if (!tr.found) return;

        float desiredYawDeg = 0.0f, desiredPitchDeg = 0.0f;
        WorldPosToAimDeltas(camPos, camRot, tr.worldPos, desiredYawDeg, desiredPitchDeg);

        if (std::fabs(desiredYawDeg) < s_settings.deadzoneDeg && std::fabs(desiredPitchDeg) < s_settings.deadzoneDeg) return;

        float alpha = SmoothAlpha(s_settings.smoothing, dt);
        float applyYaw = desiredYawDeg * s_settings.strength * alpha;
        float applyPitch = desiredPitchDeg * s_settings.strength * alpha;

        applyYaw = clampf(applyYaw, -s_settings.perFrameMaxDeg, s_settings.perFrameMaxDeg);
        applyPitch = clampf(applyPitch, -s_settings.perFrameMaxDeg, s_settings.perFrameMaxDeg);

        ApplyViewDelta(applyYaw, applyPitch);
    }

} // namespace AimAssist
