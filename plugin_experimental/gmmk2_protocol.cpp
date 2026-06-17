/*********************************************************\\
| GMMK2 OpenRGB Protocol                                  |
|                                                         |
| AI-generated with assistance. Provided as-is.           |
\\*********************************************************/

#include "gmmk2_protocol.h"
#include <hidapi/hidapi.h>
#include <cstring>

GMMK2Protocol::GMMK2Protocol()
    : dev(nullptr)
{
}

GMMK2Protocol::~GMMK2Protocol()
{
    Close();
}

bool GMMK2Protocol::Open()
{
    if(dev)
    {
        return true;
    }

    /* The keyboard exposes multiple HID interfaces. Try each one until we
       find the RAW HID interface that speaks our offset protocol. */
    struct hid_device_info* info = hid_enumerate(VID, PID);
    if(!info)
    {
        return false;
    }

    for(struct hid_device_info* cur = info; cur; cur = cur->next)
    {
        if(!cur->path)
        {
            continue;
        }

        hid_device* candidate = hid_open_path(cur->path);
        if(!candidate)
        {
            continue;
        }

        hid_set_nonblocking(candidate, 0);

        uint8_t version = 0;
        if(GetProtocolVersionInternal(candidate, version) && version == 0x0E)
        {
            dev = candidate;
            break;
        }

        hid_close(candidate);
    }

    hid_free_enumeration(info);

    if(!dev)
    {
        return false;
    }

    return true;
}

bool GMMK2Protocol::GetProtocolVersionInternal(hid_device* device, uint8_t& version)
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

void GMMK2Protocol::Close()
{
    if(dev)
    {
        hid_close(dev);
        dev = nullptr;
    }
}

bool GMMK2Protocol::IsOpen() const
{
    return dev != nullptr;
}

bool GMMK2Protocol::Send(const uint8_t* data, int len)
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

bool GMMK2Protocol::Receive(uint8_t* data, int len, int timeout_ms)
{
    if(!dev)
    {
        return false;
    }

    int res = hid_read_timeout(dev, data, len, timeout_ms);
    return res == len;
}

bool GMMK2Protocol::GetProtocolVersion(uint8_t& version)
{
    uint8_t req[PACKET_SIZE] = {0};
    req[0] = GET_PROTOCOL_VERSION;

    if(!Send(req, PACKET_SIZE))
    {
        return false;
    }

    uint8_t resp[PACKET_SIZE] = {0};
    if(!Receive(resp, PACKET_SIZE))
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

bool GMMK2Protocol::SetMode(uint8_t mode, uint8_t speed, uint8_t h, uint8_t s, uint8_t v)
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

bool GMMK2Protocol::SetSingleLED(uint8_t index, uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t req[PACKET_SIZE] = {0};
    req[0] = DIRECT_SET_SINGLE;
    req[1] = index;
    req[2] = r;
    req[3] = g;
    req[4] = b;
    return Send(req, PACKET_SIZE);
}

bool GMMK2Protocol::SetLEDs(uint8_t start, const std::vector<uint8_t>& rgb_data)
{
    /* Max 9 LEDs per packet: 1 command + 1 start + 1 count + 9*3 rgb */
    const size_t max_per_packet = 9;
    size_t sent = 0;

    while(sent < rgb_data.size() / 3)
    {
        size_t count = std::min(max_per_packet, (rgb_data.size() / 3) - sent);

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
