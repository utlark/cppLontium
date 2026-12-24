#pragma once

#include <cstdint>

// LT8619C register map.
//
// Names come from the vendor register list (LT8619C_Register_List_Preliminary.pdf).
//
// A bank is selected through the BANK_SEL register:
//   0x60: RX/TX config (soft resets, video timing readout, LVDS PLL, TX lanes)
//   0x80: HDMI RX status (detection bits, input frequency, EDID shadow)
namespace Lt8619c
{

// Bank selector register address (bank value written to it).
enum class Bank : uint8_t
{
    Default = 0x00,
    RxTx    = 0x60,
    HdmiRx  = 0x80
};

static constexpr uint8_t BankSel = 0xFF;

// Expected CHIP_ID bytes (bank 0x60, registers 0x00-0x02).
inline constexpr uint8_t ChipIdHighValue = 0x16;
inline constexpr uint8_t ChipIdMidValue  = 0x04;
inline constexpr uint8_t ChipIdLowValue  = 0xB0;

// Bank 0x60: RX/TX configuration.
struct Reg60
{
    // Identification (read-only, expected 0x16 0x04 0xB0)
    static constexpr uint8_t ChipIdHigh = 0x00;
    static constexpr uint8_t ChipIdMid  = 0x01;
    static constexpr uint8_t ChipIdLow  = 0x02;

    // Module clock gates
    static constexpr uint8_t RegClkGates   = 0x04; // RGD_GAT_*_SYS_CLK_EN, default 0xF0
    static constexpr uint8_t TxClockGates  = 0x06; // bit7 LVDS TX, bit6 BT TX, ..., default 0x67
    static constexpr uint8_t CscClockGates = 0x07; // bit7 CSC pix_clk (must stay 1), ...

    // Soft resets (bit set = released, cleared = in reset)
    static constexpr uint8_t RxSoftReset   = 0x09; // bit7 HDMI RX, bits6:4 CDR0-2, bit3 BW, bit2 index, bit1 lock detect, bit0 HW lock reset
    static constexpr uint8_t LvdsLockReset = 0x0A; // bit6 LVDS PLL lock-detect soft reset, bits5:1 HDMI audio/ACR resets (default 0xFF)
    static constexpr uint8_t ModSoftReset  = 0x0C; // bit6 EDID, bit5 DP-ID, bit4 CEC, bit3 MBIST, bit2 video check, bit1 CSC, bit0 interrupt
    static constexpr uint8_t TxSoftReset   = 0x0D; // bit3 test pattern, bit2 LVDS TX controller, bit1 BT TX, bit0 BT afifo
    static constexpr uint8_t PllSoftReset  = 0x0E; // bit7 RX cal, bit6 RX PLL, bits5:3 PI0-2, bit2 audio PLL, bit1 LVDS PLL, bit0 clkgen

    // Video timing readout (read-only, RGOD_CHK_VID_*)
    static constexpr uint8_t VSyncWidth    = 0x13; // vsync width in lines
    static constexpr uint8_t HSyncWidthHi  = 0x14; // hsync width in pixels [11:8]
    static constexpr uint8_t HSyncWidthLo  = 0x15; // hsync width in pixels [7:0]
    static constexpr uint8_t VBackPorch    = 0x16; // vertical back porch in lines
    static constexpr uint8_t VFrontPorch   = 0x17; // vertical front porch in lines
    static constexpr uint8_t HBackPorchHi  = 0x18; // horizontal back porch in pixels [11:8]
    static constexpr uint8_t HBackPorchLo  = 0x19; // [7:0]
    static constexpr uint8_t HFrontPorchHi = 0x1A; // horizontal front porch in pixels [11:8]
    static constexpr uint8_t HFrontPorchLo = 0x1B; // [7:0]
    static constexpr uint8_t VTotalHi      = 0x1C; // total lines per frame [11:8]
    static constexpr uint8_t VTotalLo      = 0x1D; // [7:0]
    static constexpr uint8_t HTotalHi      = 0x1E; // total pixels per line [15:8]
    static constexpr uint8_t HTotalLo      = 0x1F; // [7:0]
    static constexpr uint8_t VActiveHi     = 0x20; // active lines [11:8]
    static constexpr uint8_t VActiveLo     = 0x21; // [7:0]
    static constexpr uint8_t HActiveHi     = 0x22; // active pixels [15:8]
    static constexpr uint8_t HActiveLo     = 0x23; // [7:0]
    static constexpr uint8_t TimingHiMask  = 0x0F; // valid bits in the [11:8]/[15:8] timing bytes

