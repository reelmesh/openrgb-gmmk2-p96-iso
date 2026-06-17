/*********************************************************\\
| GMMK2 OpenRGB Plugin                                    |
|                                                         |
| AI-generated with assistance. Provided as-is.           |
\\*********************************************************/

#pragma once

#include "OpenRGBPluginInterface.h"
#include "gmmk2_protocol.h"
#include "gmmk2_controller.h"
#include <memory>

class GMMK2Plugin : public QObject, public OpenRGBPluginInterface
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID)
    Q_INTERFACES(OpenRGBPluginInterface)

public:
    GMMK2Plugin();
    ~GMMK2Plugin();

    OpenRGBPluginInfo   GetPluginInfo() override;
    unsigned int        GetPluginAPIVersion() override;

    void                Load(ResourceManagerInterface* resource_manager_ptr) override;
    QWidget*            GetWidget() override;
    QMenu*              GetTrayMenu() override;
    void                Unload() override;

private:
    ResourceManagerInterface* resource_manager;
    std::unique_ptr<GMMK2Protocol> protocol;
    GMMK2Controller* controller;
};
