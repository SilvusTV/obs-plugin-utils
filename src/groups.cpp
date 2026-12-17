#include "plugin.hpp"
#include <obs-frontend-api.h>
#include <algorithm>

namespace {
std::string group_name()
{
    for (unsigned index = 1;; ++index) {
        const auto name = index == 1 ? std::string("Groupe") : "Groupe " + std::to_string(index);
        OBSSourceAutoRelease existing = obs_get_source_by_name(name.c_str());
        if (!existing)
            return name;
    }
}

bool group(obs_scene_t *scene, std::vector<obs_sceneitem_t *> &selection)
{
    const auto name = group_name();
    auto *created = obs_scene_insert_group2(scene, name.c_str(), selection.data(),
                                            selection.size(), true);
    if (!created)
        return false;
    for (auto *item : selection)
        obs_sceneitem_select(item, false);
    obs_sceneitem_select(created, true);
    return true;
}

void ungroup(obs_scene_t *scene, const std::vector<obs_sceneitem_t *> &selection)
{
    const auto original = direct_items(scene);
    for (auto *group : selection)
        obs_sceneitem_group_ungroup2(group, false);
    for (const auto &item : direct_items(scene)) {
        const auto old = std::find_if(original.begin(), original.end(), [&](const auto &entry) {
            return entry.Get() == item.Get();
        });
        if (old == original.end())
            obs_sceneitem_select(item, true);
    }
}
}

void edit_groups(Operation operation)
{
    OBSSourceAutoRelease source = obs_frontend_preview_program_mode_active()
        ? obs_frontend_get_current_preview_scene() : obs_frontend_get_current_scene();
    auto *scene = obs_scene_from_source(source);
    if (!scene)
        return;

    const auto items = direct_items(scene);
    std::vector<Target> targets;
    for (const auto &item : items) {
        if (!obs_sceneitem_selected(item)) {
            targets.push_back(Target::Unselected);
        } else if (!obs_sceneitem_is_group(item)) {
            targets.push_back(Target::Source);
        } else if (operation == Operation::Ungroup) {
            const auto children = direct_items(obs_sceneitem_group_get_scene(item));
            const bool unsupported = std::any_of(children.begin(), children.end(), [](const auto &child) {
                return obs_sceneitem_is_group(child);
            });
            targets.push_back(unsupported ? Target::UnsupportedGroup : Target::Group);
        } else {
            targets.push_back(Target::Group);
        }
    }

    std::vector<obs_sceneitem_t *> selection;
    for (const auto index : selected_targets(operation, targets))
        selection.push_back(items[index]);
    if (selection.empty())
        return;

    const auto before = snapshot(scene);
    if (operation == Operation::Group) {
        if (!group(scene, selection))
            return;
    } else {
        ungroup(scene, selection);
    }
    refresh_sources();
    record_edit(operation, scene, before);
}
