#include <algorithm>
#include <array>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <fcntl.h>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <thread>
#include <unistd.h>
#include <utility>
#include <vector>

#include "Log.h"
#include "LontiumConfig.h"
#include "LontiumDevice.h"
#include "Lt8619c.h"
#include "StatusInfo.h"

using namespace Lt8619c;

namespace
{

// The bank selector (0xFF) is shared chip state, not per file descriptor.
// The recoverer and a one-shot --check/--info/--dump/--test can run as
// separate processes on the same chip. Without serialization their bank
// writes interleave, and a process can read a bank from the wrong address
// space. An advisory flock per device serializes every bank-scoped
// operation across processes. The depth counter makes the lock recursive
// inside one process, so Init/Recover/RecoverLink can hold the chip for
// their full sequence.
struct LockState
{
    int fd    = -1;
    int depth = 0;
};

std::mutex &LockMutex ()
{
    static std::mutex m;
    return m;
}

std::map<std::string, LockState> &LockTable ()
{
    static std::map<std::string, LockState> t;
    return t;
}

class DeviceLock
{
public:
    explicit DeviceLock (std::string path) : _path(std::move(path))
    {
        std::lock_guard guard(LockMutex());
        if (LockState &st = LockTable()[_path]; st.depth++ == 0)
        {
            // O_NOFOLLOW: a pre-planted symlink in the world-writable lock
            // directory must not redirect serialization to another file.
            st.fd = open(_path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
            if (st.fd < 0)
            {
                const int err = errno;
                SclLog(LogLevel::Warn, "Lontium.Device", "cannot open lock file " + _path + ": " + std::system_category().message(err) + "; continuing without inter-process lock");
                return;
            }

            // Bounded acquisition: a cross-process recovery may hold the chip
            // for tens of seconds. Waiting forever stalls one-shot diagnostics;
            // timing out with a log avoids silent bank interleaving.
            const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(kLockAcquireTimeoutMs);
            while (flock(st.fd, LOCK_EX | LOCK_NB) != 0)
            {
                if (errno == EINTR)
                    continue;

                if (errno == EWOULDBLOCK)
                {
                    if (std::chrono::steady_clock::now() >= deadline)
                    {
                        SclLog(LogLevel::Warn, "Lontium.Device", "timed out acquiring lock file " + _path + " after " + std::to_string(kLockAcquireTimeoutMs) + " ms; continuing without inter-process lock");
                        close(st.fd);
                        st.fd = -1;
                        break;
                    }
                    std::this_thread::sleep_for(std::chrono::milliseconds(kLockRetryMs));
                    continue;
                }

                const int err = errno;
                SclLog(LogLevel::Warn, "Lontium.Device", "flock failed for " + _path + ": " + std::system_category().message(err) + "; continuing without inter-process lock");
                close(st.fd);
                st.fd = -1;
                break;
            }
        }
    }

    ~DeviceLock ()
    {
        std::lock_guard guard(LockMutex());
        const auto      it = LockTable().find(_path);
        if (it == LockTable().end())
            return;

        if (--it->second.depth == 0)
        {
            if (it->second.fd >= 0)
            {
                (void) flock(it->second.fd, LOCK_UN);
                close(it->second.fd);
            }
            LockTable().erase(it);
        }
    }

    DeviceLock (const DeviceLock &)            = delete;
    DeviceLock &operator= (const DeviceLock &) = delete;

private:
    static constexpr int kLockAcquireTimeoutMs = 5000;
    static constexpr int kLockRetryMs          = 50;

    std::string _path;
};

std::string MakeLockPath (const std::string &device, const uint8_t addr)
{
    std::string base;
    base.reserve(device.size());
    for (const char c : device)
        base += std::isalnum(static_cast<unsigned char>(c)) ? c : '_';

    char suffix[16];
    std::snprintf(suffix, sizeof suffix, "-%02X.lock", addr);
    return "/tmp/lontium-" + base + suffix;
}

// 2-of-3 verified read with one retry: two equal replies are accepted, a
// mismatch is resolved by a third reply. A NACK or three different replies
// gets one more attempt. Unstable values are reported through unstable; a
// failed transfer returns nullopt.
template <typename T, typename ReadOnce>
std::optional<T> ReadVerifiedTolerant (ReadOnce readOnce, bool &unstable)
{
    unstable = false;
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        try
        {
            T a = readOnce();
            T b = readOnce();
            if (a == b)
                return a;

            T c = readOnce();
            if (c == a)
                return a;
            if (c == b)
                return b;
            unstable = true;
        }
        catch (const std::exception &)
        {
            if (attempt == 1)
                return std::nullopt;
        }
    }
    return std::nullopt;
}

} // namespace

LontiumDevice::LontiumDevice (const std::string &device, const LontiumConfig &config, const uint8_t addr, const ProbeMode mode) :
        _lockPath(MakeLockPath(device, addr)),
        _i2c(device, addr),
        _probe(mode == ProbeMode::Probe ? std::optional(I2cDevice(device, addr)) : std::nullopt),
        _config(config)
{ }

void LontiumDevice::SelectBank (const Bank bank) const
{
    // The chip has three register banks: 0x00 default, 0x60 RX/TX config,
    // 0x80 HDMI RX status. Every access starts by selecting its bank.
    _i2c.WriteReg(BankSel, static_cast<uint8_t>(bank));
}

void LontiumDevice::ModifyReg (const uint8_t reg, const uint8_t bits, const bool enable) const
{
    const uint8_t value = _i2c.ReadReg(reg);
    _i2c.WriteReg(reg, enable ? static_cast<uint8_t>(value | bits) : static_cast<uint8_t>(value & ~bits));
}

StatusInfo LontiumDevice::GetStatusInfoSettled (const int settleTimeoutMs) const
{
    // The settle loop selects a bank and reads status registers, so it must
    // hold the same per-chip lock as every other bank-scoped operation.
    DeviceLock lock(_lockPath);

    // Bounded wait (named cap) for a stable, synced input before reading the
    // timing: the reference driver's waitForInputClockStabilization model. A
    // read taken while the recovered clock is still settling is not a valid
    // timing, and the 2-of-3 read cannot tell the two apart.
    WaitFor([this] {
        SelectBank(Bank::HdmiRx);
        return (statusBus().ReadReg(Reg80::FreqStatus) & Bit(FreqStatus::ClkStable)) != 0
            && (statusBus().ReadReg(Reg80::HsyncDet) & Bit(HsyncDet::Detected)) != 0;
    },
            settleTimeoutMs, 100);

    return GetStatusInfo(true);
}

