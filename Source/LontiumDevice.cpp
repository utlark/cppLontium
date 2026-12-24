#include <stdexcept>
#include <thread>

#include "LontiumDevice.h"
#include "LontiumRegisters.h"

LontiumDevice::LontiumDevice (const std::string &device, const LontiumConfig &config, const uint8_t addr) : _i2c(device, addr), _config(config)
{ }

bool LontiumDevice::CheckChipId () const
{
    SelectBank(BANK_RXTX);

    const std::vector<uint8_t> idBytes = _i2c.ReadRegs(LT8619C_REG_CHIP_ID_23_16, 3);
    const uint32_t             chipId  = (static_cast<uint32_t>(idBytes[0]) << 16) | (static_cast<uint32_t>(idBytes[1]) << 8) | static_cast<uint32_t>(idBytes[2]);

    return chipId == LT8619C_ID;
}

bool LontiumDevice::TmdsClockIsActive () const
{
    SelectBank(BANK_HDMIRX);
    return (_i2c.ReadReg(LT8619C_REG_RGOD_CLK_DET) & 0x80) != 0; // 0x80: RGOD_CLK_DET (bit 7)
}

bool LontiumDevice::HdmiRxIsStable () const
{
    SelectBank(BANK_HDMIRX);
    return (_i2c.ReadReg(LT8619C_REG_RGOD_FREQ_CHG) & 0x08) != 0; // 0x08: RGOD_CLK_STABLE (bit 3)
}

bool LontiumDevice::HsyncIsStable () const
{
    SelectBank(BANK_HDMIRX);
    return (_i2c.ReadReg(LT8619C_REG_RGOD_HSYNC_DET) & 0x01) != 0; // 0x01: RGOD_HSYNC_DET (bit 0)
}

VideoInfo LontiumDevice::GetVideoInfo () const
{
    VideoInfo videoInfo = {};

    SelectBank(BANK_RXTX);
    videoInfo.hActive = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_ACT_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_ACT_11_8) << 8);
    videoInfo.vActive = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_ACT_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_ACT_15_8) << 8);

    videoInfo.hTotal = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_TOTAL_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_TOTAL_11_8) << 8);
    videoInfo.vTotal = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_TOTAL_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_TOTAL_15_8) << 8);

    videoInfo.vFrontPorch = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_FP_7_0);
    videoInfo.vBackPorch  = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_BP_7_0);
    videoInfo.vSyncWidth  = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_VS_WID_7_0);

    videoInfo.hFrontPorch = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_FP_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_FP_11_8) << 8);
    videoInfo.hBackPorch  = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_BP_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_BP_11_8) << 8);
    videoInfo.hSyncWidth  = _i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_WID_7_0) | (_i2c.ReadReg(LT8619C_REG_RGOD_CHK_VID_HS_WID_11_8) << 8);

    SelectBank(BANK_HDMIRX); // 0x07: RGOD_FREQ_IN_KHZ[18:16] (bits 2:0)
    videoInfo.clockFreq = (_i2c.ReadReg(LT8619C_REG_RGOD_FREQ_CHG) & 0x07) << 16 | _i2c.ReadReg(LT8619C_REG_RGOD_FREQ_IN_KHZ_15_8) << 8 | _i2c.ReadReg(LT8619C_REG_RGOD_FREQ_IN_KHZ_7_0);

    return videoInfo;
}

