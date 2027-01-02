#include "noteeditor.h"
#include "SelectionMenuIcons.h"
#include "blop_diag.h"
#include "blop_dialogs.h"
#include "blop_inwindow_menu.h"
#include "blop_theme.h"
#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeySequence>
#include <QStandardPaths>
#include <QMenu>
#include <QMessageBox>
#include <QPointer>
#include <QShortcut>
#include <QVBoxLayout>
#include "UIStyles.h"
#ifdef Q_OS_ANDROID
#include "androidcontentpicker.h"
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#endif

NoteEditor::NoteEditor(QWidget *parent) : QWidget(parent) {
    setupUi();
    setupShortcuts();
}

void NoteEditor::setupUi() {
    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    canvas_ = new MultiPageNoteView(this);
    layout->addWidget(canvas_);

    canvas_->onSaveRequested = [this](Note *n) {
        if (onSaveRequested)
            onSaveRequested(n);
    };
}

void NoteEditor::showOverflowMenuFromAnchor(QWidget *anchor) {
    BlopDiag::recordUiAction(QStringLiteral("note_overflow"));

#ifdef Q_OS_ANDROID
    {
        // QMenu spawns a top-level QWindow whose backing store allocation runs
        // QOpenGLContext::makeCurrent. Combined with QtAndroidAccessibility
        // holding the EGL surface on Android 16 this triggers the deadlock
        // protector and aborts the process (verified by tombstone v3.16.7).
        // Route to the in-window QFrame menu replacement on Android.
        QPointer<NoteEditor> safeNote(this);
        QList<BlopInWindowMenu::Item> items;
        items.append({QStringLiteral("Seitenlayout…"),
                      SelectionMenuIcons::pageLayoutIcon(),
                      [safeNote]() {
                          if (safeNote && safeNote->canvas_)
                              safeNote->canvas_->openPageLayoutForVisiblePage();
                      },
                      false, false});
        items.append({QStringLiteral("Seiten verwalten…"),
                      SelectionMenuIcons::pageLayoutIcon(),
                      [safeNote]() {
                          if (safeNote && safeNote->onOpenPageManagerRequested)
                              safeNote->onOpenPageManagerRequested();
                      },
                      false, false});
        items.append({QStringLiteral("Optionen && Tags…"),
                      SelectionMenuIcons::gearIcon(),
                      [safeNote]() {
                          if (safeNote && safeNote->onOpenNoteOptionsRequested)
                              safeNote->onOpenNoteOptionsRequested();
                      },
                      false, false});

        items.append({QString(), QIcon(), {}, false, true});
        items.append({QStringLiteral("Als PDF exportieren"),
                      SelectionMenuIcons::pdfDocIcon(),
                      [safeNote]() {
                          if (!safeNote || !safeNote->canvas_) return;
                          // SAF: user chooses the destination; we render into a
                          // cache file and publish it into the picked URI.
                          const QString name =
                              (safeNote->note_ && !safeNote->note_->title.isEmpty()
                                   ? safeNote->note_->title
                                   : QStringLiteral("Blop")) +
                              QStringLiteral(".pdf");
                          AndroidContentPicker::instance().pickSave(
                              QStringLiteral("application/pdf"), name,
                              [safeNote](const QString &cachePath) {
                                  if (cachePath.isEmpty() || !safeNote ||
                                      !safeNote->canvas_)
                                      return;
                                  const bool ok =
                                      safeNote->canvas_->exportNoteToPdf(cachePath);
                                  if (ok)
                                      AndroidContentPicker::instance().finishSave(
                                          cachePath);
                                  BlopDialogs::notify(
                                      safeNote,
                                      ok ? QStringLiteral("Exportiert")
                                         : QStringLiteral("Fehler"),
                                      ok ? QStringLiteral("PDF gespeichert.")
                                         : QStringLiteral(
                                               "PDF konnte nicht gespeichert werden."));
                              });
                      },
                      false, false});
        items.append({QStringLiteral("Als Markdown exportieren"),
                      SelectionMenuIcons::pdfDocIcon(),
                      [safeNote]() {
                          if (!safeNote || !safeNote->canvas_) return;
                          const QString name =
                              (safeNote->note_ && !safeNote->note_->title.isEmpty()
                                   ? safeNote->note_->title
                                   : QStringLiteral("Blop")) +
                              QStringLiteral(".md");
                          AndroidContentPicker::instance().pickSave(
                              QStringLiteral("text/markdown"), name,
                              [safeNote](const QString &cachePath) {
                                  if (cachePath.isEmpty() || !safeNote ||
                                      !safeNote->canvas_)
                                      return;
                                  const bool ok =
                                      safeNote->canvas_->exportNoteToMarkdown(cachePath);
                                  if (ok)
                                      AndroidContentPicker::instance().finishSave(
                                          cachePath);
                                  BlopDialogs::notify(
                                      safeNote,
                                      ok ? QStringLiteral("Exportiert")
                                         : QStringLiteral("Fehler"),
                                      ok ? QStringLiteral("Markdown gespeichert.")
                                         : QStringLiteral(
                                               "Markdown konnte nicht gespeichert werden."));
                              });
                      },
                      false, false});
        items.append({QStringLiteral("Als Bild exportieren"),
                      SelectionMenuIcons::screenshotIcon(),
                      [safeNote]() {
                          if (!safeNote || !safeNote->canvas_) return;
                          // One PNG per SAF pick: export the visible page.
                          const int page = safeNote->canvas_->currentPageIndex();
                          const QString name =
                              (safeNote->note_ && !safeNote->note_->title.isEmpty()
                                   ? safeNote->note_->title
                                   : QStringLiteral("Blop")) +
                              QStringLiteral("_S%1.png").arg(page + 1);
                          AndroidContentPicker::instance().pickSave(
                              QStringLiteral("image/png"), name,
                              [safeNote, page](const QString &cachePath) {
                                  if (cachePath.isEmpty() || !safeNote ||
                                      !safeNote->canvas_)
                                      return;
                                  const bool ok =
                                      safeNote->canvas_->exportPageToPng(page, cachePath);
                                  if (ok)
                                      AndroidContentPicker::instance().finishSave(
                                          cachePath);
                                  BlopDialogs::notify(
                                      safeNote,
                                      ok ? QStringLiteral("Exportiert")
                                         : QStringLiteral("Fehler"),
                                      ok ? QStringLiteral("Seite als Bild gespeichert.")
                                         : QStringLiteral(
                                               "Bild konnte nicht gespeichert werden."));
                              });
                      },
                      false, false});
        items.append({QStringLiteral("PDF importieren"),
                      SelectionMenuIcons::importIcon(),
                      [safeNote]() {
                          if (!safeNote || !safeNote->canvas_) return;
                          AndroidContentPicker::instance().pickOpen(
                              {QStringLiteral("application/pdf")},
                              [safeNote](const QString &localPath) {
                                  if (localPath.isEmpty() || !safeNote || !safeNote->canvas_)
                                      return;
                                  const bool ok = safeNote->canvas_->importPdfPages(localPath);
                                  BlopDialogs::notify(
                                      safeNote,
                                      ok ? QStringLiteral("Importiert")
                                         : QStringLiteral("Fehler"),
                                      ok ? QStringLiteral(
                                               "PDF wurde seitenweise importiert.\n"
                                               "Jede PDF-Seite erscheint als eigene Notizseite.")
                                         : QStringLiteral(
                                               "PDF konnte nicht importiert werden.\n"
                                               "Bitte stelle sicher, dass Qt mit "
                                               "PDF-Unterstützung kompiliert ist."));
                              });
                      },
                      false, false});

        QPoint pos;
        if (anchor && anchor->isVisible())
            pos = anchor->mapToGlobal(QPoint(0, anchor->height() + 4));
        else
            pos = QCursor::pos();
        BlopInWindowMenu::show(this, pos, items);
        return;
    }
#endif

    // Desktop: dasselbe In-Window-Menue wie ueberall sonst — Karte mit
    // Lucide-Glyphen, Sektions-Headern, Origin-Bloom vom Ankerpunkt.
    // (Das fruehere native QMenu wirkte flach und ungestylt.)
    QPointer<NoteEditor> safe(this);

    QList<BlopInWindowMenu::Item> items;
    auto addItem = [&items](const QString &label, const QString &glyph,
                            std::function<void()> handler) {
        BlopInWindowMenu::Item it;
        it.label = label;
        it.glyph = glyph;
        it.handler = std::move(handler);
        items.append(it);
    };
    auto addSep = [&items]() {
        BlopInWindowMenu::Item it;
        it.separator = true;
        items.append(it);
    };

    addItem(QStringLiteral("Seitenlayout…"), QStringLiteral("file"),
            [safe]() {
                if (safe && safe->canvas_)
                    safe->canvas_->openPageLayoutForVisiblePage();
            });
    addItem(QStringLiteral("Seiten verwalten…"), QStringLiteral("pages"),
            [safe]() {
                if (safe && safe->onOpenPageManagerRequested)
                    safe->onOpenPageManagerRequested();
            });
    addItem(QStringLiteral("Optionen & Tags…"), QStringLiteral("gear"),
            [safe]() {
                if (safe && safe->onOpenNoteOptionsRequested)
                    safe->onOpenNoteOptionsRequested();
            });

    addSep();
    addItem(QStringLiteral("An Breite anpassen"), QStringLiteral("fit_width"),
            [safe]() {
                if (safe && safe->canvas_)
                    safe->canvas_->fitToWidth();
            });
    addItem(QStringLiteral("Ganze Seite / Inhalt"), QStringLiteral("fit_page"),
            [safe]() {
                if (safe && safe->canvas_)
                    safe->canvas_->fitPage();
            });

    addSep();
    addItem(QStringLiteral("Als PDF exportieren"),
            QStringLiteral("file_output"), [safe]() {
        if (!safe)
            return;
        const QString suggested =
            QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
            QLatin1Char('/') +
            (safe->note_ && !safe->note_->title.isEmpty() ? safe->note_->title
                                                         : QStringLiteral("Notiz")) +
            QStringLiteral(".pdf");
        QString path = QFileDialog::getSaveFileName(
            safe->window(), QStringLiteral("Als PDF exportieren"), suggested,
            QStringLiteral("PDF Dokument (*.pdf)"));
        if (path.isEmpty() || !safe || !safe->canvas_)
            return;
        if (!path.endsWith(QLatin1String(".pdf"), Qt::CaseInsensitive))
            path += QStringLiteral(".pdf");
        const bool ok = safe->canvas_->exportNoteToPdf(path);
        BlopDialogs::notify(
            safe, ok ? QStringLiteral("Exportiert")
                     : QStringLiteral("Fehler"),
            ok ? QStringLiteral("PDF wurde gespeichert!")
               : QStringLiteral("PDF konnte nicht gespeichert werden."));
    });
    addItem(QStringLiteral("Als Markdown exportieren"),
            QStringLiteral("file"), [safe]() {
        if (!safe)
            return;
        QString path = QFileDialog::getSaveFileName(
            safe, QStringLiteral("Als Markdown exportieren"),
            safe->note_ ? safe->note_->title + ".md" : "Notiz.md",
            QStringLiteral("Markdown (*.md)"));
        if (path.isEmpty() || !safe || !safe->canvas_)
            return;
        const bool ok = safe->canvas_->exportNoteToMarkdown(path);
        BlopDialogs::notify(
            safe, ok ? QStringLiteral("Exportiert")
                     : QStringLiteral("Fehler"),
            ok ? QStringLiteral("Markdown wurde gespeichert!")
               : QStringLiteral("Markdown konnte nicht gespeichert werden."));
    });
    addItem(QStringLiteral("Als Bild exportieren"), QStringLiteral("image"),
            [safe]() {
        if (!safe)
            return;
        QString path = QFileDialog::getSaveFileName(
            safe, QStringLiteral("Als Bild exportieren"),
            safe->note_ ? safe->note_->title + ".png" : "Notiz.png",
            QStringLiteral("Bilder (*.png *.jpg)"));
        if (path.isEmpty() || !safe || !safe->canvas_)
            return;
        const bool ok = safe->canvas_->exportNoteToPng(path);
        BlopDialogs::notify(
            safe, ok ? QStringLiteral("Exportiert")
                     : QStringLiteral("Fehler"),
            ok ? QStringLiteral("Bild wurde gespeichert!")
               : QStringLiteral("Bild konnte nicht gespeichert werden."));
    });

    addSep();
    addItem(QStringLiteral("PDF importieren"), QStringLiteral("file_input"),
            [safe]() {
        if (!safe)
            return;
        QString path = QFileDialog::getOpenFileName(
            safe->window(), QStringLiteral("PDF importieren"), QString(),
            QStringLiteral("PDF Dokument (*.pdf)"));
        if (path.isEmpty() || !safe || !safe->canvas_)
            return;
        const bool ok = safe->canvas_->importPdfPages(path);
        BlopDialogs::notify(
            safe, ok ? QStringLiteral("Importiert")
                     : QStringLiteral("Fehler"),
            ok ? QStringLiteral(
                    "PDF wurde seitenweise importiert.\nJede PDF-Seite "
                    "erscheint als eigene Notizseite.")
               : QStringLiteral(
                    "PDF konnte nicht importiert werden.\n"
                    "Die Datei ist ungültig, oder dieser Build hat keine "
                    "PDF-Unterstützung."));
    });

    QPoint pos;
    if (anchor && anchor->isVisible())
        pos = anchor->mapToGlobal(
            QPoint(anchor->width(), anchor->height() + 4));
    else
        pos = QCursor::pos();
    BlopInWindowMenu::show(this, pos, items, BlopOverlay::Context::Editor);
}

void NoteEditor::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
}

void NoteEditor::setupShortcuts() {
    new QShortcut(QKeySequence::Save, this, [this]() {
        // Harvest scene → note (incl. ruler compass/size) before force-save.
        if (canvas_)
            canvas_->flushStickyNoteSync();
        if (onSaveRequested && note_) {
            setProperty("forceSave", true);
            onSaveRequested(note_);
        }
    });

    // Delete/Backspace for canvas objects is handled in MultiPageNoteView so
    // typing in a text box (or formula editor) keeps the keys.

    // Tool shortcuts (P/E/H/M/V/T) live in MainWindow so Favorites-rail
    // selection and ToolManager stay in sync — avoid a second parallel map.
}

void NoteEditor::setNote(Note *note) {
    note_ = note;
    canvas_->setNote(note);
#ifdef Q_OS_ANDROID
    // Open every note at "A4 fits viewport" on phones. requestAutoFit() is a
    // no-op once the user has manually pinch/wheel-zoomed in this session.
    if (canvas_)
        canvas_->requestAutoFit();
#endif
}
