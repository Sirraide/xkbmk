#include "Document.hh"
#include "LayoutSource.hh"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QUrl>
#include <QUuid>
#include <xkbcommon/xkbcommon.h>

using namespace xkbmk;

namespace {
constexpr auto Portal = "org.freedesktop.portal.Desktop";
constexpr auto Desktop = "/org/freedesktop/portal/desktop";
constexpr auto Request = "org.freedesktop.portal.Request";
constexpr auto FolderKey = "Files/LastFolder";

void RememberFolder(const QString& Path) {
    QSettings{}.setValue(FolderKey, QFileInfo(Path).absolutePath());
}

auto FormatExtension(bool Exporting) -> QString {
    return Exporting ? QString{} : QStringLiteral(".kb.json");
}
} // namespace

void xkbmk::LayoutSource::ChooseFile(const QString& Operation) {
    if (not EditorMode or not PendingOperation.isEmpty()) return;

    auto Bus = QDBusConnection::sessionBus();
    auto Token = QStringLiteral("xkbmk_") + QUuid::createUuid().toString(QUuid::Id128);
    auto Sender = Bus.baseService().mid(1).replace(QChar{u'.'}, QChar{u'_'});
    RequestPath = QStringLiteral("%1/request/%2/%3").arg(Desktop, Sender, Token);
    if (not Bus.connect(Portal, RequestPath, Request, "Response", this, SLOT(FileChosen(uint,QVariantMap)))) {
        Show(QStringLiteral("The native file chooser is unavailable."));
        if (Operation == "save") FinishSave(false);
        return;
    }

    PendingOperation = Operation;
    Window->setProperty("fileBusy", true);
    auto Folder = QSettings{}.value(FolderKey, QDir::homePath()).toString();
    if (not QFileInfo(Folder).isDir()) Folder = QDir::homePath();
    auto EncodedFolder = QFile::encodeName(Folder);
    EncodedFolder.append('\0');
    QVariantMap Options{{"handle_token", Token}, {"current_folder", EncodedFolder}, {"modal", true}};
    auto Opening = Operation == "open";
    auto Exporting = Operation == "export";
    if (not Opening) {
        auto Name = Document->Name;
        Name.replace(QChar{u'/'}, QChar{u'_'});
        if (Exporting and not Document->Id.isEmpty()) {
            Name = Document->Id;
        } else if (Exporting) {
            static QRegularExpression Regex(QStringLiteral("[^a-z0-9_-]+"));
            Name = Name.toLower().replace(Regex, QStringLiteral("_"));
            if (Name.isEmpty() or not Name.front().isLetter()) Name.prepend(QStringLiteral("layout_"));
        }
        Options.insert("current_name", Name + FormatExtension(Exporting));
    }

    auto Message = QDBusMessage::createMethodCall(
        Portal,
        Desktop,
        "org.freedesktop.portal.FileChooser",
        Opening ? "OpenFile" : "SaveFile"
    );

    Message << QString{}
            << QString::fromLatin1(
                   Opening   ? "Open Keyboard Layout"
                 : Exporting ? "Export XKB Symbols"
                             : "Save Keyboard Layout"
               )
            << Options;

    auto Reply = Bus.call(Message, QDBus::Block, 5'000);
    if (Reply.type() == QDBusMessage::ErrorMessage) FileChosen(2, {});
}

void xkbmk::LayoutSource::FileChosen(uint Response, const QVariantMap& Results) {
    QDBusConnection::sessionBus().disconnect(
        Portal,
        RequestPath,
        Request,
        "Response",
        this,
        SLOT(FileChosen(uint, QVariantMap))
    );

    RequestPath.clear();
    auto Operation = std::exchange(PendingOperation, {});
    Window->setProperty("fileBusy", false);
    if (Response != 0) {
        if (Response != 1) Show(QStringLiteral("The native file chooser could not complete the request."));
        if (Operation == "save") FinishSave(false);
        return;
    }

    auto Uris = Results.value("uris").toStringList();
    if (Uris.size() != 1 or not QUrl(Uris.front()).isLocalFile()) {
        Show(QStringLiteral("Select a local file."));
        if (Operation == "save") FinishSave(false);
        return;
    }

    auto Path = QUrl(Uris.front()).toLocalFile();
    RememberFolder(Path);
    if (Operation == "open") {
        ReadFile(Path);
        return;
    }

    auto Extension = FormatExtension(Operation == "export");
    if (not Extension.isEmpty() and not Path.endsWith(Extension, Qt::CaseInsensitive)) {
        Path += Extension;
        auto Info = QFileInfo(Path);
        if (Info.exists() or Info.isSymLink()) {
            AskToOverwrite(Operation, Path);
            return;
        }
    }

    WriteFile(Path, Operation == "export");
}

void xkbmk::LayoutSource::OpenFile() {
    ChooseFile(QStringLiteral("open"));
}

void xkbmk::LayoutSource::ReadFile(const QString& Path) {
    QFile File(Path);
    if (not File.open(QIODevice::ReadOnly)) {
        Show(File.errorString());
        return;
    }

    auto Data = File.readAll();
    if (File.error() != QFileDevice::NoError) {
        Show(File.errorString());
        return;
    }

    if (Path.endsWith(FormatExtension(false), Qt::CaseInsensitive)) {
        auto Layout = ReadDocument(Data);
        if (not Layout) {
            Show(QString::fromStdString(Layout.error()));
            return;
        }
        LoadDocument(std::move(Layout).value());
        OriginalPath = Path;
        return;
    }

    xkb_keymap* Keymap = nullptr;
    if (Data.trimmed().startsWith("default partial alphanumeric_keys modifier_keys keypad_keys")) {
        auto Symbols = CompileSymbols(Context, Data);
        if (Symbols) Keymap = Symbols.value();
    } else {
        Keymap = xkb_keymap_new_from_buffer(
            Context,
            Data.constData(),
            static_cast<std::size_t>(Data.size()),
            XKB_KEYMAP_FORMAT_TEXT_V1,
            XKB_KEYMAP_COMPILE_NO_FLAGS
        );
    }

    if (not Keymap) {
        Show(QStringLiteral("Could not load the XKB keymap or symbols file."));
        return;
    }

    if (ImportedMap) xkb_keymap_unref(ImportedMap);
    ImportedMap = Keymap;
    auto Count = xkb_keymap_num_layouts(Keymap);
    if (Count == 1) {
        OpenGroup(0);
        return;
    }

    QStringList Groups;
    for (unsigned Index = 0; Index < Count; ++Index) {
        auto Name = QString::fromUtf8(xkb_keymap_layout_get_name(Keymap, Index));
        Groups.append(Name.isEmpty() ? QStringLiteral("Layout %1").arg(Index + 1) : Name);
    }

    Window->setProperty("importGroups", Groups);
    QMetaObject::invokeMethod(Window, "showGroupPicker");
}

void xkbmk::LayoutSource::OpenGroup(int GroupIndex) {
    if (not ImportedMap) return;
    auto* Keymap = std::exchange(ImportedMap, nullptr);
    defer { xkb_keymap_unref(Keymap); };

    if (GroupIndex < 0 or static_cast<unsigned>(GroupIndex) >= xkb_keymap_num_layouts(Keymap))
        return;

    auto Snapshot = CaptureLayout(Keymap, static_cast<unsigned>(GroupIndex));
    if (Snapshot.Name.isEmpty()) {
        Show(QStringLiteral("Could not copy the imported XKB group."));
        return;
    }

    LoadDocument(std::move(Snapshot));
}

void xkbmk::LayoutSource::Save(bool SaveAs) {
    if (not Document) return;
    if (not SavePath.isEmpty() and not SaveAs) WriteFile(SavePath, false);
    else if (SavePath.isEmpty() and not OriginalPath.isEmpty()) AskToOverwrite("save", OriginalPath);
    else ChooseFile(QStringLiteral("save"));
}

void xkbmk::LayoutSource::Export() {
    if (not Document) return;
    if (ExportPath.isEmpty()) ChooseFile(QStringLiteral("export"));
    else AskToOverwrite("export", ExportPath);
}

void xkbmk::LayoutSource::AskToOverwrite(const QString& Operation, const QString& Path) {
    ConfirmOperation = Operation;
    ConfirmPath = Path;
    Window->setProperty("confirmationPath", Path);
    Window->setProperty("confirmExport", Operation == "export");
    QMetaObject::invokeMethod(Window, "showOverwritePrompt");
}

void xkbmk::LayoutSource::ConfirmFile(bool ChooseAnother) {
    auto Operation = std::exchange(ConfirmOperation, {});
    auto Path = std::exchange(ConfirmPath, {});
    if (ChooseAnother) ChooseFile(Operation);
    else WriteFile(Path, Operation == "export");
}

void xkbmk::LayoutSource::WriteFile(const QString& Path, bool Exporting) {
    if (not Document) return;
    if (Exporting) {
        if (not ValidLayoutId(QFileInfo(Path).fileName())) {
            Show(QStringLiteral("Use an extensionless XKB layout ID, such as my_layout, as the export filename."));
            return;
        }
    }

    auto Data = Exporting ? ExportDocument(Context, *Document) : Result<QByteArray>{WriteDocument(*Document)};
    if (not Data) {
        Show(QString::fromStdString(Data.error()));
        if (not Exporting) FinishSave(false);
        return;
    }

    QSaveFile File(Path);
    if (
        not File.open(QIODevice::WriteOnly) or
        File.write(Data.value()) != Data.value().size() or
        not File.commit()
    ) {
        Show(File.errorString());
        if (not Exporting) FinishSave(false);
        return;
    }

    if (Exporting) ExportPath = Path;
    else {
        SavePath = Path;
        OriginalPath.clear();
        SavedDocument = *Document;
        RefreshDirty();
    }

    RememberFolder(Path);
    Show(QStringLiteral("%1 — %2").arg(Document->Name, Exporting ? QStringLiteral("Exported") : QStringLiteral("Saved")));
    if (not Exporting) FinishSave(true);
}

void xkbmk::LayoutSource::FinishSave(bool Success) {
    QMetaObject::invokeMethod(Window, "finishSave", Q_ARG(QVariant, QVariant{Success}));
}