StatusInfo LontiumDevice::GetStatusInfo (const bool verified) const
{
    DeviceLock lock(_lockPath);
    struct Read
    {
        std::optional<uint8_t> value;
        bool                   corrupt = false;
    };

    StatusInfo status = {};
    size_t     failed = 0;

    const auto read = [this, verified, &status] (const uint8_t reg) -> Read {
        if (!verified)
            return { TolerantRead(reg), false };

        bool       corrupt = false;
        const auto value   = TolerantReadVerified(reg, &corrupt);

        if (corrupt)
            ++status.corruptReads;

        return { value, corrupt };
    };

    const bool rxtxBankSelected = TolerantSelect(Bank::RxTx);

    // 16-bit value from a Hi/Lo register pair; a failed pair counts as one
    // missed read unit. A corrupt (unstable) byte is counted in
    // corruptReads instead, so a fully corrupted bus is reported as
    // corrupt, not as unreachable/NACK.
    const auto readTiming = [rxtxBankSelected, &failed, &read] (const uint8_t hi, const uint8_t lo, const bool maskedHi, uint16_t &out) {
        if (!rxtxBankSelected)
        {
            ++failed;
            return;
        }

        const Read hiVal = read(hi);
        const Read loVal = read(lo);

        if (!hiVal.value || !loVal.value)
        {
            if ((!hiVal.value && !hiVal.corrupt) || (!loVal.value && !loVal.corrupt))
                ++failed;
            return;
        }

        const uint16_t hiPart = maskedHi ? static_cast<uint16_t>(static_cast<uint16_t>(*hiVal.value) & Reg60::TimingHiMask) : static_cast<uint16_t>(*hiVal.value);
        out                   = static_cast<uint16_t>((static_cast<uint32_t>(hiPart) << 8U) | static_cast<uint32_t>(*loVal.value));
    };

    readTiming(Reg60::HActiveHi, Reg60::HActiveLo, false, status.activePixels);
    readTiming(Reg60::VActiveHi, Reg60::VActiveLo, true, status.activeLines);
    readTiming(Reg60::HTotalHi, Reg60::HTotalLo, false, status.totalPixels);
    readTiming(Reg60::VTotalHi, Reg60::VTotalLo, true, status.totalLines);
    readTiming(Reg60::HFrontPorchHi, Reg60::HFrontPorchLo, false, status.frontPorchPixels);
    readTiming(Reg60::HBackPorchHi, Reg60::HBackPorchLo, false, status.backPorchPixels);
    readTiming(Reg60::HSyncWidthHi, Reg60::HSyncWidthLo, false, status.syncPixels);

    if (rxtxBankSelected)
    {
        if (const Read v = read(Reg60::VFrontPorch); v.value)
            status.frontPorchLines = *v.value;
        else if (!v.corrupt)
            ++failed;

        if (const Read v = read(Reg60::VBackPorch); v.value)
            status.backPorchLines = *v.value;
        else if (!v.corrupt)
            ++failed;

        if (const Read v = read(Reg60::VSyncWidth); v.value)
            status.syncLines = *v.value;
        else if (!v.corrupt)
            ++failed;
    }
    else
    {
        failed += 3;
    }

    // Bank 0x80: input detection and the 19-bit input frequency.
    const bool statusBankSelected = TolerantSelect(Bank::HdmiRx);

    const Read tmdsStatus  = statusBankSelected ? read(Reg80::ClkDet) : Read {};
    const Read hsyncStatus = statusBankSelected ? read(Reg80::HsyncDet) : Read {};
    const Read clockStatus = statusBankSelected ? read(Reg80::FreqStatus) : Read {};
    const Read clockMid    = statusBankSelected ? read(Reg80::FreqKhzMid) : Read {};
    const Read clockLow    = statusBankSelected ? read(Reg80::FreqKhzLow) : Read {};
    const Read rxLock      = statusBankSelected ? read(Reg80::PllLock) : Read {};

    // Leave the chip on the default bank.
    (void) TolerantSelect(Bank::Default);

    size_t missing = failed + (statusBankSelected ? 0U : 1U);
    for (const Read *r : { &tmdsStatus, &hsyncStatus, &clockStatus, &clockMid, &clockLow, &rxLock })
        if (!r->value && !r->corrupt)
            ++missing;

    status.failedReads = missing;
    status.readsValid  = status.failedReads == 0 && status.corruptReads == 0;
    if (!status.readsValid)
        return status;

    // readsValid is true only if every read above succeeded, so the
    // optionals are guaranteed to hold a value here.
    status.tmdsClock     = (static_cast<uint16_t>(*tmdsStatus.value) & Bit(ClkDet::Active)) != 0;
    status.hsyncDetected = (static_cast<uint16_t>(*hsyncStatus.value) & Bit(HsyncDet::Detected)) != 0;
    status.clockStable   = (static_cast<uint16_t>(*clockStatus.value) & Bit(FreqStatus::ClkStable)) != 0;
    status.rxLock        = (static_cast<uint16_t>(*rxLock.value) & Bit(PllLock::RxLock)) != 0;
    status.lvdsLock      = (static_cast<uint16_t>(*rxLock.value) & Bit(PllLock::LvdsLock)) != 0;
    status.pixelClockKhz = (static_cast<uint32_t>(*clockStatus.value) & static_cast<uint32_t>(Bit(FreqStatus::KhzHi))) << 16U
                         | (static_cast<uint32_t>(*clockMid.value) << 8U) | static_cast<uint32_t>(*clockLow.value);

    return status;
}

