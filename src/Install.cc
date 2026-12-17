#include "Document.hh"
#include "LayoutSource.hh"

#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

namespace {
auto UserXkbRoot() -> QString {
    auto Config = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    return Config.isEmpty() ? QString{} : QDir(Config).filePath("xkb");
}

auto ValidId(const QString& Id) -> bool {
    static const QRegularExpression Pattern(QStringLiteral("^[A-Za-z][A-Za-z0-9_-]*\\z"));
    return Pattern.match(Id).hasMatch();
}

auto ReadLocalFile(const QString& Path) -> Result<std::optional<QByteArray>> {
    QFileInfo Info(Path);
    if (Info.isSymLink() or (Info.exists() and not Info.isFile()))
        return Error("Refusing to replace a symbolic link or non-regular file: {}.", Path.toStdString());
    if (not Info.exists()) return std::optional<QByteArray>{};

    QFile File(Path);
    if (not File.open(QIODevice::ReadOnly)) return Error("{}", File.errorString().toStdString());
    auto Data = File.readAll();
    if (File.error() != QFileDevice::NoError) return Error("{}", File.errorString().toStdString());
    return std::optional<QByteArray>{std::move(Data)};
}

auto ParseRegistry(const std::optional<QByteArray>& Data) -> Result<QDomDocument> {
    QDomDocument Registry;
    if (Data) {
        auto Parsed = Registry.setContent(*Data);
        if (not Parsed or Registry.documentElement().tagName() != "xkbConfigRegistry")
            return Error("Could not read the local evdev.xml registry.");
    } else {
        Registry.appendChild(Registry.createProcessingInstruction("xml", "version=\"1.0\" encoding=\"UTF-8\""));
        auto Root = Registry.createElement("xkbConfigRegistry");
        Root.setAttribute("version", "1.1");
        Registry.appendChild(Root);
    }
    return Registry;
}

auto ReadLocalRegistry() -> Result<QDomDocument> {
    auto Root = UserXkbRoot();
    if (Root.isEmpty()) return Error("The user configuration directory is unavailable.");
    return ParseRegistry(Try(ReadLocalFile(Root + "/rules/evdev.xml")));
}

auto FindConfig(const QDomDocument& Registry, const QString& Id) -> QDomElement {
    auto Layouts = Registry.documentElement().firstChildElement("layoutList");
    for (auto Layout = Layouts.firstChildElement("layout"); not Layout.isNull();
         Layout = Layout.nextSiblingElement("layout")) {
        auto Config = Layout.firstChildElement("configItem");
        if (Config.firstChildElement("name").text() == Id) return Config;
    }
    return {};
}

void UpdateField(QDomElement& Config, const QString& Field, const QString& Value, const QString& After) {
    auto Previous = Config.firstChildElement(Field);
    if (Value.isEmpty()) {
        if (not Previous.isNull()) Config.removeChild(Previous);
        return;
    }
    auto Registry = Config.ownerDocument();
    auto Entry = Registry.createElement(Field);
    Entry.appendChild(Registry.createTextNode(Value));
    if (Previous.isNull()) Config.insertAfter(Entry, Config.firstChildElement(After));
    else Config.replaceChild(Entry, Previous);
}

auto EnsureDirectory(const QString& Path) -> Result<> {
    QFileInfo Info(Path);
    if (Info.isSymLink() or (Info.exists() and not Info.isDir()))
        return Error("Expected an XKB directory at {}.", Path.toStdString());
    if (not Info.exists() and not QDir{}.mkpath(Path))
        return Error("Could not create {}.", Path.toStdString());
    return {};
}

auto StageFile(QSaveFile& File, const QByteArray& Data) -> Result<> {
    if (not File.open(QIODevice::WriteOnly) or File.write(Data) != Data.size())
        return Error("{}", File.errorString().toStdString());
    return {};
}

auto RemoveLayout(const QString& Id) -> Result<> {
    if (not ValidId(Id)) return Error("Invalid layout ID.");

    auto Root = UserXkbRoot();
    if (Root.isEmpty()) return Error("The user configuration directory is unavailable.");
    Root = QFileInfo(Root).canonicalFilePath();
    if (Root.isEmpty()) return Error("The user XKB directory does not exist.");

    auto RulesPath = Root + "/rules";
    auto SymbolsPath = Root + "/symbols";
    if (QFileInfo(RulesPath).isSymLink() or QFileInfo(SymbolsPath).isSymLink())
        return Error("The local XKB rules and symbols must be in the user XKB directory.");

    auto RegistryPath = RulesPath + "/evdev.xml";
    auto SymbolPath = SymbolsPath + '/' + Id;
    auto OldRegistry = Try(ReadLocalFile(RegistryPath));
    auto Registry = Try(ParseRegistry(OldRegistry));
    auto Config = FindConfig(Registry, Id);
    if (Config.isNull()) return Error("This layout is no longer registered in the local evdev.xml.");

    auto OldSymbols = Try(ReadLocalFile(SymbolPath));
    auto Layout = Config.parentNode();
    Layout.parentNode().removeChild(Layout);

    // Stage the registry before removing the symbols so a failed update can be reversed.
    QSaveFile RegistryFile(RegistryPath);
    Try(StageFile(RegistryFile, Registry.toByteArray(2)));
    if (OldSymbols and not QFile::remove(SymbolPath))
        return Error("Could not remove the local symbols file: {}.", SymbolPath.toStdString());
    if (RegistryFile.commit()) return {};

    auto Detail = RegistryFile.errorString().toStdString();
    if (OldSymbols) {
        QSaveFile Restore(SymbolPath);
        if (not StageFile(Restore, *OldSymbols) or not Restore.commit())
            return Error("Could not update evdev.xml or restore the previous symbols: {}.", Detail);
    }
    return Error("Could not update evdev.xml: {}.", Detail);
}

auto Install(xkb_context* Context, const LayoutSnapshot& Document, const QString& Id,
             const QString& Description, const QString& Abbreviation, bool ReplaceConfirmed) -> Result<QVariantMap> {
    if (not ValidId(Id)) return Error("Use letters, digits, underscores or hyphens for the layout ID, starting with a letter.");
    if (Description.isEmpty()) return Error("Enter a layout description.");

    auto Root = UserXkbRoot();
    if (Root.isEmpty()) return Error("The user configuration directory is unavailable.");
    Try(EnsureDirectory(QFileInfo(Root).absolutePath()));

    // Resolve only the user's top-level XKB link before checking and opening its contents.
    QFileInfo RootInfo(Root);
    if (RootInfo.isSymLink()) {
        Root = RootInfo.canonicalFilePath();
        if (Root.isEmpty()) return Error("The user XKB symlink does not point to an existing directory.");
    }
    Try(EnsureDirectory(Root));
    Try(EnsureDirectory(Root + "/symbols"));
    Try(EnsureDirectory(Root + "/rules"));

    auto RegistryPath = Root + "/rules/evdev.xml";
    auto SymbolPath = Root + "/symbols/" + Id;
    auto OldRegistry = Try(ReadLocalFile(RegistryPath));
    auto OldSymbols = Try(ReadLocalFile(SymbolPath));
    auto Registry = Try(ParseRegistry(OldRegistry));
    auto Config = FindConfig(Registry, Id);

    if ((not Config.isNull() or OldSymbols) and not ReplaceConfirmed)
        return QVariantMap{{"NeedsConfirmation", true}};

    if (not OldSymbols) {
        auto CanonicalRoot = QFileInfo(Root).canonicalFilePath();
        for (unsigned Index = 0; Index < xkb_context_num_include_paths(Context); ++Index) {
            auto Include = QString::fromLocal8Bit(xkb_context_include_path_get(Context, Index));
            if (QFileInfo(Include).canonicalFilePath() != CanonicalRoot and
                QFileInfo::exists(QDir(Include).filePath("symbols/" + Id)))
                return Error("The layout ID is already used outside your local XKB directory. Choose another ID.");
        }
    }

    auto Installed = Document;
    Installed.Name = Description;
    auto Symbols = MakeSymbols(Installed);
    auto* Map = Try(CompileSymbols(Context, Symbols, Id.toLatin1()));
    defer { xkb_keymap_unref(Map); };
    if (QString::fromUtf8(xkb_keymap_layout_get_name(Map, 0)) != Description)
        return Error("The XKB rules resolve this ID to a different layout. Choose another ID.");

    if (Config.isNull()) {
        auto RootElement = Registry.documentElement();
        auto Layouts = RootElement.firstChildElement("layoutList");
        if (Layouts.isNull()) {
            Layouts = Registry.createElement("layoutList");
            RootElement.insertBefore(Layouts, RootElement.firstChildElement("optionList"));
        }
        auto Layout = Registry.createElement("layout");
        Config = Registry.createElement("configItem");
        auto Name = Registry.createElement("name");
        Name.appendChild(Registry.createTextNode(Id));
        Config.appendChild(Name);
        Layout.appendChild(Config);
        Layouts.appendChild(Layout);
    }

    UpdateField(Config, "shortDescription", Abbreviation, "name");
    UpdateField(Config, "description", Description, Abbreviation.isEmpty() ? "name" : "shortDescription");

    // Stage both writes before committing either destination.
    auto RegistryData = Registry.toByteArray(2);
    if (not QDomDocument{}.setContent(RegistryData))
        return Error("The layout metadata could not be written as valid XML.");
    QSaveFile SymbolFile(SymbolPath), RegistryFile(RegistryPath);
    Try(StageFile(SymbolFile, Symbols));
    Try(StageFile(RegistryFile, RegistryData));
    if (not SymbolFile.commit()) return Error("{}", SymbolFile.errorString().toStdString());
    if (not RegistryFile.commit()) {
        auto Detail = RegistryFile.errorString().toStdString();
        if (OldSymbols) {
            QSaveFile Restore(SymbolPath);
            if (not StageFile(Restore, *OldSymbols) or not Restore.commit())
                return Error("Could not update evdev.xml or restore the previous symbols: {}.", Detail);
        } else if (not QFile::remove(SymbolPath)) {
            return Error("Could not update evdev.xml or remove the new symbols: {}.", Detail);
        }
        return Error("Could not update evdev.xml: {}.", Detail);
    }
    return QVariantMap{};
}
}

