#pragma once

#include "Keyboard.hh"

#include <QObject>
#include <QPointer>

struct wl_display;
struct wl_keyboard;
struct wl_registry;
struct wl_seat;
struct xkb_context;
struct xkb_state;
struct xkb_compose_state;

namespace xkbmk {
class LayoutSource : public QObject {
    LIBBASE_IMMOVABLE(LayoutSource);
    Q_OBJECT

    // A Wayland seat groups input devices for one user, such as a keyboard and pointer.
    struct Seat {
        uint32_t Name;
        wl_seat* Handle;
        bool HasKeyboard = false;
    };

    xkb_context* Context;
    wl_registry* Registry = nullptr;
    wl_keyboard* Keyboard = nullptr;
    xkb_keymap* Map = nullptr;
    std::vector<Seat> Seats;
    std::optional<LayoutSnapshot> Document;
    LayoutSnapshot OriginalDocument, SavedDocument;
    std::optional<std::size_t> EditedKey;
    std::optional<std::size_t> Active;
    std::optional<unsigned> Group;
    bool ResetDraft = false;
    bool Focused = false;
    bool PublishedFocus = false;
    bool EditorMode;

    QObject* Window = nullptr;
    QString SavePath, ExportPath, OriginalPath;
    QString PendingOperation, RequestPath, ConfirmOperation, ConfirmPath;
    xkb_keymap* ImportedMap = nullptr;

    QPointer<QObject> TestField;
    xkb_state* TestState = nullptr;
    xkb_compose_state* TestCompose = nullptr;
    std::vector<u32> TestPressedKeys;

public:
    LayoutSource(bool EditorMode, xkb_context* Context);
    ~LayoutSource() override;

    void Start(QObject& View, wl_display* Display);

    Q_INVOKABLE auto BeginKeyEdit(int Index) -> QVariantList;
    Q_INVOKABLE auto CommitKeyEdit(const QVariantMap& Changes) -> bool;
    Q_INVOKABLE auto DeleteLocalLayout(const QString& Id) -> QString;
    Q_INVOKABLE auto DescribeCodepoint(const QString& Text) -> QVariantMap;
    Q_INVOKABLE auto InstallDefaults() const -> QVariantMap;
    Q_INVOKABLE auto InstallLayout(
        const QString& Id,
        const QString& Description,
        const QString& Abbreviation,
        bool ReplaceConfirmed
    ) -> QVariantMap;

    Q_INVOKABLE auto InstalledMetadata(const QString& Id) const -> QVariantMap;
    Q_INVOKABLE auto LocalLayouts() const -> QVariantMap;
    Q_INVOKABLE auto OpenSystemLayout(const QString& Layout, const QString& Variant) -> QString;
    Q_INVOKABLE auto ResetKeyEdit() -> QVariantList;
    Q_INVOKABLE auto StartLayoutTest(QObject* Field) -> QString;
    Q_INVOKABLE auto SystemLayouts() const -> QVariantList;
    Q_INVOKABLE void ConfirmFile(bool ChooseAnother);
    Q_INVOKABLE void Export();
    Q_INVOKABLE void NewBlankLayout();
    Q_INVOKABLE void OpenFile();
    Q_INVOKABLE void OpenGroup(int GroupIndex);
    Q_INVOKABLE void Save(bool SaveAs = false);
    Q_INVOKABLE void SetKeyboardFont(const QString& Family);
    Q_INVOKABLE void SetLayoutId(const QString& Id);
    Q_INVOKABLE void SetLayoutName(const QString& Name);
    Q_INVOKABLE void StopLayoutTest();
    Q_INVOKABLE void UseCurrentLayout();

    static auto KeyboardFont() -> QString;

protected:
    bool eventFilter(QObject* Object, QEvent* Event) override;

private slots:
    void FileChosen(uint Response, const QVariantMap& Results);

private:
    auto EditRows(const LayoutSnapshot& Layout) const -> QVariantList;
    void AskToOverwrite(const QString& Operation, const QString& Path);
    void ChooseFile(const QString& Operation);
    void DropKeyboard();
    void FinishSave(bool Success);
    void LoadDocument(LayoutSnapshot Snapshot);
    void ReadFile(const QString& Path);
    void Refresh();
    void RefreshDirty();
    void ReleaseTestKeys();
    void SelectSeat();
    void Show(QString Status, bool Clear = false);
    void Stop();
    void WriteFile(const QString& Path, bool Exporting);
    static void ReleaseSeat(wl_seat* Handle);
};
} // namespace xkbmk
