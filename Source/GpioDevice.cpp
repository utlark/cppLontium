#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

#include "GpioDevice.h"

GpioDevice::GpioDevice (std::string pin, const Direction direction, const Value value) : _pin(std::move(pin))
{
    const std::string dir = "/sys/class/gpio/gpio" + _pin;
    const bool        exists = std::filesystem::exists(dir);

    try
    {
        if (!exists)
            Export();

        if (direction == Direction::OUT)
        {
            const std::string want = value == Value::HIGH ? "1" : "0";
            if (exists && ReadFile(dir + "/direction") == "out")
            {
                if (ReadFile(dir + "/value") != want)
                    SetValue(value);
            }
            else
            {
                // Writing "high"/"low" to direction sets the output level in
                // the same step. Writing "out" first would drive the pin low
                // until SetValue(), glitching the chip reset line.
                try
                {
                    WriteFile(dir + "/direction", value == Value::HIGH ? "high" : "low");
                    std::this_thread::sleep_for(std::chrono::milliseconds(SettleMs));
                }
                catch (...)
                {
                    // Older kernels may reject the atomic form: fall back.
                    SetDirection(direction);
                    SetValue(value);
                }
            }
        }
        else if (!exists || ReadFile(dir + "/direction") != "in")
        {
            SetDirection(direction);
        }
    }
    catch (...)
    {
        try
        {
            if (direction == Direction::OUT)
                SetValue(Value::HIGH);
        }
        catch (...)
        { }
        throw;
    }
}

void GpioDevice::SetValue (const Value value) const
{
    WriteFile("/sys/class/gpio/gpio" + _pin + "/value", value == Value::LOW ? "0" : "1");
    std::this_thread::sleep_for(std::chrono::milliseconds(SettleMs));
}

void GpioDevice::PulseLow (const std::chrono::milliseconds low) const
{
    WriteFile("/sys/class/gpio/gpio" + _pin + "/value", "0");
    std::this_thread::sleep_for(low);
    WriteFile("/sys/class/gpio/gpio" + _pin + "/value", "1");
    std::this_thread::sleep_for(std::chrono::milliseconds(SettleMs));
}

void GpioDevice::WriteFile (const std::string &path, const std::string &data)
{
    std::ofstream file(path);
    if (!file)
        throw std::runtime_error("Failed to open: " + path);

    file << data;
    if (!file)
        throw std::runtime_error("Failed to write: " + path);
}

std::string GpioDevice::ReadFile (const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        return {};

    std::string data;
    std::getline(file, data);
    while (!data.empty() && (data.back() == '\r' || data.back() == ' ' || data.back() == '\t'))
        data.pop_back();
    return data;
}

void GpioDevice::Export () const
{
    WriteFile("/sys/class/gpio/export", _pin);
    std::this_thread::sleep_for(std::chrono::milliseconds(SettleMs));
}

void GpioDevice::SetDirection (const Direction direction) const
{
    WriteFile("/sys/class/gpio/gpio" + _pin + "/direction", direction == Direction::IN ? "in" : "out");
    std::this_thread::sleep_for(std::chrono::milliseconds(SettleMs));
}
