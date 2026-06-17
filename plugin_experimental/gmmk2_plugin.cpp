/*********************************************************\\
| GMMK2 OpenRGB Plugin                                    |
|                                                         |
| AI-generated with assistance. Provided as-is.           |
\\*********************************************************/

#include "gmmk2_plugin.h"

GMMK2Plugin::GMMK2Plugin()
    : resource_manager(nullptr)
    , controller(nullptr)
{
}

GMMK2Plugin::~GMMK2Plugin()
{
    Unload();
}

OpenRGBPluginInfo GMMK2Plugin::GetPluginInfo()
{
    OpenRGBPluginInfo info;
    info.Name        = "GMMK2 P96 ISO OpenRGB Plugin";
    info.Description = "AI-generated plugin for Glorious GMMK2 P96 ISO with Vial firmware. Uses the offset OpenRGB protocol.";
    info.Version     = "0.1.0";
    info.Commit      = "";
    info.URL         = "https://github.com/reelmesh/openrgb-gmmk2-p96-iso";
    info.Location    = OPENRGB_PLUGIN_LOCATION_SETTINGS;
    info.Label       = "GMMK2";
    return info;
}

unsigned int GMMK2Plugin::GetPluginAPIVersion()
{
    return OPENRGB_PLUGIN_API_VERSION;
}

void GMMK2Plugin::Load(ResourceManagerInterface* resource_manager_ptr)
{
    resource_manager = resource_manager_ptr;

    protocol = std::make_unique<GMMK2Protocol>();

    if(!protocol->Open())
    {
        /* Device not present — plugin stays loaded but does nothing. */
        protocol.reset();
        return;
    }

    uint8_t version = 0;
    if(!protocol->GetProtocolVersion(version) || version != 0x0E)
    {
        protocol->Close();
        protocol.reset();
        return;
    }

    controller = new GMMK2Controller(protocol.get());

    if(resource_manager)
    {
        resource_manager->RegisterRGBController(controller);
        resource_manager->UpdateDeviceList();
    }
}

QWidget* GMMK2Plugin::GetWidget()
{
    return nullptr;
}

QMenu* GMMK2Plugin::GetTrayMenu()
{
    return nullptr;
}

void GMMK2Plugin::Unload()
{
    if(resource_manager && controller)
    {
        resource_manager->UnregisterRGBController(controller);
        resource_manager->UpdateDeviceList();
    }

    delete controller;
    controller = nullptr;

    if(protocol)
    {
        protocol->Close();
        protocol.reset();
    }

    resource_manager = nullptr;
}