namespace
{

// Canonical 65-register health set: 51 bank-0x60 + 14 bank-0x80.
// The board is video-only (HDMI to LVDS, no audio hardware, no chip GPIO
// or IRQ lines), so the set keeps only the registers used by the video and
// link checks. Excluded: PatternMonitor (0x60:0x4F, read only by the deep
// test), BtClkPhase/RxTermCal (0x60:0x91/0x92), AudioPinMux0/1
// (0x60:0x4C/0x4D), IntOut (0x60:0x2F), the audio registers
// (0x80:0x04/0x01/0x11/0x12/0x08), and EdidAddr/0x80:0x8F (the EDID
// shadow offset auto-increments; ReadEdidShadow rewrites it).
constexpr std::array<uint8_t, 51> kRxtxRegs = {
    Reg60::ChipIdHigh,
    Reg60::ChipIdMid,
    Reg60::ChipIdLow,
    Reg60::RegClkGates,
    Reg60::TxClockGates,
    Reg60::RxSoftReset,
    Reg60::TxSoftReset,
    Reg60::PllSoftReset,
    Reg60::CscClockGates,
    Reg60::YuvConvert,
    Reg60::YuvToRgb,
    Reg60::VTimeHi,
    Reg60::VTimeMid,
    Reg60::VTimeLo,
    Reg60::VTotalHi,
    Reg60::VTotalLo,
    Reg60::HTotalHi,
    Reg60::HTotalLo,
    Reg60::EventLatch0,
    Reg60::EventLatch1,
    Reg60::EventLatch2,
    Reg60::EventLatch4,
    Reg60::LvdsAfifo,
    Reg60::LvdsOutput,
    Reg60::LvdsBus,
    Reg60::Dither,
    Reg60::SysClk,
    Reg60::RefRes,
    Reg60::RxClkDet,
    Reg60::LvdsPll,
    Reg60::LvdsPllLpf,
    Reg60::LvdsPllPhase,
    Reg60::LvdsPllPrediv,
    Reg60::TtlPhy,
    Reg60::LaneCurrent0,
    Reg60::LaneCurrent1,
    Reg60::LaneCurrent2,
    Reg60::LaneCurrent3,
    Reg60::LaneCurrent4,
    Reg60::ClkLaneC0,
    Reg60::ClkLaneC1,
    Reg60::ClkLaneC2,
    Reg60::ClkLaneC3,
    Reg60::ClkLaneC4,
    Reg60::ClkLaneD0,
    Reg60::ClkLaneD1,
    Reg60::ClkLaneD2,
    Reg60::ClkLaneD3,
    Reg60::ClkLaneD4,
    Reg60::ChannelBiasC,
    Reg60::ChannelBiasD,
};
constexpr std::array<uint8_t, 14> kHdmiRegs = {
    Reg80::PolarityAdjust,
    Reg80::HpD,
    Reg80::HsyncDet,
    Reg80::VidPolarity,
    Reg80::ClkStableOpt,
    Reg80::ClkDet,
    Reg80::FreqStatus,
    Reg80::FreqKhzMid,
    Reg80::FreqKhzLow,
    Reg80::AviFormat,
    Reg80::PllLock,
    Reg80::EdidIntf,
    Reg80::EdidValid,
    Reg80::RxAfeVco,
};
static_assert(std::size(kRxtxRegs) + std::size(kHdmiRegs) == kHealthReadsFailed, "health register set size changed: update kHealthReadsFailed");

// Tier partition of the 65-register set (see LontiumDevice::SnapshotTier).
constexpr std::array<uint8_t, 10> kRxtxFast = {
    Reg60::ChipIdHigh,
    Reg60::ChipIdMid,
    Reg60::ChipIdLow,
    Reg60::VTimeHi,
    Reg60::VTimeMid,
    Reg60::VTimeLo,
    Reg60::VTotalHi,
    Reg60::VTotalLo,
    Reg60::HTotalHi,
    Reg60::HTotalLo,
};
constexpr std::array<uint8_t, 5> kRxtxMedium = {
    Reg60::EventLatch0,
    Reg60::EventLatch1,
    Reg60::EventLatch2,
    Reg60::EventLatch4,
    Reg60::LvdsAfifo,
};
constexpr std::array<uint8_t, 36> kRxtxSlow = {
    Reg60::RegClkGates,
    Reg60::TxClockGates,
    Reg60::RxSoftReset,
    Reg60::TxSoftReset,
    Reg60::PllSoftReset,
    Reg60::CscClockGates,
    Reg60::YuvConvert,
    Reg60::YuvToRgb,
    Reg60::LvdsOutput,
    Reg60::LvdsBus,
    Reg60::Dither,
    Reg60::SysClk,
    Reg60::RefRes,
    Reg60::RxClkDet,
    Reg60::LvdsPll,
    Reg60::LvdsPllLpf,
    Reg60::LvdsPllPhase,
    Reg60::LvdsPllPrediv,
    Reg60::TtlPhy,
    Reg60::LaneCurrent0,
    Reg60::LaneCurrent1,
    Reg60::LaneCurrent2,
    Reg60::LaneCurrent3,
    Reg60::LaneCurrent4,
    Reg60::ClkLaneC0,
    Reg60::ClkLaneC1,
    Reg60::ClkLaneC2,
    Reg60::ClkLaneC3,
    Reg60::ClkLaneC4,
    Reg60::ClkLaneD0,
    Reg60::ClkLaneD1,
    Reg60::ClkLaneD2,
    Reg60::ClkLaneD3,
    Reg60::ClkLaneD4,
    Reg60::ChannelBiasC,
    Reg60::ChannelBiasD,
};
constexpr std::array<uint8_t, 10> kHdmiFast = {
    Reg80::HsyncDet,
    Reg80::VidPolarity,
    Reg80::ClkDet,
    Reg80::FreqStatus,
    Reg80::FreqKhzMid,
    Reg80::FreqKhzLow,
    Reg80::AviFormat,
    Reg80::PllLock,
    Reg80::EdidValid,
    Reg80::RxAfeVco,
};
constexpr std::array<uint8_t, 0> kHdmiMedium = {};
constexpr std::array<uint8_t, 4> kHdmiSlow   = {
    Reg80::PolarityAdjust,
    Reg80::HpD,
    Reg80::ClkStableOpt,
    Reg80::EdidIntf,
};

template <std::size_t N, std::size_t M>
constexpr bool IsSubset (const std::array<uint8_t, N> &sub, const std::array<uint8_t, M> &full)
{
    for (const uint8_t r : sub)
    {
        bool found = false;
        for (const uint8_t f : full)
            if (f == r)
                found = true;
        if (!found)
            return false;
    }
    return true;
}

template <std::size_t N>
constexpr bool HasNoDuplicates (const std::array<uint8_t, N> &a)
{
    for (std::size_t i = 0; i < N; ++i)
        for (std::size_t j = i + 1; j < N; ++j)
            if (a[i] == a[j])
                return false;
    return true;
}

static_assert(std::size(kRxtxFast) + std::size(kRxtxMedium) + std::size(kRxtxSlow) == std::size(kRxtxRegs), "rxtx tier partition incomplete");
static_assert(std::size(kHdmiFast) + std::size(kHdmiMedium) + std::size(kHdmiSlow) == std::size(kHdmiRegs), "hdmi tier partition incomplete");
static_assert(IsSubset(kRxtxFast, kRxtxRegs) && IsSubset(kRxtxMedium, kRxtxRegs) && IsSubset(kRxtxSlow, kRxtxRegs), "unknown rxtx tier register");
static_assert(IsSubset(kHdmiFast, kHdmiRegs) && IsSubset(kHdmiMedium, kHdmiRegs) && IsSubset(kHdmiSlow, kHdmiRegs), "unknown hdmi tier register");
static_assert(HasNoDuplicates(kRxtxFast) && HasNoDuplicates(kRxtxMedium) && HasNoDuplicates(kRxtxSlow), "duplicate rxtx tier register");
static_assert(HasNoDuplicates(kHdmiFast) && HasNoDuplicates(kHdmiMedium) && HasNoDuplicates(kHdmiSlow), "duplicate hdmi tier register");

} // namespace

HealthSnapshot LontiumDevice::ReadHealthRegisters (
        const uint8_t *rxtx,
        const size_t   rxtxCount,
        const uint8_t *hdmi,
        const size_t   hdmiCount,
        const bool     verified
) const
{
    DeviceLock lock(_lockPath);
    struct Read
    {
        std::optional<uint8_t> value;
        bool                   corrupt = false;
    };

    HealthSnapshot snap;
    snap.totalReads = rxtxCount + hdmiCount;

    const auto read = [this, verified, &snap] (const uint8_t reg) -> Read {
        if (!verified)
            return { TolerantRead(reg), false };
        bool       corrupt = false;
        const auto value   = TolerantReadVerified(reg, &corrupt);
        if (corrupt)
            ++snap.corruptReads;
        return { value, corrupt };
    };

    if (rxtxCount != 0)
    {
        if (TolerantSelect(Bank::RxTx))
        {
            for (size_t idx = 0; idx < rxtxCount; ++idx)
            {
                const uint8_t reg = rxtx[idx];
                if (const Read v = read(reg); v.value)
                    snap.regs[K60(reg)] = *v.value;
                else if (!v.corrupt)
                    ++snap.failedReads;
            }
        }
        else
            snap.failedReads += rxtxCount;
    }

    if (hdmiCount != 0)
    {
        if (TolerantSelect(Bank::HdmiRx))
        {
            for (size_t idx = 0; idx < hdmiCount; ++idx)
            {
                const uint8_t reg = hdmi[idx];
                if (const Read v = read(reg); v.value)
                    snap.regs[K80(reg)] = *v.value;
                else if (!v.corrupt)
                    ++snap.failedReads;
            }
        }
        else
            snap.failedReads += hdmiCount;
    }

    // Leave the chip on the default bank.
    (void) TolerantSelect(Bank::Default);

    snap.readsValid = snap.failedReads == 0 && snap.corruptReads == 0;
    return snap;
}