void LontiumDevice::RxReset () const
{
    SelectBank(BANK_RXTX);

    // LVDSPLL soft reset + RXPLL lock-detect control
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xBF); // 0xBF: assert RG_LVDSPLL_SW_RST_N (bit 1 = 0)
    _i2c.WriteReg(LT8619C_REG_RGD_HDMIRX_SW_RST_N, 0xFD); // 0xFD: RGD_RXPLL_LOCK_RST_EN = 0 (bit 0)
    std::this_thread::sleep_for(std::chrono::milliseconds(15));

    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xFF); // 0xFF: de-assert LVDSPLL reset
    _i2c.WriteReg(LT8619C_REG_RGD_HDMIRX_SW_RST_N, 0xFF); // 0xFF: RGD_RXPLL_LOCK_RST_EN = 1

    // ACR + LVDSPLL + HDMI RX + CDR soft resets
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xC7); // 0xC7: assert RG_ACR_SW_RST_N (bit 2) + RG_LVDSPLL_SW_RST_N (bit 1)
    _i2c.WriteReg(LT8619C_REG_RGD_HDMIRX_SW_RST_N, 0x0F); // 0x0F: assert HDMIRX + CDR0/1/2 resets (bits 7:4 = 0)
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xFF); // 0xFF: de-assert ACR + LVDSPLL resets
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    _i2c.WriteReg(LT8619C_REG_RGD_HDMIRX_SW_RST_N, 0x8F); // 0x8F: de-assert HDMIRX reset, keep CDR0/1/2 in reset
    std::this_thread::sleep_for(std::chrono::milliseconds(30));

    _i2c.WriteReg(LT8619C_REG_RGD_HDMIRX_SW_RST_N, 0xFF); // 0xFF: de-assert CDR resets
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
}

void LontiumDevice::LvdsSoftReset () const
{
    SelectBank(BANK_RXTX);

    // LVDSPLL soft reset
    uint8_t reg = _i2c.ReadReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N);
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, reg & ~0x02); // assert LVDSPLL reset (bit 1 = 0)
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, reg | 0x02); // de-assert LVDSPLL reset (bit 1 = 1)

    // LVDS Tx controller module soft reset
    reg = _i2c.ReadReg(LT8619C_REG_RGD_LVDS_SW_RST_N);
    _i2c.WriteReg(LT8619C_REG_RGD_LVDS_SW_RST_N, reg & ~0x04); // assert LVDS Tx controller reset (bit 2 = 0)
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    _i2c.WriteReg(LT8619C_REG_RGD_LVDS_SW_RST_N, reg | 0x04); // de-assert LVDS Tx controller reset (bit 2 = 1)
}

void LontiumDevice::SetHPD (const Value value) const
{
    SelectBank(BANK_HDMIRX);

    if (Value::ON == value)
        _i2c.WriteReg(LT8619C_REG_RGD_SOFT_RX_HPD, _i2c.ReadReg(LT8619C_REG_RGD_SOFT_RX_HPD) | 0x08); // set bit 3: RGD_SOFT_RX_HPD = 1
    else
        _i2c.WriteReg(LT8619C_REG_RGD_SOFT_RX_HPD, _i2c.ReadReg(LT8619C_REG_RGD_SOFT_RX_HPD) & 0xF7); // clear bit 3: RGD_SOFT_RX_HPD = 0
}

void LontiumDevice::SetEDID (const std::vector<uint8_t> &values) const
{
    SelectBank(BANK_HDMIRX);

    // EDID shadow: enable, stream 256 bytes, disable
    _i2c.WriteReg(LT8619C_REG_RGD_EDID_OFST_AUTO_RST_EN, 0x07);   // RGD_ACCS_EDID_EN + RGD_DIS_RX_DDC_60 + RGD_DIS_RX_DDC_INTF (enable EDID shadow operation)
    _i2c.WriteReg(LT8619C_REG_RGD_ACCS_EDID_INIT_ADDR_7_0, 0x00); // EDID offset address = 0x00

    _i2c.WriteRegs(LT8619C_REG_RGOD_EDID_RDATA_7_0, values);

    _i2c.WriteReg(LT8619C_REG_RGD_EDID_OFST_AUTO_RST_EN, 0x02); // RGD_DIS_RX_DDC_60 only (EDID shadow off)
}

