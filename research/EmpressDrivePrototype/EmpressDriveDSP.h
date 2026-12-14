#pragma once
#include <array>
namespace empress_proto {
class EmpressDriveDSP final {
public:
 struct Parameters {
  float driveDb=18.0f, midFrequencyHz=900.0f, midDb=0.0f, bassDb=0.0f, trebleDb=0.0f;
  float cleanBlend=0.0f, mix=1.0f, outputDb=0.0f, boostDb=0.0f;
  float gateThresholdDb=-90.0f, gateReleaseMs=120.0f, bias=0.08f;
  bool boostEnabled=false, boostPre=false, enabled=true;
 };
 void prepare(double sampleRate,int maxChannels) noexcept;
 void reset() noexcept;
 void setParameters(const Parameters&) noexcept;
 void processBlock(float* const* channels,int numChannels,int numSamples) noexcept;
 int latencySamples() const noexcept { return 16; }
private:
 static constexpr int oversampling=2, firSize=65, latency=16;
 struct Smooth {
  float current=0.0f,target=0.0f,increment=0.0f; int remaining=0;
  void reset(float) noexcept; void set(float,int) noexcept; float next() noexcept;
 };
 static float clampFinite(float,float,float,float) noexcept;
 static float dbToGain(float) noexcept;
 static float onePoleAlpha(float,double) noexcept;
 static float timeConstantAlpha(float,double) noexcept;
 static float clip(float,float,float) noexcept;
 void buildOversamplingFilter() noexcept;
 double sr=48000.0; int channelLimit=2,rampSamples=960; Parameters requested{};
 Smooth drive,midGain,bassGain,trebleGain,clean,wet,output,preBoost,postBoost;
 Smooth midLowAlpha,midHighAlpha,bassAlpha,trebleAlpha,gateThreshold,gateRelease;
 std::array<float,2> midLow{},midHigh{},bassLow{},trebleLow{};
 std::array<float,2> envelope{},gateGain{{1.0f,1.0f}};
 std::array<float,2> previousDriven{};
 std::array<std::array<float,firSize>,2> oversampleHistory{};
 std::array<float,firSize> oversampleCoefficients{};
 std::array<std::array<float,latency>,2> dryDelay{},cleanDelay{};
 std::array<int,2> firWrite{};
 int delayWrite=0;
 float gateAttackAlpha=0.0f,gateEnvelopeReleaseAlpha=0.0f;
};
}