    // Frame period, in sys_clk cycles (RGOD_CHK_SYNC_VTIME[23:0], read-only):
    // the measured frame period of the video check module.
    static constexpr uint8_t VTimeHi  = 0x10; // [23:16]
    static constexpr uint8_t VTimeMid = 0x11; // [15:8]
    static constexpr uint8_t VTimeLo  = 0x12; // [7:0]

    // Interrupt output level (read-only)
    static constexpr uint8_t IntOut = 0x2F; // bit0: 1 = active interrupt pending

    // Event latches (RGOD_INT_FLAG*, read-only, sticky; clear them by writing
    // 0x38/0x39/0x3A/0x3C; they do not clear on read)
    static constexpr uint8_t EventLatch0    = 0x40; // RXPLL lock/loss, HDMI mode, HSYNC det, DPLL lock
    static constexpr uint8_t EventLatch1    = 0x41; // VIC change, audio detect/data error, TMDS ECC error
    static constexpr uint8_t EventLatch2    = 0x42; // CDR lock/loss, RX clk det, clk stable, N/CTS, FIFO
    static constexpr uint8_t EventLatch4    = 0x44; // LVDSPLL lock/loss, LVDS AFIFO full/empty
    // Latch clear registers (writing 0 clears the corresponding latch)
    static constexpr uint8_t IntClr0        = 0x38; // clears 0x40
    static constexpr uint8_t IntClr1        = 0x39; // clears 0x41
    static constexpr uint8_t IntClr2        = 0x3A; // clears 0x42
    static constexpr uint8_t IntClr4        = 0x3C; // clears 0x44
    static constexpr uint8_t PatternMonitor = 0x4F; // pattern-monitor VT/HT/DE/data flags, GPIO FT done/ok

    // Color space converter
    static constexpr uint8_t YuvConvert = 0x52; // bit3 RGB->YCbCr, bit2 YPbPr->YCbCr, bit1 444->422, bit0 422->444
    static constexpr uint8_t YuvToRgb   = 0x53; // bit6 YCbCr->RGB enable, bits5:4 convert mode

    // LVDS output
    static constexpr uint8_t LvdsAfifo  = 0x58; // config bits7:2 + RO bits1:0 LVDS AFIFO empty/full
    static constexpr uint8_t LvdsOutput = 0x59; // bit7: bit shift (VESA/JEIDA). bit6: data out enable. bit5: DE mode. bit4: 6-bit.
                                                // bit3: hsync pol adjust. bit2: vsync pol adjust. bit1: C/D port swap. bit0: R/B swap.
    static constexpr uint8_t LvdsBus    = 0x5C; // bit0 bus width: 0 = single port, 1 = dual port
    static constexpr uint8_t Dither     = 0x5F; // bit5 6-bit out, bit4 round, bit3 dither

    // Audio pin mux (bit set = pin routed to the audio function; 0xFF = GPIO)
    static constexpr uint8_t AudioPinMux0 = 0x4C; // pin 19: IIS SD0 / SPDIF select (default 0x00 = IIS on the pin)
    static constexpr uint8_t AudioPinMux1 = 0x4D; // pins 68-71: IIS D1-D3 / WS / SCLK / MCLK select (default 0x00 = IIS on the pins)

    // System clock & reference
    static constexpr uint8_t SysClk     = 0x80; // bit4: 0 = xtal, 1 = internal ring; bits3:0 ring bias
    static constexpr uint8_t RefRes     = 0x89; // bit3: 0 = external 2K (REXT), 1 = internal; bits7:4 bandgap chop frequency
    static constexpr uint8_t RxCalOpt   = 0x8A; // bits7:6 cal iterations (15/31/47/63), bit5 auto power-down, bit4 cal enable, bits3:0 AFE bandwidth (default 0xF8)
    static constexpr uint8_t RxClkDet   = 0x8B; // bit4 clk detect comparator, bit1 clk detect sel, bit0 receiver power down
    static constexpr uint8_t RxPllBtClk = 0x96; // bit7: doub clock valid. bits6:5: reference mux. bit4: LPF select.
                                                // bits3:0: LPF resistance (BT/YUV path, not used on this line).

