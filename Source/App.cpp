#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <iostream>
#include <iterator>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

#include "App.h"
#include "GpioDevice.h"
#include "Log.h"
#include "LontiumDevice.h"
#include "LontiumHealth.h"
#include "LontiumRecoverer.h"
#include "Lt8619c.h"
#include "StatusInfo.h"
#include "Version.h"

#include "cxxopts.hpp"

using namespace Lt8619c;

// clang-format off
const std::map<std::string, std::vector<uint8_t>> edidMap = {
    { "1920x1080", {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x05, 0xD7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xFF, 0x23, 0x01, 0x03, 0x80, 0x46, 0x14, 0x78, 0x07, 0xEE, 0x95, 0xA3, 0x54, 0x4C, 0x99, 0x26,
        0x0F, 0x50, 0x54, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFD, 0x00, 0x17, 0xF0, 0x0F,
        0xFF, 0x0F, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x1F,
        0x00, 0x48, 0x44, 0x54, 0x56, 0x20, 0x31, 0x30, 0x38, 0x30, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xCD,
        0x02, 0x03, 0x16, 0x00, 0x41, 0x90, 0x67, 0x03, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x1E, 0x67, 0xD8,
        0x5D, 0xC4, 0x01, 0x1E, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x81
    } },
    { "1024x768", {
        0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x05, 0xD7, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0xFF, 0x23, 0x01, 0x03, 0x80, 0x18, 0x12, 0x78, 0x07, 0xEE, 0x95, 0xA3, 0x54, 0x4C, 0x99, 0x26,
        0x0F, 0x50, 0x54, 0x00, 0x00, 0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
        0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x64, 0x19, 0x00, 0x40, 0x41, 0x00, 0x26, 0x30, 0x18, 0x88,
        0x36, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0xFD, 0x00, 0x17, 0xF0, 0x0F,
        0xFF, 0x07, 0x00, 0x0A, 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x00, 0x00, 0x00, 0xFC, 0x00, 0x31,
        0x30, 0x32, 0x34, 0x78, 0x37, 0x36, 0x38, 0x20, 0x58, 0x47, 0x41, 0x0A, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x83,
        0x02, 0x03, 0x14, 0x00, 0x67, 0x03, 0x0C, 0x00, 0x00, 0x00, 0x00, 0x0E, 0x67, 0xD8, 0x5D, 0xC4,
        0x01, 0x0E, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x74
    } }
};
// clang-format on

namespace
{

// Outcome of the bounded live-timing sample shared by --check and --test.
struct TimingSample
{
    bool       matched      = false;
    bool       sawValid     = false;
    bool       sawStable    = false;
    bool       havePlausible = false;
    StatusInfo matchedStatus {};
    StatusInfo plausible {};
    size_t     lastFailed  = 0;
    size_t     lastCorrupt = 0;
    std::string lastError;
};

// Three attempts: the first waits (bounded) for a settled clock, two fast
// verified retries absorb a transient pixel-clock sample. A match requires a
// plausible timing that agrees with the health snapshot; --check additionally
// accepts a plausible timing when the snapshot itself is not valid.
TimingSample SampleSettledTiming (
        const LontiumDevice  &dev,
        const HealthSnapshot &snap,
        const int            attempts,
        const int            settleTimeoutMs,
        const bool           matchWithoutValidSnapshot
)
{
    TimingSample out;
    for (int attempt = 0; attempt < attempts && !out.matched; ++attempt)
    {
        try
        {
            const StatusInfo status = (attempt == 0) ? dev.GetStatusInfoSettled(settleTimeoutMs) : dev.GetStatusInfo(true);
            out.lastFailed          = status.failedReads;
            out.lastCorrupt         = status.corruptReads;
            if (!status.readsValid)
                continue;
            out.sawValid = true;
            if (!status.clockStable)
                continue;
            out.sawStable = true;
            if (!TimingPlausible(status))
                continue;
            if (matchWithoutValidSnapshot ? (!snap.readsValid || TimingMatchesSnapshot(status, snap)) : TimingMatchesSnapshot(status, snap))
            {
                out.matched       = true;
                out.matchedStatus = status;
                break;
            }
            if (!out.havePlausible)
            {
                out.plausible     = status;
                out.havePlausible = true;
            }
        }
        catch (const std::exception &e)
        {
            out.lastError = e.what();
        }
    }
    return out;
}

} // namespace

