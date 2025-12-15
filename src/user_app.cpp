#include "lvgl.h"
#include <Arduino.h>
#include "lvgl_port_m5stack.hpp"
#include "demos/lv_demos.h"
#include "M5Dial.h"

#if defined(ARDUINO) && defined(ESP_PLATFORM)
#include "led_strip_ctl.h"
#endif

#ifdef USE_EEZ_STUDIO
#include "ui/ui.h"

// EEZ Studio specific actions
/*
extern "C" void action_example_for_eez(lv_event_t* e)
{
    // Example action for EEZ Studio
    // You can add your own logic here
    // The following code demonstrates how to change the UI
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "Hello EEZ Studio!");
}
*/
#endif

// 全局变量存储UI元素
static lv_obj_t* colorwheel       = NULL;
static lv_obj_t* label_status     = NULL;  // 显示ON/OFF
static lv_obj_t* label_color_info = NULL;

// 状态变量
static bool is_light_on           = false;
static long last_encoder_position = 0;
static bool anim_active           = false;
static uint32_t last_toggle_ms    = 0;

// 动画执行回调：设置对象的缩放
static void anim_exec_zoom_cb(void* obj, int32_t v)
{
    lv_obj_set_style_transform_zoom((lv_obj_t*)obj, v, 0);
}

// 动画完成回调
static void zoom_in_anim_ready_cb(lv_anim_t* a)
{
    // 展开动画完成后显示颜色信息
    if (label_color_info) {
        lv_obj_clear_flag(label_color_info, LV_OBJ_FLAG_HIDDEN);
    }
    anim_active = false;
}

static void zoom_out_anim_ready_cb(lv_anim_t* a)
{
    // 缩回动画完成后隐藏colorwheel
    if (colorwheel) {
        lv_obj_add_flag(colorwheel, LV_OBJ_FLAG_HIDDEN);
    }
    anim_active = false;
}

// 色环值变化事件
static void colorwheel_event_cb(lv_event_t* e)
{
    lv_obj_t* cw     = lv_event_get_target(e);
    lv_color_t color = lv_colorwheel_get_rgb(cw);

    if (label_color_info && is_light_on) {
        char buf[64];
        lv_snprintf(buf, sizeof(buf), "RGB: #%02X%02X%02X", color.ch.red, color.ch.green, color.ch.blue);
        lv_label_set_text(label_color_info, buf);
        
        // 背景颜色与实际颜色一致
        lv_obj_set_style_bg_color(label_color_info, color, 0);
        lv_obj_set_style_bg_opa(label_color_info, LV_OPA_COVER, 0);
        
        // 背景圆角
        lv_obj_set_style_radius(label_color_info, 8, 0);
        
        // 字体颜色为黑色
        lv_obj_set_style_text_color(label_color_info, lv_color_make(0, 0, 0), 0);
        
        // 添加内边距，让文字不贴边
        lv_obj_set_style_pad_all(label_color_info, 5, 0);
        
#if defined(ARDUINO) && defined(ESP_PLATFORM)
        // 设置LED灯条颜色
        ledStrip.setColor(color.ch.red, color.ch.green, color.ch.blue);
#endif
    }
}

// 切换灯光开关
static void toggle_light(void)
{
    // 仅显示/隐藏，无动画，防止重启
    uint32_t now = millis();
    if (now - last_toggle_ms < 200) return;  // 防抖
    last_toggle_ms = now;
    if (colorwheel == NULL || label_status == NULL || label_color_info == NULL) return;
    is_light_on = !is_light_on;

    if (lvgl_port_lock()) {
        if (is_light_on) {
            lv_label_set_text(label_status, "ON");
            
            // ON文字淡入动画（颜色从灰色渐变到白色）
            lv_anim_t a_color;
            lv_anim_init(&a_color);
            lv_anim_set_var(&a_color, label_status);
            lv_anim_set_values(&a_color, 128, 255);
            lv_anim_set_time(&a_color, 400);
            lv_anim_set_exec_cb(&a_color, [](void* var, int32_t v) {
                lv_obj_set_style_text_color((lv_obj_t*)var, lv_color_make(v, v, v), 0);
            });
            lv_anim_start(&a_color);
            
            // 色环淡入动画
            lv_obj_clear_flag(colorwheel, LV_OBJ_FLAG_HIDDEN);
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, colorwheel);
            lv_anim_set_values(&a, 0, LV_OPA_COVER);
            lv_anim_set_time(&a, 500);
            lv_anim_set_exec_cb(&a, [](void* var, int32_t v) {
                lv_obj_set_style_opa((lv_obj_t*)var, v, 0);
            });
            lv_anim_start(&a);
            
            // RGB信息淡入动画
            lv_obj_clear_flag(label_color_info, LV_OBJ_FLAG_HIDDEN);
            lv_anim_t a2;
            lv_anim_init(&a2);
            lv_anim_set_var(&a2, label_color_info);
            lv_anim_set_values(&a2, 0, LV_OPA_COVER);
            lv_anim_set_time(&a2, 500);
            lv_anim_set_delay(&a2, 100);
            lv_anim_set_exec_cb(&a2, [](void* var, int32_t v) {
                lv_obj_set_style_opa((lv_obj_t*)var, v, 0);
            });
            lv_anim_start(&a2);
            
            lv_event_send(colorwheel, LV_EVENT_VALUE_CHANGED, NULL);
            
#if defined(ARDUINO) && defined(ESP_PLATFORM)
            // 开启LED灯条
            ledStrip.turnOn();
#endif
        } else {
            lv_label_set_text(label_status, "OFF");
            
            // OFF文字淡出动画（颜色从白色渐变到灰色）
            lv_anim_t a_color;
            lv_anim_init(&a_color);
            lv_anim_set_var(&a_color, label_status);
            lv_anim_set_values(&a_color, 255, 128);
            lv_anim_set_time(&a_color, 400);
            lv_anim_set_exec_cb(&a_color, [](void* var, int32_t v) {
                lv_obj_set_style_text_color((lv_obj_t*)var, lv_color_make(v, v, v), 0);
            });
            lv_anim_start(&a_color);
            
            // 色环淡出动画
            lv_anim_t a;
            lv_anim_init(&a);
            lv_anim_set_var(&a, colorwheel);
            lv_anim_set_values(&a, LV_OPA_COVER, 0);
            lv_anim_set_time(&a, 400);
            lv_anim_set_exec_cb(&a, [](void* var, int32_t v) {
                lv_obj_set_style_opa((lv_obj_t*)var, v, 0);
            });
            lv_anim_set_ready_cb(&a, [](lv_anim_t* a) {
                lv_obj_add_flag(colorwheel, LV_OBJ_FLAG_HIDDEN);
            });
            lv_anim_start(&a);
            
            // RGB信息淡出动画
            lv_anim_t a2;
            lv_anim_init(&a2);
            lv_anim_set_var(&a2, label_color_info);
            lv_anim_set_values(&a2, LV_OPA_COVER, 0);
            lv_anim_set_time(&a2, 300);
            lv_anim_set_exec_cb(&a2, [](void* var, int32_t v) {
                lv_obj_set_style_opa((lv_obj_t*)var, v, 0);
            });
            lv_anim_set_ready_cb(&a2, [](lv_anim_t* a) {
                lv_obj_add_flag(label_color_info, LV_OBJ_FLAG_HIDDEN);
            });
            lv_anim_start(&a2);
            
#if defined(ARDUINO) && defined(ESP_PLATFORM)
            // 关闭LED灯条
            ledStrip.turnOff();
#endif
        }
        lvgl_port_unlock();
    }
}


