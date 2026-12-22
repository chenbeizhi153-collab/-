#include "input.h"
#include <3ds.h>
void input_poll(Input *in){
 hidScanInput();
 in->down=hidKeysDown();in->held=hidKeysHeld();
 circlePosition cp;hidCircleRead(&cp);
 in->circle_x=cp.dx;in->circle_y=cp.dy;
 touchPosition tp;hidTouchRead(&tp);
 in->touch_x=tp.px;in->touch_y=tp.py;}
