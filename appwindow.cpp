#include "appwindow.h"
// ui_appwindow.h is generated with "uic -tr tr2i18n": KLocalizedString first.
#include <KLocalizedString>
#include "ui_appwindow.h"
#include "systeminfo.h"
#include <QProcess>
#include <QFont>
#include <QFrame>
#include <QAbstractItemView>
#include <QTabBar>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QEventLoop>
#include <algorithm>

static QString withoutMnemonic(const QString &text);

namespace {

void waitForSystemSettingsToClose()
{
    // KDE System Settings uses KDBusService::Unique and registers this name.
    // A second invocation forwards its module request to the existing window
    // and exits immediately, so waiting only for QProcess is not sufficient.
    const QString serviceName = QStringLiteral("org.kde.systemsettings");
    const QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface()) {
        return;
    }

    QDBusServiceWatcher watcher(
        serviceName, bus, QDBusServiceWatcher::WatchForUnregistration);
    QEventLoop waitLoop;
    QObject::connect(&watcher, &QDBusServiceWatcher::serviceUnregistered,
                     &waitLoop, &QEventLoop::quit);

    const QDBusReply<bool> registered =
        bus.interface()->isServiceRegistered(serviceName);
    if (registered.isValid() && registered.value()) {
        waitLoop.exec();
    }
}

} // namespace

AppWindow::AppWindow(QWidget *parent) : QMainWindow(parent), ui(new Ui::AppWindow){
    ui->setupUi(this);

    // Follow the active KDE/Qt theme instead of imposing a separate palette.
    ui->sidebar->setIconSize(QSize(22, 22));
    ui->sidebar->setSpacing(2);
    ui->sidebar->setUniformItemSizes(true);
    ui->sidebar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    ui->sidebar->setFrameShape(QFrame::NoFrame);
    ui->sidebar->setSelectionMode(QAbstractItemView::SingleSelection);

    QFont headingFont = ui->heading->font();
    headingFont.setBold(true);
    if (headingFont.pointSize() > 0) {
        headingFont.setPointSize(headingFont.pointSize() + 1);
    }
    ui->heading->setFont(headingFont);

    for (QPushButton* button : ui->tabWidget->findChildren<QPushButton*>()) {
        connect(button, &QPushButton::clicked,this,&AppWindow::hotspotClick,Qt::UniqueConnection);
        button->setFlat(true);
        button->setFocusPolicy(Qt::StrongFocus);
        button->setToolTip(withoutMnemonic(button->text()));
        button->setStyleSheet(
            "QPushButton { border: 1px solid transparent; border-radius: 7px; "
            "color: transparent; background: transparent; padding: 0; }"
            "QPushButton:hover, QPushButton:focus { "
            "border: 2px solid palette(highlight); background: transparent; }"
            "QPushButton:pressed { background: palette(alternate-base); }"
        );
        button->setIconSize(QSize(0, 0));
        // Keep all transparent hotspots above the device illustration.
        button->raise();
    }

    // Monitor controls are ordered by everyday use. Hardware-specific pages are
    // included only when udev detects the device and the matching KCM is installed.
    const bool hasGraphicsTablet = SystemInfo::hasInputDeviceType(
        SystemInfo::InputDeviceType::GraphicsTablet);
    const bool hasTouchscreen = SystemInfo::hasInputDeviceType(
        SystemInfo::InputDeviceType::Touchscreen);
    const QString sessionType = SystemInfo::graphicsSessionType();

    QStringList installedInputKcms;
    if (hasGraphicsTablet || hasTouchscreen) {
        installedInputKcms = SystemInfo::availableKcms();
    }
    const bool hasXsetwacom = hasGraphicsTablet
        && sessionType == QStringLiteral("x11")
        && SystemInfo::hasXsetwacomDevice();
    const QStringList monitorModules = SystemInfo::monitorKcms(
        sessionType, hasGraphicsTablet, hasTouchscreen, installedInputKcms, hasXsetwacom);

    // Both the desktop and notebook maps contain a Monitor hotspot.
    for (QPushButton *button : ui->tabWidget->findChildren<QPushButton *>()) {
        const QStringList modules = button->property("kcms").toStringList();
        if (modules.contains(QStringLiteral("kcm_kscreen"))) {
            button->setProperty("kcms", monitorModules);
        }
    }

    // The device view is selected from SMBIOS chassis information, with a
    // battery-presence fallback on hardware whose firmware omits that field.
    if (auto *tabBar = ui->tabWidget->findChild<QTabBar *>()) {
        tabBar->hide();
    }
    const int deviceIndex = SystemInfo::detectDeviceType() == SystemInfo::DeviceType::Laptop ? 1 : 0;
    if (ui->tabWidget->currentIndex() == deviceIndex) {
        // setCurrentIndex() emits currentChanged only when the index changes.
        // Initialize the default desktop page explicitly in that case.
        on_tabWidget_currentChanged(deviceIndex);
    } else {
        // The connected currentChanged slot initializes the newly selected page.
        ui->tabWidget->setCurrentIndex(deviceIndex);
    }
}

