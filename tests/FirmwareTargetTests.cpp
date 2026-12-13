#include "Firmware/FirmwareTarget.h"

#include <cassert>

using namespace gbdv::firmware;

int main()
{
    TargetProfile target;
    target.targetId = "example-dsp-board";
    target.boardRevision = "rev-a";
    target.architecture = CpuArchitecture::armCortexM;
    target.cpuHz = 480000000;
    target.flashBytes = 2u * 1024u * 1024u;
    target.ramBytes = 512u * 1024u;
    target.audioSampleRate = 48000;
    target.audioChannels = 2;
    target.maxBlockSize = 128;
    target.transport = FlashTransport::usbDfu;
    target.requiresSignedImage = true;
    target.hasDualBankRollback = true;

    FirmwareManifest manifest;
    manifest.targetId = target.targetId;
    manifest.boardRevision = target.boardRevision;
    manifest.firmwareVersion = "0.1.0";
    manifest.minimumBootloaderVersion = "1.0";
    manifest.imageSha256 = std::string(64, 'a');
    manifest.signingKeyId = "test-key";
    manifest.imageBytes = 256u * 1024u;
    manifest.audioSampleRate = 48000;
    manifest.audioChannels = 2;

    assert(validatePackage(target, manifest));

    InstallEvidence evidence;
    evidence.deviceIdentityConfirmed = true;
    evidence.signatureVerified = true;
    evidence.backupCreated = true;
    evidence.recoveryPathVerified = true;
    assert(validateInstall(target, manifest, evidence));

    auto wrongTarget = manifest;
    wrongTarget.targetId = "different-board";
    assert(validatePackage(target, wrongTarget).error == ValidationError::targetMismatch);

    auto oversized = manifest;
    oversized.imageBytes = target.flashBytes + 1u;
    assert(validatePackage(target, oversized).error == ValidationError::imageTooLarge);

    auto unsignedEvidence = evidence;
    unsignedEvidence.signatureVerified = false;
    assert(validateInstall(target, manifest, unsignedEvidence).error == ValidationError::unsignedImage);

    auto noBackup = evidence;
    noBackup.backupCreated = false;
    assert(validateInstall(target, manifest, noBackup).error == ValidationError::backupMissing);

    auto noRecovery = evidence;
    noRecovery.recoveryPathVerified = false;
    assert(validateInstall(target, manifest, noRecovery).error == ValidationError::recoveryUnavailable);

    target.boardRevision = "rev-b";
    assert(validatePackage(target, manifest).error == ValidationError::boardRevisionMismatch);

    return 0;
}
