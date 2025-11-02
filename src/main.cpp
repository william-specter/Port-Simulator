#include "buildconfig.hpp"
#include "configurationmanager.hpp"
#include "mainwindow.hpp"

#include <QApplication>
#include <QDebug>
#include <QLocale>
#include <QStyleFactory>
#include <QTranslator>

void setupApplicationStyle()
{
    auto &config = ConfigurationManager::instance();

    const QString style = config.appStyle();
    QStringList availableStyles = QStyleFactory::keys();

    qDebug() << "Available styles on system:" << availableStyles;
    qDebug() << "Configured style:" << style;

    if (availableStyles.contains(style)) {
        QApplication::setStyle(style);
        qDebug() << "Application style set to:" << style;
    } else {
        QString fallbackStyle = "Fusion";
        if (availableStyles.contains("Fusion")) {
            fallbackStyle = "Fusion";
        } else if (!availableStyles.isEmpty()) {
            fallbackStyle = availableStyles.first();
        }

        qWarning() << "Style" << style << "not available. Using" << fallbackStyle;
        QApplication::setStyle(fallbackStyle);

        if (config.appStyle() != fallbackStyle) {
            config.setAppStyle(fallbackStyle, true);
        }
    }
}

void setupTranslations(QApplication &app)
{
    auto &config = ConfigurationManager::instance();
    auto language = config.language();

    QString locale = language.value_or(QLocale::system().name());
    QLocale::setDefault(QLocale(locale));

    auto translator = std::make_unique<QTranslator>();
    const QString baseName = "frontend_qt_cpp_" + locale;

    // Buscar en recursos compilados
    if (translator->load(":/i18n/" + baseName)) {
        app.installTranslator(translator.release());
        qDebug() << "Translations loaded for locale:" << locale;
    } else {
        qDebug() << "No translations found for locale:" << locale;
    }
}

void logApplicationStart()
{
    qDebug() << "=== Application Starting ===";
    qDebug() << "App:" << BuildConfig::APP_NAME << BuildConfig::APP_VERSION;
    qDebug() << "Build:" << BuildConfig::buildType() << "Qt:" << BuildConfig::qtVersion();
    qDebug() << "Debug mode:" << ConfigurationManager::instance().debugMode();
    qDebug() << "First run:" << ConfigurationManager::instance().isFirstRun();
    qDebug() << "App URL:" << ConfigurationManager::instance().appUrl();
    qDebug() << "App Style:" << ConfigurationManager::instance().appStyle();
    qDebug() << "=============================";
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    // Base app setup.
    QApplication::setApplicationName(BuildConfig::APP_NAME);
    QApplication::setApplicationVersion(BuildConfig::APP_VERSION);
    QApplication::setOrganizationName(BuildConfig::COMPANY_NAME);
    QApplication::setOrganizationDomain(BuildConfig::DOMAIN_NAME);

    // Setup style and translations.
    setupApplicationStyle();
    setupTranslations(app);

    // Init Log.
    logApplicationStart();

    try {
        MainWindow window;
        window.showMaximized();

        return app.exec();

    } catch (const std::exception &e) {
        qCritical() << "Application crashed:" << e.what();
        return -1;
    }
}