HealthSnapshot LontiumDevice::GetHealthSnapshot (const bool verified) const
{
    return ReadHealthRegisters(kRxtxRegs.data(), kRxtxRegs.size(), kHdmiRegs.data(), kHdmiRegs.size(), verified);
}

HealthSnapshot LontiumDevice::GetHealthSnapshotTier (const SnapshotTier tier) const
{
    const uint8_t *rxtx      = nullptr;
    const uint8_t *hdmi      = nullptr;
    size_t         rxtxCount = 0;
    size_t         hdmiCount = 0;
    switch (tier)
    {
        case SnapshotTier::Fast:
            rxtx      = kRxtxFast.data();
            rxtxCount = kRxtxFast.size();
            hdmi      = kHdmiFast.data();
            hdmiCount = kHdmiFast.size();
            break;
        case SnapshotTier::Medium:
            rxtx      = kRxtxMedium.data();
            rxtxCount = kRxtxMedium.size();
            hdmi      = kHdmiMedium.data();
            hdmiCount = kHdmiMedium.size();
            break;
        case SnapshotTier::Slow:
            rxtx      = kRxtxSlow.data();
            rxtxCount = kRxtxSlow.size();
            hdmi      = kHdmiSlow.data();
            hdmiCount = kHdmiSlow.size();
            break;
    }
    // Fast status and timing bits are read once; the debounced checks
    // absorb a single bit flip. The rarely refreshed latch and config
    // tiers use verified reads, so a corrupted byte cannot poison the
    // cache for the next 5-10 s.
    const bool verified = tier != SnapshotTier::Fast;
    return ReadHealthRegisters(rxtx, rxtxCount, hdmi, hdmiCount, verified);
}

bool LontiumDevice::ReadEdidShadow (std::vector<uint8_t> &out, const bool verified) const
{
    DeviceLock lock(_lockPath);
    out.clear();

    if (!TolerantSelect(Bank::HdmiRx))
        return false;

    // 0x8E: open the EDID shadow for reads (the SetEDID access pattern);
    // 0x8F arms the chunk offset, 0x90 auto-increments across a chunk.
    const auto intfSave = TolerantRead(Reg80::EdidIntf);
    if (!TolerantWrite(Reg80::EdidIntf, Bits(EdidIntf::DdcShadow, EdidIntf::Ddc60Slave, EdidIntf::ShadowAccess)))
    {
        (void) TolerantSelect(Bank::Default);
        return false;
    }

    // The 256 B blob (128 B base + 128 B secondary) in 63 B chunks, the
    // same chunk size that SetEDID writes. 0x8F is an auto-incrementing
    // pointer: each burst read advances it, so every verification read
    // must set 0x8F again. TolerantReadRegsVerified does not do this, so
    // it reads different chunks and always reports corruption.
    constexpr size_t kTotal    = 256;
    constexpr size_t kChunk    = 63;
    const auto       readChunk = [this, verified] (const uint8_t offset, const size_t len, bool &corrupt)
            -> std::optional<std::vector<uint8_t>> {
        corrupt             = false;
        bool       unstable = false;
        const auto readOnce = [this, offset, len] () -> std::optional<std::vector<uint8_t>> {
            if (!TolerantWrite(Reg80::EdidAddr, offset))
                return std::nullopt;
            auto data = TolerantReadRegs(Reg80::EdidData, len);
            if (!data || data->size() != len)
                return std::nullopt;
            return data;
        };
        for (int attempt = 0; attempt < 2; ++attempt)
        {
            auto a = readOnce();
            if (!a)
                continue;
            if (!verified)
                return a;
            auto b = readOnce();
            if (!b)
                continue;
            if (*a == *b)
                return a;
            auto c = readOnce();
            if (!c)
                continue;
            if (*c == *a)
                return a;
            if (*c == *b)
                return b;
            unstable = true;
        }
        corrupt = unstable;
        return std::nullopt;
    };

    std::vector<uint8_t> shadow(kTotal);
    bool                 complete = true;
    for (size_t offset = 0; offset < kTotal; offset += kChunk)
    {
        const size_t len     = std::min(kChunk, kTotal - offset);
        bool         corrupt = false;
        const auto   data    = readChunk(static_cast<uint8_t>(offset), len, corrupt);
        if (!data || corrupt || data->size() != len)
        {
            complete = false;
            break;
        }
        std::copy(data->begin(), data->end(), shadow.begin() + static_cast<std::ptrdiff_t>(offset));
    }

    // Restore the 0x8E register and the default bank (best-effort: the
    // chip may be gone). If the saved value could not be read, fall back to
    // the SetEDID default (DDC 0x60 slave enabled).
    (void) TolerantWrite(Reg80::EdidIntf, intfSave.value_or(static_cast<uint8_t>(Bit(EdidIntf::Ddc60Slave))));
    (void) TolerantSelect(Bank::Default);

    if (!complete)
    {
        out.clear();
        return false;
    }
    out = std::move(shadow);
    return true;
}

bool LontiumDevice::CheckChipId () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);

    if (const std::vector<uint8_t> idBytes = _i2c.ReadRegs(Reg60::ChipIdHigh, 3);
        idBytes[0] == ChipIdHighValue && idBytes[1] == ChipIdMidValue && idBytes[2] == ChipIdLowValue)
        return true;
    return false;
}

