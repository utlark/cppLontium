#pragma once

#include <cstdint>

/**
 * @brief Measured input video status of an LT8619C.
 *
 * Filled by LontiumDevice::GetStatusInfo(). The timing values come from the
 * bank 0x60 video-check counters; the health bits and the 19-bit pixel
 * clock come from bank 0x80.
 */
struct StatusInfo
{
    uint16_t activePixels {};       // Horizontal active pixels
    uint16_t activeLines {};        // Vertical active lines
    uint16_t totalPixels {};        // Total pixels per line
    uint16_t totalLines {};         // Total lines per frame

    uint16_t frontPorchPixels {};   // Horizontal front porch, pixels
    uint16_t backPorchPixels {};    // Horizontal back porch, pixels
    uint16_t syncPixels {};         // Horizontal sync width, pixels
    uint16_t frontPorchLines {};    // Vertical front porch, lines
    uint16_t backPorchLines {};     // Vertical back porch, lines
    uint16_t syncLines {};          // Vertical sync width, lines

    uint32_t pixelClockKhz = 0;     // Pixel clock, kHz (0x80:0x44-0x46)
    bool     tmdsClock     = false; // TMDS clock detected (0x80:0x43)
    bool     hsyncDetected = false; // Horizontal sync detected (0x80:0x13)
    bool     clockStable   = false; // Pixel clock stable (0x80:0x44)
    bool     rxLock        = false; // Input RX PLL lock (0x80:0x87)
    bool     lvdsLock      = false; // LVDS TX PLL lock (0x80:0x87)
    bool     readsValid    = false; // All status reads succeeded and passed verification
    size_t   failedReads   = 0;     // Failed reads (max 17: 10 bank-0x60 + 7 bank-0x80)
    size_t   corruptReads  = 0;     // Integrity failures (verified mode only)
};

/// failedReads value of a completely unreachable device (10 bank-0x60 units
/// + 7 bank-0x80 units). This is the all-NACK state used by the recoverer
/// and by one-shot --check.
inline constexpr size_t kAllReadsFailed = 17;
