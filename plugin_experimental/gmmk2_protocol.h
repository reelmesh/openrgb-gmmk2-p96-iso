/*********************************************************\\
| GMMK2 OpenRGB Protocol                                  |
|                                                         |
| Raw HID communication using hidapi.                     |
| Uses the offset OpenRGB protocol (+0x20).               |
|                                                         |
| AI-generated with assistance. Provided as-is.           |
\\*********************************************************/

#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct hid_device_;
typedef struct hid_device_ hid_device;

class GMMK2Protocol
{
public:
    static const uint16_t VID = 0x320F;
    static const uint16_t PID = 0x505A;
    static const int PACKET_SIZE = 32;
    static const uint8_t OFFSET = 0x20;

    enum Command
    {
        GET_PROTOCOL_VERSION = OFFSET + 0x01,
        GET_QMK_VERSION      = OFFSET + 0x02,
        GET_DEVICE_INFO      = OFFSET + 0x03,
        GET_MODE_INFO        = OFFSET + 0x04,
        GET_LED_INFO         = OFFSET + 0x05,
        GET_ENABLED_MODES    = OFFSET + 0x06,
        SET_MODE             = OFFSET + 0x07,
        DIRECT_SET_SINGLE    = OFFSET + 0x08,
        DIRECT_SET_LEDS      = OFFSET + 0x09,
    };

    GMMK2Protocol();
    ~GMMK2Protocol();

    bool Open();
    void Close();
    bool IsOpen() const;

    bool GetProtocolVersion(uint8_t& version);
    bool SetMode(uint8_t mode, uint8_t speed, uint8_t h, uint8_t s, uint8_t v);
    bool SetSingleLED(uint8_t index, uint8_t r, uint8_t g, uint8_t b);
    bool SetLEDs(uint8_t start, const std::vector<uint8_t>& rgb_data);

private:
    hid_device* dev;

    bool Send(const uint8_t* data, int len);
    bool Receive(uint8_t* data, int len, int timeout_ms = 500);
    bool GetProtocolVersionInternal(hid_device* device, uint8_t& version);
};
