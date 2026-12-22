#pragma once
#include "types.h"
typedef struct{u32 down,held;int circle_x,circle_y;int touch_x,touch_y;} Input;
void input_poll(Input *in);