App::App (const int argc, char **argv) : _config(Parse(argc, argv))
{
}

App::Config App::Parse (int argc, char **argv)
{
    Config           config;
    cxxopts::Options options("lontium-config", "Lontium configurator utility\n");
    options.set_width(100);

    // clang-format off
    options.add_options()
            ("h,help", "Print usage")
            ("version", "Print the version string and exit")
            ("c,check", "One-shot health check: exit 0 healthy / 1 degraded / 2 unreachable")
            ("t,test", "Self test: quick (read-only: chip ID, invariants, EDID shadow) | deep (+ pattern generator, EQ sweep, PLL re-lock)", cxxopts::value<std::string>())
            ("d,dump", "Dump raw health registers (for field diagnostics)")
            ("i,info", "Print video info")
            ("r,recover", "Monitor link health and auto-recover on degradation (PLL/TMDS/HSYNC/LVDS lock loss, mode change, pixel clock drift). " "Re-initializes the chips on degradation; the reset GPIO (--reset-pin, the same pin as init) is pulsed only for hard resets")
            ("recover-once", "One-shot: chip-side re-init (RxReset + LVDS re-config) WITHOUT HPD, EDID write or the reset GPIO. Field experiment: isolates the chip-side part of a recovery")
            ("reset-pin", "GPIO pin for reset", cxxopts::value<std::string>()->default_value("154"))
            ("edid", "EDID name: 1920x1080|1024x768", cxxopts::value<std::string>()->default_value("1920x1080"))
            ("dev", "I2C device path, multiple allowed", cxxopts::value<std::vector<std::string>>())
            ("recover-window", "Recover: window length in seconds", cxxopts::value<int>()->default_value("10"))
            ("recover-max", "Recover: max recoveries per window", cxxopts::value<int>()->default_value("3"))
            ("heartbeat", "Recover: heartbeat file path (epoch + per-chip state, written every poll cycle)", cxxopts::value<std::string>()->default_value("/var/run/lontium-recover.heartbeat"))
            ("mapping", "LVDS mapping: vesa|jeida", cxxopts::value<std::string>()->default_value("vesa"))
            ("color-depth", "Color depth: 6|8", cxxopts::value<std::string>()->default_value("8"))
            ("output", "LVDS output enable: on|off", cxxopts::value<std::string>()->default_value("on"))
            ("cp-mode", "Conversion mode: sdtv|sdpc|hdtv|hdpc (RGB input passes through; RGB->YCbCr422 conversion not implemented)", cxxopts::value<std::string>()->default_value("hdtv"))
            ("channel-width", "LVDS channel width: single|dual", cxxopts::value<std::string>()->default_value("dual"))
            ("sync", "Sync mode: de|sync", cxxopts::value<std::string>()->default_value("sync"))
            ("sync-polarity", "Output sync polarity: keep (pass the detected input polarity through, v1.0.0 behavior)|auto (force active-high, SDK semantics)", cxxopts::value<std::string>()->default_value("keep"))
            ("cd-swap", "Channel-port swap: on|off", cxxopts::value<std::string>()->default_value("off"))
            ("rb-swap", "Red-blue swap: on|off", cxxopts::value<std::string>()->default_value("off"));
    // clang-format on

    const auto parse = options.parse(argc, argv);

    if (parse.count("version") > 0)
    {
        config.version = true;
        return config;
    }

    if (parse.count("help") > 0)
    {
        config.help = options.help() + "\nExample: " + std::string(argv[0]) + " --dev=/dev/i2c-1 --dev=/dev/i2c-2";
        return config;
    }

    if (parse.count("dev") == 0)
        throw std::invalid_argument("required option missing: --dev (I2C device path)");
    config.devices = parse["dev"].as<std::vector<std::string>>();

    int resetPin    = 0;
    config.resetPin = parse["reset-pin"].as<std::string>();

    const char *const pinBegin = config.resetPin.data();
    const char *const pinEnd   = std::next(pinBegin, static_cast<std::ptrdiff_t>(config.resetPin.size()));
    if (const auto [ptr, result] = std::from_chars(pinBegin, pinEnd, resetPin); result != std::errc {} || ptr != pinEnd || resetPin < 0 || resetPin > 999)
        throw std::invalid_argument("Invalid reset pin: " + config.resetPin + ". Allowed: integer 0-999");

    config.recoverWindowSec = parse["recover-window"].as<int>();
    config.recoverMax       = parse["recover-max"].as<int>();
    if (config.recoverWindowSec <= 0 || config.recoverMax <= 0)
        throw std::invalid_argument("recover-window/recover-max must be positive");

    config.heartbeat = parse["heartbeat"].as<std::string>();

    config.edid       = parse["edid"].as<std::string>();
    const auto edidIt = edidMap.find(config.edid);
    if (edidIt == edidMap.end())
        throw std::invalid_argument("Invalid edid: " + config.edid + ". Allowed: 1920x1080|1024x768");
    config.edidData = edidIt->second;

    config.lontiumConfig.lvdsMap    = LontiumConfig::strToMap(parse["mapping"].as<std::string>());
    config.lontiumConfig.lvdsOutput = LontiumConfig::strToOutput(parse["output"].as<std::string>());

    auto cpMode = parse["cp-mode"].as<std::string>();
    if (parse.count("cp-mode") == 0 && config.edid == "1024x768")
        cpMode = "sdpc";

    config.lontiumConfig.cpConvertMode = LontiumConfig::strToCP(cpMode);
    config.lontiumConfig.channelWidth  = LontiumConfig::strToChannel(parse["channel-width"].as<std::string>());
    config.lontiumConfig.syncMode      = LontiumConfig::strToSync(parse["sync"].as<std::string>());
    config.lontiumConfig.colorDepth    = LontiumConfig::strToColorDepth(parse["color-depth"].as<std::string>());
    config.lontiumConfig.cdPortSwap    = LontiumConfig::strToCD(parse["cd-swap"].as<std::string>());
    config.lontiumConfig.rbColorSwap   = LontiumConfig::strToRB(parse["rb-swap"].as<std::string>());
    config.lontiumConfig.syncPolarity  = LontiumConfig::strToSyncPolarity(parse["sync-polarity"].as<std::string>());

    if (parse.count("info") > 0)
        config.workMode = WorkMode::Info;
    else if (parse.count("check") > 0)
        config.workMode = WorkMode::Check;
    else if (parse.count("test") > 0)
    {
        config.testLevel = parse["test"].as<std::string>();
        if (config.testLevel != "quick" && config.testLevel != "deep")
            throw std::invalid_argument("Invalid test level: " + config.testLevel + ". Allowed: quick, deep");
        config.workMode = WorkMode::Test;
    }
    else if (parse.count("dump") > 0)
        config.workMode = WorkMode::Dump;
    else if (parse.count("recover") > 0)
        config.workMode = WorkMode::Recover;
    else if (parse.count("recover-once") > 0)
        config.workMode = WorkMode::RecoverOnce;

    return config;
}