void LontiumDevice::RxReset () const
{
    DeviceLock lock(_lockPath);
    // The stage order is the vendor SDK sequence. Do not reorder it.
    SelectBank(Bank::RxTx);

    // Stage 1: release everything except the RX PLL itself; 0x09 keeps the
    // RX PLL lock detection in reset.
    _i2c.WriteReg(Reg60::PllSoftReset, Bits(PllReset::RxCal, PllReset::RxPi0, PllReset::RxPi1, PllReset::RxPi2, PllReset::Ac, PllReset::LvdsPll, PllReset::ClkGen));
    _i2c.WriteReg(Reg60::RxSoftReset, Bits(RxReset::HdmiRx, RxReset::Cdr0, RxReset::Cdr1, RxReset::Cdr2, RxReset::CdrBw, RxReset::CdrIndex, RxReset::RxPllLockHw));
    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    // Stage 2: release the RX PLL together with everything else, and the
    // lock detection.
    _i2c.WriteReg(Reg60::PllSoftReset, Bits(PllReset::RxCal, PllReset::RxPll, PllReset::RxPi0, PllReset::RxPi1, PllReset::RxPi2, PllReset::Ac, PllReset::LvdsPll, PllReset::ClkGen));
    _i2c.WriteReg(Reg60::RxSoftReset, Bits(RxReset::HdmiRx, RxReset::Cdr0, RxReset::Cdr1, RxReset::Cdr2, RxReset::CdrBw, RxReset::CdrIndex, RxReset::RxPllLock, RxReset::RxPllLockHw));

    // Stage 3: CDRs and the HDMI RX logic back into reset; the PLL side
    // stays up.
    _i2c.WriteReg(Reg60::PllSoftReset, Bits(PllReset::RxCal, PllReset::RxPll, PllReset::Ac, PllReset::LvdsPll, PllReset::ClkGen));
    _i2c.WriteReg(Reg60::RxSoftReset, Bits(RxReset::CdrBw, RxReset::CdrIndex, RxReset::RxPllLock, RxReset::RxPllLockHw));
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Stage 4: the phase interpolators back.
    _i2c.WriteReg(Reg60::PllSoftReset, Bits(PllReset::RxCal, PllReset::RxPll, PllReset::RxPi0, PllReset::RxPi1, PllReset::RxPi2, PllReset::Ac, PllReset::LvdsPll, PllReset::ClkGen));
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Stage 5: the HDMI RX logic and the CDR bandwidth/index back.
    _i2c.WriteReg(Reg60::RxSoftReset, Bits(RxReset::HdmiRx, RxReset::CdrBw, RxReset::CdrIndex, RxReset::RxPllLock, RxReset::RxPllLockHw));
    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Stage 6: the CDR channels themselves, which complete the RX reset sequence.
    _i2c.WriteReg(Reg60::RxSoftReset, Bits(RxReset::HdmiRx, RxReset::Cdr0, RxReset::Cdr1, RxReset::Cdr2, RxReset::CdrBw, RxReset::CdrIndex, RxReset::RxPllLock, RxReset::RxPllLockHw));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
}

void LontiumDevice::KickPllsCore (const RegWrite &write)
{
    // 0x0E with bit1 (LVDS PLL) cleared: only the LVDS PLL goes into reset
    // and back. The previous version already wrote 0xFD/0xFF for 0x0E, but
    // additionally pulsed the RX HW lock reset (0x09 bit0) and the LVDS
    // lock-detect reset (0x0A bit6) on every kick: each kick could force a
    // full RX re-acquisition at exactly the moment a marginal CDR was
    // re-locking, i.e. the kick could create the crooked re-lock it was
    // meant to cure.
    write(Reg60::PllSoftReset,
          Bits(PllReset::RxCal, PllReset::RxPll, PllReset::RxPi0, PllReset::RxPi1, PllReset::RxPi2, PllReset::Ac, PllReset::ClkGen));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    write(Reg60::PllSoftReset, 0xFF);
}

void LontiumDevice::KickPlls () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    KickPllsCore([this] (const uint8_t reg, const uint8_t value) {
        _i2c.WriteReg(reg, value);
    });
}

bool LontiumDevice::StableGate (const RegRead &read, const int timeoutMs, const int intervalMs, const int consecutive)
{
    int run = 0;
    return WaitFor([&read, &run, consecutive] {
        try
        {
            const bool stable = (read(Reg80::FreqStatus) & Bit(FreqStatus::ClkStable)) != 0;
            const bool hsync  = (read(Reg80::HsyncDet) & Bit(HsyncDet::Detected)) != 0;
            run = (stable && hsync) ? run + 1 : 0; // one broken sample resets the streak
        }
        catch (...)
        {
            run = 0; // a NACK is also a broken sample
            throw;   // WaitFor treats it as "not ready yet" and keeps polling
        }
        return run >= consecutive;
    },
    timeoutMs, intervalMs);
}

bool LontiumDevice::WaitFor (const std::function<bool()> &isReady, const int timeoutMs, const int intervalMs)
{
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(timeoutMs);
    for (;;)
    {
        try
        {
            if (isReady())
                return true;
        }
        catch (const std::exception &)
        {
            // A NACK is "not ready yet"; keep polling to the cap.
        }

        if (std::chrono::steady_clock::now() >= deadline)
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(intervalMs));
    }
}

