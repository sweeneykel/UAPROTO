#include "rotary_encoder_control.h"
#include "encoder_software_i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace rotary_encoder_control {
namespace {
constexpr uint8_t STATUS_REGISTER = 0x01;
constexpr uint8_t COUNT_REGISTER = 0x05;
constexpr uint8_t CLICKED_BIT = 1 << 2;
bool ready = false;
SemaphoreHandle_t encoderMutex = nullptr;
// HTTP sampling and loop polling share the software I2C bus.
struct EncoderLock {
    EncoderLock() { xSemaphoreTake(encoderMutex, portMAX_DELAY); }
    ~EncoderLock() { xSemaphoreGive(encoderMutex); }
};
int32_t pendingSteps = 0;
uint16_t previousCount = 0;

bool yellowActive = false;
bool resultPending = false;
uint32_t yellowStarted = 0;
IndicatorColor pendingColor = IndicatorColor::Green;

void writeIndicator(IndicatorColor color)
{
    const uint8_t red = color == IndicatorColor::Green ? 0 : 255;
    const uint8_t green = color == IndicatorColor::Red ? 0 : 255;
    if (!encoder_software_i2c::writeRegister(0x0D, red) ||
        !encoder_software_i2c::writeRegister(0x0E, green) ||
        !encoder_software_i2c::writeRegister(0x0F, 0)) {
        Serial.println("Encoder indicator write failed");
    }
}

void updateIndicator()
{
    if (yellowActive && resultPending &&
        millis() - yellowStarted >= ANALYSIS_INDICATOR_MS) {
        writeIndicator(pendingColor);
        yellowActive = false;
        resultPending = false;
    }
}

bool readCount(uint16_t &count)
{
    uint8_t bytes[2];
    if (!encoder_software_i2c::readRegister(COUNT_REGISTER, bytes, 2)) return false;
    // Qwiic Twist count is little endian.
    count = static_cast<uint16_t>(bytes[0]) | (static_cast<uint16_t>(bytes[1]) << 8);
    return true;
}
}

bool begin()
{
    if (!encoderMutex) encoderMutex = xSemaphoreCreateMutex();
    if (!encoderMutex) return false;
    EncoderLock lock;
    ready = false;
    pendingSteps = 0;
    yellowActive = false;
    resultPending = false;
    if (!encoder_software_i2c::begin() || !readCount(previousCount)) return false;
    uint8_t status;
    if (!encoder_software_i2c::readRegister(STATUS_REGISTER, &status, 1)) return false;
    if (!encoder_software_i2c::writeRegister(STATUS_REGISTER, status & ~CLICKED_BIT)) return false;
    // Disable rotation-driven color changes on all three 16-bit channels.
    for (uint8_t reg = 0x10; reg <= 0x15; ++reg) {
        if (!encoder_software_i2c::writeRegister(reg, 0)) return false;
    }
    if (!encoder_software_i2c::writeRegister(0x0D, 0) ||
        !encoder_software_i2c::writeRegister(0x0E, 255) ||
        !encoder_software_i2c::writeRegister(0x0F, 0)) return false;
    ready = true;
    Serial.println("Encoder software I2C: SDA GPIO15, SCL GPIO16, address 0x3F");
    return true;
}

EncoderEvent pollEvent()
{
    if (!encoderMutex) return EncoderEvent::None;
    EncoderLock lock;
    if (!ready) return EncoderEvent::None;
    updateIndicator();
    uint16_t count;
    uint8_t status;
    if (!readCount(count) ||
        !encoder_software_i2c::readRegister(STATUS_REGISTER, &status, 1)) {
        return EncoderEvent::None; // Do not fabricate events from failed reads.
    }
    const uint16_t rawDelta = count - previousCount;
    const int32_t delta = rawDelta <= 0x7FFF ? rawDelta : static_cast<int32_t>(rawDelta) - 0x10000;
    previousCount = count;
    pendingSteps += delta;
    if (status & CLICKED_BIT) {
        if (!encoder_software_i2c::writeRegister(STATUS_REGISTER, status & ~CLICKED_BIT)) {
            return EncoderEvent::None;
        }
        return EncoderEvent::SamplePressed;
    }
    if (pendingSteps > 0) { --pendingSteps; return EncoderEvent::Next; }
    if (pendingSteps < 0) { ++pendingSteps; return EncoderEvent::Previous; }
    return EncoderEvent::None;
}

void setIndicator(IndicatorColor color)
{
    if (!encoderMutex) return;
    EncoderLock lock;
    if (!ready) return;
    if (color == IndicatorColor::Yellow) {
        yellowStarted = millis();
        yellowActive = true;
        resultPending = false;
        writeIndicator(color);
    } else if (yellowActive) {
        pendingColor = color;
        resultPending = true;
        updateIndicator();
    } else {
        writeIndicator(color);
    }
}
}