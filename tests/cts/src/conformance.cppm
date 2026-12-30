// opendesk.conformance: what a desktop is held to, clause by clause of ../../SPEC.md, by requests alone.
//
// The harness has a desktop with two programs, one window each, titled "One" and "Two". It asks in the name of whoever is
// said, and does what the person and the programs would.
export module opendesk.conformance;

import std;
import nlohmann.json;
export import opendesk;

export namespace opendesk::conformance {

using Json = nlohmann::json;

enum class Who : std::uint8_t { person, agent, administrator, observer };

// The records of an answer, a line each, as they came; none where it has not ended (it waits).
using Records = std::optional<std::vector<std::string>>;

template <class H>
concept Harness = requires(H& h, Who who, const std::string& request, std::size_t choice, std::chrono::milliseconds most) {
    { h.asks(who, request, most) } -> std::same_as<Records>;      // waited for at most so long
    { h.opens(request) } -> std::same_as<bool>;                   // one more program, its window of this title
    { h.was_asked_to_close(request) } -> std::same_as<bool>;      // the program of the window of this title
    { h.points_at(request) } -> std::same_as<bool>;               // the person's own hand; false: it cannot
    // `request` is asked by `who`, and once the person is shown the question they choose this answer.
    { h.answers(who, request, choice) } -> std::same_as<Records>;
};

struct Report {
    std::size_t              held { 0 };
    std::vector<std::string> failed, unsupported;    // the clause, and what of it; the parts that are not there
    [[nodiscard]] bool passed() const { return failed.empty() && held > 0; }
};

namespace detail {

struct Answered {
    Json        data;
    std::string error;       // its code; "" where there is none
    Json        next, undo;
    int         exit { -1 };
    [[nodiscard]] bool done() const { return exit == 0; }
};

inline Answered read(const Records& records) {
    Answered out;
    for (const auto& line : records.value_or(std::vector<std::string>{})) {
        const auto record = Json::parse(line, nullptr, false);
        if (!record.is_object()) continue;
        const auto kind = record.value("kind", "");
        if (kind == "data") {
            out.data = record.value("data", Json{});
            if (out.data.is_object() && out.data.contains("undo")) out.undo = out.data["undo"];
        } else if (kind == "error") out.error = record.value("code", ""), out.next = record.value("next", Json::array());
        else if (kind == "result") out.exit = record.value("exitCode", -1);
    }
    return out;
}

template <Harness H>
struct Talk {
    H&      h;
    Report& r;

