/*********************************************************\\
| GMMK2 OpenRGB Controller                                |
|                                                         |
| AI-generated with assistance. Provided as-is.           |
\\*********************************************************/

#pragma once

#include "RGBController/RGBController.h"
#include "gmmk2_protocol.h"

class GMMK2Controller : public RGBController
{
public:
    GMMK2Controller(GMMK2Protocol* protocol_ptr);
    ~GMMK2Controller();

    void SetupZones() override;

    void ResizeZone(int zone, int new_size) override;

    void DeviceUpdateLEDs() override;
    void UpdateZoneLEDs(int zone) override;
    void UpdateSingleLED(int led) override;

    void DeviceUpdateMode() override;
    void DeviceSaveMode() override;

    void SetCustomMode() override;

private:
    GMMK2Protocol* protocol;

    void SetupModes();
    void SendLEDRange(int start, int count);
};
