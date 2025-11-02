#pragma once

#include <QDebug>
#include <QHash>
#include <QObject>
#include <QSettings>
#include <QString>
#include <QStyleFactory>
#include <QUrl>
#include <QVariant>
#include <cassert>
#include <memory>
#include <optional>

class ConfigurationManager : public QObject
{
    Q_OBJECT

public:
    static ConfigurationManager &instance();

    // Contracts for URL validation
    [[nodiscard]] static bool isValidUrl(const QString &url)
    {
        return !url.isEmpty() && QUrl(url).isValid();
    }

    [[nodiscard]] static bool isValidTimeout(int timeout)
    {
        return timeout > 0 && timeout <= 300000; // 5 minutes max
    }

    [[nodiscard]] static bool isValidStyle(const QString &style)
    {
        static const QStringList validStyles = QStyleFactory::keys();
        return validStyles.contains(style);
    }

    [[nodiscard]] static bool isValidTtl(int ttl)
    {
        return ttl > 0 && ttl <= 86400; // 1 day max
    }

    // Delete copy operations.
    ConfigurationManager(const ConfigurationManager &) = delete;
    ConfigurationManager &operator=(const ConfigurationManager &) = delete;

    // Runtime configuration (in-memory only)
    template<typename T>
    [[nodiscard]] std::optional<T> getRuntimeConfig(const QString &key) const
    {
        // Pre-condition: key must not be empty
        assert(!key.isEmpty() && "Configuration key cannot be empty");

        auto it = m_runtimeConfig.find(key);
        if (it != m_runtimeConfig.end() && it->canConvert<T>()) {
            return it->value<T>();
        }
        return std::nullopt;
    }

    template<typename T>
    void setRuntimeConfig(const QString &key, T &&value)
    {
        // Pre-condition: key must not be empty
        assert(!key.isEmpty() && "Configuration key cannot be empty");

        m_runtimeConfig[key] = QVariant::fromValue(std::forward<T>(value));
        emit runtimeConfigChanged(key, m_runtimeConfig[key]);
        qDebug() << "Runtime config set:" << key << "=" << value;

        // Post-condition: value should be retrievable
        assert(m_runtimeConfig.contains(key) && "Value should be stored after set");
    }

    void clearRuntimeConfig(const QString &key);
    void clearAllRuntimeConfig();

    // Persistent configuration (QSettings)
    [[nodiscard]] QString appUrl() const;
    [[nodiscard]] QString appStyle() const;
    [[nodiscard]] QString appVersion() const;
    [[nodiscard]] std::optional<QString> language() const;
    [[nodiscard]] int apiTimeout() const;
    [[nodiscard]] bool debugMode() const;
    [[nodiscard]] bool cacheEnabled() const;
    [[nodiscard]] int cacheTtl() const;

    // Setters with optional runtime override
    void setAppUrl(const QString &url, bool persistent = true);
    void setAppStyle(const QString &style, bool persistent = true);
    void setLanguage(const std::optional<QString> &language, bool persistent = true);
    void setDebugMode(bool enabled, bool persistent = true);
    void setApiTimeout(int timeout, bool persistent = true);
    void setCacheEnabled(bool enabled, bool persistent = true);
    void setCacheTtl(int ttl, bool persistent = true);

    // Class invariant
    [[nodiscard]] bool invariant() const
    {
        return m_settings != nullptr && isValidUrl(appUrl()) && isValidTimeout(apiTimeout())
               && isValidStyle(appStyle());
    }

    // Utilities
    void resetToDefaults();
    [[nodiscard]] bool isFirstRun() const;
    [[nodiscard]] QStringList getAllKeys() const;
    [[nodiscard]] QVariant getValue(const QString &key, const QVariant &defaultValue = {}) const;
    void setValue(const QString &key, const QVariant &value, bool persistent = true);

signals:
    void configurationChanged(const QString &key, const QVariant &value);
    void runtimeConfigChanged(const QString &key, const QVariant &value);
    void persistentConfigChanged(const QString &key, const QVariant &value);
    void validationError(const QString &key, const QString &error);

private:
    explicit ConfigurationManager(QObject *parent = nullptr);
    ~ConfigurationManager() override = default;

    void initializeDefaults();
    [[nodiscard]] QVariant getPersistentValue(const QString &key,
                                              const QVariant &defaultValue = {}) const;
    void setPersistentValue(const QString &key, const QVariant &value);

    // Helper to convert std::optional to QVariant
    template<typename T>
    [[nodiscard]] QVariant optionalToVariant(const std::optional<T> &value) const
    {
        return value.has_value() ? QVariant::fromValue(value.value()) : QVariant();
    }

    std::unique_ptr<QSettings> m_settings;
    QHash<QString, QVariant> m_runtimeConfig;
};
