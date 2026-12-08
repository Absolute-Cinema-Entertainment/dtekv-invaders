#pragma once

#include "main.h"

#ifdef PROFILE
#include <stdbool.h>

// The number of frames into a new game during which profiling will happen.
#define PROFILE_FRAMES 450

extern bool profiling;

void begin_profile();
void finish_profile();

#endif
