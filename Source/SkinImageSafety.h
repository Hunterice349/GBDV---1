#pragma once

#include <JuceHeader.h>
#include <cstdint>
#include <limits>

namespace SkinImageSafety
{
constexpr std::size_t maxFileBytes = 5u * 1024u * 1024u;
constexpr std::uint32_t maxDimension = 8192u;
constexpr std::uint64_t maxPixelCount = 16000000u;

inline std::uint16_t readBE16(const std::uint8_t* p) noexcept
{
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8u) | p[1]);
}

inline std::uint32_t readBE32(const std::uint8_t* p) noexcept
{
    return (static_cast<std::uint32_t>(p[0]) << 24u)
         | (static_cast<std::uint32_t>(p[1]) << 16u)
         | (static_cast<std::uint32_t>(p[2]) << 8u)
         | static_cast<std::uint32_t>(p[3]);
}

inline bool dimensionsAreSafe(std::uint32_t width, std::uint32_t height) noexcept
{
    return width > 0u && height > 0u
        && width <= maxDimension && height <= maxDimension
        && static_cast<std::uint64_t>(width) * height <= maxPixelCount;
}

// Read dimensions from the image header before asking the decoder to allocate
// a pixel buffer. Supported formats intentionally match the skin file picker.
inline bool hasSafeHeader(const void* rawData, std::size_t size) noexcept
{
    if (rawData == nullptr || size < 10u || size > maxFileBytes)
        return false;

    const auto* data = static_cast<const std::uint8_t*>(rawData);

    // PNG: signature followed by IHDR width/height.
    static constexpr std::uint8_t pngSignature[] {
        0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a
    };
    if (size >= 24u && juce::MemoryBlock(data, 8u).matches(pngSignature, 8u))
        return dimensionsAreSafe(readBE32(data + 16u), readBE32(data + 20u));

    // GIF87a / GIF89a: logical screen width and height are little-endian.
    if (size >= 10u
        && ((data[0] == 'G' && data[1] == 'I' && data[2] == 'F'
             && data[3] == '8' && (data[4] == '7' || data[4] == '9') && data[5] == 'a')))
    {
        const auto width = static_cast<std::uint32_t>(data[6])
                         | (static_cast<std::uint32_t>(data[7]) << 8u);
        const auto height = static_cast<std::uint32_t>(data[8])
                          | (static_cast<std::uint32_t>(data[9]) << 8u);
        return dimensionsAreSafe(width, height);
    }

    // JPEG: walk marker segments and stop at the first supported SOF marker.
    if (size < 4u || data[0] != 0xffu || data[1] != 0xd8u)
        return false;

    std::size_t offset = 2u;
    while (offset + 4u <= size)
    {
        if (data[offset] != 0xffu)
            return false;

        while (offset < size && data[offset] == 0xffu)
            ++offset;
        if (offset >= size)
            return false;

        const auto marker = data[offset++];
        if (marker == 0xd9u || marker == 0xdau)
            return false;

        // Standalone markers do not carry a segment length.
        if (marker == 0x01u || (marker >= 0xd0u && marker <= 0xd7u))
            continue;

        if (offset + 2u > size)
            return false;
        const auto segmentLength = static_cast<std::size_t>(readBE16(data + offset));
        if (segmentLength < 2u || segmentLength > size - offset)
            return false;

        const bool isStartOfFrame =
            (marker >= 0xc0u && marker <= 0xc3u)
            || (marker >= 0xc5u && marker <= 0xc7u)
            || (marker >= 0xc9u && marker <= 0xcbu)
            || (marker >= 0xcdu && marker <= 0xcfu);

        if (isStartOfFrame)
        {
            if (segmentLength < 7u)
                return false;
            const auto height = readBE16(data + offset + 3u);
            const auto width = readBE16(data + offset + 5u);
            return dimensionsAreSafe(width, height);
        }

        offset += segmentLength;
    }

    return false;
}

inline bool isSafeData(const void* data, std::size_t size) noexcept
{
    return hasSafeHeader(data, size);
}

inline juce::Image loadFromData(const void* data, std::size_t size)
{
    if (!hasSafeHeader(data, size))
        return {};

    auto image = juce::ImageFileFormat::loadFrom(data, size);
    if (!image.isValid()
        || !dimensionsAreSafe(static_cast<std::uint32_t>(image.getWidth()),
                              static_cast<std::uint32_t>(image.getHeight())))
        return {};

    return image;
}

inline juce::Image loadFromFile(const juce::File& file)
{
    if (!file.existsAsFile())
        return {};

    const auto fileSize = file.getSize();
    if (fileSize <= 0 || static_cast<std::uint64_t>(fileSize) > maxFileBytes)
        return {};

    juce::MemoryBlock bytes;
    if (!file.loadFileAsData(bytes) || bytes.getSize() != static_cast<std::size_t>(fileSize))
        return {};

    return loadFromData(bytes.getData(), bytes.getSize());
}
} // namespace SkinImageSafety
