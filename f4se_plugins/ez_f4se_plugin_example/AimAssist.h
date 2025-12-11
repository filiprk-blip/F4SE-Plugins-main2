#pragma once

// AimAssist.h
// AimAssist - lekki modu³ "magnetycznego" aim assist dla F4SE pluginu.
// Autorem drobnych dopasowañ do Twojego SDK: Twój pomocnik ChatGPT.
//
// Zawiera prosty, bezpieczny interfejs: Init(), Update(dt) oraz konfiguracjê.
// UWAGA: implementacja w AimAssist.cpp u¿ywa typowych symboli z F4SE SDK:
//  - f4se/GameCamera.h  (g_playerCamera, PlayerCamera)
//  - f4se/GameReferences.h (g_player, PlayerCharacter)
//  - f4se/GameInput.h (g_inputMgr)
// Je¿eli Twój SDK u¿ywa innych nazw, instrukcja poni¿ej wyjaœnia jak zamieniæ.

namespace AimAssist {

    void Init();                 // wywo³aj raz przy starcie pluginu
    void Update(float dt);       // wywo³aj co klatkê (dt w sekundach)

    struct Settings {
        float strength = 0.12f;        // 0..1 - ile korekty stosujemy (wiêksze = mocniejsze przyci¹gniêcie)
        float smoothing = 8.0f;        // wyg³adzanie (wiêksze = bardziej miêkko)
        float maxAngleDeg = 15.0f;     // sto¿ek szukania celu (stopnie)
        float maxRange = 4000.0f;      // zasiêg wyszukiwania (jednostki silnika)
        float perFrameMaxDeg = 4.0f;   // maks korekta (stopnie) na klatkê
        float deadzoneDeg = 0.5f;      // poni¿ej tej ró¿nicy nic nie robimy
        bool requireController = true; // w³¹czamy tylko, gdy gracz u¿ywa pada
        bool onlyWhileAiming = true;   // tylko podczas ADS / aim
    };

    Settings& GetSettings();
}
