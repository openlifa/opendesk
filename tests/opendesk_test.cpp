import std;
import mcpplibs.mtest;
import opendesk;

using namespace mcpplibs::mtest;

UTest Opendesk__EachPartIsWhole{"Opendesk.EachPartIsWhole", [] {
    std::vector<std::string> named;
    for (const auto& one : opendesk::operations) named.emplace_back(one.name);
    const auto all = opendesk::parts_of(named);
    expect(fatal(all.has_value()));
    expect(all->size() == opendesk::part_names.size());
    std::erase(named, "desktop.past");
    expect(!opendesk::parts_of(named).has_value() && opendesk::parts_of(named).error() == "desktop.past");
    std::erase(named, "desktop.log");
    expect(opendesk::parts_of(named)->size() + 1 == opendesk::part_names.size());
    std::erase(named, "desktop.focus");
    expect(opendesk::parts_of(named).error() == "desktop.focus") << "`state` is always there";
}};

UTest Opendesk__TheTableIsTheSpecifications{"Opendesk.TheTableIsTheSpecifications", [] {
    std::ifstream     file{std::filesystem::exists("SPEC.md") ? "SPEC.md" : "../SPEC.md"};
    const std::string text{std::istreambuf_iterator<char>{file}, {}};
    const auto        table = text.substr(text.find("## 8."), text.find("## 9.") - text.find("## 8."));
    for (const auto& one : opendesk::operations) {
        const auto at = table.find(std::format("`{}`", one.name));
        expect(fatal(at != table.npos)) << one.name;
        const auto from = table.rfind('\n', at) + 1;
        const auto line = table.substr(from, table.find('\n', at) - from);
        expect(line.contains(std::format("| `{}` |", opendesk::name(one.part))) && line.contains(std::format("| {}", one.effect))) << one.name << line;
    }
}};
