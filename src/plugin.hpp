#pragma once
#include <obs.hpp>
#include <string>
#include <vector>

#include "selection.hpp"
void edit_groups(Operation operation);
std::string snapshot(obs_scene_t *scene);
void record_edit(Operation operation, obs_scene_t *scene, const std::string &before);
void refresh_sources();
bool start_hotkeys();
void stop_hotkeys();
void start_separators();
void stop_separators();

inline std::vector<OBSSceneItem> direct_items(obs_scene_t *scene)
{
    std::vector<OBSSceneItem> items;
    obs_scene_enum_items(scene, [](obs_scene_t *, obs_sceneitem_t *item, void *data) {
        static_cast<std::vector<OBSSceneItem> *>(data)->emplace_back(item);
        return true;
    }, &items);
    return items;
}
