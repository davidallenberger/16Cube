#pragma once
#include <Arduino.h>
#include "CubeCore.h"

constexpr size_t SHARED_APP_MEMORY_BYTES = 8192U;
extern uint8_t* SharedAppMemory;

void initAppMemory();