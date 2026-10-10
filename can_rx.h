#pragma once

#include "dash_data.h"

// Starts the CAN receiver task (core 0). The bus is only listened to and acknowledged, nothing is sent.
void canStart();

// Latest values from the ECU; odoKm is left for the caller to fill in.
DashData canSnapshot(uint32_t nowMs);
