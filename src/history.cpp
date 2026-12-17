#include "plugin.hpp"
#include <obs-frontend-api.h>
#include <obs-module.h>

#include <unordered_set>

namespace {
void save_selection(obs_scene_t *scene, obs_data_t *saved)
{
    OBSDataArrayAutoRelease selection = obs_data_array_create();
    for (const auto &item : direct_items(scene)) {
        if (!obs_sceneitem_selected(item))
            continue;
        OBSDataAutoRelease entry = obs_data_create();
        obs_data_set_int(entry, "id", obs_sceneitem_get_id(item));
        obs_data_array_push_back(selection, entry);
    }
    obs_data_set_array(saved, "utils_selection", selection);
}

void restore(const char *json)
{
    OBSDataAutoRelease base = obs_data_create_from_json(json);
    if (!base)
        return;
    OBSDataArrayAutoRelease array = obs_data_get_array(base, "sources");
    struct Entry {
        OBSData data;
        OBSSource source;
        bool created;
    };
    std::vector<Entry> sources;
    std::vector<OBSSceneItem> old_items;
    for (size_t i = 0; i < obs_data_array_count(array); ++i) {
        OBSDataAutoRelease saved = obs_data_array_item(array, i);
        OBSSourceAutoRelease source = obs_get_source_by_uuid(obs_data_get_string(saved, "uuid"));
        const bool created = !source;
        if (!source)
            source = obs_load_source(saved);
        if (!source)
            return;
        sources.push_back({OBSData(saved.Get()), OBSSource(source.Get()), created});
        if (obs_data_has_user_value(saved, "utils_selection")) {
            for (const auto &item : direct_items(obs_group_or_scene_from_source(source)))
                old_items.push_back(item);
        }
    }

    for (const auto &entry : sources) {
        if (obs_data_has_user_value(entry.data, "utils_selection")) {
            OBSDataAutoRelease settings = obs_data_get_obj(entry.data, "settings");
            obs_source_update(entry.source, settings);
        }
    }
    for (const auto &entry : sources) {
        if (entry.created || obs_data_has_user_value(entry.data, "utils_selection"))
            obs_source_load2(entry.source);
        if (!obs_data_has_user_value(entry.data, "utils_selection"))
            continue;
        const auto scene = obs_group_or_scene_from_source(entry.source);
        OBSDataArrayAutoRelease selected = obs_data_get_array(entry.data, "utils_selection");
        for (size_t i = 0; i < obs_data_array_count(selected); ++i) {
            OBSDataAutoRelease item = obs_data_array_item(selected, i);
            auto *found = obs_scene_find_sceneitem_by_id(scene, obs_data_get_int(item, "id"));
            if (found)
                obs_sceneitem_select(found, true);
        }
    }
    refresh_sources();
}

void save_source(obs_data_array_t *array, obs_source_t *source, obs_scene_t *scene,
                 std::unordered_set<obs_source_t *> &seen)
{
    if (!seen.insert(source).second)
        return;
    OBSDataAutoRelease entry = obs_save_source(source);
    if (scene)
        save_selection(scene, entry);
    obs_data_array_push_back(array, entry);
}
}

std::string snapshot(obs_scene_t *scene)
{
    OBSDataAutoRelease base = obs_data_create();
    OBSDataArrayAutoRelease array = obs_data_array_create();
    std::unordered_set<obs_source_t *> seen;
    for (const auto &item : direct_items(scene)) {
        auto *group = obs_sceneitem_group_get_scene(item);
        if (group) {
            for (const auto &child : direct_items(group))
                save_source(array, obs_sceneitem_get_source(child), nullptr, seen);
        }
        save_source(array, obs_sceneitem_get_source(item), group, seen);
    }
    save_source(array, obs_scene_get_source(scene), scene, seen);
    obs_data_set_array(base, "sources", array);
    return obs_data_get_json(base);
}

void record_edit(Operation operation, obs_scene_t *scene, const std::string &before)
{
    const auto after = snapshot(scene);
    if (before == after)
        return;
    obs_frontend_add_undo_redo_action(
        obs_module_text(operation == Operation::Group ? "GroupUndo" : "UngroupUndo"),
        restore, restore, before.c_str(), after.c_str(), false);
}
