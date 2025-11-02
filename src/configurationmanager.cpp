#include "configurationmanager.hpp"
#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QStandardPaths>

ConfigurationManager &ConfigurationManager::instance()
{
    static ConfigurationManager instance;
    return instance;
}

ConfigurationManager::ConfigurationManager(QObject *parent)
    : QObject(parent)
{
    // Configure QSettings to use INI format in the configuration directory.
    const QString configPath = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    const QString configFile = QDir(configPath).absoluteFilePath("frontend_qt_app.ini");

    qDebug() << "Configuration file:" << configFile;

    m_settings = std::make_unique<QSettings>(configFile, QSettings::IniFormat);

    // Initialize default values if is necessary.
    initializeDefaults();
}

void ConfigurationManager::initializeDefaults()
{
    // Only set defaults if they do not exist.
    if (m_settings->allKeys().isEmpty()) {
        setPersistentValue("APP_URL", "http://localhost:8000");
        setPersistentValue("APP_STYLE", "Fusion");
        setPersistentValue("APP_VERSION", "1.0.0");
        setPersistentValue("API_TIMEOUT", 30000);
        setPersistentValue("DEBUG_MODE", true);
        setPersistentValue("LANGUAGE", "es");
        setPersistentValue("CACHE_ENABLED", true);
        setPersistentValue("CACHE_TTL", 3600);

        m_settings->sync();
    }
}

