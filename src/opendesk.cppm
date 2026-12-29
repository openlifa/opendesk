// opendesk: the parts of a desktop and its operations, each with its effect (SPEC.md §2.3, §8). It depends on the standard
// library alone.
export module opendesk;

import std;

export namespace opendesk {

inline constexpr std::string_view interface_name = "opendesk.desktop@0.2";
inline constexpr std::string_view interface_of_the_interface = "opendesk.interface@0.2";

enum class Part : std::uint8_t { state, point, past, plane, screens, reader };
inline constexpr std::array<std::string_view, 6> part_names{"state", "point", "past", "plane", "screens", "reader"};
constexpr std::string_view name(Part part) { return part_names[static_cast<std::size_t>(part)]; }

struct Operation {
    std::string_view name;
    Part             part;
    std::string_view effect;    // openas's word
};
inline constexpr std::array operations = std::to_array<Operation>({
    {"desktop.state", Part::state, "read"},
    {"desktop.wait", Part::state, "read"},
    {"desktop.find", Part::state, "read"},
    {"desktop.picture", Part::state, "read"},
    {"desktop.focus", Part::state, "reversible"},
    {"desktop.place", Part::state, "reversible"},
    {"desktop.stand", Part::state, "reversible"},
    {"desktop.close", Part::state, "irreversible"},
    {"desktop.dismiss", Part::state, "irreversible"},
    {"desktop.input", Part::state, "external"},
    {"desktop.move", Part::plane, "reversible"},
    {"desktop.show", Part::plane, "reversible"},
    {"desktop.workspace", Part::plane, "reversible"},
    {"desktop.overview", Part::plane, "reversible"},
    {"desktop.screen", Part::screens, "reversible"},
    {"desktop.request", Part::reader, "read"},
    {"desktop.pointed", Part::point, "read"},
    {"desktop.ask", Part::point, "read"},
    {"desktop.look_at", Part::point, "reversible"},
    {"desktop.looked", Part::point, "reversible"},
    {"desktop.stop", Part::point, "reversible"},
    {"desktop.go_on", Part::point, "reversible"},
    {"desktop.log", Part::past, "read"},
    {"desktop.past", Part::past, "read"},
});

constexpr const Operation* find(std::string_view name) {
    const auto found = std::ranges::find(operations, name, &Operation::name);
    return found == operations.end() ? nullptr : &*found;
}

// The parts a desktop has, of the operations it names: each is there whole or not at all. Error: the first operation of one
// that is there in part.
constexpr std::expected<std::vector<Part>, std::string_view> parts_of(std::span<const std::string> named) {
    std::vector<Part> all;
    for (std::size_t number = 0; number < part_names.size(); ++number) {
        const auto  part = static_cast<Part>(number);
        std::size_t has = 0, of = 0;
        const Operation* missing = nullptr;
        for (const auto& one : operations) {
            if (one.part != part) continue;
            ++of;
            if (std::ranges::contains(named, one.name)) ++has;
            else if (!missing) missing = &one;
        }
        if (has == of) all.push_back(part);
        else if (has != 0 || part == Part::state) return std::unexpected(missing->name);
    }
    return all;
}

}  // namespace opendesk
