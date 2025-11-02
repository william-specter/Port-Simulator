#pragma once

#include <QString>
#include <cassert>

class BuildConfig
{
public:
    // Compile-time constants (like .env)
    static constexpr const char *APP_NAME = "Port Simulator - Qt C++";
    static constexpr const char *APP_VERSION = "1.0.0";
    static constexpr const char *COMPANY_NAME = "William Corporation";
    static constexpr const char *DOMAIN_NAME = "https://github.com/william-specter";

    static_assert(APP_NAME != nullptr, "APP_NAME must be defined");
    static_assert(APP_VERSION != nullptr, "APP_VERSION must be defined");

    // Feature flags at compile time
    static constexpr bool ENABLE_CACHE = true;
    static constexpr bool ENABLE_NETWORK = true;
    static constexpr bool ENABLE_LOGGING = true;

    // Default values that should never change
    static constexpr int DEFAULT_TIMEOUT = 30000;
    static constexpr int MAX_CACHE_SIZE = 100 * 1024 * 1024; // 100MB

    static_assert(DEFAULT_TIMEOUT > 0, "DEFAULT_TIMEOUT must be positive");
    static_assert(MAX_CACHE_SIZE > 0, "MAX_CACHE_SIZE must be positive");

    // Runtime contracts
    [[nodiscard]] static bool isValidBuild()
    {
        return APP_NAME != nullptr && APP_VERSION != nullptr && DEFAULT_TIMEOUT > 0;
    }

    static void ensureValidBuild() { assert(isValidBuild() && "Build configuration is invalid"); }

    // Runtime detection
    [[nodiscard]] static bool isDebugBuild();
    [[nodiscard]] static bool isReleaseBuild();
    [[nodiscard]] static QString buildType();
    [[nodiscard]] static QString qtVersion();

private:
    BuildConfig() = delete;
    ~BuildConfig() = delete;
};