int App::Run () const
{
    if (_config.version)
    {
        std::cout << "lontium-config " LONTIUM_VERSION " (build " LONTIUM_BUILD_STAMP ")" << "\n";
        return 0;
    }

    if (!_config.help.empty())
    {
        std::cout << _config.help << "\n";
        return 0;
    }

    try
    {
        switch (_config.workMode)
        {
            case WorkMode::Init:
                return WorkInit();
            case WorkMode::Info:
                return WorkInfo();
            case WorkMode::Check:
                return WorkCheck();
            case WorkMode::Test:
                return WorkTest();
            case WorkMode::Dump:
                return WorkDump();
            case WorkMode::Recover:
                LontiumRecoverer(_config.devices, _config.lontiumConfig, _config.edidData, _config.recoverWindowSec, _config.recoverMax, _config.resetPin, _config.heartbeat).Run();
                break;
            case WorkMode::RecoverOnce:
                return WorkRecoverOnce();
            default:
                throw std::logic_error("unhandled work mode");
        }
    }
    catch (const std::exception &e)
    {
        SclLog(LogLevel::Error, "Lontium.App", e.what());
        return 1;
    }
    return 0;
}

int App::WorkInit () const
{
    const GpioDevice resetGpio(_config.resetPin, GpioDevice::Direction::OUT, GpioDevice::Value::HIGH);
    resetGpio.PulseLow(std::chrono::milliseconds(250));

    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::cout << "Init device: " << devPath << " with EDID=" << _config.edid << "\n";
        try
        {
            if (const LontiumDevice dev(devPath, _config.lontiumConfig); !dev.Init(_config.edidData))
                exitCode = std::max(exitCode, 2);
        }
        catch (const std::exception &e)
        {
            SclLog(LogLevel::Error, "Lontium.App.Init", devPath + ": " + e.what());
            exitCode = std::max(exitCode, 1);
        }
    }
    return exitCode;
}