    bool hold(bool holds, std::string_view what) { return holds ? (++r.held, true) : (r.failed.emplace_back(what), false); }
    Answered ask(const Json& request, Who who = Who::person, std::chrono::milliseconds most = std::chrono::seconds{10}) { return read(h.asks(who, request.dump(), most)); }
    Json     state(Who who = Who::person) { return ask({{"op", "desktop.state"}}, who).data; }
    Json     window(std::string_view title) {
        const auto all = state().value("windows", Json::array());
        const auto found = std::ranges::find_if(all, [&](const Json& one) { return one.value("title", "") == title; });
        return found == all.end() ? Json{} : *found;
    }
    // Until it is so, as a program and its desktop take a moment.
    bool sooner(const std::function<bool()>& is) {
        for (int i = 0; i < 300; ++i) {
            if (is()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds{10});
        }
        return false;
    }
};

}  // namespace detail

// Every part the desktop has.
template <Harness H>
Report check(H& harness) {
    Report           report;
    detail::Talk<H>  t{harness, report};

    // §2
    const auto               described = t.ask({{"op", "describe"}, {"subject", "desktop"}});
    std::vector<std::string> named;
    if (!t.hold(described.done(), "2.1 [DESK-REACHED] the subject `desktop` answers")) return report;
    for (const auto& one : described.data.value("operations", Json::array())) {
        const auto name = one.value("name", one.value("op", ""));
        named.push_back(name);
        if (const auto* const known = find(name)) t.hold(one.value("effect", "") == known->effect, std::format("2.2 [DESK-DESCRIBE] `{}` is {}", name, known->effect));
    }
    const auto parts = parts_of(named);
    if (!t.hold(parts.has_value(), std::format("2.3 [DESK-PARTS] a part is whole or not there: `{}` is missing", parts ? "" : parts.error()))) return report;
    const auto has = [&](Part part) { return std::ranges::contains(*parts, part); };
    for (const auto name : part_names)
        if (std::ranges::none_of(*parts, [&](Part part) { return opendesk::name(part) == name; })) report.unsupported.emplace_back(name);
    t.hold(t.ask({{"op", "desktop.stand"}, {"window", 1}, {"as", "placed"}}, Who::observer).error == "refused" || t.ask({{"op", "desktop.stand"}, {"window", 1}, {"as", "placed"}}, Who::observer).error == "not-found",
           "2.4 [DESK-DECIDED] who only looks changes nothing");

    // §3
    const auto state = t.state();
    for (const auto* const member : {"version", "screen", "screens", "front", "windows", "programs", "participants", "log", "remarks"}) t.hold(state.contains(member), std::format("3.1 [DESK-STATE] the state has `{}`", member));
    const auto one = t.window("One"), two = t.window("Two");
    if (!t.hold(one.is_object() && two.is_object(), "3.1 [DESK-STATE] every window is there")) return report;
    for (const auto* const member : {"window", "title", "program", "run", "at", "as", "shown", "focused"}) t.hold(one.contains(member), std::format("3.1 [DESK-STATE] a window has `{}`", member));
    t.hold(one["window"] != two["window"] && one["run"] != two["run"], "3.1 [DESK-STATE] numbers are each one's own");
    t.hold(one.value("content", "") == "title", "3.7 [DESK-CONTENT] a title is said to be the program's");
    {
        const auto version = t.state()["version"];
        t.hold(t.sooner([&] { const auto now = t.state()["version"]; return t.ask({{"op", "desktop.state"}, {"since", now}}).data.value("same", false); }), "3.2 [DESK-SINCE] the same is said to be the same");
        t.hold(t.ask({{"op", "desktop.wait"}, {"since", -1}}).error == "invalid-argument", "3.3 [DESK-WAIT] a version is a number of an answer");
        const auto now = t.state()["version"];
        t.hold(t.ask({{"op", "desktop.wait"}, {"since", now}, {"most", 0.05}}).data.value("same", false), "3.3 [DESK-WAIT] it ends after its time");
        (void)version;
    }
    {
        const auto found = t.ask({{"op", "desktop.find"}, {"words", "two"}}).data.value("windows", Json::array());
        t.hold(!found.empty() && found[0].value("title", "") == "Two", "3.4 [DESK-FIND] the best is the first");
        const auto picture = t.ask({{"op", "desktop.picture"}}).data;
        t.hold(picture.value("mime", "") == "image/png" && picture.value("base64", "").starts_with("iVBORw0KGgo"), "3.5 [DESK-PICTURE] a PNG");
        const auto alone = t.ask({{"op", "desktop.picture"}, {"window", one["window"]}}).data;
        t.hold(alone.value("mime", "") == "image/png" && alone.contains("scale") && alone.contains("from") && alone["from"].size() == 2, "3.5 [DESK-PICTURE] a window alone, and whose places its pixels are");
        const auto missing = t.ask({{"op", "desktop.focus"}, {"window", 999999}});
        t.hold(missing.error == "not-found" && missing.next.is_array() && !missing.next.empty(), "3.6 [DESK-MISSING] one that is not there, and which are");
    }

    // §4
    const auto taken_back = [&](std::string_view clause, const Json& request, const std::function<Json()>& how) {
        const auto before = how();
        const auto changed = t.ask(request);
        const bool other = changed.done() && t.sooner([&] { return how() != before; });
        t.hold(other, std::format("{} is done", clause));
        if (!t.hold(changed.undo.is_object(), std::format("2.5 [DESK-UNDO] {} says how it is taken back", clause))) return;
        t.hold(t.ask(changed.undo).done() && t.sooner([&] { return how() == before; }), std::format("2.5 [DESK-UNDO] {} is taken back", clause));
    };
    const auto        front = [&] { return t.state()["front"].value("title", "") == "One" ? Json("One") : Json("another"); };
    const auto        first = front() == "One" ? two["window"] : one["window"];
    taken_back("4.1 [DESK-FOCUS]", {{"op", "desktop.focus"}, {"window", first}}, front);
    {
        // In the window that is not in front, which stays so.
        const Json was = t.state()["front"];
        const auto behind = was.value("window", 0) == one["window"] ? two["window"] : one["window"];
        const auto none = t.ask({{"op", "desktop.input"}, {"window", behind}, {"does", {{{"point", {20, 20}}}, {{"jump", 1}}}}, {"answer", "yes"}});
        t.hold(none.error == "invalid-argument" && t.state().value("participants", Json::array()).empty(), "4.3 [DESK-INPUT] every step is read before any is done");
        const auto done = t.ask({{"op", "desktop.input"}, {"window", behind}, {"does", {{{"point", {20, 20}}}, {{"press", "left"}}, {{"drag", {60, 40}}}, {{"scroll", {0, 1}}}}}, {"answer", "yes"}});
        const auto now = t.state();
        t.hold(done.done() && done.data.value("steps", 0) == 4, "4.3 [DESK-INPUT] all of it is done");
        t.hold(now["front"] == was, "4.3 [DESK-INPUT] what the person types to is as it was");
        const auto all = now.value("participants", Json::array());
        t.hold(all.size() == 1 && all[0].value("window", 0) == behind && all[0]["at"].size() == 2 && all[0]["does"].is_null(), "4.3 [DESK-INPUT] a pointer of the asker's own is in that window");
    }
    if (has(Part::plane)) {
        taken_back("4.6 [DESK-PLANE] a window to a workspace", {{"op", "desktop.move"}, {"window", one["window"]}, {"workspace", one.value("workspace", 1) == 3 ? 4 : 3}}, [&] { return t.window("One")["workspace"]; });
        taken_back("4.6 [DESK-PLANE] the plane shown", {{"op", "desktop.overview"}}, [&] { return t.state()["view"]; });
        (void)t.ask({{"op", "desktop.workspace"}, {"workspace", one.value("workspace", 1)}, {"rule", "tile"}});
        taken_back("4.1 [DESK-PLACE] where its workspace arranges it", {{"op", "desktop.place"}, {"window", one["window"]}, {"at", t.window("Two")["at"]}}, [&] { return t.window("One")["at"]; });
        (void)t.ask({{"op", "desktop.workspace"}, {"workspace", one.value("workspace", 1)}, {"rule", "stack"}});
    }
    taken_back("4.1 [DESK-PLACE]", {{"op", "desktop.place"}, {"window", one["window"]}, {"at", {60, 80, 420, 300}}}, [&] { return t.window("One")["at"]; });
    taken_back("4.1 [DESK-STAND]", {{"op", "desktop.stand"}, {"window", one["window"]}, {"as", "maximized"}}, [&] { return t.window("One")["as"]; });
    if (has(Part::screens)) {
        const auto all = t.state()["screens"];
        t.hold(!all.empty() && all[0].contains("screen") && all[0]["at"].size() == 4 && all[0].contains("density"), "4.8 [DESK-SCREENS] each says where it lies, and its density");
        t.hold(t.ask({{"op", "desktop.show"}, {"workspace", 1}, {"screen", 999999}}).error == "invalid-argument", "4.8 [DESK-SCREENS] one that is not there");
        if (all.size() > 1) taken_back("4.8 [DESK-SCREENS] where one lies", {{"op", "desktop.screen"}, {"screen", all[1]["screen"]}, {"at", {-all[1]["at"][2].template get<double>(), 0}}}, [&] { return t.state()["screens"][1]["at"]; });
    }
    if (has(Part::reader)) {
        const auto refused = t.ask({{"op", "desktop.request"}, {"window", one["window"]}, {"says", {{"op", "describe"}, {"actor", "person"}}}});
        t.hold(refused.error == "invalid-argument" || refused.error == "refused", "4.7 [DESK-READER] nobody says who asks");
    }

    // §5
    if (has(Part::point)) {
        t.hold(t.ask({{"op", "desktop.pointed"}, {"why", "to see"}}, Who::agent).error == "refused", "5.1 [DESK-POINTED] not for every agent");
        t.hold(!t.ask({{"op", "desktop.pointed"}}, Who::administrator).done(), "5.1 [DESK-POINTED] it says why");
        if (harness.points_at("One")) {
            const auto before = t.state()["log"];
            const auto seen = t.ask({{"op", "desktop.pointed"}, {"why", "to know which"}}, Who::administrator);
            t.hold(seen.done() && seen.data["window"].is_object() && seen.data["window"].value("title", "") == "One", "5.1 [DESK-POINTED] for one that administers");
            t.hold(t.sooner([&] { return t.state()["log"] != before; }), "5.1 [DESK-POINTED] and it is on record");
        }
        const auto was = t.state()["front"];
        const auto shown = t.ask({{"op", "desktop.look_at"}, {"window", one["window"]}, {"why", "a reason"}, {"stays", true}}, Who::agent);
        const auto looks = t.state().value("look_at", Json::array());
        t.hold(shown.done() && looks.size() == 1 && looks[0].value("why", "") == "a reason" && looks[0].value("content", "") == "reason", "5.2 [DESK-LOOK-AT] it is among the facts, with its reason");
        t.hold(t.state()["front"] == was, "5.2 [DESK-LOOK-AT] nothing is brought forward");
        t.hold(t.ask(shown.undo.is_object() ? shown.undo : Json{{"op", "desktop.looked"}, {"number", 0}}).done() && t.state().value("look_at", Json::array()).empty(), "5.2 [DESK-LOOK-AT] until somebody has looked");
        t.hold(!t.ask({{"op", "desktop.look_at"}, {"window", one["window"]}}, Who::agent).done(), "5.2 [DESK-LOOK-AT] it says why");

        t.hold(!t.ask({{"op", "desktop.ask"}, {"text", "Which?"}, {"choices", {"one"}}}, Who::agent).done(), "5.3 [DESK-ASK] one answer is none");
        const auto waited = t.ask({{"op", "desktop.ask"}, {"text", "Which?"}, {"choices", {"one", "two"}}, {"most", 1}}, Who::agent);
        t.hold(waited.data.is_object() && waited.data.value("unanswered", false), "5.3 [DESK-ASK] it ends after its time");
        const auto chosen = detail::read(harness.answers(Who::agent, Json{{"op", "desktop.ask"}, {"text", "Which?"}, {"choices", {"one", "two"}}}.dump(), 1));
        t.hold(chosen.data.is_object() && chosen.data.value("choice", -1) == 1 && chosen.data.value("text", "") == "two", "5.3 [DESK-ASK] what the person chose");

        t.hold(t.ask({{"op", "desktop.stop"}}, Who::observer).done() || t.ask({{"op", "desktop.stop"}}, Who::agent).done(), "5.5 [DESK-STOP] any agent may stop them all");
        t.hold(t.state().value("stopped", false), "5.5 [DESK-STOP] it is among the facts");
        t.hold(t.ask({{"op", "desktop.focus"}, {"window", one["window"]}}, Who::administrator).error == "refused", "5.5 [DESK-STOP] what changes something is refused");
        t.hold(!t.ask({{"op", "desktop.go_on"}}, Who::administrator).done(), "5.5 [DESK-STOP] that they go on is the person's to say");
        t.hold(t.ask({{"op", "desktop.go_on"}}).done() && !t.state().value("stopped", true), "5.5 [DESK-STOP] and they say it");
    }

    // §6
    if (has(Part::past)) {
        t.hold(t.sooner([&] {
            const auto log = t.ask({{"op", "desktop.log"}}).data.value("log", Json::array());
            return !log.empty() && std::ranges::all_of(log, [](const Json& each) { return !each.value("words", "").empty() && each.contains("actor") && each.contains("number") && each.contains("outcome"); });
        }), "6.1 [DESK-LOG] what was done, in words, and by whom");
        const auto moments = t.ask({{"op", "desktop.past"}}).data.value("moments", Json::array());
        t.hold(!moments.empty() && t.ask({{"op", "desktop.past"}, {"version", moments.empty() ? Json(0) : moments.back()["version"]}}).data.contains("windows"), "6.2 [DESK-PAST] the desktop as it was");
        t.hold(t.ask({{"op", "desktop.past"}, {"version", 0}}).error == "not-found", "6.2 [DESK-PAST] a moment that is not kept");
    }

    // Last: what the person is asked about, which stands before them until they have answered; and what is not taken back.
    t.hold(t.ask({{"op", "desktop.input"}, {"window", one["window"]}, {"does", {{{"point", {20, 20}}}}}}, Who::agent).exit != 0, "4.3 [DESK-INPUT] an agent is asked about first");
    const auto asks_first = [&](std::string_view clause, Json request) {
        t.hold(t.ask(request).exit == 2, std::format("{} it asks first", clause));
        request["answer"] = "yes";
        return t.ask(request).done();
    };
    t.hold(asks_first("4.2 [DESK-CLOSE]", {{"op", "desktop.close"}, {"window", two["window"]}}) && t.sooner([&] { return harness.was_asked_to_close("Two"); }), "4.2 [DESK-CLOSE] the program is asked");
    t.hold(asks_first("4.2 [DESK-CLOSE]", {{"op", "desktop.dismiss"}, {"program", two["run"]}}) && t.sooner([&] { return !t.window("Two").is_object(); }), "4.2 [DESK-CLOSE] one that does not go is let go");
    if (harness.opens("Two")) t.hold(t.sooner([&] { const auto again = t.window("Two"); return again.is_object() && again["window"] != two["window"] && again["run"] != two["run"]; }), "3.1 [DESK-STATE] a number is not used again");
    return report;
}

}  // namespace opendesk::conformance
