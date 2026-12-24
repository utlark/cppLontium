#pragma once

#include <string>
#include <vector>

#include "I2cDevice.h"
#include "LontiumConfig.h"
#include "VideoInfo.h"

class LontiumDevice
{
public:
    enum class Value
    {
        OFF = 0,
        ON  = 1
    };

    explicit LontiumDevice (const std::string &device, const LontiumConfig &config, uint8_t addr = 0x32);

    [[nodiscard]] bool CheckChipId () const;

    [[nodiscard]] bool TmdsClockIsActive () const;

    [[nodiscard]] bool HdmiRxIsStable () const;

    [[nodiscard]] bool HsyncIsStable () const;

    [[nodiscard]] VideoInfo GetVideoInfo () const;

    void RxReset () const;

    void LvdsSoftReset () const;

    void SetHPD (Value value) const;

    void SetEDID (const std::vector<uint8_t> &values) const;

    void LvdsInit ();

    void LockDetect () const;

    void ColorConfig ();

private:
    I2cDevice     _i2c;
    LontiumConfig _config;

    void SelectBank (uint8_t bank) const;
};
