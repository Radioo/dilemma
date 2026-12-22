#pragma once

#ifdef _M_X64
#include "features/afp_layer_layout_x64.h"
#else
#include "features/afp_layer_layout_x86.h"
#endif