void LontiumDevice::LvdsInit ()
{
    // HDMI Rx: clock stabilization option
    SelectBank(BANK_HDMIRX);
    _i2c.WriteReg(LT8619C_REG_RGD_CLK_STABLE_OPT_1_0, _i2c.ReadReg(LT8619C_REG_RGD_CLK_STABLE_OPT_1_0) | 0x30); // 0x30: RGD_CLK_STABLE_OPT[1:0] = 11b (CLK_DET & ~FREQ_CHG)

    // System clock, Rx clock detector, gate clocks
    SelectBank(BANK_RXTX);
    _i2c.WriteReg(LT8619C_REG_RG_SYS_CLK_SEL, 0x08);             // 0x08: sys_clk = xtal (25 MHz)
    _i2c.WriteReg(LT8619C_REG_RG_CLK_DET_COMP_EN, 0x90);         // 0x90: RG_CLK_DET_COMP_EN (bit 4) + RESERVED (bit 7)
    _i2c.WriteReg(LT8619C_REG_RG_TTL_EN, 0x07);                  // 0x07: RG_TTL_EN + STR_SET A/B/C = enhanced
    _i2c.WriteReg(LT8619C_REG_RGD_GAT_ANA_REG_SYS_CLK_EN, 0xf2); // 0xf2: ANA/BIM/HDMI/HDCP + GPIO test clocks on, LVDSPLL lock-detect clock off

    // LVDS output path: gate clocks, data format, PLL
    SelectBank(BANK_RXTX);
    _i2c.WriteReg(LT8619C_REG_RGD_GAT_LVDS_CLK_EN, 0xe7); // 0xe7: LVDS/BT/EDID/DP-ID/vid-chk/int clocks on, CEC off
    // clang-format off
    _i2c.WriteReg(
            LT8619C_REG_RGD_LVDS_DP_BIT_SHF, static_cast<uint8_t>(_config.lvdsMap) |
                                              static_cast<uint8_t>(_config.lvdsOutput)  |
                                              static_cast<uint8_t>(_config.syncMode)    |
                                              static_cast<uint8_t>(_config.colorDepth)  |
                                              static_cast<uint8_t>(_config.cDPortSwap)  |
                                              static_cast<uint8_t>(_config.rBColorSwap)
    ); // mapping (7) + LVDS out (6) + DE (5) + 6-bit (4) + port swap (1) + R/B swap (0)
    // clang-format on
    if (_config.colorDepth == ColorDepth::Bit_6)
        _i2c.WriteReg(LT8619C_REG_RGD_DT_6B_OUT_EN, 0x38);                                            // 0x38: 6-bit output + 8->6-bit dither
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_PD, 0x58);                                                   // 0x58: adaptive PLL, lock block on, ref = pixel clock, BT = 2x ref
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_PREDIV_SEL_1_0, static_cast<uint8_t>(_config.channelWidth)); // 0x00/0x01: ref divider /1 (single) / /2 (dual)
    _i2c.WriteReg(LT8619C_REG_RG_TTL_EN, 0x00);                                                       // 0x00: TTL phy off

    // LVDS lane drive current (3.5 mA per lane)
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX0_ISEL_3_0, 0x66); // 0x66: 3.5 mA per lane (0110b x2)
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX2_ISEL_3_0, 0x66); // 0x66: 3.5 mA per lane (0110b x2)
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX3_ISEL_3_0, 0x66); // 0x66: 3.5 mA per lane (0110b x2)
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TX1_ISEL_3_0, 0x66); // 0x66: 3.5 mA per lane (0110b x2)
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TXC_ISEL_3_0, 0x66); // 0x66: 3.5 mA per lane (0110b x2)

    // LVDS lane VCOM (1.20 V) + tail resistor
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX0_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX1_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX2_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TXC_POL_SEL, 0x4c);      // 0x4c: VCOM = 1.20 V, no swap, tail on, clk delay = 4 serial clocks
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_TX3_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TX0_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TX1_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TX2_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TXC_POL_SEL, 0x4c);      // 0x4c: VCOM = 1.20 V, no swap, tail on, clk delay = 4 serial clocks
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_TX3_VCOM_SEL_2_0, 0x41); // 0x41: VCOM = 1.20 V, no polarity swap, tail resistor on

    // PLL filter, charge pump, dual-port output
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_LPF_SEL_3_0, 0xb0);                                    // 0xb0: RG_LVDSPLL_LPF_SEL = 1011b
    _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_CPCUR_SET_3_0, 0x10);                                  // 0x10: RG_LVDSPLL_CPCUR_SET = 0001b
    _i2c.WriteReg(LT8619C_REG_RGD_LVDS_DP_BUS_WID, static_cast<uint8_t>(_config.channelWidth)); // 0x00/0x01: single/dual-port output

    LockDetect();
    LvdsSoftReset();

    // Channel bias + final gate clocks
    SelectBank(BANK_RXTX);
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_C_IBIAS_ABS_EN, 0x18);     // 0x18: abs + relative bias on, PD/test off
    _i2c.WriteReg(LT8619C_REG_RG_LVDS_D_IBIAS_ABS_EN, 0x18);     // 0x18: abs + relative bias on, PD/test off
    _i2c.WriteReg(LT8619C_REG_RGD_GAT_ANA_REG_SYS_CLK_EN, 0xe7); // 0xe7: ANA/BIM/HDMI/HDCP + LVDSPLL lock-detect + GPIO test clocks on
}

