#include "systeminfo.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QStringList>
#include <QTextStream>

namespace SystemInfo {
namespace {

QString readFirstLine(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }

    QTextStream stream(&file);
    return stream.readLine().trimmed();
}

bool hasBattery()
{
    const QDir powerSupplyDirectory(QStringLiteral("/sys/class/power_supply"));
    const QStringList supplies = powerSupplyDirectory.entryList(
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);

    for (const QString &supply : supplies) {
        const QString type = readFirstLine(
            powerSupplyDirectory.filePath(supply) + QStringLiteral("/type"));
        if (type.compare(QStringLiteral("Battery"), Qt::CaseInsensitive) == 0) {
            return true;
        }
    }

    return false;
}

QString inputProperty(InputDeviceType type)
{
    switch (type) {
    case InputDeviceType::GraphicsTablet:
        return QStringLiteral("ID_INPUT_TABLET");
    case InputDeviceType::Touchscreen:
        return QStringLiteral("ID_INPUT_TOUCHSCREEN");
    }

    return {};
}

} // namespace

bool isLaptopChassisType(int chassisType)
{
    // SMBIOS chassis types: portable, laptop, notebook, handheld,
    // sub-notebook, tablet, convertible and detachable.
    switch (chassisType) {
    case 8:
    case 9:
    case 10:
    case 11:
    case 14:
    case 30:
    case 31:
    case 32:
        return true;
    default:
        return false;
    }
}

DeviceType detectDeviceType()
{
    bool ok = false;
    const int chassisType = readFirstLine(
        QStringLiteral("/sys/class/dmi/id/chassis_type")).toInt(&ok);

    // SMBIOS values 3–36 identify a chassis class. Values 0–2 mean that
    // firmware did not provide a usable classification.
    if (ok && chassisType >= 3 && chassisType <= 36) {
        return isLaptopChassisType(chassisType) ? DeviceType::Laptop : DeviceType::Desktop;
    }

    // Some virtual machines and ARM devices do not expose chassis_type.
    return hasBattery() ? DeviceType::Laptop : DeviceType::Desktop;
}

bool hasInputDeviceType(InputDeviceType type,
                        const QString &sysfsInputDirectory,
                        const QString &udevDataDirectory)
{
    const QString property = inputProperty(type);
    if (property.isEmpty()) {
        return false;
    }

    const QDir inputDirectory(sysfsInputDirectory);
    const QStringList eventDevices = inputDirectory.entryList(
        QStringList{QStringLiteral("event*")},
        QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    const QRegularExpression deviceNumberPattern(QStringLiteral(R"(^\d+:\d+$)"));
    const QDir udevDirectory(udevDataDirectory);
    const QString expectedProperty = QStringLiteral("E:%1=1").arg(property);

    // systemd-udev's input_id builtin classifies event nodes with
    // ID_INPUT_TABLET and ID_INPUT_TOUCHSCREEN. Resolve each event node's
    // major:minor number to its udev database record instead of guessing
    // from device names or USB vendor strings.
    for (const QString &eventDevice : eventDevices) {
        const QString deviceNumber = readFirstLine(
            inputDirectory.filePath(eventDevice + QStringLiteral("/dev")));
        if (!deviceNumberPattern.match(deviceNumber).hasMatch()) {
            continue;
        }

        QFile record(udevDirectory.filePath(QStringLiteral("c") + deviceNumber));
        if (!record.open(QIODevice::ReadOnly | QIODevice::Text)) {
            continue;
        }

        QTextStream stream(&record);
        while (!stream.atEnd()) {
            if (stream.readLine().trimmed() == expectedProperty) {
                return true;
            }
        }
    }

    return false;
}

QString graphicsSessionType()
{
    const QString session = qEnvironmentVariable("XDG_SESSION_TYPE").trimmed().toLower();
    if (session == QStringLiteral("wayland") || session == QStringLiteral("x11")) {
        return session;
    }

    // Some launchers omit XDG_SESSION_TYPE; these display-server variables
    // provide a safe fallback. If neither is set, do not guess a tablet KCM.
    if (!qEnvironmentVariable("WAYLAND_DISPLAY").trimmed().isEmpty()) {
        return QStringLiteral("wayland");
    }
    if (!qEnvironmentVariable("DISPLAY").trimmed().isEmpty()) {
        return QStringLiteral("x11");
    }

    return QStringLiteral("unknown");
}

QStringList availableKcms()
{
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("kcmshell6"));
    if (executable.isEmpty()) {
        return {};
    }

    QProcess process;
    process.start(executable, {QStringLiteral("--list")});
    if (!process.waitForStarted(2000) || !process.waitForFinished(5000)) {
        process.kill();
        process.waitForFinished();
        return {};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        return {};
    }

    const QString output = QString::fromLocal8Bit(
        process.readAllStandardOutput() + process.readAllStandardError());
    const QRegularExpression modulePattern(
        QStringLiteral(R"(^\s*(kcm_[A-Za-z0-9_]+)\b)"),
        QRegularExpression::MultilineOption);

    QStringList modules;
    auto match = modulePattern.globalMatch(output);
    while (match.hasNext()) {
        const QString module = match.next().captured(1);
        if (!modules.contains(module)) {
            modules.append(module);
        }
    }
    return modules;
}

bool hasXsetwacomDevice()
{
    const QString executable = QStandardPaths::findExecutable(QStringLiteral("xsetwacom"));
    if (executable.isEmpty()) {
        return false;
    }

    QProcess process;
    process.start(executable, {QStringLiteral("list"), QStringLiteral("devices")});
    if (!process.waitForStarted(2000) || !process.waitForFinished(3000)) {
        process.kill();
        process.waitForFinished();
        return false;
    }

    return process.exitStatus() == QProcess::NormalExit
        && process.exitCode() == 0
        && !process.readAllStandardOutput().trimmed().isEmpty();
}

QStringList monitorKcms(const QString &sessionType,
                        bool hasGraphicsTablet,
                        bool hasTouchscreen,
                        const QStringList &installedKcms,
                        bool hasXsetwacom)
{
    // The three everyday monitor controls must always appear first.
    QStringList modules{
        QStringLiteral("kcm_kscreen"),    // Resolution, refresh rate and scale
        QStringLiteral("kcm_nightlight"), // Night Light
        QStringLiteral("kcm_kgamma")      // Gamma
    };

    if (hasTouchscreen && installedKcms.contains(QStringLiteral("kcm_touchscreen"))) {
        modules.append(QStringLiteral("kcm_touchscreen"));
    }

    if (!hasGraphicsTablet) {
        return modules;
    }

    if (sessionType == QStringLiteral("wayland")
        && installedKcms.contains(QStringLiteral("kcm_tablet"))) {
        modules.append(QStringLiteral("kcm_tablet"));
    } else if (sessionType == QStringLiteral("x11")
               && hasXsetwacom
               && installedKcms.contains(QStringLiteral("kcm_wacomtablet"))) {
        modules.append(QStringLiteral("kcm_wacomtablet"));
    }

    return modules;
}

} // namespace SystemInfo
