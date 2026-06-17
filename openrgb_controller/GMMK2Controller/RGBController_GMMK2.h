/*********************************************************\\
| GMMK2 OpenRGB RGBController                             |
|                                                           |
| AI-generated with assistance. Provided as-is.             |
\\*********************************************************/

#pragma once

#include "RGBController.h"
#include "GMMK2Controller.h"

class RGBController_GMMK2 : public RGBController
{
public:
    RGBController_GMMK2(GMMK2Controller* controller_ptr);
    ~RGBController_GMMK2();

    void SetupZones() override;

    void ResizeZone(int zone, int new_size) override;

    void DeviceUpdateLEDs() override;
    void UpdateZoneLEDs(int zone) override;
    void UpdateSingleLED(int led) override;

    void DeviceUpdateMode() override;
    void DeviceSaveMode() override;

    void SetCustomMode() override;

private:
    GMMK2Controller* controller;

    void SetupModes();
    void SendLEDRange(int start, int count);
};
