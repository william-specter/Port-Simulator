#pragma once

#include <QMainWindow>
#include <cassert>
#include <optional>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class ConfigurationManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    // Class invariant
    [[nodiscard]] bool invariant() const
    {
        return ui != nullptr && m_currentTimeout.has_value() && *m_currentTimeout > 0;
    }

public slots:
    void onConfigurationChanged(const QString &key, const QVariant &value);

private slots:
    void showAboutApp();
    void showAboutQt();
    void closeApplication();
    void changeApplicationStyle();
    void toggleDebugMode();

private:
    void connectUiActions();
    void setupConnections();
    void applyRuntimeConfiguration();
    void setDebugMode(bool enabled);
    void updateApiTimeouts();

    // Contract validation methods
    [[nodiscard]] bool isValidTimeout(int timeout) const
    {
        return timeout > 0 && timeout <= 300000;
    }

    [[nodiscard]] bool isUiInitialized() const { return ui != nullptr; }

    Ui::MainWindow *ui;

    // Runtime configuration that can change
    std::optional<QString> m_currentTheme;
    std::optional<int> m_currentTimeout;
};
