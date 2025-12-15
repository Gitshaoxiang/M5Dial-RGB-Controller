#include "led_strip_ctl.h"

// 全局实例
LEDStripController ledStrip;

// 构造函数
LEDStripController::LEDStripController()
    : _currentColor(CRGB::Black)
    , _targetColor(CRGB::White)
    , _currentBrightness(0)
    , _targetBrightness(DEFAULT_BRIGHTNESS)
    , _isOn(false)
    , _transitionSteps(DEFAULT_TRANSITION_STEPS)
    , _fadeSteps(DEFAULT_FADE_STEPS)
    , _currentStep(0)
    , _totalSteps(0)
{
}

// 初始化LED灯条
void LEDStripController::init()
{
    FastLED.addLeds<LED_TYPE, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS);
    FastLED.setBrightness(_currentBrightness);
    
    // 初始化为关闭状态
    fill_solid(leds, NUM_LEDS, CRGB::Black);
    FastLED.show();
}

// 设置目标颜色（RGB）
void LEDStripController::setColor(uint8_t r, uint8_t g, uint8_t b)
{
    _targetColor = CRGB(r, g, b);
    _currentStep = 0;
    _totalSteps = _transitionSteps;
}

// 设置目标颜色（CRGB）
void LEDStripController::setColor(CRGB color)
{
    _targetColor = color;
    _currentStep = 0;
    _totalSteps = _transitionSteps;
}

// 设置目标颜色（HSV）
void LEDStripController::setColorHSV(uint8_t hue, uint8_t sat, uint8_t val)
{
    _targetColor = CHSV(hue, sat, val);
    _currentStep = 0;
    _totalSteps = _transitionSteps;
}

// 更新LED状态（执行渐变过渡）
bool LEDStripController::update()
{
    // 如果没有渐变任务，返回false
    if (_currentStep >= _totalSteps) {
        return false;
    }
    
    // 计算渐变进度 (0.0 到 1.0)
    float progress = (float)_currentStep / (float)_totalSteps;
    
    // 平滑曲线 (ease-in-out)
    // 使用正弦函数实现平滑过渡
    progress = (1.0f - cosf(progress * PI)) / 2.0f;
    
    // 颜色插值
    _currentColor = _lerpColor(_currentColor, _targetColor, progress);
    
    // 亮度插值
    _currentBrightness = _lerpBrightness(_currentBrightness, _targetBrightness, progress);
    
    // 更新LED显示
    _updateLEDs();
    
    // 增加步数
    _currentStep++;
    
    // 如果完成渐变，确保最终值精确
    if (_currentStep >= _totalSteps) {
        _currentColor = _targetColor;
        _currentBrightness = _targetBrightness;
        _updateLEDs();
        return false;
    }
    
    return true;
}

// 开灯（带渐变效果）
void LEDStripController::turnOn()
{
    if (_isOn) return;
    
    _isOn = true;
    _targetBrightness = DEFAULT_BRIGHTNESS;
    _currentStep = 0;
    _totalSteps = _fadeSteps;
}

// 关灯（带渐变效果）
void LEDStripController::turnOff()
{
    if (!_isOn) return;
    
    _isOn = false;
    uint8_t prevBrightness = _targetBrightness;
    _targetBrightness = 0;
    _currentStep = 0;
    _totalSteps = _fadeSteps;
}

// 设置亮度
void LEDStripController::setBrightness(uint8_t brightness)
{
    if (!_isOn) return;  // 关灯状态下不调整亮度
    
    _targetBrightness = brightness;
    _currentStep = 0;
    _totalSteps = _fadeSteps;
}

// 立即应用颜色（无渐变）
void LEDStripController::applyColorImmediately()
{
    _currentColor = _targetColor;
    _currentBrightness = _targetBrightness;
    _currentStep = _totalSteps;  // 跳过渐变
    _updateLEDs();
}

// 更新LED显示
void LEDStripController::_updateLEDs()
{
    // 填充所有LED为当前颜色
    fill_solid(leds, NUM_LEDS, _currentColor);
    
    // 设置亮度
    FastLED.setBrightness(_currentBrightness);
    
    // 显示
    FastLED.show();
}

// 颜色线性插值
CRGB LEDStripController::_lerpColor(CRGB from, CRGB to, float t)
{
    // 确保t在0-1范围内
    if (t <= 0.0f) return from;
    if (t >= 1.0f) return to;
    
    return CRGB(
        from.r + (to.r - from.r) * t,
        from.g + (to.g - from.g) * t,
        from.b + (to.b - from.b) * t
    );
}

// 亮度线性插值
uint8_t LEDStripController::_lerpBrightness(uint8_t from, uint8_t to, float t)
{
    // 确保t在0-1范围内
    if (t <= 0.0f) return from;
    if (t >= 1.0f) return to;
    
    return from + (to - from) * t;
}