auto xkbmk::LayoutSource::LocalLayouts() const -> QVariantMap {
    auto Registry = ReadLocalRegistry();
    if (not Registry) return {{"Error", QString::fromStdString(Registry.error())}};

    QVariantList Entries;
    const auto AddEntry = [&](const QString& Id, const QString& Variant, QString Name) {
        auto Identifier = Variant.isEmpty() ? Id : QStringLiteral("%1 (%2)").arg(Id, Variant);
        if (Name.isEmpty()) Name = Identifier;
        Entries.append(QVariantMap{
            {"Layout", Id},
            {"Variant", Variant},
            {"Name", Name},
            {"Identifier", Identifier},
            {"Pinned", false},
        });
    };

    auto Layouts = Registry.value().documentElement().firstChildElement("layoutList");
    for (auto Layout = Layouts.firstChildElement("layout"); not Layout.isNull();
         Layout = Layout.nextSiblingElement("layout")) {
        auto Config = Layout.firstChildElement("configItem");
        auto Id = Config.firstChildElement("name").text().trimmed();
        if (Id.isEmpty()) continue;

        auto Description = Config.firstChildElement("description").text().trimmed();
        auto Variants = Layout.firstChildElement("variantList");
        auto FirstVariant = Variants.firstChildElement("variant");
        // A name-only parent can register variants of an existing system layout.
        if (not Description.isEmpty() or FirstVariant.isNull()) AddEntry(Id, {}, Description);

        for (auto Variant = FirstVariant; not Variant.isNull(); Variant = Variant.nextSiblingElement("variant")) {
            auto VariantConfig = Variant.firstChildElement("configItem");
            auto VariantId = VariantConfig.firstChildElement("name").text().trimmed();
            if (not VariantId.isEmpty())
                AddEntry(Id, VariantId, VariantConfig.firstChildElement("description").text().trimmed());
        }
    }

    return {{"Entries", Entries}};
}

