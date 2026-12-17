#include "../src/selection.hpp"

int main()
{
    using enum Target;
    using Order = std::vector<std::size_t>;
    return selected_targets(Operation::Group, {Source, Unselected, Source}) == Order{0, 2} &&
           selected_targets(Operation::Group, {Source, Unselected}).empty() &&
           selected_targets(Operation::Group, {Source, Group, Source}).empty() &&
           selected_targets(Operation::Ungroup, {Source, Group, Unselected, Group}) ==
               Order{1, 3} &&
           selected_targets(Operation::Ungroup, {UnsupportedGroup, Source}).empty() ? 0 : 1;
}