int App::WorkRecoverOnce () const
{
    // Deliberately no reset GPIO pulse and no RenegotiateHpd: the point of
    // this mode is to test whether the chip-side re-init alone restores the
    // output, with the source left completely untouched.
    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::cout << "RecoverOnce device: " << devPath << " (no HPD, no EDID, no reset GPIO)\n";
        try
        {
            const LontiumDevice dev(devPath, _config.lontiumConfig);
            if (!dev.Recover())
                exitCode = std::max(exitCode, 1);
            const auto status = dev.GetStatusInfoSettled();
            std::cout << "  RX lock = " << status.rxLock
                      << ", LVDS lock = " << status.lvdsLock
                      << ", kHz = " << status.pixelClockKhz << "\n";
        }
        catch (const std::exception &e)
        {
            SclLog(LogLevel::Error, "Lontium.App.RecoverOnce", devPath + ": " + e.what());
            exitCode = std::max(exitCode, 1);
        }
    }
    return exitCode;
}

int App::WorkInfo () const
{
    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::cout << "Get video info for device: " << devPath << "\n";
        try
        {
            const LontiumDevice dev(devPath, _config.lontiumConfig);

            // Verified reads (2-of-3 with retries). A bit-flipped reply on a
            // loaded bus is counted in corruptReads, not printed as a timing.
            const auto status = dev.GetStatusInfoSettled();
            if (!status.readsValid)
                exitCode = 1;
            std::cout << "StatusInfo:\n";
            std::cout << "  Active pixels      = " << status.activePixels << "\n";
            std::cout << "  Active lines       = " << status.activeLines << "\n";
            std::cout << "  Total pixels       = " << status.totalPixels << "\n";
            std::cout << "  Total lines        = " << status.totalLines << "\n";
            std::cout << "  Front porch pixels = " << status.frontPorchPixels << "\n";
            std::cout << "  Back porch pixels  = " << status.backPorchPixels << "\n";
            std::cout << "  Sync pixels        = " << status.syncPixels << "\n";
            std::cout << "  Front porch lines  = " << status.frontPorchLines << "\n";
            std::cout << "  Back porch lines   = " << status.backPorchLines << "\n";
            std::cout << "  Sync lines         = " << status.syncLines << "\n";
            std::cout << "  Pixel clock (kHz)  = " << status.pixelClockKhz << "\n\n";
            std::cout << "  RX PLL lock        = " << status.rxLock << "\n";
            std::cout << "  TMDS clock         = " << status.tmdsClock << "\n";
            std::cout << "  Hsync detected     = " << status.hsyncDetected << "\n";
            std::cout << "  Clock stable       = " << status.clockStable << "\n";
            std::cout << "  Reads valid        = " << status.readsValid << "\n";
            std::cout << "  Failed reads       = " << status.failedReads << "\n";
            std::cout << "  Corrupt reads      = " << status.corruptReads << "\n";
            std::cout << "  Timing plausible   = " << TimingPlausible(status) << "\n\n";
        }
        catch (const std::exception &e)
        {
            SclLog(LogLevel::Error, "Lontium.App.Info", devPath + ": " + e.what());
            std::cout << "  error: " << e.what() << "\n\n";
            exitCode = 1;
        }
    }
    return exitCode;
}