void light_control_demo()
{
    // 设置背景为黑色
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);

    // 创建状态标签 (ON/OFF) - 大字显示在中间
    label_status = lv_label_create(lv_scr_act());
    lv_label_set_text(label_status, "OFF");
    lv_obj_set_style_text_font(label_status, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(label_status, lv_color_make(128, 128, 128), 0);  // 初始灰色
    lv_obj_center(label_status);

    // 创建彩虹色环 (使用 LVGL 内置的 colorwheel)
    colorwheel = lv_colorwheel_create(lv_scr_act(), true);
    lv_obj_set_size(colorwheel, 200, 200);
    lv_obj_align(colorwheel, LV_ALIGN_CENTER, 0, 0);
    // 以自身中心为缩放基点，避免缩放时位置偏移
    lv_obj_set_style_transform_pivot_x(colorwheel, 100, 0);
    lv_obj_set_style_transform_pivot_y(colorwheel, 100, 0);
    lv_obj_set_style_opa(colorwheel, LV_OPA_COVER, 0);
    lv_obj_add_flag(colorwheel, LV_OBJ_FLAG_HIDDEN);  // 初始隐藏
    // 确保状态文本在最前层，避免被色环覆盖
    lv_obj_move_foreground(label_status);

    // 添加值变化事件
    lv_obj_add_event_cb(colorwheel, colorwheel_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // 创建颜色信息标签 - 小字显示在 ON/OFF 下方
    label_color_info = lv_label_create(lv_scr_act());
    lv_label_set_text(label_color_info, "RGB: #FFFFFF");
    lv_obj_set_style_text_font(label_color_info, &lv_font_montserrat_14, 0);
    lv_obj_align_to(label_color_info, label_status, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);
    lv_obj_add_flag(label_color_info, LV_OBJ_FLAG_HIDDEN);  // 初始隐藏
}

// 更新Encoder输入
void update_encoder_input(void)
{
    M5Dial.update();

    // 检查触摸按键（仅在释放时切换，避免双触发）
    auto t = M5Dial.Touch.getDetail();
    if (t.wasReleased()) {
        toggle_light();
    }

    // 只有在灯光打开时才处理encoder输入
    if (is_light_on) {
        long new_position = M5Dial.Encoder.read();

        if (new_position != last_encoder_position && colorwheel != NULL) {
            // 计算encoder的变化量
            long delta            = new_position - last_encoder_position;
            last_encoder_position = new_position;

            if (lvgl_port_lock()) {
                // 获取当前HSV值
                lv_color_hsv_t hsv = lv_colorwheel_get_hsv(colorwheel);

                // 根据encoder变化调整色相 (每次旋转改变5度，反向)
                int16_t new_hue = hsv.h - (delta * 5);

                // 确保色相在0-360范围内
                if (new_hue < 0) new_hue += 360;
                if (new_hue >= 360) new_hue -= 360;

                // 设置新的HSV值
                hsv.h = new_hue;
                lv_colorwheel_set_hsv(colorwheel, hsv);

                // 手动触发值变化事件更新显示
                lv_event_send(colorwheel, LV_EVENT_VALUE_CHANGED, NULL);

                lvgl_port_unlock();
            }
        }
    }
}

void user_app(void)
{
    M5Dial.begin(true, false);

#ifndef USE_EEZ_STUDIO
    // 启动灯光控制演示
    if (lvgl_port_lock()) {
        light_control_demo();
        lvgl_port_unlock();
    }
#else
    if (lvgl_port_lock()) {
        ui_init();
        lvgl_port_unlock();
    }
#endif
}
