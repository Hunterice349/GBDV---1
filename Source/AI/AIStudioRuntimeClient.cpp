#include "AIStudioRuntimeClient.h"

namespace
{
constexpr juce::int64 maximumUploadBytes = 32LL * 1024LL * 1024LL;
constexpr std::size_t maximumResponseBytes = 256U * 1024U;
constexpr int connectionTimeoutMs = 2500;

void finish(const AIStudioRuntimeClient::Completion& completion,
            bool success,
            const juce::String& message)
{
    if (completion)
        completion(success, message);
}
}

AIStudioRuntimeClient::AIStudioRuntimeClient() = default;

AIStudioRuntimeClient::~AIStudioRuntimeClient()
{
    // Requests are confined to this worker pool and never run on the audio thread.
    // The local endpoint has a bounded connection timeout.
    workerPool.removeAllJobs(true, 3500);
}

void AIStudioRuntimeClient::analyseWavAsync(juce::File wavFile, Completion completion)
{
    if (!wavFile.existsAsFile())
    {
        finish(completion, false, "The selected WAV file no longer exists.");
        return;
    }

    if (!wavFile.getFileExtension().equalsIgnoreCase(".wav"))
    {
        finish(completion, false, "Only WAV reference files are supported in this stage.");
        return;
    }

    const auto fileSize = wavFile.getSize();
    if (fileSize <= 0 || fileSize > maximumUploadBytes)
    {
        finish(completion, false, "WAV size must be between 1 byte and 32 MiB.");
        return;
    }

    workerPool.addJob([wavFile = std::move(wavFile),
                       completion = std::move(completion)]() mutable
    {
        juce::MemoryBlock audioData;
        if (!wavFile.loadFileAsData(audioData) || audioData.getSize() == 0
            || audioData.getSize() > static_cast<std::size_t>(maximumUploadBytes))
        {
            finish(completion, false, "Could not read the selected WAV file safely.");
            return;
        }

        // The endpoint is deliberately fixed to loopback. No remote host or cloud
        // service can be selected by project state or by the reference filename.
        const auto requestUrl = juce::URL(
            "http://127.0.0.1:8765/v1/analyze-audio").withPOSTData(audioData);

        int httpStatus = 0;
        const juce::URL::InputStreamOptions options(juce::URL::ParameterHandling::inAddress);
        auto input = requestUrl.createInputStream(
            options.withConnectionTimeoutMs(connectionTimeoutMs)
                   .withNumRedirectsToFollow(0)
                   .withExtraHeaders("Content-Type: audio/wav\r\n")
                   .withStatusCode(&httpStatus));

        if (input == nullptr)
        {
            finish(completion, false,
                   "Local AI Runtime is not responding at 127.0.0.1:8765. "
                   "Start the GBDV runtime and try again.");
            return;
        }

        juce::MemoryBlock response;
        char buffer[4096] {};
        while (response.getSize() < maximumResponseBytes)
        {
            const int bytesRead = input->read(buffer, static_cast<int>(sizeof(buffer)));
            if (bytesRead <= 0)
                break;
            response.append(buffer, static_cast<std::size_t>(bytesRead));
        }

        if (response.getSize() >= maximumResponseBytes && !input->isExhausted())
        {
            finish(completion, false, "Runtime response exceeded the 256 KiB safety limit.");
            return;
        }

        const auto responseText = juce::String::fromUTF8(
            static_cast<const char*>(response.getData()),
            static_cast<int>(response.getSize()));

        if (httpStatus != 200)
        {
            finish(completion, false,
                   "Runtime returned HTTP " + juce::String(httpStatus) + ". "
                   + responseText.substring(0, 1000));
            return;
        }

        if (responseText.isEmpty())
        {
            finish(completion, false, "Runtime returned an empty response.");
            return;
        }

        finish(completion, true, responseText);
    });
}
