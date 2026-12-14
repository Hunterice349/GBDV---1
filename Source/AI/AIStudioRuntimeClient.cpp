#include "AIStudioRuntimeClient.h"

namespace
{
constexpr juce::int64 maximumUploadBytes = 32LL * 1024LL * 1024LL;
constexpr std::size_t maximumResponseBytes = 256U * 1024U;
constexpr int connectionTimeoutMs = 2500;
constexpr int socketWaitTimeoutMs = 15000;

juce::ThreadPool& getRuntimeWorkerPool()
{
    // Shared for the plug-in module lifetime so closing an editor never waits
    // for a file read or local IPC request to finish.
    static juce::ThreadPool pool { 1 };
    return pool;
}

void finish(const AIStudioRuntimeClient::Completion& completion,
            bool success,
            const juce::String& message)
{
    if (completion)
        completion(success, message);
}

bool writeAll(juce::StreamingSocket& socket, const void* data, int bytes)
{
    const auto* cursor = static_cast<const char*>(data);
    int remaining = bytes;

    while (remaining > 0)
    {
        if (socket.waitUntilReady(false, connectionTimeoutMs) != 1)
            return false;

        const int written = socket.write(cursor, remaining);
        if (written <= 0)
            return false;

        cursor += written;
        remaining -= written;
    }

    return true;
}

bool readHttpResponse(juce::StreamingSocket& socket, juce::String& body, int& statusCode)
{
    juce::MemoryBlock response;
    char buffer[8192] {};

    while (response.getSize() < maximumResponseBytes)
    {
        const int ready = socket.waitUntilReady(true, socketWaitTimeoutMs);
        if (ready == 0)
            return false;
        if (ready < 0)
            return false;

        const int bytesRead = socket.read(buffer, static_cast<int>(sizeof(buffer)), false);
        if (bytesRead < 0)
            return false;
        if (bytesRead == 0)
            break;

        response.append(buffer, static_cast<std::size_t>(bytesRead));
    }

    if (response.getSize() >= maximumResponseBytes)
        return false;

    const auto raw = juce::String::fromUTF8(
        static_cast<const char*>(response.getData()),
        static_cast<int>(response.getSize()));
    const int separator = raw.indexOf("\r\n\r\n");
    if (separator < 0)
        return false;

    const auto headers = raw.substring(0, separator);
    body = raw.substring(separator + 4);
    const auto statusLine = headers.upToFirstOccurrenceOf("\r\n", false, false);
    const auto firstSpace = statusLine.indexOfChar(' ');
    if (firstSpace < 0)
        return false;

    statusCode = statusLine.substring(firstSpace + 1).upToFirstOccurrenceOf(" ", false, false).getIntValue();
    if (statusCode <= 0)
        return false;

    int expectedBodyBytes = -1;
    juce::StringArray headerLines;
    headerLines.addLines(headers);
    for (const auto& line : headerLines)
        if (line.trimStart().startsWithIgnoreCase("Content-Length:"))
            expectedBodyBytes = line.fromFirstOccurrenceOf(":", false, false).trim().getIntValue();

    if (expectedBodyBytes >= 0 && body.getNumBytesAsUTF8() != expectedBodyBytes)
        return false;

    return true;
}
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

    getRuntimeWorkerPool().addJob([wavFile = std::move(wavFile),
                       completion = std::move(completion)]() mutable
    {
        juce::MemoryBlock audioData;
        if (!wavFile.loadFileAsData(audioData) || audioData.getSize() == 0
            || audioData.getSize() > static_cast<std::size_t>(maximumUploadBytes))
        {
            finish(completion, false, "Could not read the selected WAV file safely.");
            return;
        }

        // Raw HTTP over a TCP socket keeps local IPC available on Windows, macOS
        // and Linux without enabling JUCE's optional libcurl dependency.
        juce::StreamingSocket socket;
        if (!socket.connect("127.0.0.1", 8765, connectionTimeoutMs))
        {
            finish(completion, false,
                   "Local AI Runtime is not responding at 127.0.0.1:8765. "
                   "Start the GBDV runtime and try again.");
            return;
        }

        const auto requestHeader =
            "POST /v1/analyze-audio HTTP/1.1\r\n"
            "Host: 127.0.0.1:8765\r\n"
            "Content-Type: audio/wav\r\n"
            "Content-Length: " + juce::String(static_cast<juce::int64>(audioData.getSize())) + "\r\n"
            "Connection: close\r\n\r\n";

        if (!writeAll(socket, requestHeader.toRawUTF8(), requestHeader.getNumBytesAsUTF8())
            || !writeAll(socket, audioData.getData(), static_cast<int>(audioData.getSize())))
        {
            socket.close();
            finish(completion, false, "Could not send the WAV reference to the local runtime.");
            return;
        }

        juce::String responseBody;
        int statusCode = 0;
        const bool responseRead = readHttpResponse(socket, responseBody, statusCode);
        socket.close();

        if (!responseRead)
        {
            finish(completion, false,
                   "The local runtime response was incomplete, timed out, or exceeded 256 KiB.");
            return;
        }

        if (statusCode != 200)
        {
            finish(completion, false,
                   "Runtime returned HTTP " + juce::String(statusCode) + ". "
                   + responseBody.substring(0, 1000));
            return;
        }

        if (responseBody.isEmpty())
        {
            finish(completion, false, "Runtime returned an empty response.");
            return;
        }

        finish(completion, true, responseBody);
    });
}