// Persistent configuration getters
QString ConfigurationManager::appUrl() const
{
    if (auto runtime = getRuntimeConfig<QString>("APP_URL"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("APP_URL", "http://localhost:8000").toString();
}

QString ConfigurationManager::appStyle() const
{
    if (auto runtime = getRuntimeConfig<QString>("APP_STYLE"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("APP_STYLE", "Fusion").toString();
}

QString ConfigurationManager::appVersion() const
{
    return getPersistentValue("APP_VERSION", "1.0.0").toString();
}

std::optional<QString> ConfigurationManager::language() const
{
    if (auto runtime = getRuntimeConfig<QString>("LANGUAGE"); runtime.has_value()) {
        return runtime;
    }

    auto value = getPersistentValue("LANGUAGE");
    return value.isValid() ? std::make_optional(value.toString()) : std::nullopt;
}

int ConfigurationManager::apiTimeout() const
{
    if (auto runtime = getRuntimeConfig<int>("API_TIMEOUT"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("API_TIMEOUT", 30000).toInt();
}

bool ConfigurationManager::debugMode() const
{
    if (auto runtime = getRuntimeConfig<bool>("DEBUG_MODE"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("DEBUG_MODE", true).toBool();
}

bool ConfigurationManager::cacheEnabled() const
{
    if (auto runtime = getRuntimeConfig<bool>("CACHE_ENABLED"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("CACHE_ENABLED", true).toBool();
}

int ConfigurationManager::cacheTtl() const
{
    if (auto runtime = getRuntimeConfig<int>("CACHE_TTL"); runtime.has_value()) {
        return runtime.value();
    }
    return getPersistentValue("CACHE_TTL", 3600).toInt();
}

// Setters
void ConfigurationManager::setAppUrl(const QString &url, bool persistent)
{
    if (!isValidUrl(url)) {
        QString error = QString("Invalid URL format: %1").arg(url);
        qWarning() << error;
        emit validationError("APP_URL", error);
        return;
    }

    if (persistent) {
        setPersistentValue("APP_URL", url);
        emit persistentConfigChanged("APP_URL", url);
    } else {
        setRuntimeConfig("APP_URL", url);
    }

    assert(invariant() && "Class invariant violated after setAppUrl");
}

void ConfigurationManager::setAppStyle(const QString &style, bool persistent)
{
    if (!isValidStyle(style)) {
        QStringList availableStyles = QStyleFactory::keys();
        QString error = QString("Unsupported style: %1. Valid styles: %2")
                            .arg(style, availableStyles.join(", "));
        qWarning() << error;
        emit validationError("APP_STYLE", error);
        return;
    }

    if (persistent) {
        setPersistentValue("APP_STYLE", style);
        emit persistentConfigChanged("APP_STYLE", style);
    } else {
        setRuntimeConfig("APP_STYLE", style);
    }
}

void ConfigurationManager::setLanguage(const std::optional<QString> &language, bool persistent)
{
    if (persistent) {
        setPersistentValue("LANGUAGE", optionalToVariant(language));
        emit persistentConfigChanged("LANGUAGE", optionalToVariant(language));
    } else {
        if (language.has_value()) {
            setRuntimeConfig("LANGUAGE", language.value());
        } else {
            clearRuntimeConfig("LANGUAGE");
        }
    }
}

void ConfigurationManager::setDebugMode(bool enabled, bool persistent)
{
    if (persistent) {
        setPersistentValue("DEBUG_MODE", enabled);
        emit persistentConfigChanged("DEBUG_MODE", enabled);
    } else {
        setRuntimeConfig("DEBUG_MODE", enabled);
    }
}

void ConfigurationManager::setApiTimeout(int timeout, bool persistent)
{
    if (!isValidTimeout(timeout)) {
        QString error = QString("Invalid timeout: %1. Must be between 1 and 300000 ms").arg(timeout);
        qWarning() << error;
        emit validationError("API_TIMEOUT", error);
        return;
    }

    if (persistent) {
        setPersistentValue("API_TIMEOUT", timeout);
        emit persistentConfigChanged("API_TIMEOUT", timeout);
    } else {
        setRuntimeConfig("API_TIMEOUT", timeout);
    }
}

void ConfigurationManager::setCacheEnabled(bool enabled, bool persistent)
{
    if (persistent) {
        setPersistentValue("CACHE_ENABLED", enabled);
        emit persistentConfigChanged("CACHE_ENABLED", enabled);
    } else {
        setRuntimeConfig("CACHE_ENABLED", enabled);
    }
}

void ConfigurationManager::setCacheTtl(int ttl, bool persistent)
{
    if (persistent) {
        setPersistentValue("CACHE_TTL", ttl);
        emit persistentConfigChanged("CACHE_TTL", ttl);
    } else {
        setRuntimeConfig("CACHE_TTL", ttl);
    }
}

void ConfigurationManager::clearRuntimeConfig(const QString &key)
{
    m_runtimeConfig.remove(key);
    emit runtimeConfigChanged(key, QVariant());
}

void ConfigurationManager::clearAllRuntimeConfig()
{
    m_runtimeConfig.clear();
    emit runtimeConfigChanged("ALL", QVariant());
}

void ConfigurationManager::resetToDefaults()
{
    m_settings->clear();
    m_runtimeConfig.clear();
    initializeDefaults();
    emit configurationChanged("ALL", QVariant());
}

bool ConfigurationManager::isFirstRun() const
{
    return m_settings->allKeys().isEmpty();
}

QVariant ConfigurationManager::getPersistentValue(const QString &key,
                                                  const QVariant &defaultValue) const
{
    return m_settings->value(key, defaultValue);
}

void ConfigurationManager::setPersistentValue(const QString &key, const QVariant &value)
{
    m_settings->setValue(key, value);
    m_settings->sync();
}

QStringList ConfigurationManager::getAllKeys() const
{
    return m_settings->allKeys();
}

QVariant ConfigurationManager::getValue(const QString &key, const QVariant &defaultValue) const
{
    // Check runtime first, then persistent
    auto it = m_runtimeConfig.find(key);
    if (it != m_runtimeConfig.end()) {
        return it.value();
    }
    return getPersistentValue(key, defaultValue);
}

void ConfigurationManager::setValue(const QString &key, const QVariant &value, bool persistent)
{
    if (persistent) {
        setPersistentValue(key, value);
        emit persistentConfigChanged(key, value);
    } else {
        m_runtimeConfig[key] = value;
        emit runtimeConfigChanged(key, value);
    }
}
