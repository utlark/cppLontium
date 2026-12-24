#pragma once

#include <cstdint>
#include <stdexcept>
#include <string>

/**
 * Selects the number of LVDS channels: single or dual link.
 */
enum class ChannelWidth : uint8_t
{
    Single = 0x00, // Single LVDS link (one channel)
    Dual   = 0x01  // Dual LVDS link (two channels)
};

/**
 * Selects how the LVDS output carries sync signals.
 */
enum class SyncMode : uint8_t
{
    DE   = 0x20, // Data Enable mode with a separate DE signal
    Sync = 0x00  // Sync-on-Green mode with composite sync signals
};

/**
 * Sets the number of bits per color channel.
 */
enum class ColorDepth : uint8_t
{
    Bit_8 = 0x00, // 8 bits per color channel (24-bit total color)
    Bit_6 = 0x10  // 6 bits per color channel (18-bit total color, FRC)
};

/**
 * Swaps the data channels between the LVDS ports.
 */
enum class CDPortSwap : uint8_t
{
    Disabled = 0x00, // Normal operation
    Enabled  = 0x02  // Swap the channel ports
};

/**
 * Swaps the red and blue color channels.
 */
enum class RBColorSwap : uint8_t
{
    Disabled = 0x00, // Normal RGB order
    Enabled  = 0x01  // Swap red and blue
};

/**
 * Selects how the detected input sync polarities map to the LVDS output.
 */
enum class SyncPolarity : uint8_t
{
    Auto = 0x00, // Invert active-low input syncs; output active-high (SDK behavior)
    Keep = 0x01  // Pass the detected input polarity through unchanged (default)
};

/**
 * Master control for the LVDS output stage.
 */
enum class LvdsOutput : uint8_t
{
    Disabled = 0x00, // Disable LVDS output (power saving mode)
    Enabled  = 0x40  // Enable LVDS output
};

/**
 * Selects the data mapping format for the LVDS output.
 */
enum class LvdsMap : uint8_t
{
    VESA  = 0x00, // VESA mapping (common for PC displays)
    JEIDA = 0x80  // JEIDA mapping (common for Japanese displays)
};

/**
 * Conversion mode for video and color formats.
 */
enum class CpConvertMode : uint8_t
{
    // Standard-definition television formats (4:3 or 16:9), for example
    // 480i, 480p (720x480), 576i, 576p (720x576).
    SDTV = 0x00,

    // Standard-definition PC formats (4:3), for example 640x480 (VGA),
    // 800x600 (SVGA), 1024x768 (XGA), 1152x864 (XGA+).
    SDPC = 0x10,

    // High-definition television formats (16:9), for example 1280x720
    // (720p), 1920x1080 (1080p, 1080i).
    HDTV = 0x20,

    // High-definition PC formats (16:9 or 16:10), for example 1366x768
    // (WXGA), 1600x900 (HD+), 1920x1200 (WUXGA), 2560x1440 (QHD).
    HDPC = 0x30
};

struct LontiumConfig
{
    LvdsMap       lvdsMap       = LvdsMap::VESA;
    LvdsOutput    lvdsOutput    = LvdsOutput::Enabled;
    CpConvertMode cpConvertMode = CpConvertMode::HDTV;
    ChannelWidth  channelWidth  = ChannelWidth::Dual;
    SyncMode      syncMode      = SyncMode::Sync;
    ColorDepth    colorDepth    = ColorDepth::Bit_8;
    CDPortSwap    cdPortSwap    = CDPortSwap::Disabled;
    RBColorSwap   rbColorSwap   = RBColorSwap::Disabled;
    SyncPolarity  syncPolarity  = SyncPolarity::Keep;

    static auto strToMap (const std::string &s) -> LvdsMap
    {
        if (s == "vesa")
            return LvdsMap::VESA;
        if (s == "jeida")
            return LvdsMap::JEIDA;
        throw std::invalid_argument("Invalid mapping: " + s + ". Allowed: vesa|jeida");
    }

    static auto strToOutput (const std::string &s) -> LvdsOutput
    {
        if (s == "on")
            return LvdsOutput::Enabled;
        if (s == "off")
            return LvdsOutput::Disabled;
        throw std::invalid_argument("Invalid output: " + s + ". Allowed: on|off");
    }

    static auto strToCP (const std::string &s) -> CpConvertMode
    {
        if (s == "sdtv")
            return CpConvertMode::SDTV;
        if (s == "sdpc")
            return CpConvertMode::SDPC;
        if (s == "hdtv")
            return CpConvertMode::HDTV;
        if (s == "hdpc")
            return CpConvertMode::HDPC;
        throw std::invalid_argument("Invalid cp-mode: " + s + ". Allowed: sdtv|sdpc|hdtv|hdpc");
    }

    static auto strToChannel (const std::string &s) -> ChannelWidth
    {
        if (s == "single")
            return ChannelWidth::Single;
        if (s == "dual")
            return ChannelWidth::Dual;
        throw std::invalid_argument("Invalid channel-width: " + s + ". Allowed: single|dual");
    }

    static auto strToSync (const std::string &s) -> SyncMode
    {
        if (s == "de")
            return SyncMode::DE;
        if (s == "sync")
            return SyncMode::Sync;
        throw std::invalid_argument("Invalid sync: " + s + ". Allowed: de|sync");
    }

    static auto strToColorDepth (const std::string &s) -> ColorDepth
    {
        if (s == "6")
            return ColorDepth::Bit_6;
        if (s == "8")
            return ColorDepth::Bit_8;
        throw std::invalid_argument("Invalid color-depth: " + s + ". Allowed: 6|8");
    }

    static auto strToCD (const std::string &s) -> CDPortSwap
    {
        if (s == "on")
            return CDPortSwap::Enabled;
        if (s == "off")
            return CDPortSwap::Disabled;
        throw std::invalid_argument("Invalid cd-swap: " + s + ". Allowed: on|off");
    }

    static auto strToRB (const std::string &s) -> RBColorSwap
    {
        if (s == "on")
            return RBColorSwap::Enabled;
        if (s == "off")
            return RBColorSwap::Disabled;
        throw std::invalid_argument("Invalid rb-swap: " + s + ". Allowed: on|off");
    }

    static auto strToSyncPolarity (const std::string &s) -> SyncPolarity
    {
        if (s == "auto")
            return SyncPolarity::Auto;
        if (s == "keep")
            return SyncPolarity::Keep;
        throw std::invalid_argument("Invalid sync-polarity: " + s + ". Allowed: auto|keep");
    }
};
