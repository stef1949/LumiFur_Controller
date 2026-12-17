#pragma once

#include <cstdint>

// Pure APDS9960 ALS math, kept free of Arduino so it can be unit tested natively.
namespace apds_lux
{
// Datasheet: one ADC integration step is 2.78 ms and adds up to 1025 counts, capped at 16 bits.
constexpr float kStepMs = 2.78f;
constexpr uint32_t kCountsPerStep = 1025;
constexpr uint32_t kMaxCount = 65535;

// Calibration: clear counts per lux at 4x gain and 4 steps (the 10 ms boot setting).
// 1.0 keeps lux equal to the raw clear count at that setting, as before. Tune against a lux meter.
constexpr float kReferenceGain = 4.0f;
constexpr float kReferenceCycles = 4.0f;
constexpr float kCountsPerLuxAtReference = 1.0f;

// Mirrors Adafruit_APDS9960::setADCIntegrationTime(), which truncates ATIME and so rounds the
// number of steps up. 3 ms and 5 ms both become 2 steps (5.56 ms), for example.
inline uint16_t cyclesForRequestedMs(uint16_t requestedMs)
{
  float atime = 256.0f - (static_cast<float>(requestedMs) / kStepMs);
  if (atime > 255.0f)
  {
    atime = 255.0f;
  }
  if (atime < 0.0f)
  {
    atime = 0.0f;
  }
  return static_cast<uint16_t>(256 - static_cast<uint8_t>(atime));
}

// Saturation count for the given number of steps.
inline uint32_t maxCountForCycles(uint16_t cycles)
{
  const uint32_t count = kCountsPerStep * cycles;
  return count > kMaxCount ? kMaxCount : count;
}

// Count above which the range should step down, leaving headroom below saturation.
inline uint32_t highThresholdForCycles(uint16_t cycles)
{
  return (maxCountForCycles(cycles) * 4u) / 5u;
}

inline bool isSaturated(uint16_t clear, uint16_t cycles)
{
  return clear >= maxCountForCycles(cycles);
}

// Clear count to lux, normalised by the gain and the steps actually programmed.
inline float clearToLux(uint16_t clear, float gain, uint16_t cycles)
{
  if (gain <= 0.0f || cycles == 0)
  {
    return 0.0f;
  }
  const float scale = (kReferenceGain * kReferenceCycles) / (gain * static_cast<float>(cycles));
  return (static_cast<float>(clear) * scale) / kCountsPerLuxAtReference;
}
} // namespace apds_lux