    // Clock delay-detect status (read-only, RGO_*)
    static constexpr uint8_t BtClkPhase = 0x91; // bit2: 0 = BT clock ahead, 1 = lag. bit1: resistor cal.
                                                // bit0: rx cal done (BT/YUV path, not used on this line).

    static constexpr uint8_t RxTermCal = 0x92;  // RO: RX termination calibration result [7:0] (analog output)

    // Test pattern generator (replaces the real video on the output while enabled)
    static constexpr uint8_t PatternEn  = 0x74; // bit3: TX video source (0 = HDMI RX, 1 = internal pattern); bits2:0 repetitions
    static constexpr uint8_t PatternSel = 0x75; // bit7 interlace, bit6 data invert, bits5:3 pattern type 0-7, bits2:0 channels
    static constexpr uint8_t PatternVal = 0x76; // pattern data value (type 0 = constant)
    static constexpr uint8_t PatternThr = 0x7A; // pattern-monitor thresholds: bits7:4 vtotal, bits3:0 htotal

    // LVDS TX PLL
    static constexpr uint8_t LvdsPll          = 0xA0; // bit7 power down, bit6 adaptive CP, bit5 charge bump, bit4 lock, bit3 reference select
    static constexpr uint8_t LvdsPllLpf       = 0xA1; // bits7:4 LPF select, bits3:0 LPF resistance
    static constexpr uint8_t LvdsPllPhase     = 0xA2; // bits7:4 charge pump current, bits3:0 BT clock phase (bit3 = polarity). Not the PHEN enable (that is 0xA3 bit6, 0x40)
    static constexpr uint8_t LvdsPllBtclkPhen = 0xA3; // bit6 phase detect enable, bits5:4 test signal select, bits3:2 clock mux, bits1:0 divider
    static constexpr uint8_t LvdsPllPrediv    = 0xA4; // bit4 BT clk delay-detect enable, bit2 DDR mode, bits1:0 pre-divider /1 /2 /4 /8
    static constexpr uint8_t TtlPhy           = 0xA8; // bit3 TTL phy enable, bits2:0 driver strength A/B/C

    // TX lane drive current (4-bit ISEL per lane, 0x6 = 3.5mA)
    static constexpr uint8_t LaneCurrent0 = 0xB0; // C port data lanes 0-1
    static constexpr uint8_t LaneCurrent1 = 0xB1; // C port data lane 2, C port clock lane
    static constexpr uint8_t LaneCurrent2 = 0xB2; // C port data lane 3, D port data lane 0
    static constexpr uint8_t LaneCurrent3 = 0xB3; // D port data lanes 1-2
    static constexpr uint8_t LaneCurrent4 = 0xB4; // D port clock lane, D port data lane 3

    // TX clock lane setup (VCOM / polarity / tail resistor)
    static constexpr uint8_t ClkLaneC0 = 0xB5;
    static constexpr uint8_t ClkLaneC1 = 0xB6;
    static constexpr uint8_t ClkLaneC2 = 0xB7;
    static constexpr uint8_t ClkLaneC3 = 0xB8;
    static constexpr uint8_t ClkLaneC4 = 0xB9;
    static constexpr uint8_t ClkLaneD0 = 0xBB;
    static constexpr uint8_t ClkLaneD1 = 0xBC;
    static constexpr uint8_t ClkLaneD2 = 0xBD;
    static constexpr uint8_t ClkLaneD3 = 0xBE;
    static constexpr uint8_t ClkLaneD4 = 0xBF;

    // Channel absolute/relative bias enable; 0x18 (Abs|Rela) is the vendor value for LVDS output
    static constexpr uint8_t ChannelBiasC = 0xBA; // bit4 absolute, bit3 relative, bit2 power down
    static constexpr uint8_t ChannelBiasD = 0xC0; // bit4 absolute, bit3 relative, bit2 power down
};

// Bank 0x80: HDMI RX status.
struct Reg80
{
    // Sync polarity adjustment (bit set = output sync inverted)
    static constexpr uint8_t PolarityAdjust = 0x05; // bit5 HSYNC, bit4 VSYNC

