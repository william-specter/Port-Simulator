#include "mainwindow.hpp"
#include <QAction>
#include <QDebug>
#include <QInputDialog>
#include <QMenu>
#include <QMessageBox>
#include <QStyleFactory>
#include "buildconfig.hpp"
#include "configurationmanager.hpp"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    assert(ui != nullptr && "UI initialization failed");

    ui->setupUi(this);

    connectUiActions();

    setupConnections();
    applyRuntimeConfiguration();

    assert(invariant() && "MainWindow invariant violated after construction");
}

MainWindow::~MainWindow()
{
    assert(ui != nullptr && "UI destroyed prematurely");
    delete ui;
}

void MainWindow::connectUiActions()
{
    connect(ui->closeApplication, &QAction::triggered, this, &MainWindow::closeApplication);
    connect(ui->showAboutApp, &QAction::triggered, this, &MainWindow::showAboutApp);
    connect(ui->showAboutQt, &QAction::triggered, this, &MainWindow::showAboutQt);
    connect(ui->toggleDebugMode, &QAction::triggered, this, &MainWindow::toggleDebugMode);
    connect(ui->changeApplicationStyle,
            &QAction::triggered,
            this,
            &MainWindow::changeApplicationStyle);
}

void MainWindow::setupConnections()
{
    auto &config = ConfigurationManager::instance();

    // Connect persistent and runtime configuration changes
    connect(&config,
            &ConfigurationManager::persistentConfigChanged,
            this,
            &MainWindow::onConfigurationChanged);
    connect(&config,
            &ConfigurationManager::runtimeConfigChanged,
            this,
            &MainWindow::onConfigurationChanged);
}

void MainWindow::onConfigurationChanged(const QString &key, const QVariant &value)
{
    assert(isUiInitialized() && "UI not initialized when handling configuration change");

    qDebug() << "Configuration changed:" << key << "=" << value;

    if (key == "APP_STYLE") {
        QApplication::setStyle(value.toString());
    } else if (key == "DEBUG_MODE") {
        setDebugMode(value.toBool());
    } else if (key == "API_TIMEOUT") {
        int timeout = value.toInt();
        // Contract: Validate timeout range
        if (isValidTimeout(timeout)) {
            m_currentTimeout = timeout;
            updateApiTimeouts();
        } else {
            qWarning() << "Invalid timeout received:" << timeout;
        }
    }

    assert(invariant() && "MainWindow invariant violated after configuration change");
}

void MainWindow::showAboutApp()
{
    QMessageBox::about(this,
                       "App Information",
                       QString(
                           "%1 v%2\n\nPort simulation system created by github.com/william-specter")
                           .arg(BuildConfig::APP_NAME)
                           .arg(BuildConfig::APP_VERSION));
}

void MainWindow::showAboutQt()
{
    QMessageBox::aboutQt(this, "Qt Information");
}

void MainWindow::closeApplication()
{
    close();
}

void MainWindow::changeApplicationStyle()
{
    assert(isUiInitialized() && "UI not initialized for style change");

    // Display dialog to change the style
    QStringList availableStyles = QStyleFactory::keys();
    qDebug() << "Available styles:" << availableStyles;
    QString currentStyle = ConfigurationManager::instance().appStyle();

    bool ok;
    QString newStyle = QInputDialog::getItem(this,
                                             "Change app style",
                                             "Select a style:",
                                             availableStyles,
                                             availableStyles.indexOf(currentStyle),
                                             false,
                                             &ok);
    if (ok && !newStyle.isEmpty()) {
        ConfigurationManager::instance().setAppStyle(newStyle);
    }

    assert(invariant() && "MainWindow invariant violated after style change");
}

void MainWindow::toggleDebugMode()
{
    bool currentMode = ConfigurationManager::instance().debugMode();
    bool newMode = !currentMode;

    ConfigurationManager::instance().setDebugMode(newMode);

    QMessageBox::information(this,
                             "Debug mode",
                             QString("Debug mode %1").arg(newMode ? "on" : "off"));
}

void MainWindow::applyRuntimeConfiguration()
{
    auto &config = ConfigurationManager::instance();

    // Apply current timeout settings
    if (auto timeout = config.getRuntimeConfig<int>("API_TIMEOUT"); timeout.has_value()) {
        m_currentTimeout = timeout;
        updateApiTimeouts();
    }

    // Apply current debug mode
    setDebugMode(config.debugMode());
}

void MainWindow::setDebugMode(bool enabled)
{
    // Setup debug mode
    if (enabled) {
        qSetMessagePattern("[%{time hh:mm:ss}] %{type} %{function}: %{message}");
        qDebug() << "Debug mode enabled - detailed logging activated";
    } else {
        qSetMessagePattern("%{message}");
        qDebug() << "Debug mode disabled - basic logging activated";
    }
}

void MainWindow::updateApiTimeouts()
{
    assert(m_currentTimeout.has_value() && "Timeout not set before update");
    assert(isValidTimeout(*m_currentTimeout) && "Invalid timeout value");

    ConfigurationManager::instance().setApiTimeout(m_currentTimeout.value_or(30000));

    qDebug() << "Updating API timeouts to: " << m_currentTimeout.value_or(0) << "ms";

    assert(invariant() && "MainWindow invariant violated after timeout update");
}
