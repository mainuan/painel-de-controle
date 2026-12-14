#ifndef APPWINDOW_H
#define APPWINDOW_H

#include <QMainWindow>
#include <QListWidgetItem>
#include <QPushButton>

QT_BEGIN_NAMESPACE
namespace Ui {
    class AppWindow;
}
QT_END_NAMESPACE

class AppWindow : public QMainWindow {
    Q_OBJECT

public:
    AppWindow(QWidget *parent = nullptr);
    ~AppWindow();

private slots:
    void hotspotClick();
    void on_sidebar_itemActivated(QListWidgetItem *item);

    void on_tabWidget_currentChanged(int index);

    void on_callSystemSettings_clicked();

private:
    Ui::AppWindow *ui;
    // Virtual launch hooks let interaction tests verify routing without
    // launching external configuration processes.
    virtual void callKCMs(QString title, QString iconName, QStringList kcms);
    virtual int executeSystemSettings(const QStringList &arguments);

    void openSystemSettings(const QStringList &arguments);

    const int KCMS  = 42;
};
#endif // APPWINDOW_H