// Button labels carry Qt mnemonics: "&&" is a literal ampersand and a single
// "&" marks the shortcut letter. List items and window captions show text
// verbatim, so they need the plain form ("Date && Time" -> "Date & Time").
static QString withoutMnemonic(const QString &text) {
    QString plain;
    plain.reserve(text.size());
    for (qsizetype i = 0; i < text.size(); ++i) {
        if (text.at(i) == QLatin1Char('&')) {
            if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('&')) {
                plain += QLatin1Char('&');
                ++i;
            }
            continue;
        }
        plain += text.at(i);
    }
    return plain;
}

AppWindow::~AppWindow(){
    delete ui;
}

void AppWindow::callKCMs(QString title, QString iconName, QStringList kcms) {
    kcms.prepend(title);
    kcms.prepend("--caption");

    kcms.prepend(iconName);
    kcms.prepend("--icon");

    QProcess p;
    p.waitForFinished(-1);

    this->hide();

    p.execute(
        kcms.last() == "guvcview" ? "guvcview" :"kcmshell6",
        kcms.last() == "guvcview" ? QStringList() : kcms
    );

    this->show();
    ui->sidebar->clearSelection();
    ui->sidebar->clearFocus();
}

void AppWindow::hotspotClick() {
    QPushButton *sender = qobject_cast<QPushButton*>(QObject::sender());
    const QStringList kcms = sender->property("kcms").toStringList();

    // The monitor illustration opens the full System Settings display page.
    // The sidebar continues to use callKCMs() and its grouped Monitor modules.
    if (kcms.contains(QStringLiteral("kcm_kscreen"))) {
        openSystemSettings({QStringLiteral("kcm_kscreen")});
        return;
    }

    callKCMs(withoutMnemonic(sender->text()), sender->icon().name(), kcms);
}

void AppWindow::on_sidebar_itemActivated(QListWidgetItem *item) {
    callKCMs(item->text(),item->icon().name(),item->data(KCMS).toStringList());
}

void AppWindow::on_tabWidget_currentChanged(int index) {
    QWidget *tab = index == 0 ? ui->tabDesktop : ui->tabNotebook;

    ui->sidebar->clear();
    const auto buttons = tab->findChildren<QPushButton*>();
    for (QPushButton* button : buttons) {
        QListWidgetItem *item = new QListWidgetItem(button->icon(), withoutMnemonic(button->text()));
        item->setSizeHint(QSize(0, 40));
        const QStringList kcms = button->property("kcms").toStringList();
        item->setData(KCMS, kcms);
        item->setToolTip(withoutMnemonic(button->text()));
        ui->sidebar->addItem(item);

    }

    // Start with an alphabetical order, then stably promote the six most
    // commonly needed setup categories. Use KCM IDs, never translated labels.
    ui->sidebar->sortItems();

    const auto priority = [this](const QListWidgetItem *item) {
        const QStringList kcms = item->data(KCMS).toStringList();
        if (kcms.contains(QStringLiteral("kcm_kscreen"))) {
            return 0; // Display / monitor
        }
        if (kcms.contains(QStringLiteral("kcm_pulseaudio"))) {
            return 1; // Microphone / speakers
        }
        if (kcms.contains(QStringLiteral("kcm_networkmanagement"))) {
            return 2; // Network / Wi-Fi / Internet
        }
        if (kcms.contains(QStringLiteral("kcm_keyboard"))) {
            return 3; // Keyboard
        }
        if (kcms.contains(QStringLiteral("kcm_printer_manager"))) {
            return 4; // Printers
        }
        if (kcms.contains(QStringLiteral("kcm_bluetooth"))) {
            return 5; // Bluetooth
        }
        return 6; // Other settings retain their alphabetical order.
    };

    QList<QListWidgetItem *> orderedItems;
    orderedItems.reserve(ui->sidebar->count());
    while (ui->sidebar->count() > 0) {
        orderedItems.append(ui->sidebar->takeItem(0));
    }
    std::stable_sort(orderedItems.begin(), orderedItems.end(),
                     [&priority](const QListWidgetItem *left, const QListWidgetItem *right) {
        return priority(left) < priority(right);
    });
    for (QListWidgetItem *item : orderedItems) {
        ui->sidebar->addItem(item);
    }

    ui->heading->setText(ui->tabWidget->tabText(index));
    ui->sidebar->setMinimumHeight(0);
}


int AppWindow::executeSystemSettings(const QStringList &arguments) {
    return QProcess::execute(QStringLiteral("systemsettings"), arguments);
}

void AppWindow::openSystemSettings(const QStringList &arguments) {
    this->hide();

    const int exitCode = executeSystemSettings(arguments);
    if (exitCode >= 0) {
        waitForSystemSettingsToClose();
    }

    this->show();
    ui->sidebar->clearSelection();
    ui->sidebar->clearFocus();
}

void AppWindow::on_callSystemSettings_clicked() {
    openSystemSettings({});
}
