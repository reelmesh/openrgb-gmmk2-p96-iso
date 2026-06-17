# GMMK2 P96 ISO OpenRGB Plugin
# AI-generated with assistance. Provided as-is.

TEMPLATE = lib
CONFIG += plugin c++17

TARGET = gmmk2_openrgb_plugin

# Adjust this path to point to your OpenRGB source checkout.
OPENRGB_DIR = $$PWD/../../OpenRGB

INCLUDEPATH += \
    $$OPENRGB_DIR \
    $$OPENRGB_DIR/RGBController \
    $$OPENRGB_DIR/hidapi_wrapper \
    $$OPENRGB_DIR/i2c_smbus \
    $$OPENRGB_DIR/i2c_tools \
    $$OPENRGB_DIR/interop \
    $$OPENRGB_DIR/net_port \
    $$OPENRGB_DIR/pci_ids \
    $$OPENRGB_DIR/scsiapi \
    $$OPENRGB_DIR/serial_port \
    $$OPENRGB_DIR/super_io \
    $$OPENRGB_DIR/AutoStart \
    $$OPENRGB_DIR/KeyboardLayoutManager \
    $$OPENRGB_DIR/qt \
    $$OPENRGB_DIR/SPDAccessor \
    $$OPENRGB_DIR/SuspendResume \
    /usr/include/hidapi

HEADERS += \
    gmmk2_plugin.h \
    gmmk2_protocol.h \
    gmmk2_controller.h

SOURCES += \
    gmmk2_plugin.cpp \
    gmmk2_protocol.cpp \
    gmmk2_controller.cpp

# Link hidapi. On some distros the pkg-config name is hidapi-hidraw or hidapi-libusb.
CONFIG += link_pkgconfig
PKGCONFIG += hidapi-hidraw

# Qt modules
QT += core widgets gui

# Install target (optional): copy the plugin to the OpenRGB user plugin directory.
# Adjust the path if your OpenRGB config directory is elsewhere.
# target.path = /home/$$USER/.config/OpenRGB/plugins
# INSTALLS += target
