#include "Editor.hh"

#include <base/Clopts.hh>

using namespace xkbmk;
using namespace std::literals;

int main(int Argc, char** Argv) {
    using Options = base::cmd::clopts<
        base::cmd::flag<"--preview", "Preview the active Wayland keyboard layout; implied if the executable is renamed to 'xkbdisplay'">,
        base::cmd::help<>>;

    auto Parsed = Options::parse(Argc, Argv, [](std::string&& Message) -> bool {
        std::println(stderr, "xkbmk: {}", Message);
        std::exit(2);
    });

    auto EditorMode = not Parsed.get<"--preview">() and not std::string_view{Argv[0]}.ends_with("xkbdisplay"sv);
    return Editor::Run(Argv[0], EditorMode);
}
