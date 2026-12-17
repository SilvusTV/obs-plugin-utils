#pragma once
#include <cstddef>
#include <vector>

enum class Operation { Group, Ungroup };
enum class Target { Unselected, Source, Group, UnsupportedGroup };

inline std::vector<std::size_t> selected_targets(Operation operation,
                                                 const std::vector<Target> &targets)
{
    std::vector<std::size_t> selection;
    for (std::size_t index = 0; index < targets.size(); ++index) {
        const auto target = targets[index];
        if (operation == Operation::Group) {
            if (target == Target::Group || target == Target::UnsupportedGroup)
                return {};
            if (target == Target::Source)
                selection.push_back(index);
        } else if (target == Target::Group) {
            selection.push_back(index);
        }
    }
    if (operation == Operation::Group && selection.size() < 2)
        return {};
    return selection;
}
