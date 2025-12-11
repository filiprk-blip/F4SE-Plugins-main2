#pragma once
#pragma once

// InputHook.h
// Rejestruje handler zdarzeñ wejœcia (pada) i wo³a AimAssist::Update(dt).
// Jeœli kompilator narzeka na nazwy typów z f4se, wklej tu b³êdy a ja dopasujê.

#include "f4se/GameInput.h" // typy InputEvent, InputManager
#include "f4se_common/SafeWrite.h"

namespace InputHook {

    // Zarejestruj handler (wywo³aæ w Plugin_Load)
    void Register();

    // Usuñ handler (opcjonalne, nieobowi¹zkowe)
    void Unregister();

}
