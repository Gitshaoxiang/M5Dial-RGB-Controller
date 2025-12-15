#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "lvgl_port_m5stack.hpp"

#if defined(ARDUINO) && defined(ESP_PLATFORM)
#include "led_strip_ctl.h"
#endif

extern void user_app(void);
extern void update_encoder_input(void);

M5GFX gfx;

void setup(void)
{
    gfx.init();

    lvgl_port_init(gfx);
    
#if defined(ARDUINO) && defined(ESP_PLATFORM)
    // 初始化LED灯条（仅在真实硬件环境）
    ledStrip.init();
#endif

    user_app();
}

void loop(void)
{
    // 更新encoder输入
    update_encoder_input();
    
#if defined(ARDUINO) && defined(ESP_PLATFORM)
    // 更新LED灯条（执行渐变动画）
    ledStrip.update();
#endif

#if defined(ARDUINO) && defined(ESP_PLATFORM)
    delay(10);
#elif !defined(ARDUINO) && (__has_include(<SDL2/SDL.h>) || __has_include(<SDL.h>))
    usleep(10 * 000);
#endif
}