bool LontiumDevice::LockDetect () const
{
    DeviceLock lock(_lockPath);

    const auto locked = [this] {
        SelectBank(Bank::HdmiRx);
        return (static_cast<uint16_t>(_i2c.ReadReg(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) != 0;
    };

    // Bounded (named cap): kick the LVDS PLL, give it a 1 s sub-window to
    // lock, re-kick on a miss. One kick per sub-window keeps the reset
    // cadence gentle (no reset-storm) while stretching the total budget.
    KickPlls();
    constexpr int subWindowMs = 1000;
    constexpr int subWindows  = std::max(1, LvdsLockWaitMs / subWindowMs);
    for (int window = 0; window < subWindows; ++window)
    {
        const int windowMs = (window + 1 == subWindows)
                                   ? LvdsLockWaitMs - window * subWindowMs
                                   : subWindowMs;
        if (WaitFor(locked, windowMs, 100))
            return true;
        if (window + 1 < subWindows)
            KickPlls();
    }
    return false;
}

bool LontiumDevice::SoftRelock (const int timeoutMs) const
{
    DeviceLock lock(_lockPath);
    // Soft re-lock: reset the RX side (CDR and RX PLL) and wait for the RX
    // lock bit. A good signal re-locks in about 1-2 s, and the TX side
    // keeps its current configuration. Returns false if the chip is silent
    // or the lock does not return in time; the caller then escalates to a
    // full RecoverLink.
    RxReset();

    SelectBank(Bank::HdmiRx);
    const bool locked = WaitFor([this] {
        return (static_cast<uint16_t>(statusBus().ReadReg(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
    },
                                timeoutMs, 100);
    SelectBank(Bank::Default);
    return locked;
}

void LontiumDevice::LvdsInit () const
{
    DeviceLock  lock(_lockPath);
    std::string failure;
    if (!LvdsInitTolerant(&failure))
        throw std::runtime_error(failure);
}

bool LontiumDevice::LvdsInitTolerant (std::string *failure, const bool rebuildOnGateFail) const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::HdmiRx);

    // 0x2C: define "input stable" as clock detected and frequency unchanged.
    ModifyReg(Reg80::ClkStableOpt, Bit(ClkStableOpt::DetNoChg), true);

    // 0x08: SPDIF audio output off (the register default is on).
    ModifyReg(Reg80::SpdifCtrl, Bit(SpdifCtrl::Enable), false);

    SelectBank(Bank::RxTx);

    // System clocking: crystal with the default ring bias (0x08) and the
    // default bandgap reference (0x89).
    _i2c.WriteReg(Reg60::SysClk, Bit(SysClk::RingBias100));

    _i2c.WriteReg(Reg60::RefRes, Bit(RefRes::FreqDefault));

    // 0x06: power up the LVDS TX, BT TX, EDID shadow and video-check
    // modules.
    _i2c.WriteReg(Reg60::TxClockGates, Bits(TxClockGate::LvdsTx, TxClockGate::BtTx, TxClockGate::Edid, TxClockGate::VidChkSys, TxClockGate::VidChkPix));

    SelectBank(Bank::HdmiRx);

    // Wait for the input TMDS clock first. Each wait is bounded with a
    // named cap; hitting a cap is a clear failure, not a blind "waited N
    // seconds". A missing clock always aborts: there is nothing to
    // configure.
    if (!WaitFor([this] { return (_i2c.ReadReg(Reg80::ClkDet) & Bit(ClkDet::Active)) != 0; }, ClkDetWaitMs, 100))
    {
        (void) TolerantSelect(Bank::Default);
        if (failure != nullptr)
            *failure = "TMDS clock not stable";
        return false;
    }

    // Unified stability gate (reference-firmware pattern): ClkStable (0x44.3)
    // and HsyncDet (0x13.0) must be up TOGETHER for StableConsec consecutive
    // polls; the previous two separate bounded waits could pass on a single
    // transient sample each.
    if (!StableGate([this] (const uint8_t reg) { return _i2c.ReadReg(reg); },
                    StableGateMs, StablePollMs, StableConsec))
    {
        if (failure != nullptr)
            *failure = "input not stable (unified gate)";
        if (!rebuildOnGateFail)
        {
            (void) TolerantSelect(Bank::Default);
            return false;
        }
        if (failure != nullptr)
            *failure = "input not stable (gate), TX configured anyway (forced rebuild)";
    }

    // Settle: the gate just passed; give the recovered clock a beat of quiet
    // before the first TX write (reference firmware: 300 ms).
    std::this_thread::sleep_for(std::chrono::milliseconds(TxFixSettleMs));

    SelectBank(Bank::RxTx);

    // Drop the LVDS TX controller into reset before its first
    // configuration (0x0D bit2).
    const uint16_t txReset = _i2c.ReadReg(Reg60::TxSoftReset);
    _i2c.WriteReg(Reg60::TxSoftReset, static_cast<uint8_t>(txReset & static_cast<uint16_t>(~Bit(TxReset::LvdsTx))));
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    _i2c.WriteReg(Reg60::TxSoftReset, static_cast<uint8_t>(txReset | Bit(TxReset::LvdsTx)));
    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // 1 ms pause after each write (all reference drivers insert one)
    const auto write = [this] (const uint8_t reg, const uint8_t value) {
        _i2c.WriteReg(reg, value);
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    };

    // 0x59: LVDS output format from the config (data format, DE mode,
    // color depth, port and R/B swaps).
    write(Reg60::LvdsOutput, static_cast<uint8_t>(static_cast<uint32_t>(_config.lvdsMap) | static_cast<uint32_t>(_config.lvdsOutput) | static_cast<uint32_t>(_config.syncMode) | static_cast<uint32_t>(_config.colorDepth) | static_cast<uint32_t>(_config.cdPortSwap) | static_cast<uint32_t>(_config.rbColorSwap)));

    // 0x5F: dithering off for 8-bit output; a 6-bit panel gets 8->6
    // dithering with rounding.
    if (_config.colorDepth == ColorDepth::Bit_8)
        write(Reg60::Dither, 0x00);
    else
        write(Reg60::Dither, Bits(Dither::Out6bit, Dither::Round, Dither::Dither6));

    // HW quirk: bit7 of 0x8B is not latched (reads back 0x10); clock detection works regardless.
    write(Reg60::RxClkDet, Bits(RxClkDet::Reserved, RxClkDet::CompEn));

    // 0x4C/0x4D: route every audio pin to GPIO (0xFF). The board does not
    // use the chip audio.
    write(Reg60::AudioPinMux0, 0xFF);
    write(Reg60::AudioPinMux1, 0xFF);

    // 0x04: clock the register blocks we are about to configure.
    write(Reg60::RegClkGates, Bits(RegClkGate::AnaReg, RegClkGate::BimReg, RegClkGate::HdmiReg, RegClkGate::HdcpReg, RegClkGate::LvdsPllLock));

    // SDK two-stage 0xA0: adaptive charge pump first for a fast initial lock.
    write(Reg60::LvdsPll, Bits(LvdsPll::AdaptiveCp, LvdsPll::Lock, LvdsPll::PixRef));

    // 0xA4: PLL pre-divider from the configured channel width.
    write(Reg60::LvdsPllPrediv, static_cast<uint8_t>(_config.channelWidth));

    // 0xA8: TTL PHY off (the line is LVDS, not TTL).
    write(Reg60::TtlPhy, 0x00);

    // Bias currents on both ports, before the final 0xA0 write (reference order).
    write(Reg60::ChannelBiasC, Bits(ChannelBias::Abs, ChannelBias::Rela));
    write(Reg60::ChannelBiasD, Bits(ChannelBias::Abs, ChannelBias::Rela));

    // 0xB0-0xB4: 3.5 mA drive current on every TX lane.
    write(Reg60::LaneCurrent0, Bits(LaneIsel::Upper3mA, LaneIsel::Lower3mA));
    write(Reg60::LaneCurrent1, Bits(LaneIsel::Upper3mA, LaneIsel::Lower3mA));
    write(Reg60::LaneCurrent2, Bits(LaneIsel::Upper3mA, LaneIsel::Lower3mA));
    write(Reg60::LaneCurrent3, Bits(LaneIsel::Upper3mA, LaneIsel::Lower3mA));
    write(Reg60::LaneCurrent4, Bits(LaneIsel::Upper3mA, LaneIsel::Lower3mA));

    // Clock lanes (C3/D3) take the register-default 4-serial-clock delay.
    write(Reg60::ClkLaneC0, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneC1, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneC2, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneC3, Bits(ClockLane::Vcom120, ClockLane::ClkRtDly4));
    write(Reg60::ClkLaneC4, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneD0, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneD1, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneD2, Bits(ClockLane::Vcom120, ClockLane::RtEn));
    write(Reg60::ClkLaneD3, Bits(ClockLane::Vcom120, ClockLane::ClkRtDly4));
    write(Reg60::ClkLaneD4, Bits(ClockLane::Vcom120, ClockLane::RtEn));

    // Final 0xA0: adaptive charge pump off (the steady-state setting).
    write(Reg60::LvdsPll, Bits(LvdsPll::Lock, LvdsPll::PixRef));

    // 0xA1/0xA2: PLL loop filter and charge pump current.
    write(Reg60::LvdsPllLpf, Bit(LvdsPllLpf::LpfSelB));

    write(Reg60::LvdsPllPhase, Bit(LvdsPllPhase::CpCur1));

    // 0x5C: output bus width from the config (single/dual port).
    write(Reg60::LvdsBus, static_cast<uint8_t>(_config.channelWidth));
    return true;
}

void LontiumDevice::LvdsSoftReset () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);

    _i2c.WriteReg(Reg60::TxClockGates, 0x7F);
    _i2c.WriteReg(Reg60::PllSoftReset, 0xFE);
    _i2c.WriteReg(Reg60::TxSoftReset, 0xFB);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
    _i2c.WriteReg(Reg60::TxSoftReset, 0xFF);
    _i2c.WriteReg(Reg60::TxClockGates, 0xFF);
    _i2c.WriteReg(Reg60::PllSoftReset, 0xFF);

    // Re-open the register clock gates.
    _i2c.WriteReg(Reg60::RegClkGates, Bits(RegClkGate::AnaReg, RegClkGate::BimReg, RegClkGate::HdmiReg, RegClkGate::LvdsPllLock));
}

void LontiumDevice::AdjustSyncPolarity () const
{
    DeviceLock lock(_lockPath);
    if (_config.syncPolarity == SyncPolarity::Keep)
    {
        // Keep: no inversion.
        SelectBank(Bank::Default);
        return;
    }

    SelectBank(Bank::HdmiRx);

    const uint8_t detected = _i2c.ReadReg(Reg80::VidPolarity);
    const uint8_t current  = _i2c.ReadReg(Reg80::PolarityAdjust);

    // Toggle, not absolute set: 0x17 reports the adjusted polarity
    // (D = P XOR A). An absolute set would re-invert an already-correct output.
    uint8_t target = current;
    if ((detected & Bit(VidPolarity::HsPol)) == 0)
        target ^= Bit(PolarityAdjust::HsAdj);
    if ((detected & Bit(VidPolarity::VsPol)) == 0)
        target ^= Bit(PolarityAdjust::VsAdj);

    _i2c.WriteReg(Reg80::PolarityAdjust, target);
    SelectBank(Bank::Default);
}

void LontiumDevice::ClearEventLatches () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    _i2c.WriteReg(Reg60::IntClr0, 0x00);
    _i2c.WriteReg(Reg60::IntClr1, 0x00);
    _i2c.WriteReg(Reg60::IntClr2, 0x00);
    _i2c.WriteReg(Reg60::IntClr4, 0x00);
}

