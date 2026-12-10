#pragma once
#include "app_state.h"

void sensors_setup(AppState& s);
void sensors_update(AppState& s, uint32_t now);

// Individual update calls (optional, but useful)
void update_joystick(AppState& s, uint32_t now);
void update_dht(AppState& s, uint32_t now);
void update_distance(AppState& s, uint32_t now);
void update_microphone(AppState& s, uint32_t now);
void update_room_light_b30(AppState& s, uint32_t now);
void update_air_quality(AppState& s, uint32_t now);


