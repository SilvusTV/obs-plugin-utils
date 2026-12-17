#include "plugin.hpp"
#include <obs-frontend-api.h>
#include <obs-module.h>
#include <QMetaObject>
#include <QObject>
#include <memory>

namespace {
struct Shortcut {
    const char *name;
    const char *label;
    const char *key;
    uint32_t modifiers;
    Operation operation;
    obs_hotkey_id id = OBS_INVALID_HOTKEY_ID;
};

Shortcut shortcuts[] = {
    {"obs_plugin_utils.group_selected_sources", "GroupShortcut",
     "obs_plugin_utils_group_selected_sources_hotkey", INTERACT_CONTROL_KEY, Operation::Group},
    {"obs_plugin_utils.safe_ungroup_selected", "UngroupShortcut",
     "obs_plugin_utils_safe_ungroup_hotkey", INTERACT_CONTROL_KEY | INTERACT_SHIFT_KEY,
     Operation::Ungroup},
};
std::unique_ptr<QObject> receiver;

void defaults(const Shortcut &shortcut)
{
    obs_key_combination_t binding{shortcut.modifiers, OBS_KEY_G};
    obs_hotkey_load_bindings(shortcut.id, &binding, 1);
}

void save(obs_data_t *data, bool saving, void *)
{
    for (const auto &shortcut : shortcuts) {
        if (saving) {
            OBSDataArrayAutoRelease bindings = obs_hotkey_save(shortcut.id);
            obs_data_set_array(data, shortcut.key, bindings);
        } else if (obs_data_has_user_value(data, shortcut.key)) {
            OBSDataArrayAutoRelease bindings = obs_data_get_array(data, shortcut.key);
            obs_hotkey_load(shortcut.id, bindings);
        } else {
            defaults(shortcut);
        }
    }
}

void pressed(void *data, obs_hotkey_id, obs_hotkey_t *, bool down)
{
    if (down) {
        const auto operation = static_cast<Shortcut *>(data)->operation;
        QMetaObject::invokeMethod(receiver.get(), [operation] { edit_groups(operation); },
                                  Qt::QueuedConnection);
    }
}
}

bool start_hotkeys()
{
    receiver = std::make_unique<QObject>();
    for (auto &shortcut : shortcuts) {
        shortcut.id = obs_hotkey_register_frontend(shortcut.name, obs_module_text(shortcut.label), pressed, &shortcut);
        if (shortcut.id == OBS_INVALID_HOTKEY_ID) {
            for (auto &registered : shortcuts) {
                if (registered.id != OBS_INVALID_HOTKEY_ID) {
                    obs_hotkey_unregister(registered.id);
                    registered.id = OBS_INVALID_HOTKEY_ID;
                }
            }
            receiver.reset();
            return false;
        }
        defaults(shortcut);
    }
    obs_frontend_add_save_callback(save, nullptr);
    return true;
}

void stop_hotkeys()
{
    obs_frontend_remove_save_callback(save, nullptr);
    for (auto &shortcut : shortcuts) {
        obs_hotkey_unregister(shortcut.id);
        shortcut.id = OBS_INVALID_HOTKEY_ID;
    }
    receiver.reset();
}