void LontiumDevice::SetHPD (const Value value) const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::HdmiRx);

    ModifyReg(Reg80::HpD, Bit(HpD::SoftHpd), value == Value::ON);
}

void LontiumDevice::SetEDID (const std::vector<uint8_t> &values) const
{
    if (values.size() > 256)
        throw std::invalid_argument("EDID payload exceeds 256 bytes");

    DeviceLock lock(_lockPath);
    SelectBank(Bank::HdmiRx);

    // 0x8E: open the EDID shadow for writes (DDC shadow + 0x60 slave);
    // 0x8F sets the shadow write offset, 0x90 auto-increments across a
    // chunk.
    _i2c.WriteReg(Reg80::EdidIntf, Bits(EdidIntf::DdcShadow, EdidIntf::Ddc60Slave, EdidIntf::ShadowAccess));
    try
    {
        // 63 B per chunk: the EDID block size, well inside the i2c-dev
        // 256 B message buffer.
        constexpr size_t kMaxChunk = 63;
        for (size_t offset = 0; offset < values.size(); offset += kMaxChunk)
        {
            _i2c.WriteReg(Reg80::EdidAddr, static_cast<uint8_t>(offset));
            const auto end   = std::min(offset + kMaxChunk, values.size());
            const auto first = values.begin() + static_cast<std::ptrdiff_t>(offset);
            const auto last  = values.begin() + static_cast<std::ptrdiff_t>(end);
            _i2c.WriteRegs(Reg80::EdidData, std::vector(first, last));
        }
    }
    catch (...)
    {
        // Never leave the DDC interface locked: restore the 0x8E default on
        // any failure.
        try
        {
            _i2c.WriteReg(Reg80::EdidIntf, Bit(EdidIntf::Ddc60Slave));
        }
        catch (const std::exception &) // NOLINT(bugprone-empty-catch)
        {
            // The chip is not answering at all: the restore write is
            // best-effort.
        }
        throw;
    }

    // Restore the 0x8E register default.
    _i2c.WriteReg(Reg80::EdidIntf, Bit(EdidIntf::Ddc60Slave));
}

void LontiumDevice::ColorConfig () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::HdmiRx);

    if (const uint8_t avi = _i2c.ReadReg(Reg80::AviFormat); (avi & Bit(AviFormat::NonRgb)) != 0)
    {
        // YCbCr input: ungate the CSC pipeline (0x07).
        SelectBank(Bank::RxTx);
        _i2c.WriteReg(Reg60::CscClockGates, Bits(CscClockGate::Csc, CscClockGate::To444, CscClockGate::YCbcr2Rgb));

        // A 4:2:2 input needs the 422->444 stage before the YCbCr->RGB
        // matrix.
        if ((static_cast<uint16_t>(avi) & Bit(AviFormat::YCbCr422)) != 0)
            _i2c.WriteReg(Reg60::YuvConvert, Bit(YuvConvert::To444));
        else
            _i2c.WriteReg(Reg60::YuvConvert, 0x00);

        _i2c.WriteReg(Reg60::YuvToRgb, static_cast<uint8_t>(static_cast<uint16_t>(Bit(YuvToRgb::Enable)) | static_cast<uint16_t>(_config.cpConvertMode)));
    }
    else
    {
        // RGB input: only the CSC core clock stays on, no conversion.
        SelectBank(Bank::RxTx);
        _i2c.WriteReg(Reg60::CscClockGates, Bit(CscClockGate::Csc));
        _i2c.WriteReg(Reg60::YuvToRgb, 0x00);
    }

    SelectBank(Bank::Default);
}

void LontiumDevice::RenegotiateHpd (const std::vector<uint8_t> &edid) const
{
    DeviceLock lock(_lockPath);
    // EDID is loaded with HPD deasserted; the source re-reads it on re-assert.
    SetHPD(Value::OFF);
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    SetEDID(edid);
    SetHPD(Value::ON);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // Bounded wait (named cap) for the source to re-lock after the HPD
    // re-assert; a missing source is a warning, not an error.
    const bool relocked = WaitFor([this] {
        SelectBank(Bank::HdmiRx);
        return (_i2c.ReadReg(Reg80::PllLock) & Bit(PllLock::RxLock)) != 0
            || (_i2c.ReadReg(Reg80::ClkDet) & Bit(ClkDet::Active)) != 0;
    },
                                  HpdRelockWaitMs, 100);

    if (!relocked)
        SclLog(LogLevel::Warn, "Lontium.Device", "no source lock/TMDS activity " + std::to_string(HpdRelockWaitMs / 1000) + " s after HPD re-assert (continuing)");
}

bool LontiumDevice::CompleteVideoPath (const bool warnOnNoLock) const
{
    const bool locked = LockDetect();
    if (!locked && warnOnNoLock)
        SclLog(LogLevel::Warn, "Lontium.Device", "LVDS PLL lock not detected");
    LvdsSoftReset();
    AdjustSyncPolarity();
    ColorConfig();
    ClearEventLatches();
    return locked;
}

