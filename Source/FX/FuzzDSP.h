#pragma once
namespace ufx {
class FuzzDSP final {
public:
 struct Parameters { float driveDb=24.0f; float tone=0.55f; float levelDb=0.0f; float mix=1.0f; bool enabled=true; };
 void prepare(double sampleRate,int maximumChannels) noexcept;
 void reset() noexcept;
 void setParameters(const Parameters&) noexcept;
 void processBlock(float* const* channels,int numChannels,int numSamples) noexcept;
private:
 struct SmoothedValue { float current=0,target=0,step=0; int samplesRemaining=0;
  void reset(float) noexcept; void setTarget(float,int) noexcept; float next() noexcept; };
 static float decibelsToGain(float) noexcept;
 double currentSampleRate=44100.0; int channelLimit=2,rampLength=882;
 float inputHighPassCoefficient=0,interstageHighPassCoefficient=0,dcBlockCoefficient=0;
 SmoothedValue driveGain,toneCoefficient,outputGain,wetMix;
 float previousInput[2]{},inputHighPassState[2]{},previousStageOne[2]{};
 float interstageHighPassState[2]{},toneState[2]{},previousToneInput[2]{},previousHighPassOutput[2]{};
};
} // namespace ufx