int App::WorkCheck () const
{
    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::string state;
        std::string detail;
        try
        {
            const LontiumDevice  dev(devPath, _config.lontiumConfig, 0x32, LontiumDevice::ProbeMode::Probe);
            // One-shot diagnostics verify every register with 2-of-3 reads.
            // A bit-flipped reply on a loaded bus must not look healthy or
            // degraded. The resident poll loop uses tiered reads instead.
            const HealthSnapshot snap   = dev.GetHealthSnapshot(true);
            const int            i2cErr = dev.StatusBus().LastError();

            // Live resolution from the status path. Every read is verified
            // (2-of-3 with retry), and the timing must be plausible and
            // match the snapshot's H/V totals and pixel clock. Up to three
            // attempts can absorb a corrupt or disagreeing reply; a failed
            // read is never reported as 0x0.
            const auto readResolution = [&dev, &snap] (const bool rxLock) -> std::string {
                if (!rxLock)
                    return "resolution unknown";

                // --check may inspect two devices inside S11's bounded
                // timeout, so cap the settle wait per device at 5 s.
                const TimingSample sample = SampleSettledTiming(dev, snap, 3, 5000, true);
                if (sample.matched)
                    return std::to_string(sample.matchedStatus.activePixels) + "x" + std::to_string(sample.matchedStatus.activeLines);
                if (sample.havePlausible)
                    return std::to_string(sample.plausible.activePixels) + "x" + std::to_string(sample.plausible.activeLines) + " (snapshot timing mismatch)";

                std::string text = "resolution unknown (status read failed/corrupt";
                if (sample.lastFailed > 0)
                    text += ", " + std::to_string(sample.lastFailed) + " failed reads";
                if (sample.lastCorrupt > 0)
                    text += ", " + std::to_string(sample.lastCorrupt) + " corrupt reads";
                text += ')';

                return text;
            };

            if (snap.AllFailed())
            {
                state  = "UNREACHABLE";
                detail = "all " + std::to_string(kHealthReadsFailed) + " health reads failed";
                if (i2cErr != 0)
                    detail += " (i2c errno " + std::to_string(i2cErr) + ")";
            }
            else if (!snap.readsValid)
            {
                state  = "DEGRADED";
                detail = std::to_string(snap.failedReads) + " failed reads";
                if (snap.corruptReads > 0)
                    detail.insert(0, std::to_string(snap.corruptReads) + " corrupt reads, ");

                // The snapshot is incomplete/unstable, but if the lock bit
                // itself was read, still report the live resolution.
                if (snap.Has(K80(Reg80::PllLock)) && (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0)
                    detail += ", " + readResolution(true);
            }
            else
            {
                // One-shot engine: a throwaway monitor with debounce off on
                // the single snapshot.
                HealthMonitor mon(_config.lontiumConfig, false);
                const auto    findings = mon.Evaluate(snap);

                const bool        tmds       = (snap.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;
                const bool        hsync      = (snap.Get(K80(Reg80::HsyncDet)) & Bit(HsyncDet::Detected)) != 0;
                const bool        rxLock     = (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
                const bool        lvdsLock   = (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) != 0;
                const uint32_t    khz        = snap.FreqKhz();
                const std::string resolution = readResolution(rxLock);

                if (!rxLock)
                {
                    state  = "DEGRADED";
                    detail = "no RX lock (tmds=" + std::to_string(tmds ? 1 : 0) + " hsync=" + std::to_string(hsync ? 1 : 0) + ", " + std::to_string(khz) + " kHz)";
                }
                else if (!lvdsLock)
                {
                    state  = "DEGRADED";
                    detail = "no LVDS TX lock (" + std::to_string(khz) + " kHz, " + resolution + ")";
                }
                else
                {
                    // The first Degraded-or-worse finding in priority order
                    // is the detail. Warn and Log findings do not degrade the
                    // one-shot report. The live resolution is always
                    // appended, so --check reports it on a locked but
                    // degraded link too.
                    if (const Finding *worst = WorstDegraded(findings))
                    {
                        state  = "DEGRADED";
                        detail = worst->message + ", " + resolution;
                    }
                    else
                    {
                        state  = "OK";
                        detail = "rx lock, " + std::to_string(khz) + " kHz, " + resolution;
                    }
                }
            }
        }
        catch (const std::exception &e)
        {
            state  = "UNREACHABLE";
            detail = e.what();
        }

        std::cout << devPath << ": " << state << " (" << detail << ")" << "\n";

        if (state == "UNREACHABLE")
            exitCode = 2;
        else if (state == "DEGRADED" && exitCode < 1)
            exitCode = 1;
    }
    return exitCode;
}

int App::WorkDump () const
{
    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::cout << "Health dump for device: " << devPath << "\n";
        bool deviceOk = true;
        try
        {
            const LontiumDevice  dev(devPath, _config.lontiumConfig, 0x32, LontiumDevice::ProbeMode::Probe);
            const HealthSnapshot snap = dev.GetHealthSnapshot(true);
            if (!snap.readsValid)
                deviceOk = false;

            // One line per successfully read register, in address order.
            for (const auto &kv : snap.regs)
            {
                char buf[24];
                std::snprintf(buf, sizeof buf, "0x%02X:0x%02X = 0x%02X\n", kv.first >> 8, kv.first & 0xFF, kv.second);
                std::cout << buf;
            }

            // Decoded block.
            std::cout << "kHz = " << snap.FreqKhz() << "\n";
            std::cout << "VTIME = " << snap.VTimeRaw() << "\n";
            std::cout << "H/V total = " << snap.HTotal() << "/" << snap.VTotal() << "\n";

            const std::string issue = SnapshotConsistencyIssue(snap);
            std::cout << "snapshot consistency = " << (issue.empty() ? "ok" : issue) << "\n";

            // Verified live timing/resolution decode (separate register path).
            try
            {
                if (const StatusInfo status = dev.GetStatusInfoSettled(); !status.readsValid)
                {
                    deviceOk = false;
                    std::cout << "status timing: invalid (" << status.failedReads << " failed, " << status.corruptReads << " corrupt reads)\n";
                }
                else if (!TimingPlausible(status))
                    std::cout << "status timing: implausible (likely corrupted read)\n";
                else
                    std::cout << "resolution = " << status.activePixels << "x" << status.activeLines
                              << " @ " << status.pixelClockKhz << " kHz (timing plausible, "
                              << (TimingMatchesSnapshot(status, snap) ? "snapshot match" : "snapshot mismatch") << ")\n";
            }
            catch (const std::exception &e)
            {
                deviceOk = false;
                std::cout << "status timing: error (" << e.what() << ")\n";
            }

            // One-shot engine findings (debounce off).
            HealthMonitor mon(_config.lontiumConfig, false);
            const auto    findings = mon.Evaluate(snap);
            if (findings.empty())
                std::cout << "findings: none\n";

            for (const auto &f : findings)
            {
                auto sev = "log";
                if (f.severity == Severity::Warn)
                    sev = "warn";
                else if (f.severity == Severity::Degraded)
                    sev = "degraded";
                else if (f.severity == Severity::Recover)
                    sev = "recover";
                std::cout << "finding " << f.id << " (" << sev << "): " << f.message << "\n";
            }

            std::cout << "failed reads = " << snap.failedReads << "/" << kHealthReadsFailed << ", corrupt reads = " << snap.corruptReads << "\n\n";
        }
        catch (const std::exception &e)
        {
            deviceOk = false;
            SclLog(LogLevel::Error, "Lontium.App.Dump", devPath + ": " + e.what());
            std::cout << "  error: " << e.what() << "\n\n";
        }
        if (!deviceOk)
            exitCode = 1;
    }
    return exitCode;
}

int App::WorkTest () const
{
    // quick: read-only (chip ID, invariants, EDID shadow); deep adds the
    // pattern generator round-trip, the EQ sweep and a PLL re-lock.
    int exitCode = 0;
    for (const auto &devPath : _config.devices)
    {
        std::cout << "Self test (" << _config.testLevel << ") for device: " << devPath << "\n";

        const auto report = [&] (const bool pass, const std::string &item) {
            std::cout << (pass ? "PASS " : "FAIL ") << item << "\n";
            if (!pass && exitCode < 1)
                exitCode = 1;
        };

        const auto info = [] (const std::string &item) {
            std::cout << "INFO " << item << "\n";
        };

        std::optional<LontiumDevice> devHolder;
        try
        {
            devHolder.emplace(devPath, _config.lontiumConfig, 0x32, LontiumDevice::ProbeMode::Probe);
        }
        catch (const std::exception &e)
        {
            report(false, std::string("device open (") + e.what() + ")");
            exitCode = 2;
            std::cout << "  (device unreachable, remaining tests skipped)\n";
            continue;
        }
        LontiumDevice &dev = *devHolder;

        HealthSnapshot snap;
        try
        {
            snap = dev.GetHealthSnapshot(true);
        }
        catch (const std::exception &e)
        {
            report(false, std::string("health snapshot (") + e.what() + ")");
            exitCode = 2;
            std::cout << "  (device unreachable, remaining tests skipped)\n";
            continue;
        }

        if (snap.AllFailed())
        {
            const int err = dev.StatusBus().LastError();
            report(false, "health snapshot (all " + std::to_string(kHealthReadsFailed) + " reads failed" + (err != 0 ? ", i2c errno " + std::to_string(err) : std::string()) + ")");
            exitCode = 2;
            std::cout << "  (device unreachable, remaining tests skipped)\n";
            continue;
        }

        const bool readsClean = snap.failedReads == 0 && snap.corruptReads == 0;
        report(readsClean, "i2c read integrity (" + std::to_string(snap.failedReads) + " failed, "
                                   + std::to_string(snap.corruptReads) + " corrupt of "
                                   + std::to_string(snap.totalReads) + " reads)");

        report(ChipIdOk(snap), "chip id (0x16 0x04 0xB0)");
        {
            char idBuf[48];
            std::snprintf(idBuf, sizeof idBuf, "chip id read: 0x%02X 0x%02X 0x%02X", snap.Get(K60(Reg60::ChipIdHigh)), snap.Get(K60(Reg60::ChipIdMid)), snap.Get(K60(Reg60::ChipIdLow)));
            info(idBuf);
        }

        const auto invariantFails = CheckInvariants(snap, _config.lontiumConfig);
        report(invariantFails.empty(), "config invariants");
        for (const auto &line : invariantFails)
            std::cout << "  " << line << "\n";

        const std::string consistencyIssue = SnapshotConsistencyIssue(snap);
        report(consistencyIssue.empty(), "snapshot consistency" + (consistencyIssue.empty() ? std::string() : " (" + consistencyIssue + ")"));

        const bool tmds     = (snap.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;
        const bool hsync    = (snap.Get(K80(Reg80::HsyncDet)) & Bit(HsyncDet::Detected)) != 0;
        const bool rxLock   = (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::RxLock)) != 0;
        const bool lvdsLock = (snap.Get(K80(Reg80::PllLock)) & Bit(PllLock::LvdsLock)) != 0;
        info("input: tmds=" + std::to_string(tmds ? 1 : 0) + " hsync=" + std::to_string(hsync ? 1 : 0) + " rx_lock=" + std::to_string(rxLock ? 1 : 0) + " lvds_lock=" + std::to_string(lvdsLock ? 1 : 0));

        try
        {
            if (!tmds)
            {
                info("live timing: skipped (no input signal)");
            }
            else
            {
                // Same shape as --check: the first read waits (bounded) for
                // a settled clock, two fast verified retries absorb a
                // transient pixel-clock sample. The snapshot and live timing
                // are two independent decodes; a mismatch between them is a
                // WARN, not a hard failure unless no attempt is plausible.
                const TimingSample sample = SampleSettledTiming(dev, snap, 3, LontiumDevice::SettleWaitMs, false);
                if (sample.matched)
                    report(true, "live timing (" + std::to_string(sample.matchedStatus.activePixels) + "x" + std::to_string(sample.matchedStatus.activeLines) + " @ " + std::to_string(sample.matchedStatus.pixelClockKhz) + " kHz)");
                else if (sample.havePlausible)
                    std::cout << "  WARN live timing mismatch (" << sample.plausible.activePixels << "x" << sample.plausible.activeLines
                              << " @ " << sample.plausible.pixelClockKhz << " kHz; snapshot differs)\n";
                else if (sample.sawValid && !sample.sawStable)
                    info("live timing: not available (input clock not stable)");
                else if (sample.sawStable)
                    report(false, "live timing (implausible)");
                else if (sample.lastError.empty())
                    report(false, "live status read (" + std::to_string(sample.lastFailed) + " failed, " + std::to_string(sample.lastCorrupt) + " corrupt)");
                else
                    report(false, std::string("live status read (") + sample.lastError + ")");
            }
        }
        catch (const std::exception &e)
        {
            report(false, std::string("live status read (") + e.what() + ")");
        }

        if (std::vector<uint8_t> shadow; !dev.ReadEdidShadow(shadow, true))
            report(false, "edid shadow (read failed/corrupt)");
        else
            report(CompareEdid(shadow, _config.edidData) == 0, "edid shadow content");

        if (_config.testLevel != "deep")
            continue;

        // The deep sections need an input signal to verify against; without
        // a source they would fail for the lack of one, not for a fault.
        const bool hasSignal = (snap.Get(K80(Reg80::ClkDet)) & Bit(ClkDet::Active)) != 0;

        // The pattern round-trip runs in both directions. With an input
        // present it verifies the source is restored after the pattern; the
        // input video keeps the output while it is present, so the monitor
        // flags may stay 0x00 (not a failure, a warning). With the input
        // cut the pattern is the only possible output, which makes this the
        // only way to verify the output chain (chip -> LVDS -> panel) on
        // its own: there, a missing pattern is a failure.
        std::cout << "[pattern]\n";
        try
        {
            dev.TestPatternEnable(0);
            std::this_thread::sleep_for(std::chrono::seconds(3));
            const uint8_t flags = dev.PatternMonitorFlags();
            std::cout << "  monitor flags = 0x" << std::hex << static_cast<int>(flags) << std::dec << "\n";
            dev.TestPatternDisable();
            std::this_thread::sleep_for(std::chrono::seconds(1));

            const bool patternSeen =
                    (flags & (Bit(PatternMonitorBits::PtnVt) | Bit(PatternMonitorBits::PtnHt) | Bit(PatternMonitorBits::PtnDe) | Bit(PatternMonitorBits::PtnData))) != 0;

            if (hasSignal)
            {
                if (patternSeen)
                    report(true, "pattern: generator ran");
                else
                    std::cout << "  WARN pattern not observed: the input video keeps the output; re-run with the source cut to verify the output chain\n";

                const auto status = dev.GetStatusInfoSettled();
                report(status.readsValid && TimingPlausible(status) && status.tmdsClock && status.hsyncDetected, "pattern: video source restored");
            }
            else
            {
                report(patternSeen, "pattern: generator ran with the input cut (output chain verified)");
            }
        }
        catch (const std::exception &e)
        {
            std::cout << "  (pattern test error: " << e.what() << ")\n";
            try
            {
                dev.TestPatternDisable(); // do not leave the panel on the pattern
            }
            catch (const std::exception &)
            {
            }
            report(false, "pattern: generator test errored");
        }

        std::cout << "[eq]\n";
        try
        {
            if (const int sum = dev.SweepEq(); sum < 0)
                std::cout << "  no index produced an RX lock\n";
            else
                std::cout << "  best index sum = " << sum << "\n";
        }
        catch (const std::exception &e)
        {
            std::cout << "  (EQ sweep error: " << e.what() << ")\n";
        }
        // informational: does not affect the exit code

        std::cout << "[relock]\n";
        if (!hasSignal)
        {
            std::cout << "  (skipped: no input signal)\n";
        }
        else
        {
            bool lockOk = false;
            try
            {
                dev.SoftResetPlls();
                lockOk = dev.LockDetect();
            }
            catch (const std::exception &e)
            {
                std::cout << "  (relock error: " << e.what() << ")\n";
            }
            report(lockOk, "PLL re-lock");
        }
    }
    return exitCode;
}
