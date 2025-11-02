#include "buildconfig.hpp"
#include <QtGlobal>

bool BuildConfig::isDebugBuild()
{
#ifdef QT_DEBUG
    return true;
#else
    return false;
#endif
}

bool BuildConfig::isReleaseBuild()
{
    return !isDebugBuild();
}

QString BuildConfig::buildType()
{
    return isDebugBuild() ? "Debug" : "Release";
}

QString BuildConfig::qtVersion()
{
    return QT_VERSION_STR;
}
