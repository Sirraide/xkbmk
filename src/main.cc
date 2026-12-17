#include "Editor.hh"

#include <base/Clopts.hh>

using namespace xkbmk;

int main(int Argc, char** Argv) {
    using Options = base::cmd::clopts<
        base::cmd::flag<"--preview", "Preview the active Wayland keyboard layout">,
        base::cmd::help<>
    >;

    auto Parsed = Options::parse(Argc, Argv, [](std::string&& Message) -> bool {
        std::println(stderr, "xkbmk: {}", Message);
        std::exit(2);
    });

    auto EditorMode = not Parsed.get<"--preview">();
    return Editor::Run(Argv[0], EditorMode);
}
