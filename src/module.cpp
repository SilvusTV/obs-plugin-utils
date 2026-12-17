#include "plugin.hpp"
#include <obs-module.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-plugin-utils", "en-US")

const char *obs_module_name()
{
    return "OBS Utils";
}

bool obs_module_load()
{
    if (!start_hotkeys())
        return false;
    start_separators();
    return true;
}

void obs_module_unload()
{
    stop_hotkeys();
    stop_separators();
}
