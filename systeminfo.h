#ifndef SYSTEMINFO_H
#define SYSTEMINFO_H

#include <QString>
#include <QStringList>

namespace SystemInfo {

enum class DeviceType {
    Desktop,
    Laptop
};

enum class InputDeviceType {
    GraphicsTablet,
    Touchscreen
};

bool isLaptopChassisType(int chassisType);
DeviceType detectDeviceType();

bool hasInputDeviceType(
    InputDeviceType type,
    const QString &sysfsInputDirectory = QStringLiteral("/sys/class/input"),
    const QString &udevDataDirectory = QStringLiteral("/run/udev/data"));

QString graphicsSessionType();
QStringList availableKcms();
bool hasXsetwacomDevice();
QStringList monitorKcms(
    const QString &sessionType,
    bool hasGraphicsTablet,
    bool hasTouchscreen,
    const QStringList &installedKcms,
    bool hasXsetwacom);

} // namespace SystemInfo

#endif // SYSTEMINFO_H