    // SPDIF audio output
    static constexpr uint8_t SpdifCtrl = 0x08; // bit7 SPDIF_EN (default 0x8F = on), bits6:5 ECC mask, bits4:0 overflow threshold

    // HPD & DDC
    static constexpr uint8_t HpD      = 0x06; // bit3 software HPD
    static constexpr uint8_t EdidIntf = 0x8E; // bit2 DDC intf shadow, bit1 0x60 DDC slave, bit0 EDID shadow access
    static constexpr uint8_t EdidAddr = 0x8F; // EDID shadow initial offset
    static constexpr uint8_t EdidData = 0x90; // EDID data

    // Input detection & frequency
    static constexpr uint8_t HsyncDet     = 0x13; // bit0: hsync detected and stable
    // HSYNC/VSYNC polarity AFTER the 0x05 adjustment (1 = active-high).
    // Enabling an inversion flips the detected value, so these bits track
    // the output, not the raw input.
    static constexpr uint8_t VidPolarity  = 0x17;
    static constexpr uint8_t ClkStableOpt = 0x2C; // bits5:4 stable criterion, bits7:6 freq-change threshold
    static constexpr uint8_t ClkDet       = 0x43; // bit7: activity on input TMDS clock line
    static constexpr uint8_t FreqStatus   = 0x44; // bit7 FREQ_CHG (internal use, SW cannot capture), bit3 clock stable, bits2:0 kHz[18:16]
    static constexpr uint8_t FreqKhzMid   = 0x45; // input frequency kHz[15:8]
    static constexpr uint8_t FreqKhzLow   = 0x46; // input frequency kHz[7:0]

    // AVI info packet byte 1: bits6:5 = {Y1,Y0} (00=RGB, 01=YCbCr422, 10=YCbCr444)
    static constexpr uint8_t AviFormat = 0x71;

    // PLL lock status
    static constexpr uint8_t PllLock = 0x87; // bit5 LVDS PLL lock, bit4 RX PLL lock, bit3 cal done, bit2 cal fail

    // RX PLL lock timing, in sysclk cycles (vendor register list):
    // lock-hold timer / lock wait time. Defaults 0xFA / 0x1F; raising them
    // is the vendor-side knob for a slow/intermittent RX PLL re-lock.
    static constexpr uint8_t RxPllTimerSet = 0x80; // RGD_RXPLL_TIMER_SET
    static constexpr uint8_t RxPllWaitSet  = 0x81; // RGD_RXPLL_WAIT_SET

    // ACR / audio PLL status
    static constexpr uint8_t AcrDivRatio = 0x01; // RO: audio PLL divider ratio [5:0]
    static constexpr uint8_t AcrStatus   = 0x04; // RO: ACR lock / K err / FIFO abnm / N-CTS unstable
    static constexpr uint8_t FsValHi     = 0x11; // RO: detected sample rate kHz [9:8]
    static constexpr uint8_t FsValLo     = 0x12; // RO: detected sample rate kHz [7:0]

    // Manual per-lane TMDS equalizer index (RW, default 0x02; bits[4:0])
    static constexpr uint8_t EqLane0 = 0x2D;   // data lane 0 EQ index [4:0]
    static constexpr uint8_t EqLane1 = 0x2E;   // data lane 1 EQ index [4:0]
    static constexpr uint8_t EqLane2 = 0x2F;   // data lane 2 EQ index [4:0]

    static constexpr uint8_t EdidValid = 0x91; // RO: bit0 internal EDID valid, bit1 CEC interrupt