bool LontiumDevice::Init (const std::vector<uint8_t> &edid) const
{
    DeviceLock lock(_lockPath);
    if (!CheckChipId())
        throw std::runtime_error("Chip ID mismatch");

    RenegotiateHpd(edid);
    RxReset();
    LvdsInit();
    return CompleteVideoPath(true);
}

bool LontiumDevice::Recover (const bool rebuildOnGateFail) const
{
    DeviceLock lock(_lockPath);
    RxReset();

    std::string failure;
    if (!LvdsInitTolerant(&failure, rebuildOnGateFail))
        throw std::runtime_error(failure);
    if (!failure.empty())
        SclLog(LogLevel::Warn, "Lontium.Device", failure);

    return CompleteVideoPath();
}

bool LontiumDevice::RecoverLink (const std::vector<uint8_t> &edid) const
{
    DeviceLock lock(_lockPath);
    RenegotiateHpd(edid);
    RxReset();

    std::string failure;
    if (!LvdsInitTolerant(&failure))
    {
        SclLog(LogLevel::Warn, "Lontium.Device", failure + " (waiting for source)");
        return false; // no lock: the re-init did not complete
    }

    return CompleteVideoPath();
}

const I2cDevice &LontiumDevice::statusBus () const
{
    return _probe ? *_probe : _i2c;
}

std::optional<uint8_t> LontiumDevice::TolerantRead (const uint8_t reg) const
{
    // Tolerant status path: a NACK is data (the chip is degraded), not an
    // exception.
    try
    {
        return statusBus().ReadReg(reg);
    }
    catch (const std::exception &)
    {
        return std::nullopt;
    }
}

std::optional<uint8_t> LontiumDevice::TolerantReadVerified (const uint8_t reg, bool *corrupt) const
{
    // A loaded bus can corrupt a byte without a NACK. Two equal reads are
    // accepted; a mismatch is resolved by a third read (2-of-3). A NACK or
    // three different values gets one more attempt. An unstable register is
    // reported as corrupt, a failed transfer as a NACK.
    bool       unstable = false;
    const auto value    = ReadVerifiedTolerant<uint8_t>([this, reg] { return statusBus().ReadReg(reg); }, unstable);
    *corrupt            = value ? false : unstable;
    return value;
}

std::optional<std::vector<uint8_t>> LontiumDevice::TolerantReadRegs (const uint8_t reg, const size_t len) const
{
    try
    {
        return statusBus().ReadRegs(reg, len);
    }
    catch (const std::exception &)
    {
        return std::nullopt;
    }
}

std::optional<std::vector<uint8_t>> LontiumDevice::TolerantReadRegsVerified (const uint8_t reg, const size_t len, bool *corrupt) const
{
    bool unstable = false;
    auto value    = ReadVerifiedTolerant<std::vector<uint8_t>>([this, reg, len] { return statusBus().ReadRegs(reg, len); }, unstable);
    *corrupt      = value ? false : unstable;
    return value;
}

bool LontiumDevice::TolerantWrite (const uint8_t reg, const uint8_t value) const
{
    try
    {
        statusBus().WriteReg(reg, value);
        return true;
    }
    catch (const std::exception &)
    {
        return false;
    }
}

bool LontiumDevice::TolerantSelect (const Bank bank) const
{
    try
    {
        statusBus().WriteReg(BankSel, static_cast<uint8_t>(bank));
        return true;
    }
    catch (const std::exception &)
    {
        return false;
    }
}

void LontiumDevice::TestPatternEnable (const uint8_t type) const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    ModifyReg(Reg60::PatternEn, Bit(PatternEnBits::En), true);
    _i2c.WriteReg(Reg60::PatternSel, static_cast<uint8_t>((type & 0x07) << 3));
}

void LontiumDevice::TestPatternDisable () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    ModifyReg(Reg60::PatternEn, Bit(PatternEnBits::En), false);
}

uint8_t LontiumDevice::PatternMonitorFlags () const
{
    DeviceLock lock(_lockPath);
    SelectBank(Bank::RxTx);
    return _i2c.ReadReg(Reg60::PatternMonitor);
}

int LontiumDevice::SweepEq () const
{
    DeviceLock        lock(_lockPath);
    constexpr uint8_t lanes[3]  = { Reg80::EqLane0, Reg80::EqLane1, Reg80::EqLane2 };
    int               sum       = 0;
    bool              anyLocked = false;

    for (size_t lane = 0; lane < 3; ++lane)
    {
        SelectBank(Bank::HdmiRx);
        const uint8_t origValue = _i2c.ReadReg(lanes[lane]);

        int    bestIdx    = -1;
        size_t bestScore  = 0;
        size_t worstScore = 1000;

        for (int idx = 0; idx < 16; ++idx)
        {
            SelectBank(Bank::HdmiRx);
            _i2c.WriteReg(lanes[lane], static_cast<uint8_t>(idx));
            std::this_thread::sleep_for(std::chrono::milliseconds(50));

            const uint16_t clk     = _i2c.ReadReg(Reg80::ClkDet);
            const uint16_t pllLock = _i2c.ReadReg(Reg80::PllLock);
            const uint16_t freq    = _i2c.ReadReg(Reg80::FreqStatus);

            size_t score = 0;
            if ((pllLock & Bit(PllLock::RxLock)) != 0)
                score += 100;
            if ((freq & Bit(FreqStatus::HewChg)) == 0)
                score += 50;
            if (const auto ch = static_cast<uint8_t>(1u << lane); (clk & Bit(ClkDet::EqScanDone)) == ch)
                score += 10;

            if (score < worstScore)
                worstScore = score;
            if (bestIdx < 0 || score > bestScore)
            {
                bestIdx   = idx;
                bestScore = score;
            }
        }

        if (bestScore >= 100)
            anyLocked = true;

        // A flat score means the sweep cannot tell the indices apart: restore
        // the lane's original value (the auto-EQ value) instead of leaving
        // the last swept index in the register.
        int keptIdx = bestIdx;
        if (bestScore > worstScore)
        {
            SelectBank(Bank::HdmiRx);
            _i2c.WriteReg(lanes[lane], static_cast<uint8_t>(bestIdx));
        }
        else
        {
            SelectBank(Bank::HdmiRx);
            _i2c.WriteReg(lanes[lane], origValue);
            keptIdx = static_cast<int>(origValue & 0x1F);
        }

        sum += keptIdx;
        SclLog(LogLevel::Info, "Lontium.Device", "EQ sweep: lane " + std::to_string(lane) + " best index " + std::to_string(bestIdx) + " (score " + std::to_string(bestScore) + (bestScore > worstScore ? ", written)" : ", flat, restored original " + std::to_string(keptIdx)) + ")");
    }

    // Converge the PLLs on the new settings; a final lock failure means the
    // sweep did not leave a working link.
    const bool converged = LockDetect();
    return anyLocked && converged ? sum : -1;
}

void LontiumDevice::SoftResetPlls () const
{
    DeviceLock lock(_lockPath);
    // The single "kick" of LockDetect() without the lock polling.
    KickPlls();
}
