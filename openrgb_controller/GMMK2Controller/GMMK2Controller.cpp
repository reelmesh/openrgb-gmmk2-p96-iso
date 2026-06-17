/*********************************************************\\
| GMMK2 OpenRGB Hardware Controller                         |
|                                                           |
| AI-generated with assistance. Provided as-is.             |
\\*********************************************************/

#include "GMMK2Controller.h"
#include <hidapi/hidapi.h>
#include <cstring>

GMMK2Controller::GMMK2Controller(hid_device* dev_handle)
    : dev(dev_handle)
{
}

GMMK2Controller::~GMMK2Controller()
{
    if(dev)
    {
        hid_close(dev);
        dev = nullptr;
    }
}

bool GMMK2Controller::Send(const uint8_t* data, int len)
{
    if(!dev || len > PACKET_SIZE)
    {
        return false;
    }

    uint8_t buf[PACKET_SIZE + 1];
    buf[0] = 0x00; /* report ID */
    std::memcpy(buf + 1, data, len);
    std::memset(buf + 1 + len, 0, PACKET_SIZE - len);

    int res = hid_write(dev, buf, PACKET_SIZE + 1);
    return res == PACKET_SIZE + 1;
}

bool GMMK2Controller::GetProtocolVersionInternal(hid_device* device, uint8_t& version)
{
    uint8_t req[PACKET_SIZE] = {0};
    req[0] = GET_PROTOCOL_VERSION;

    uint8_t buf[PACKET_SIZE + 1];
    buf[0] = 0x00;
    std::memcpy(buf + 1, req, PACKET_SIZE);

    if(hid_write(device, buf, PACKET_SIZE + 1) != PACKET_SIZE + 1)
    {
        return false;
    }

    uint8_t resp[PACKET_SIZE] = {0};
    int res = hid_read_timeout(device, resp, PACKET_SIZE, 500);
    if(res != PACKET_SIZE)
    {
        return false;
    }

    if(resp[0] != GET_PROTOCOL_VERSION)
    {
        return false;
    }

    version = resp[1];
    return true;
}

bool GMMK2Controller::GetProtocolVersion(uint8_t& version)
{
    if(!dev)
    {
        return false;
    }
    return GetProtocolVersionInternal(dev, version);
}

bool GMMK2Controller::SetMode(uint8_t mode, uint8_t speed, uint8_t h, uint8_t s, uint8_t v)
{
    uint8_t req[PACKET_SIZE] = {0};
    req[0] = SET_MODE;
    req[1] = mode;
    req[2] = speed;
    req[3] = h;
    req[4] = s;
    req[5] = v;
    return Send(req, PACKET_SIZE);
}

bool GMMK2Controller::SetSingleLED(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t req[PACKET_SIZE] = {0};
    req[0] = DIRECT_SET_SINGLE;
    req[1] = index;
    req[2] = r;
    req[3] = g;
    req[4] = b;
    return Send(req, PACKET_SIZE);
}

bool GMMK2Controller::SetLEDs(uint8_t start, const std::vector<uint8_t>& rgb_data)
{
    /* Max 9 LEDs per packet: 1 command + 1 start + 1 count + 9*3 rgb */
    const size_t max_per_packet = 9;
    size_t sent = 0;
    size_t total = rgb_data.size() / 3;

    while(sent < total)
    {
        size_t count = std::min(max_per_packet, total - sent);

        uint8_t req[PACKET_SIZE] = {0};
        req[0] = DIRECT_SET_LEDS;
        req[1] = start + sent;
        req[2] = static_cast<uint8_t>(count);

        for(size_t i = 0; i < count; ++i)
        {
            req[3 + i * 3 + 0] = rgb_data[(sent + i) * 3 + 0];
            req[3 + i * 3 + 1] = rgb_data[(sent + i) * 3 + 1];
            req[3 + i * 3 + 2] = rgb_data[(sent + i) * 3 + 2];
        }

        if(!Send(req, PACKET_SIZE))
        {
            return false;
        }

        sent += count;
    }

    return true;
}
