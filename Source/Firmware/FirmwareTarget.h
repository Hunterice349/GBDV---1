#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace gbdv::firmware
{
enum class CpuArchitecture
{
    unknown,
    armCortexM,
    armCortexA,
    sharc,
    xtensa,
    riscv,
    x86
};

enum class FlashTransport
{
    none,
    usbDfu,
    serialBootloader,
    swd,
    jtag,
    vendorUtility,
    networkBootloader
};

struct TargetProfile
{
    std::string targetId;
    std::string boardRevision;
    CpuArchitecture architecture = CpuArchitecture::unknown;
    std::uint32_t cpuHz = 0;
    std::uint32_t flashBytes = 0;
    std::uint32_t ramBytes = 0;
    std::uint32_t audioSampleRate = 0;
    std::uint16_t audioChannels = 0;
    std::uint16_t maxBlockSize = 0;
    FlashTransport transport = FlashTransport::none;
    bool requiresSignedImage = true;
    bool hasDualBankRollback = false;
    bool hasBootloaderRecovery = false;
};

struct FirmwareManifest
{
    std::uint32_t formatVersion = 1;
    std::string targetId;
    std::string boardRevision;
    std::string firmwareVersion;
    std::string minimumBootloaderVersion;
    std::string imageSha256;
    std::string signingKeyId;
    std::uint32_t imageBytes = 0;
    std::uint32_t audioSampleRate = 0;
    std::uint16_t audioChannels = 0;
};

struct InstallEvidence
{
    // These values must come from trusted device discovery, cryptographic
    // verification and backup/recovery checks, never from the user's prompt.
    bool deviceIdentityConfirmed = false;
    bool signatureVerified = false;
    bool backupCreated = false;
    bool recoveryPathVerified = false;
};

enum class ValidationError
{
    none,
    unsupportedTarget,
    unsupportedArchitecture,
    unsupportedTransport,
    targetMismatch,
    boardRevisionMismatch,
    invalidManifest,
    imageTooLarge,
    sampleRateMismatch,
    channelMismatch,
    unsignedImage,
    deviceIdentityNotConfirmed,
    backupMissing,
    recoveryUnavailable
};

struct ValidationResult
{
    ValidationError error = ValidationError::none;

    constexpr explicit operator bool() const noexcept
    {
        return error == ValidationError::none;
    }
};

inline bool isSupportedArchitecture(CpuArchitecture architecture) noexcept
{
    return architecture != CpuArchitecture::unknown;
}

inline bool isSupportedTransport(FlashTransport transport) noexcept
{
    return transport != FlashTransport::none;
}

inline ValidationResult validatePackage(const TargetProfile& target,
                                        const FirmwareManifest& manifest) noexcept
{
    if (target.targetId.empty() || target.boardRevision.empty()
        || target.architecture == CpuArchitecture::unknown
        || target.flashBytes == 0 || target.ramBytes == 0)
        return { ValidationError::unsupportedTarget };

    if (!isSupportedArchitecture(target.architecture))
        return { ValidationError::unsupportedArchitecture };

    if (!isSupportedTransport(target.transport))
        return { ValidationError::unsupportedTransport };

    if (manifest.formatVersion != 1 || manifest.targetId.empty()
        || manifest.firmwareVersion.empty() || manifest.imageSha256.size() != 64
        || manifest.imageBytes == 0)
        return { ValidationError::invalidManifest };

    if (manifest.targetId != target.targetId)
        return { ValidationError::targetMismatch };

    if (manifest.boardRevision != target.boardRevision)
        return { ValidationError::boardRevisionMismatch };

    if (manifest.imageBytes > target.flashBytes)
        return { ValidationError::imageTooLarge };

    if (manifest.audioSampleRate != target.audioSampleRate)
        return { ValidationError::sampleRateMismatch };

    if (manifest.audioChannels != target.audioChannels)
        return { ValidationError::channelMismatch };

    return {};
}

// This is deliberately a policy gate, not a flasher. Actual flashing must be
// implemented by a target-specific adapter and must re-check the device before
// writing. A prompt or generated source code can never bypass these checks.
inline ValidationResult validateInstall(const TargetProfile& target,
                                         const FirmwareManifest& manifest,
                                         const InstallEvidence& evidence) noexcept
{
    const auto packageResult = validatePackage(target, manifest);
    if (!packageResult)
        return packageResult;

    if (target.requiresSignedImage && !evidence.signatureVerified)
        return { ValidationError::unsignedImage };

    if (!evidence.deviceIdentityConfirmed)
        return { ValidationError::deviceIdentityNotConfirmed };

    if (!evidence.backupCreated)
        return { ValidationError::backupMissing };

    if (!target.hasDualBankRollback && !target.hasBootloaderRecovery)
        return { ValidationError::recoveryUnavailable };

    if (!evidence.recoveryPathVerified)
        return { ValidationError::recoveryUnavailable };

    return {};
}

inline std::string_view toString(ValidationError error) noexcept
{
    switch (error)
    {
        case ValidationError::none: return "valid";
        case ValidationError::unsupportedTarget: return "unsupported target";
        case ValidationError::unsupportedArchitecture: return "unsupported CPU architecture";
        case ValidationError::unsupportedTransport: return "unsupported flash transport";
        case ValidationError::targetMismatch: return "firmware target mismatch";
        case ValidationError::boardRevisionMismatch: return "board revision mismatch";
        case ValidationError::invalidManifest: return "invalid firmware manifest";
        case ValidationError::imageTooLarge: return "firmware image exceeds flash capacity";
        case ValidationError::sampleRateMismatch: return "audio sample rate mismatch";
        case ValidationError::channelMismatch: return "audio channel count mismatch";
        case ValidationError::unsignedImage: return "firmware signature not verified";
        case ValidationError::deviceIdentityNotConfirmed: return "device identity not confirmed";
        case ValidationError::backupMissing: return "firmware backup missing";
        case ValidationError::recoveryUnavailable: return "verified recovery path unavailable";
    }
    return "unknown validation error";
}
} // namespace gbdv::firmware