auto xkbmk::LayoutSource::DeleteLocalLayout(const QString& Id) -> QString {
    if (not EditorMode) return tr("Local layouts can only be deleted in the editor.");
    auto Result = RemoveLayout(Id);
    if (not Result) return QString::fromStdString(Result.error());
    if (InstalledId == Id) InstalledId.clear();
    return {};
}

auto xkbmk::LayoutSource::InstalledMetadata(const QString& Id) const -> QVariantMap {
    if (not ValidId(Id)) return {};
    auto Registry = ReadLocalRegistry();
    if (not Registry) return {};
    auto Config = FindConfig(Registry.value(), Id);
    if (Config.isNull()) return {};
    return {{"Description", Config.firstChildElement("description").text()},
            {"Abbreviation", Config.firstChildElement("shortDescription").text()}};
}

auto xkbmk::LayoutSource::InstallDefaults() const -> QVariantMap {
    if (not Document) return {};
    auto Id = InstalledId;
    if (Id.isEmpty()) {
        auto Slug = Document->Name.toLower().replace(QRegularExpression(QStringLiteral("[^a-z0-9_-]+")), "_");
        Id = "xkbmk_" + Slug;
    }
    auto Values = InstalledMetadata(Id);
    if (Values.isEmpty()) Values.insert("Description", Document->Name);
    Values.insert("Id", Id);
    return Values;
}

auto xkbmk::LayoutSource::InstallLayout(const QString& Id, const QString& Description,
                                       const QString& Abbreviation, bool ReplaceConfirmed) -> QVariantMap {
    if (not EditorMode or not Document) return {{"Error", tr("Open a layout before installing.")}};

    auto Name = Id.trimmed();
    auto Result = Install(Context, *Document, Name, Description.simplified(), Abbreviation.simplified(), ReplaceConfirmed);
    if (not Result) return {{"Error", QString::fromStdString(Result.error())}};

    auto Values = std::move(Result).value();
    if (Values.isEmpty()) {
        InstalledId = Name;
        auto Root = QFile::encodeName(UserXkbRoot());
        auto Paths = std::views::iota(0u, xkb_context_num_include_paths(Context));
        if (std::ranges::none_of(Paths, [&](unsigned Index) {
            return Root == xkb_context_include_path_get(Context, Index);
        })) xkb_context_include_path_append(Context, Root.constData());
    }
    return Values;
}
