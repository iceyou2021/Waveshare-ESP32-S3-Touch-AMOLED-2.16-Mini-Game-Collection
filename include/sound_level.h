#pragma once

// ES8311's percentage API maps 75 to register 0xBF, or 0 dB.
constexpr int CodecUnityVolume=75;
// Leave headroom at maximum volume for the small speaker and amplifier.
constexpr int SoundMaxPeak=20000;
constexpr int soundPeak(int percent) {
  return SoundMaxPeak*(percent<0?0:percent>100?100:percent)/100;
}
