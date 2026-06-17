/*********************************************************\\
| GMMK2 OpenRGB Detector                                  |
|                                                           |
| AI-generated with assistance. Provided as-is.             |
\\*********************************************************/

#include "Detector.h"
#include "GMMK2Controller.h"
#include "RGBController_GMMK2.h"
#include <hidapi/hidapi.h>

#define GMMK2_VID 0x320F
#define GMMK2_PID 0x505A

void DetectGMMK2Controllers(hid_device_info* info, const std::string& name)
{
    /* OpenRGB calls this detector for each HID interface of the keyboard.
       Only the RAW HID interface speaks our offset protocol, so we try the
       current path and register a controller if it responds correctly. */
    if(!info || !info->path)
    {
        return;
    }

    hid_device* dev = hid_open_path(info->path);
    if(!dev)
    {
        return;
    }

    GMMK2Controller* controller = new GMMK2Controller(dev);

    uint8_t version = 0;
    if(controller->GetProtocolVersion(version) && version == 0x0E)
    {
        RGBController_GMMK2* rgb_controller = new RGBController_GMMK2(controller);
        ResourceManager::get()->RegisterRGBController(rgb_controller);
        return;
    }

    delete controller;
}

REGISTER_HID_DETECTOR("Glorious GMMK V2 96 ISO", DetectGMMK2Controllers, GMMK2_VID, GMMK2_PID);
