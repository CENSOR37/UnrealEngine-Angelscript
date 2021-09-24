#pragma once
#include "CoreMinimal.h"

#define AS_CAN_GENERATE_JIT (PLATFORM_WINDOWS || PLATFORM_LINUX)

#if WITH_EDITOR
#define AS_SKIP_JITTED_CODE
#endif
