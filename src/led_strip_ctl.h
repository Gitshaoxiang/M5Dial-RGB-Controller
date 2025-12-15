#ifndef LED_STRIP_CTL_H
#define LED_STRIP_CTL_H

#include <FastLED.h>

// LED灯条配置
#define NUM_LEDS 50
#define DATA_PIN 2
#define LED_TYPE WS2812B
#define COLOR_ORDER GRB

// 默认参数
#define DEFAULT_BRIGHTNESS 255
#define DEFAULT_TRANSITION_STEPS 200  // 渐变步数（更大=更慢）
#define DEFAULT_FADE_STEPS 120        // 开关灯渐变步数（更大=更慢）

// LED灯条类
class LEDStripController {
public:
    LEDStripController();
    
    // 初始化LED灯条
    void init();
    
    // 设置目标颜色（不立即应用，需要调用update）
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    void setColor(CRGB color);
    void setColorHSV(uint8_t hue, uint8_t sat, uint8_t val);
    
    // 更新LED状态（执行渐变过渡）
    // 返回true表示正在过渡中，返回false表示已完成
    bool update();
    
    // 开关灯（带渐变效果）
    void turnOn();
    void turnOff();
    bool isOn() const { return _isOn; }
    
    // 设置亮度（0-255）
    void setBrightness(uint8_t brightness);
    uint8_t getBrightness() const { return _targetBrightness; }
    
    // 设置渐变速度（步数，越小越快）
    void setTransitionSteps(uint16_t steps) { _transitionSteps = steps; }
    void setFadeSteps(uint16_t steps) { _fadeSteps = steps; }
    
    // 获取当前颜色
    CRGB getCurrentColor() const { return _currentColor; }
    CRGB getTargetColor() const { return _targetColor; }
    
    // 立即应用颜色（无渐变）
    void applyColorImmediately();
    
private:
    CRGB leds[NUM_LEDS];
    
    // 当前状态
    CRGB _currentColor;      // 当前显示的颜色
    CRGB _targetColor;       // 目标颜色
    uint8_t _currentBrightness;  // 当前亮度
    uint8_t _targetBrightness;   // 目标亮度
    bool _isOn;              // 开关状态
    
    // 渐变控制
    uint16_t _transitionSteps;   // 颜色渐变总步数
    uint16_t _fadeSteps;         // 亮度渐变总步数
    uint16_t _currentStep;       // 当前步数
    uint16_t _totalSteps;        // 本次渐变总步数
    
    // 辅助函数
    void _updateLEDs();
    CRGB _lerpColor(CRGB from, CRGB to, float t);
    uint8_t _lerpBrightness(uint8_t from, uint8_t to, float t);
};

// 全局实例声明
extern LEDStripController ledStrip;

#endif // LED_STRIP_CTL_H