    // RX PLL auto-cal result (RO): VCO current set [5:0], color depth [7:6].
    // Drift of the VCO current = PLL re-calibration (temperature, signal).
    static constexpr uint8_t RxAfeVco = 0x7F;
};

// ---- Bank 0x60 bit flags ----

// RegClkGates (0x04): module register clock gates
enum class RegClkGate : uint8_t
{
    AnaReg      = 0x80, // analog register block (0x80-0xFE)
    BimReg      = 0x40, // control register block (0x10-0x7F)
    HdmiReg     = 0x20, // HDMI RX register block (0x80 bank)
    HdcpReg     = 0x10, // HDCP register block
    LvdsPllLock = 0x02, // LVDS PLL lock detect module
    GpioTest    = 0x01  // GPIO test module
};

// TxClockGates (0x06): TX module clock gates
enum class TxClockGate : uint8_t
{
    LvdsTx    = 0x80, // LVDS TX controller
    BtTx      = 0x40, // BT TX controller
    Edid      = 0x20, // EDID shadow
    IdSlave   = 0x10, // DP-ID i2c slave
    Cec       = 0x08, // CEC controller
    VidChkSys = 0x04, // video check (sys clk)
    VidChkPix = 0x02, // video check (pix clk)
    Int       = 0x01  // interrupt process
};

// CscClockGates (0x07): color space converter clock gates
enum class CscClockGate : uint8_t
{
    Csc         = 0x80, // CSC pix clk (must stay 1)
    Rgb2YCbcr   = 0x40, // RGB -> YCbCr 444 converter
    YPbPr2YCbcr = 0x20, // YPbPr -> YCbCr converter
    To422       = 0x10, // 444 -> 422 converter
    To444       = 0x08, // 422 -> 444 converter
    YCbcr2Rgb   = 0x04, // YCbCr -> RGB converter
    RgbExpand   = 0x02  // RGB range expand
};

// RxSoftReset (0x09): a bit set = released from reset
enum class RxReset : uint8_t
{
    HdmiRx      = 0x80, // HDMI RX control logic
    Cdr0        = 0x40, // CDR channel 0
    Cdr1        = 0x20, // CDR channel 1
    Cdr2        = 0x10, // CDR channel 2
    CdrBw       = 0x08, // CDR bandwidth detect
    CdrIndex    = 0x04, // CDR index toggle
    RxPllLock   = 0x02, // RX PLL lock detect
    RxPllLockHw = 0x01  // hardware reset of PI/CDR/RX on lock loss
};

// LvdsLockReset (0x0A): a bit set = released from reset
enum class LvdsLockReset : uint8_t
{
    LvdsPll = 0x40 // LVDS PLL lock-detect soft reset (0x3F -> 0x7F pulse in reg2020 phase_config)
};

// ModSoftReset (0x0C): a bit set = released from reset
enum class ModReset : uint8_t
{
    Edid    = 0x40, // EDID shadow
    IdSlave = 0x20, // DP-ID i2c slave
    Cec     = 0x10, // CEC controller
    Mbist   = 0x08, // memory MBIST
    VidChk  = 0x04, // video check logic
    Csc     = 0x02, // CSC process logic
    Int     = 0x01  // interrupt process
};

// TxSoftReset (0x0D): a bit set = released from reset
enum class TxReset : uint8_t
{
    Pattern = 0x08, // test pattern
    LvdsTx  = 0x04, // LVDS TX controller
    BtTx    = 0x02, // BT TX controller
    BtAfifo = 0x01  // BT TX afifo
};

// PllSoftReset (0x0E): a bit set = released from reset
enum class PllReset : uint8_t
{
    RxCal   = 0x80, // HDMI RX calibration
    RxPll   = 0x40, // RX PLL
    RxPi0   = 0x20, // phase interpolator 0
    RxPi1   = 0x10, // phase interpolator 1
    RxPi2   = 0x08, // phase interpolator 2
    Ac      = 0x04, // audio PLL
    LvdsPll = 0x02, // LVDS PLL
    ClkGen  = 0x01  // LVDS TX clock generation
};

// YuvConvert (0x52): converter enables
enum class YuvConvert : uint8_t
{
    Rgb2Yuv   = 0x08, // RGB -> YCbCr
    YPbPr2Yuv = 0x04, // YPbPr -> YCbCr
    To422     = 0x02, // 444 -> 422
    To444     = 0x01  // 422 -> 444
};

// YuvToRgb (0x53): converter enables
enum class YuvToRgb : uint8_t
{
    Enable       = 0x40, // YCbCr -> RGB enable
    RgbExpand    = 0x08, // RGB range expand
    BlankClip    = 0x04, // blanking clip
    BlankClipSel = 0x02  // blanking clip select
};

// Dither (0x5F): 8 -> 6 bit dithering
enum class Dither : uint8_t
{
    Out6bit = 0x20, // display 6-bit color depth
    Round   = 0x10, // rounding mode
    Dither6 = 0x08  // dithering
};

// RxClkDet (0x8B): receiver & clock detect
enum class RxClkDet : uint8_t
{
    Reserved    = 0x80, // default pattern in bits7:5 (0x4); bit7 is not latched on HW (read-back 0x0)
    CompEn      = 0x10, // DC clk detect comparator
    N20k        = 0x08, // 20k pull-down on N
    P20k        = 0x04, // 20k pull-down on P
    Sel         = 0x02, // clk detect select
    RxPowerDown = 0x01  // receiver phy power down
};

// RxPllBtClk (0x96): RX PLL reference & LPF
enum class RxPllBtClk : uint8_t
{
    BtClkEn = 0x80, // doub clock valid
    MuxDoub = 0x40, // reference = doub clock
    MuxDrpt = 0x20, // reference = drpt clock
    MuxPix  = 0x60, // reference = pixel clock
    LpfSel  = 0x10, // LPF select
    LpfSet1 = 0x01  // LPF resistance
};

// LvdsPll (0xA0): LVDS PLL configuration
enum class LvdsPll : uint8_t
{
    PowerDown  = 0x80, // 1 = power down
    AdaptiveCp = 0x40, // adaptive BW tracking PLL
    CpHighBw   = 0x20, // adaptive charge bump, high BW
    Lock       = 0x10, // PLL lock detect block
    PixRef     = 0x08, // reference = pixel clock
    DualMode   = 0x04, // 2x lvds clock as pix clock
    HalfMode   = 0x02  // 4x lvds clock as pix clock
};

// TtlPhy (0xA8): TTL phy
enum class TtlPhy : uint8_t
{
    Ttl  = 0x08, // TTL phy enable
    StrA = 0x04, // group A drivers enhanced
    StrB = 0x02, // group B drivers enhanced
    StrC = 0x01  // group C drivers enhanced
};

// ChannelBiasC/D (0xBA/0xC0): channel bias currents
enum class ChannelBias : uint8_t
{
    Abs  = 0x10, // absolute bias current
    Rela = 0x08  // relative bias current
};

// EventLatch0 (0x60:0x40): sticky event latches (clear: write 0x38)
enum class EventLatch0 : uint8_t
{
    RxPllLock   = 0x80, // RX PLL lock event
    RxPllLoss   = 0x40, // RX PLL lock loss event
    HdmiModeDet = 0x20, // HDMI mode detected
    HsyncDet    = 0x08, // hsync detected
    DpllLock    = 0x03  // DPLL lock (bits1:0)
};

// EventLatch1 (0x60:0x41): sticky event latches (clear: write 0x39)
enum class EventLatch1 : uint8_t
{
    VicChg     = 0x80, // VIC (video format) changed
    AudDataErr = 0x20, // audio data error
    EccErr     = 0x10  // TMDS ECC error detected
};

// EventLatch2 (0x60:0x42): sticky event latches (clear: write 0x3A)
enum class EventLatch2 : uint8_t
{
    CdrLock   = 0x80, // CDR lock event
    CdrLoss   = 0x40, // CDR lock loss event
    RxClkDet  = 0x20, // RX clock detected
    ClkStable = 0x10  // clock stable
};

// EventLatch4 (0x60:0x44): sticky event latches (clear: write 0x3C)
enum class EventLatch4 : uint8_t
{
    LvdsPllLock = 0x80, // LVDS PLL lock event
    LvdsPllLoss = 0x40, // LVDS PLL lock loss event
    AfifoFull   = 0x20, // LVDS AFIFO full
    AfifoEmpty  = 0x10  // LVDS AFIFO empty
};

// PatternMonitor (0x60:0x4F): test / monitor flags
enum class PatternMonitorBits : uint8_t
{
    GpiDone = 0x20, // GPIO FT test done
    GpiOk   = 0x10, // GPIO FT test ok
    PtnVt   = 0x08, // pattern vtotal counter correct
    PtnHt   = 0x04, // pattern htotal counter correct
    PtnDe   = 0x02, // pattern data-enable counter correct
    PtnData = 0x01  // pattern video data correct
};

// LvdsAfifo (0x60:0x58): RO LVDS TX AFIFO status
enum class LvdsAfifoBits : uint8_t
{
    Empty = 0x02, // afifo empty
    Full  = 0x01  // afifo full
};

// PatternEn (0x60:0x74)
enum class PatternEnBits : uint8_t
{
    En = 0x08 // bit3: TX video source = internal pattern generator
};

// ---- Bank 0x80 bit flags ----

// PolarityAdjust (0x80:0x05): sync polarity adjustment
enum class PolarityAdjust : uint8_t
{
    HsAdj = 0x20, // HSYNC adjustment applied
    VsAdj = 0x10  // VSYNC adjustment applied
};

// HpD (0x80:0x06): HPD
enum class HpD : uint8_t
{
    SoftHpd = 0x08 // software HPD
};

// SpdifCtrl (0x80:0x08): SPDIF audio output
enum class SpdifCtrl : uint8_t
{
    Enable = 0x80 // bit7 SPDIF_EN (register default 0x8F leaves it on)
};

// EdidIntf (0x80:0x8E): EDID shadow access
enum class EdidIntf : uint8_t
{
    DdcShadow    = 0x04, // disable DDC intf shadow
    Ddc60Slave   = 0x02, // disable 0x60 DDC i2c slave
    ShadowAccess = 0x01  // EDID shadow access
};

// AcrStatus (0x80:0x04): audio PLL / FIFO status
enum class AcrStatusBits : uint8_t
{
    AcrLock   = 0x01, // ACR lock
    AcrKErr   = 0x02, // ACR K error
    FifoAbnm  = 0x08, // audio FIFO in abnormal state
    NctsUnstb = 0x10  // unstable N/CTS
};

// EdidValid (0x80:0x91)
enum class EdidValidBits : uint8_t
{
    Valid = 0x01 // internal EDID valid
};

// ---- Status bit masks (read-only registers) ----

enum class HsyncDet : uint8_t
{
    Detected = 0x01, // hsync detected & stable (0x80:0x13)
    EccLive  = 0x08  // TMDS ECC error detected, live (not latched)
};

enum class VidPolarity : uint8_t
{
    HsPol     = 0x80, // detected hsync polarity (0x80:0x17)
    VsPol     = 0x40, // detected vsync polarity
    PclkFull  = 0x20, // TMDS pixel-clock FIFO full (video generation)
    PclkEmpty = 0x10  // TMDS pixel-clock FIFO empty (video generation)
};

enum class ClkDet : uint8_t
{
    Active     = 0x80, // activity on input TMDS clock line (0x80:0x43)
    EqLoopAct  = 0x78, // bits6:3 equalizer loop active, per channel (diagnostic)
    EqScanDone = 0x07  // bits2:0 equalizer scan complete, per channel (diagnostic)
};

enum class FreqStatus : uint8_t
{
    FreqChg   = 0x80, // input frequency changed (0x80:0x44); vendor list: internal use, SW cannot capture; do not rely on it
    HewChg    = 0x70, // bits6:4 half-eye-width changed too much (diagnostic: unstable input eye)
    ClkStable = 0x08, // clock stable per CLK_STABLE_OPT
    KhzHi     = 0x07  // kHz[18:16]
};

enum class PllLock : uint8_t
{
    LvdsLock     = 0x20, // LVDS PLL lock (0x80:0x87)
    RxLock       = 0x10, // RX PLL lock
    CalDone      = 0x08, // PLL calibration done
    CalFail      = 0x04, // PLL calibration failed
    RxPllMinLock = 0x02, // diagnostic: RX PLL locked at minimum VCO current (intermittent lock)
    RxPllMaxLock = 0x01  // diagnostic: RX PLL locked at maximum VCO current (intermittent lock)
};

enum class AviFormat : uint8_t
{
    YCbCr422 = 0x20, // AVI info: Y1Y0 = 01
    YCbCr444 = 0x40, // AVI info: Y1Y0 = 10
    NonRgb   = 0x60  // any non-RGB
};

// BtClkPhase (0x60:0x91): clock delay-detect status
enum class BtClkPhase : uint8_t
{
    Lag       = 0x04, // BT clock lagging
    ResCal    = 0x02, // internal resistor calibration
    RxCalDone = 0x01  // RX calibration done
};

// ---- Field values for multi-bit fields (no independent flags) ----

// SysClk (0x60:0x80): RG_SYS_CLK_SEL / RG_RING_IBIAS_SEL
enum class SysClk : uint8_t
{
    Ring        = 0x10, // bit4: 1 = internal ring (0 = xtal)
    RingBias100 = 0x08  // bits3:0 = 0x8: ring bias 100uA (register default)
};

// RefRes (0x60:0x89): RG_BG33_RING_FREQ_SEL / RG_BG33_INR_EN / RG_BG33_RING_TEST_EN
enum class RefRes : uint8_t
{
    FreqDefault = 0x80, // bits7:4 = 0x8 (register default chop frequency)
    Internal    = 0x08, // bit3: 1 = internal resistance (0 = external)
    RingTest    = 0x04  // bit2: bandgap ring test
};

// Lane drive current nibbles (RG_LVDS_*_TXn_ISEL in 0xB0-0xB4): 0x6 = 3.5mA
enum class LaneIsel : uint8_t
{
    Upper3mA = 0x60, // bits7:4 (upper lane)
    Lower3mA = 0x06  // bits3:0 (lower lane)
};

// TX clock lane setup (RG_LVDS_*_VCOM_SEL / POL_SEL / RTSEL in 0xB5-0xB9/0xBB-0xBF)
enum class ClockLane : uint8_t
{
    Vcom120   = 0x40, // bits6:4 = 0b100: 1.20V common mode voltage
    ClkRtDly4 = 0x0C, // clock lane bits3:0: tail resistor + 4 serial clk delay (register default 0x4C)
    PolSwap   = 0x02, // bit1: polarity swap
    RtEn      = 0x01  // bit0: tail resistor
};

// ClkStableOpt (0x80:0x2C): RGD_CLK_STABLE_OPT[1:0]
enum class ClkStableOpt : uint8_t
{
    DetNoChg  = 0x30, // bits5:4 = 2'b11: stable = CLK_DET & ~FREQ_CHG
    CdrBwAdap = 0x08  // bit3 CDR bandwidth adaptation (lock robustness on a drifting input)
};

// LvdsPllLpf (0x60:0xA1): RG_LVDSPLL_LPF_SEL[3:0]
enum class LvdsPllLpf : uint8_t
{
    LpfSelB = 0xB0 // LPF select 0xB, LPFRES = 0 (vendor reference value)
};

// LvdsPllPhase (0x60:0xA2) charge pump current & BT clock polarity
enum class LvdsPllPhase : uint8_t
{
    CpCur1 = 0x10, // charge pump current 1
    CpCur2 = 0x20, // charge pump current 2
    Pol    = 0x08  // BT clock polarity select
};

// LvdsPllBtclkPhen (0x60:0xA3): BT clock phase detection
enum class LvdsPllBtclkPhen : uint8_t
{
    Phen = 0x40 // bit6: phase detect enable (default 0)
};

// LvdsPllPrediv (0x60:0xA4): LVDS PLL pre-divider & delay detect
enum class LvdsPllPrediv : uint8_t
{
    DlyDetEn = 0x10 // bit4: RG_BTCLK_DLY_DET_EN; enables the 0x91 delay detector (not used on this line)
};

// ---- Bit flag helpers ----

// Value of a single bit flag
template <typename Flag>
constexpr uint8_t Bit (Flag flag)
{
    return static_cast<uint8_t>(flag);
}

// Bitwise OR of bit flags
constexpr uint8_t Bits ()
{
    return 0;
}

template <typename Flag, typename... Rest>
constexpr uint8_t Bits (Flag flag, Rest... rest)
{
    return static_cast<uint8_t>(flag) | Bits(rest...);
}

} // namespace Lt8619c
