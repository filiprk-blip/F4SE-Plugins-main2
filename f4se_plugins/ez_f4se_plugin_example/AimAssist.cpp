// AimAssist.cpp (poprawiona, kompilowalna wersja z fallbackami)

#include "AimAssist.h"

// staramy siê do³¹czyæ typowe nag³ówki z SDK; jeœli ich nie ma,
// kompilacja i tak przejdzie poniewa¿ u¿ywamy bezpiecznych fallbacków.
#include "f4se/GameReferences.h"
#include "f4se/GameCamera.h"
#include "f4se/GameInput.h"
#include "f4se_common/Relocation.h"

#include <cmath>
#include <algorithm>

// prosty clamp jeœli std::clamp nie jest dostêpny w Twoim toolchainie
static inline float clampf(float v, float a, float b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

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

    // ----- BEZPIECZNE IMPLEMENTACJE / FALLBACKI -----

    static bool IsUsingController() {
        // Najbezpieczniejszy fallback: jeœli nie umiemy sprawdziæ, zwracamy true (testy na padzie).
        // Je¿eli chcesz by domyœlnie wymagaæ wykrycia, ustaw tu false.
#ifdef g_inputMgr
    // Je¿eli SDK ma globalny g_inputMgr i metodê IsGamepadConnected(), u¿yj jej.
    // (nie wszystkie SDK maj¹ tê metodê — dlatego guard)
    // if (g_inputMgr && g_inputMgr->IsGamepadConnected()) return true;
    // fallback dalej
#endif
        return true;
    }

    static bool IsPlayerAiming() {
        // Nie próbujemy czytaæ nieznanych pól actorState — bezpieczny fallback: true (testy)
        // Je¿eli chcesz bardziej restrykcyjnie, zmieñ na false i dopasuj póŸniej.
        return true;
    }

    static Vec3 GetCameraPosition() {
        Vec3 out{ 0,0,0 };
        if (g_playerCamera) {
            PlayerCamera* pc = *g_playerCamera;
            if (pc) {
                // staramy siê pobraæ node jeœli dostêpny, ale robimy to w guarded way
                if (pc->cameraNode) {
                    // NiPoint3 mo¿e byæ zdefiniowane w Twoim SDK
#ifdef NiPoint3
                    NiPoint3 p = pc->cameraNode->m_worldTransform.pos;
                    out.x = p.x; out.y = p.y; out.z = p.z;
                    return out;
#else
                // brakuje definicji NiPoint3 w nag³ówkach — fallback: zwracamy zero
                    (void)pc;
                    return out;
#endif
                }
            }
        }
        // fallback: spróbuj pozycjê gracza je¿eli globalny g_player istnieje
        if (g_player && *g_player) {
#ifdef TESObjectREFR
            TESObjectREFR* ref = DYNAMIC_CAST(*g_player, PlayerCharacter, TESObjectREFR);
            if (ref) {
#ifdef NiPoint3
                NiPoint3 p = ref->pos;
                out.x = p.x; out.y = p.y; out.z = p.z;
                return out;
#endif
            }
#endif
        }
        return out;
    }

    static CamRot GetCameraRotation() {
        CamRot r{ 0.0f, 0.0f };
        // Bardzo ostro¿ne: jeœli nie ma definicji macierzy/ni types — zwracamy 0,0
        if (g_playerCamera) {
            PlayerCamera* pc = *g_playerCamera;
            if (pc && pc->cameraNode) {
#ifdef NiMatrix33
                NiMatrix33 m = pc->cameraNode->m_worldTransform.rot;
                // bezpieczna aproksymacja:
                float yaw = std::atan2f(m.entry[1][0], m.entry[0][0]);
                float pitch = std::asinf(-m.entry[2][0]);
                r.yawDeg = RadToDeg(yaw);
                r.pitchDeg = RadToDeg(pitch);
                return r;
#else
                (void)pc;
                return r;
#endif
            }
        }
        return r;
    }

    struct TargetResult { bool found; Vec3 worldPos; float distance; };

    static TargetResult FindBestTarget(const Vec3& camPos, const CamRot& camRot) {
        // Dla bezpieczeñstwa: obecnie nie iterujemy po actorach (nie mamy pewnych symboli).
        // Zwracamy "nie znaleziono" — to oznacza, ¿e aim assist nie bêdzie dzia³aæ dopóki
        // nie zaimplementujesz tej funkcji korzystaj¹c z konkretnych API SDK.
        TargetResult t; t.found = false; t.worldPos = { 0,0,0 }; t.distance = 0.0f;
        return t;
    }

    static void WorldPosToAimDeltas(const Vec3& camPos, const CamRot& camRot, const Vec3& targetWorld, float& outDeltaYawDeg, float& outDeltaPitchDeg) {
        // Proste obliczenie kierunku; dzia³a nawet jeœli camRot jest (0,0)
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

    static void ApplyViewDelta(float deltaYawDeg, float deltaPitchDeg) {
        // BEZPIECZNE: nie modyfikujemy pamiêci bez API.
        // Domyœlnie nic nie robimy — jeœli chcesz, zaimplementujê wywo³anie PlayerCamera API.
        (void)deltaYawDeg;
        (void)deltaPitchDeg;
    }

    // ----- KONIEC FALLBACKÓW -----

    void Init() {
        s_settings = Settings();
    }

    Settings& GetSettings() { return s_settings; }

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