void LontiumDevice::LockDetect () const
{
    const auto timeout   = std::chrono::seconds(5);
    const auto startTime = std::chrono::steady_clock::now();

    SelectBank(BANK_HDMIRX);
    while ((_i2c.ReadReg(LT8619C_REG_LVDSPLL_LOCK_OUT) & 0x20) == 0x00) // 0x20: LVDSPLL_LOCK_OUT (bit 5)
    {
        if (std::chrono::steady_clock::now() - startTime >= timeout)
            throw std::runtime_error("LVDS PLL lock det failed");

        SelectBank(BANK_RXTX);

        _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xFD); // 0xFD: assert RG_CLKGEN_SW_RST_N (bit 0 = 0)
        std::this_thread::sleep_for(std::chrono::milliseconds(75));

        _i2c.WriteReg(LT8619C_REG_RG_LVDSPLL_SW_RST_N, 0xFF); // 0xFF: de-assert CLKGEN reset
        std::this_thread::sleep_for(std::chrono::milliseconds(75));

        SelectBank(BANK_HDMIRX);
    }
}

void LontiumDevice::ColorConfig ()
{
    SelectBank(BANK_HDMIRX);

    // AVI info packet: bits 5:4 = input color space (00 = RGB, 01 = YCbCr422, 10 = YCbCr444)
    if ((_i2c.ReadReg(LT8619C_REG_RGOD_PKT_AVI_PB1_7_0) & 0x60) != 0x00)
    {
        SelectBank(BANK_RXTX);
        _i2c.WriteReg(LT8619C_REG_RGD_GAT_CSC_PIX_CLK_EN, 0x8c); // 0x8c: CSC pix clock + YCbCr444<->422 converter clocks

        SelectBank(BANK_HDMIRX);
        if ((_i2c.ReadReg(LT8619C_REG_RGOD_PKT_AVI_PB1_7_0) & 0x60) == 0x20)
        {
            SelectBank(BANK_RXTX);
            _i2c.WriteReg(LT8619C_REG_RGD_YCBCR_422TO444_EN, 0x01); // 0x01: RGD_YCBCR_422TO444_EN (YUV422 to YUV444)
        }
        else
        {
            SelectBank(BANK_RXTX);
            _i2c.WriteReg(LT8619C_REG_RGD_YCBCR_422TO444_EN, 0x00); // 0x00: YUV422 to YUV444 off
        }

        _i2c.WriteReg(LT8619C_REG_RGD_Y2R_EN, 0x40 | static_cast<uint8_t>(_config.cpConvertMode)); // 0x40: RGD_Y2R_EN + RGD_Y2R_MODE[5:4]
    }
    else
    {
        SelectBank(BANK_RXTX);
        _i2c.WriteReg(LT8619C_REG_RGD_GAT_CSC_PIX_CLK_EN, 0x80); // 0x80: CSC pix clock only (bit 7 must stay 1)
        _i2c.WriteReg(LT8619C_REG_RGD_Y2R_EN, 0x00);             // 0x00: YCbCr to RGB off (input is RGB)
    }
}

void LontiumDevice::SelectBank (const uint8_t bank) const
{
    _i2c.WriteReg(LT8619C_REG_BANK_SELECT, bank);
}
