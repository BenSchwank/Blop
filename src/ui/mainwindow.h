#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QButtonGroup>
#include <QSet>
#include <functional>
#include <QPointer>
#include <QColor>
#include <QComboBox>
#include <QEvent>
#include <QFileSystemModel>
#include <QFrame>
#include <QIcon>
#include <QLabel>
#include <QPersistentModelIndex>
#include <QPointer>
#include <QLineEdit>
#include <QListView>
#include <QListWidget>
#include <QMainWindow>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSplitter>
#include <QStackedWidget>
#include <QStyledItemDelegate>
#include <QTabWidget>
#include <QTimer>
#include <QToolButton>
#include <QTreeView>
#include <QUrl>
#include <QVector>

#include "cloudstoragestore.h"
#include "canvasview.h"
#include "freegridview.h"
#include "notechromeedge.h"
#include "notemanager.h"
#include "tools/ToolManager.h" // WICHTIG: Include für ToolManager
#include "uiprofilemanager.h"

class QProgressBar;
class QShortcut;
class QVBoxLayout;

// Forward Declarations
class QBoxLayout;
class QFrame;
class QVariantAnimation;
class DocumentTabBar;
class BlopWindowControls;
class FocusTimerChip;
class LibraryTagsPanel;
class LibraryOrgBar;
class LibraryListHeader;
class MainWindow;
class PageManager;
class PageThumbnailSidebar;
class PageBookmarkRail;
class PenPresetBar;
class NoteLeftRail;
class RadialToolbarFab;
class NoteToolbarHost;
class StrukturNoteEditor;
class StudioToolbarDebugPalette;
class MultiPageNoteView;
class ToolPropertiesPanel;
class AllPagesOverlay;
class PhoneLibraryNav;
class PhoneShell;
class LibraryIconRail;
class LibraryDetailPanel;
class LibraryExplorerTree;
class SettingsDialog;
class QSortFilterProxyModel;
class QStandardItemModel;
class QStandardItem;
class QShowEvent;
class QKeyEvent;
struct WebBookmark {
  QString title;
  QUrl url;
};
#ifdef Q_OS_ANDROID
class QQuickView;
class QVBoxLayout;
#endif

#ifdef BLOP_HAS_WEBENGINE
#include <QWebEnginePage>
#ifndef Q_OS_ANDROID
class QWebEngineView;
#endif

class InterceptingWebPage : public QWebEnginePage {
  Q_OBJECT
public:
  explicit InterceptingWebPage(QObject *parent = nullptr) : QWebEnginePage(parent) {}
protected:
  bool acceptNavigationRequest(const QUrl &url, NavigationType type, bool isMainFrame) override;
  QWebEnginePage *createWindow(WebWindowType type) override;
signals:
  void googleLoginRequested();
};
#endif

// --- SidebarNavDelegate ---
class SidebarNavDelegate : public QStyledItemDelegate {
  Q_OBJECT
public:
  explicit SidebarNavDelegate(MainWindow *parent);
  void paint(QPainter *painter, const QStyleOptionViewItem &option,
             const QModelIndex &index) const override;
  QSize sizeHint(const QStyleOptionViewItem &option,
                 const QModelIndex &index) const override;
  bool editorEvent(QEvent *event, QAbstractItemModel *model,
                   const QStyleOptionViewItem &option,
                   const QModelIndex &index) override;

private:
  MainWindow *m_window;
};

// --- ModernButton ---
class ModernButton : public QToolButton {
  Q_OBJECT
  Q_PROPERTY(double buttonScale READ buttonScale WRITE setButtonScale)
public:
  explicit ModernButton(QWidget *parent = nullptr);

  double buttonScale() const { return m_scale; }
  void setButtonScale(double s);

  void setAccentColor(QColor c);
  void setHoverScaleEnabled(bool enabled) { m_hoverScaleEnabled = enabled; }

protected:
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void paintEvent(QPaintEvent *event) override;
  bool hitButton(const QPoint &pos) const override;

private:
  double m_scale;
  QPropertyAnimation *m_anim;
  QColor m_accentColor;
  bool m_hoverScaleEnabled{true};
};

// --- ModernItemDelegate ---
class ModernItemDelegate : public QStyledItemDelegate {
  Q_OBJECT
public:
  explicit ModernItemDelegate(MainWindow *parent);
  void paint(QPainter *painter, const QStyleOptionViewItem &option,
             const QModelIndex &index) const override;
  QSize sizeHint(const QStyleOptionViewItem &option,
                 const QModelIndex &index) const override;
  bool editorEvent(QEvent *event, QAbstractItemModel *model,
                   const QStyleOptionViewItem &option,
                   const QModelIndex &index) override;

private:
  MainWindow *m_window;
};

class MainWindow : public QMainWindow {
  Q_OBJECT
  friend class ModernItemDelegate;
  friend class SidebarNavDelegate;

public:
  MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

  QIcon createModernIcon(const QString &name, const QColor &color);
  QColor currentAccentColor() const { return m_currentAccentColor; }
  ToolManager *toolManager() const { return m_toolManager; }

  bool isTouchMode() const { return m_currentProfile.isTouchOptimized(); }

#ifdef Q_OS_ANDROID
  /// Static method to reset OAuth timer - can be called from GoogleAuthManager
  static void resetOAuthTimer();
#endif

#ifdef Q_OS_ANDROID
  /// Sync Notizen/Study tab visuals (narrow-aware: smaller padding/font on
  /// phones). Called from the free-function syncAndroidHeaderGeometry on
  /// every resize, and from onModeChanged on tab switches.
  void applyAndroidTabStyles(int index);
#endif

  void showContextMenu(const QPoint &globalPos, const QModelIndex &index,
                       bool explorerExtras = false);
  void startRename(const QModelIndex &index);

  // Set by AndroidTileDelegate::editorEvent when the user taps the
  // three-dots pill on a Welcome tile so the QListView::clicked handler
  // knows to skip opening the note (which would otherwise occlude the
  // menu). Declared unconditionally because androidtiledelegate.cpp
  // compiles on every platform via BLOP_SOURCES even though the click
  // suppression only ever fires on Android.
  void setAndroidPillClickPending(bool v) { m_androidPillClickPending = v; }

  void switchToSelectTool();

  /// Open Drive / Nextcloud / OneDrive / Dropbox / custom URL in the
  /// system browser (cookies / saved passwords). Name kept for call sites.
  void openEmbeddedCloudBrowser(const CloudStorageEntry &entry);
  /// API clouds: OAuth in system browser if needed, then BlopNotizen explorer.
  /// Others: system browser for the web URL.
  void openCloudIntegration(const CloudStorageEntry &entry);
  void restoreWindowState();

  bool isAuthNavigationLocked() const { return m_authNavigationLocked; }

protected:
  bool eventFilter(QObject *obj, QEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void changeEvent(QEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void closeEvent(QCloseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  bool event(QEvent *event) override;
#ifdef Q_OS_WIN
  bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
  /// Match DWM caption/border to the custom title bar and keep WS_CAPTION off.
  void syncWindowsDwmChrome();
#endif

signals:
  void injectToken(const QString &token);
  void oauthFailed(const QString &reason);

public slots:
  /// Re-apply theme-aware stylesheets after BlopTheme::themeChanged. v3.17.0.
  void applyThemeRefresh();
  void refreshOpenEditorSceneBackgrounds();
  void requestGoogleLogin();
  void cancelGoogleLogin();
  /// QML Fertig on the in-app cloud browser (Android WebView).
  void closeCloudBrowser();
  void onSessionCheck(const QString &sessionData);
  void resetAndroidWebViewStorage();
  void resetAndroidWebViewStorageFull();
  void nudgeAndroidWebViewStopOnly();
  void applyAndroidStudyWebViewNetworkCache();
  void scheduleAndroidStudyWebViewNetworkCache();
  bool showAuthOverlay(const QUrl &url);
  void switchToNotesFromWebQmlBar();
  void openWebBookmarkMenuFromWebQmlBar();
  QVariantList webBookmarksForQml() const;
  bool addWebBookmarkFromQml(const QString &urlInput, const QString &titleInput);
  bool removeWebBookmarkFromQml(int index);
  void openWebBookmarkFromQml(int index);
  void notifyStudyFirstLoadDone();
  /// Called from AndroidWebView.qml once surfaceBootTimer arms the WebView
  /// Loader — completes a deferred main-stack switch to Study.
  void notifyStudySurfacePhaseActive();
  /// Called from AndroidWebView.qml immediately before surfacePhaseActive=true
  /// so QtAndroidAccessibility releases the EGL lock before WebView boots.
  void prepareStudySurfaceBoot();
  void showAndroidStudyBootRetry();
  /// Returns "&blop_usr=...&blop_sid=..." (URL-encoded) built from the
  /// natively-persisted session, or an empty string when none is stored.
  /// Appended to the Study entry URL so the embedded WebView can hydrate its
  /// localStorage synchronously before the auth guard runs — closing the race
  /// where AuthCheck redirects to /login before C++'s async injectToken lands.
  QString savedStudySessionParam() const;
  /// Open a note file by absolute path (CLI / automation).
  void openNotePath(const QString &absolutePath);
#ifndef Q_OS_ANDROID
  /// Obsidian-style thought-thread graph on an infinite canvas (.blop).
  void openThoughtThreadsCanvas();
#endif
#ifndef Q_OS_ANDROID
  /// Single-instance / blop:// hand-off from a second process or cold start.
  void handleDesktopDeepLinkMessage(const QString &message);
  /// Assistent socket: STATUS / CLOSE / OPEN, otherwise the deep link.
  QString assistantIpc(const QString &message);
#endif

private slots:
  void checkForUpdates();

  void onNewPage();
  void showNotePlusOverlay();
  void refreshNotePaperSlip();
  void positionNotePaperSlip();
  void positionPageHud();
  void importPdfIntoCurrentNote();
  void exportCurrentNoteToPdf();
  void onCreateFolder();

  void onToggleSidebar();
  void onOpenSettings();

  void updateTheme(QColor accentColor);
  void updateInputMode(bool penOnly);
  void applyProfile(const UiProfile &profile);

  void onNavItemClicked(QListWidgetItem *item);
  void onFileDoubleClicked(const QModelIndex &index);
  void onBackToOverview();

  void onToolSelect();
  void onToolPen();
  void onToolEraser();
  void onToolLasso();
  void onUndo();
  void onRedo();

  void onItemDropped(const QModelIndex &sourceIndex,
                     const QModelIndex &targetIndex);

  void finishRename();

  void addNoteTab(const QString &title,
                  const QString &iconName = QStringLiteral("note"));
  void closeNoteTab(int index);
  void closeEditorTabAt(int index);
  void remapOrCloseEditorTabs(const QString &oldPath, const QString &newPath);

  void onShowNewTabPopup();

  void onItemSizeChanged(int value);
  void onGridSpacingChanged(int value);

  void onTabChanged(int index);

  void setPageSettingsOverlayVisible(bool show);
  /// Oeffnet das "Seite & Notiz"-Overlay und waehlt direkt einen Tab
  /// (0 = Optionen, 1 = Werkzeuge, 2 = Tags).
  void showPageSettingsTab(int index);
  /// Sichtbarkeit des Eigenschaften-Panels (Properties-Panel) setzen.
  void setToolPropertiesVisible(bool on);
  /// Checked-Zustaende der toolOpt:*-Buttons im Werkzeuge-Tab neu lesen.
  void refreshToolOptionButtons();
  /// Dev harness (BLOP_UI_SNAPSHOT, Schritt 19): Werkzeuge-Tab + ⋯-Panel.
  void debugSnapshotToolOverlay(const QString &dir);
  /// Dev-Hook BLOP_UI_OVERLAYS: oeffnet alle Overlays/Dialoge/Menues
  /// einmal, speichert dark/light PNGs + index.log nach `rootDir`.
  void runOverlayGallery(const QString &rootDir);
  void runStrukturShot(const QString &rootDir);
  void runMotionSheet(const QString &rootDir);
  /// Dev-Hook BLOP_UI_TOUR: filmt die eigene UI (H.264 mp4 via Qt
  /// Multimedia + Keyframe-PNGs + tour.log), waehrend eine
  /// automatisierte Klick-Tour durchs Redesign laeuft. _Exit(0).
  void runUiTour(const QString &outDir);
  void syncPageSettingsPanelFromEditor();
  void onTogglePageManager();
  void onEditorNoteOverflowMenu();

  void setPageColor(bool dark);

  void onPageStyleButtonToggled(QAbstractButton *button, bool checked);
  void onPageGridSpacingSliderChanged(int value);
  void applyDelayedGridSpacing();

  void onContentModified();
  void performAutoSave();

  void updateSidebarBadges();
  void refreshSidebarNotesList();
  void refreshSidebarCloudList();

  void onNavigateUp();

  void onWinMinimize();
  void onWinMaximize();
  void onWinClose();

  void onModeChanged(int index);
  void applyModeChange(int index);
  void selectModeIndex(int index);

private:
  void setupUi();
  void setupTools(); // Initialisiert und registriert Tools
  void flushPendingA4Save();
  /// Synchronous save of the pending A4 debounce buffer (tab close / app exit).
  void flushPendingA4SaveSync();
  bool pendingA4SaveValid() const {
    return m_pendingA4SaveNote && m_pendingA4SaveOwner &&
           !m_pendingA4SavePath.isEmpty();
  }
  void saveA4Async(const Note &copy, const QString &path);
  void retrySaveForPath(const QString &path);
  void onSaveFailed(const QString &what, const QString &path);
  /// Persist one open editor tab (Struktur / A4 stickies / infinite canvas / md).
  void flushEditorWidget(QWidget *w);
  /// Flush every open editor tab, then the A4 debounce buffer.
  void flushAllOpenEditors();
  void setupTitleBar();
  void setupSidebar();
  void setupRightSidebar();
  /// v3.18.5: (re-)apply theme-aware stylesheets to every control in
  /// the right-side Page-Settings sheet. Called once from
  /// setupRightSidebar() and again from applyThemeRefresh() so the
  /// Light/Dark switch reskins the inner buttons/sliders/combos.
  void refreshPageSettingsTheme();
  void createDefaultFolder();
  QString noteWriteDirectory() const;
  void applyStoragePrefsToLibrary();
  /// First-run wizard. force=true ignores ui/onboardingDone (settings replay).
  void showOnboardingWizard(bool force = false);
  /// Help & first steps modal (rail "Hilfe").
  void showHelp();
  /// Opens the settings shell and jumps to a section (0 = Konto).
  void openSettingsSection(int sectionIndex);
  /// Defer first-run side effects (reopen last note, crash replay, update
  /// check) until the onboarding wizard is closed.
  class UpdateChecker *m_updateChecker{nullptr};
  void mirrorNoteNow(const QString &notePath);
  QSet<QString> m_mirrorQueue;
  bool m_mirrorBusy{false};
  bool m_mirrorScheduled{false};
  void runWhenStartupIdle(std::function<void()> fn);
  void mirrorNoteIfNeeded(const QString &notePath);
  void refreshCloudSyncStatus(const QString &flash = QString());
  void runStudyJavaScript(const QString &js);
  void setLibraryBusy(bool busy, const QString &text = QString());
  /// Kachel-Skeleton ueber der Bibliotheksliste, solange ein Ordner laedt.
  void setLibraryLoading(bool on, bool immediate = false);
  void switchToEditorChrome();
  /// Same minimal title bar as A4, but without drawing toolbars.
  void switchToStrukturChrome();
  void switchToWorkspaceChrome();
  void openSettingsShell(bool fromRight = false);
  void animateSettingsShellOpen(bool fromRight);
  void closeSettingsShell();
  void rebuildSettingsShellNav();
  void setLibraryMidChromeVisible(bool visible);
  void connectSettingsAccountActions(class SettingsDialog *dlg);
  void openStudyAuthPage(const QString &path);
  void showPhoneTagsSheet();
  void onPhoneNavAction(const QString &id);
  void setupPhoneLibraryNav();
  void syncPhoneShell();
  void syncLibraryFabGeometry();
  void applyCompactNavPref();
  bool handleAndroidBack();
  bool editorTabIsWorkspace(QWidget *w) const;
  int findWorkspaceTabIndex(const QString &kind) const;
  void openLoadedA4Note(const QString &path, const QString &fileName, Note note);
  void openStrukturPath(const QString &absolutePath);
  void applyTheme();
  void refreshSidebarSearchHint();
  void refreshSidebarHeaderChrome();
  void refreshSidebarCloudSectionChrome();
#ifndef Q_OS_ANDROID
  QWidget *makeSidebarSplitterPane(const QString &title,
                                   const QString &titleObjectName,
                                   QWidget *body);
  void persistLibrarySidebarSplitter();
  void restoreLibrarySidebarSplitter();
#endif
  void applyAutoSavePrefs();
  void applyToolHotkeys();
  /// Title-bar mark: built-in Blop logo, or a user logo / wide banner.
  void applyBrandMark();
  void applyLibraryFilters();
  void rebuildPageSettingsTags();
  void assignTagsForNotePath(const QString &path);
  QString currentEditorNotePath() const;
  void setLibraryRootFromSource(const QModelIndex &sourceIndex);
  /// Open a folder in the main library grid (and keep QFileSystemModel in sync).
  void navigateLibraryToPath(const QString &path);
  void updateLibraryHeader();
  void refreshFavoritesModel();
  void setLibraryFavoritesMode(bool on);
  bool libraryFavoritesMode() const { return m_libraryFavoritesMode; }
  void refreshCloudNotesModel();
  void setLibraryCloudNotesMode(bool on, const QString &providerType = {},
                                const QString &displayName = {});
  bool libraryCloudNotesMode() const { return m_libraryCloudNotesMode; }
  void enterCloudFolder(const QString &folderId, const QString &folderName);
  void cloudNavigateUp();
  QString ensureCloudNoteCached(const QModelIndex &index);
  void openCloudLibraryItem(const QModelIndex &index);
  void renameCloudLibraryItem(const QModelIndex &index);
  void deleteCloudLibraryItems();
  void createCloudFolder();
  void showCloudContextMenu(const QPoint &globalPos, const QModelIndex &index);
  void syncCloudDetailFromIndex(const QModelIndex &index);
  void wireLibrarySelectionModel();
  QString movePathToTrash(const QString &absolutePath);
  QString restorePathFromTrash(const QString &absolutePath);
  bool isLibraryTrashView() const;
  bool isPathInLibraryTrash(const QString &absolutePath) const;
  void deleteSelectedLibraryItems();
  void restoreSelectedLibraryItems();
  void emptyLibraryTrash();
  QStringList selectedLibraryPaths() const;
  QStringList libraryContextTargetPaths(const QString &clickedPath) const;
  void assignTagsForNotePaths(const QStringList &paths);
  void updateLibraryBulkBar();
  void promptMoveSelectedLibraryItems();
  void openSelectedLibraryItem();
  void flashLibraryStatus(const QString &text);
  void syncLibraryShellCorners();
  QString m_libraryOverviewChromeQss;

  void updateGrid();
  void showLibrarySizeMenu(const QPoint &globalPos);
  void setLibraryDensity(int density);
  void updateSidebarState();
  void updateOverviewBackButton();
  /// Sidebar rect in MainWindow coords (below title bar on desktop, under toolbar on Android).
  QRect sidebarPushContentRect() const;
  /// Drawer width: capped on narrow Android screens so the panel never exceeds ~86% of window width.
  int effectiveSidebarWidthPx() const;
#ifndef Q_OS_ANDROID
  /// Icon-rail width while the nav panel is folded (desktop).
  int collapsedSidebarWidthPx() const;
#endif
  /// Keep push offset + sidebar geometry in sync (no overlap with main content).
  void syncSidebarPushLayout();
  void syncTitleBarSidebarInset();
  void refreshSidebarToggleButton();
  /// Float the expand control on MainWindow above the sidebar overlay.
  void syncSidebarToggleOverlayGeometry();
  void setTitleBarSidebarInset(int insetPx);
#ifdef Q_OS_ANDROID
  void updateAndroidSidebarScrimGeometry();
#endif

  void showRenameOverlay(const QString &currentName);

  void animateSidebar(bool show);
  /// Open the drawer on the notes library. No-op in the editor and on phone burger UI.
  void ensureNotesLibrarySidebar();
  /// Smooth width change when Dashboard vs. Notes changes sidebar footprint.
  void animateSidebarWidth(int targetWidthPx);
  /// Hard-cut between Dashboard and Notes apps (dual-app shell).
  void switchToApp(bool notesApp);

  void performCopy(const QModelIndex &index);
  /// Duplicates a note/folder next to the original ("<name> Kopie"), including
  /// tags and (for .struct) private copies of embedded notes. Returns the new
  /// path or an empty string on failure.
  QString duplicateLibraryItem(const QString &srcPath);
  bool copyRecursive(const QString &src, const QString &dst);

  void toggleFolderContent(QListWidgetItem *parentItem);
  void rebuildOrdnerTree();
  int folderEntryCount(const QString &dirPath) const;

  CanvasView *getCurrentCanvas();
  void setActiveTool(CanvasView::ToolType tool);
  int noteHeaderHeight() const;
  /// Bottom-edge clearance for Favorites rail / presets (0 if chrome is elsewhere).
  int noteBottomChromeHeight() const;
  int noteChromeClearanceTop() const;
  int noteChromeClearanceLeft() const;
  int noteChromeClearanceRight() const;
  int noteChromeThickness() const;
  QRect noteChromeContentRect() const;
  NoteChromeEdge nearestNoteChromeEdge(const QPoint &posInParent) const;
  void setNoteChromeEdge(NoteChromeEdge edge);
  void applyNoteChromeLayoutOrientation();
  void refreshNoteChromeStyle();
  void persistNoteChromeEdge() const;
  void showNoteChromeEdgeMenu(const QPoint &globalPos);
  void loadPageChromePrefs();
  void persistPageChromePrefs() const;
  void applyPageChromePrefs();
  bool noteLeftChromeVisible() const;
  bool pageRailOnRight() const;
  /// Keep PenPresetBar pinned under the floating/docked toolbar as one cluster.
  void syncPenPresetBarGeometry();
  void updateNoteBottomChrome();
  void positionDrawboardToolbar();
  void positionNoteChrome();
  /// Desktop note toolbars (Balken/Floating/Radiant/Wissenschaftlich).
  bool noteToolbarsActive() const;
  void syncNoteToolbarUndoState();
  void positionNoteToolbars();
  /// "Zurück zu <Struktur>" pill while an embed's A4 page is open.
  void showStrukturBackPill(StrukturNoteEditor *source, const QString &notePath);
  void syncStrukturBackPill();
  void styleStrukturBackPill();
  void returnToStruktur();
  void applyNoteChromeTheme();
  /// Dark note: icon rail + sidebar header stay the title-bar color; the list well shifts.
  void applyLibraryNoteFrame(bool on);
  void setLibrarySidebarMode(bool explorer);
  void applyLibrarySidebarMode();
  void refreshLibraryModeSwitchChrome();
  /// Move note/folder paths into destDir; remaps tags/org metadata.
  bool moveLibraryPaths(const QStringList &sources, const QString &destDir);
  void styleNoteHeaderChrome();
  void refreshTopNavChrome();
  void applyWindowControlsChrome(const QColor &foreground, bool lightTitleBar);
  void showNoteBookmarksMenu();
  void showNoteHistoryMenu();
  void showNoteExportMenu(QWidget *anchor = nullptr);
  MultiPageNoteView *currentNoteView() const;

  // --- Web Integration ---
  void setupWebBrowser();
  void updateSidebarUser(const QString &username); // syncs login from webview
  void loadWebBookmarksFromSettings();
  void saveWebBookmarksToSettings() const;
  void rebuildModeSelectorItems();
  QUrl normalizedUserWebUrl(QString input) const;
  void showAddWebBookmarkDialog();
  void showManageWebBookmarksDialog();
  void openModeMenuAtButton();
  void openWebBookmarkOverflowMenuFromWidget(QWidget *anchor);
  void applyDesktopWebSubviewForModeIndex(int modeIndex);
#ifdef Q_OS_ANDROID
  void invokeAndroidWebDestination(int kind, const QString &url = QString());
  void invokeAndroidCloudBrowser(const QString &url, const QString &title);
  void dismissAndroidOAuthOverlay();
  void ensureAndroidNativeLoginGate();
  void syncAndroidNativeLoginGateGeometry();
  void setAndroidNativeLoginGateVisible(bool visible);
  void setAndroidNativeLoginBusy(bool busy, const QString &status = QString());
  void syncAndroidNativeLoginModeUi();
  void requestPasswordAuth();
#endif
  void resetEmbeddedWebToStudy();
  QWidget *m_studyContainer{nullptr};
#ifdef Q_OS_ANDROID
  // Embedded Study UI (QML + QtWebView) using QQuickView for proper SurfaceView compositing.
  QQuickView *m_studyQQuickView{nullptr};
  QWidget *m_androidHeader{nullptr};
  /// In-note top search for Android header (hidden outside editor mode).
  QLineEdit *m_androidTopSearchBar{nullptr};
  QVBoxLayout *m_studyVBoxLayout{nullptr};
  QWidget *m_studyWindowContainer{nullptr}; // host widget for embedded Study view
  /// Timestamp (ms since epoch) of when the user last left the Study tab.
  /// Used by onModeChanged() to decide whether the SurfaceView likely lost
  /// its surface during the absence and needs a budget-free refresh. Zero
  /// means "never deactivated since startup".
  qint64 m_lastStudyDeactivationMs{0};
  QPushButton *m_btnAndroidNotes{nullptr};
  QPushButton *m_btnAndroidStudy{nullptr};
  QPushButton *m_btnAndroidAddWebBookmark{nullptr};
  /// Overview/editor shortcut back to the file list (left of hamburger).
  ModernButton *m_btnAndroidHome{nullptr};
  /// Shown only while editing a note (overview uses floating btnEditorMenu).
  ModernButton *m_btnAndroidToolbarMenu{nullptr};
  void syncStudyChromeTheme();
  void refreshAndroidTopChrome();
  /// Orange page manager button (only for A4 notes).
  ModernButton *m_btnAndroidToolbarPageManager{nullptr};
  /// Export current note while editing on Android.
  ModernButton *m_btnAndroidToolbarExport{nullptr};
  /// Dimmed overlay behind drawer; taps close the sidebar (Material-style).
  QWidget *m_androidSidebarScrim{nullptr};
  /// Android OAuth uses Chrome Custom Tabs (see showAuthOverlay); overlay slot unused.
  QWidget *m_androidOAuthOverlay{nullptr};
  /// Opaque native login (no WebView) so first-start / Custom-Tab return is not a gray surface.
  QWidget *m_androidNativeLoginGate{nullptr};
  QLabel *m_androidNativeLoginStatus{nullptr};
  QPushButton *m_androidNativeLoginGoogleBtn{nullptr};
  QPushButton *m_androidNativeLoginCancelBtn{nullptr};
  QPushButton *m_androidNativeLoginSubmitBtn{nullptr};
  QPushButton *m_androidNativeLoginModeLogin{nullptr};
  QPushButton *m_androidNativeLoginModeRegister{nullptr};
  QPushButton *m_androidNativeLoginForgotBtn{nullptr};
  QLineEdit *m_androidNativeLoginUser{nullptr};
  QLineEdit *m_androidNativeLoginEmail{nullptr};
  QLineEdit *m_androidNativeLoginPassword{nullptr};
  QProgressBar *m_androidNativeLoginProgress{nullptr};
  bool m_androidNativeLoginRegisterMode{false};
  bool m_passwordAuthInFlight{false};
  /// Study boot spinner above QtWebView SurfaceView (sibling of content stack).
  QWidget *m_androidStudyBootOverlay{nullptr};
  QPushButton *m_androidStudyBootRetryBtn{nullptr};
  QTimer *m_androidStudyBootRetryTimer{nullptr};
  void ensureAndroidStudyBootOverlay();
  void syncAndroidStudyBootOverlayGeometry();
  void setAndroidStudyBootOverlayVisible(bool visible);
  void completeAndroidStudyTabEntry();
  bool m_pendingStudyStackSwitch{false};
  /// 0 = Study home, 2 = Study login/register URL, 3 = in-app cloud browser.
  int m_pendingAndroidWebKind{0};
  QString m_pendingAndroidWebUrl;
  QString m_pendingCloudBrowserTitle;
#endif
  /// After CloudLink OAuth, open BlopNotizen explorer for this type.
  QString m_pendingCloudNotesType;
  QString m_pendingCloudNotesName;
  QDialog *m_authOverlay{nullptr};
  QStackedWidget *m_mainContentStack{nullptr};
  QComboBox *m_modeSelector{nullptr};
  int m_pendingModeIndex{0};
  bool m_modeChangePosted{false};
  /// Desktop title bar: visible Notizen/Study control (logic in m_modeSelector).
  QPushButton *m_btnMode{nullptr};
  QPushButton *m_btnAddWebBookmark{nullptr};
#if defined(BLOP_HAS_WEBENGINE) && !defined(Q_OS_ANDROID)
  QStackedWidget *m_webViewStack{nullptr};
  QWebEngineView *m_studyWebView{nullptr};
  QWebEngineView *m_customWebView{nullptr};
  QTimer *m_studySsoTimer{nullptr};
#endif
  QVector<WebBookmark> m_webBookmarks;
  // ----------------------------
  /// True while auth is unresolved: prevent switching from Study/Login to Notes.
  bool m_authNavigationLocked{false};
  bool m_onboardingOpen{false};
  /// Prevents duplicate OAuth browser launches from repeated poll triggers.
  bool m_googleLoginInFlight{false};
  /// Start timestamp for login in-flight guard; stale requests are auto-recovered.
  qint64 m_googleLoginInFlightSinceMs{0};
  /// Prevents multiple overlapping Android bookmark sheets.
  bool m_androidWebMenuOpen{false};

  // --- Sidebar user section labels (updated on webview login) ---
  QLabel *m_lblSidebarUser{nullptr};
  QLabel *m_lblSidebarAvatar{nullptr};
  // ----------------------------

  UiProfileManager *m_profileManager{nullptr};
  UiProfile m_currentProfile;
  ToolManager *m_toolManager{nullptr};

  QWidget *m_centralContainer{nullptr};
  /// Left column width for push-style sidebar (desktop only; Android uses layout margins).
  QWidget *m_desktopSidebarPushSpacer{nullptr};

  QLabel *m_lblBrand{nullptr};
  QLabel *m_titleBrandMark{nullptr};
  QLabel *m_sidebarBrandMark{nullptr};
  bool m_brandIsBanner{false};
  QFrame *m_titleBarSep{nullptr};
  QWidget *m_titleBarWidget{nullptr};
  class ToolOptionsStrip *m_toolOptionsStrip{nullptr};
  QWidget *m_topNavControls{nullptr};
  /// Home + note tabs row in title bar (hidden in Study / web bookmarks).
  DocumentTabBar *m_documentTabBar{nullptr};
  /// Drawboard Pages panel (left column thumbnails).
  PageThumbnailSidebar *m_pageThumbnailSidebar{nullptr};
  PageBookmarkRail *m_pageBookmarkRail{nullptr};
  bool m_pageBookmarkRailPref{true};
  void positionPageBookmarkRail();
  void setPageBookmarkRailPref(bool on);
  /// Drawboard left menu strip (pages / search / utilities).
  NoteLeftRail *m_noteLeftRail{nullptr};
  /// Right-side tool properties dock (color / width / opacity).
  class ToolPropertiesPanel *m_toolPropertiesPanel{nullptr};
  /// Full-note "All Pages" grid overlay.
  class AllPagesOverlay *m_allPagesOverlay{nullptr};
  bool m_toolPropertiesVisible{false};
  /// Movable radial tool FAB (expands to Drawboard-style wheel).
  RadialToolbarFab *m_radialFab{nullptr};
  /// Desktop: four mockup toolbars replacing the ModernToolbar rail.
  NoteToolbarHost *m_noteToolbars{nullptr};
  QMetaObject::Connection m_noteSelChromeConn;
  QMetaObject::Connection m_notePagesChromeConn;
  QPushButton *m_strukturBackPill{nullptr};
  QPointer<StrukturNoteEditor> m_strukturReturnEditor;
  QPointer<QWidget> m_strukturReturnNote;
  /// A4 path opened from the Struktur embed; resolved to a tab once loaded.
  QString m_strukturReturnPath;
  QLineEdit *m_titleSearchBar{nullptr};
  QPushButton *m_btnTitleSettings{nullptr};
  QPushButton *m_btnTitleShare{nullptr};
  QWidget *m_editorTitleControls{nullptr};
#ifndef Q_OS_ANDROID
  BlopWindowControls *m_winControls{nullptr};
  FocusTimerChip *m_focusChip{nullptr};
#endif
  QPoint m_windowDragPos;
  bool m_isDragging{false};

  QSplitter *m_mainSplitter{nullptr};
  /// Dashboard | Notes (overview+editor stack).
  QStackedWidget *m_shellStack{nullptr};
  QStackedWidget *m_rightStack{nullptr};

  QWidget *m_sidebarStrip{nullptr};
  ModernButton *btnStripMenu{nullptr};
  ModernButton *btnEditorMenu{nullptr};

  ModernButton *btnOverviewMenu{nullptr};

  bool m_isSidebarOpen;
  bool m_lastIsEditor{false};
  bool m_lastBurgerNav{false};
  qint64 m_lastBackHandledMs{0};
  /// True while width animation runs — syncSidebarPushLayout must not snap
  /// the drawer back to full width mid-fold.
  bool m_sidebarAnimating{false};
  int m_sidebarAnimGeneration{0};
  QPointer<QVariantAnimation> m_sidebarAnim;

  QWidget *m_sidebarContainer{nullptr};
  QWidget *m_sidebarNavPanel{nullptr};
  QWidget *m_sidebarNavCard{nullptr};
  QScrollArea *m_sidebarMidScroll{nullptr};
  QWidget *m_sidebarMidHost{nullptr};
  QVBoxLayout *m_sidebarMidLay{nullptr};
  class QSplitter *m_sidebarMidSplitter{nullptr};
  QWidget *m_sidebarSegNav{nullptr};
  QWidget *m_sidebarSegCloud{nullptr};
  QWidget *m_sidebarSegTags{nullptr};
  QWidget *m_sidebarSearchWrap{nullptr};
  LibraryIconRail *m_libraryIconRail{nullptr};
  QLineEdit *m_sidebarSearch{nullptr};
  QLabel *m_sidebarSearchHint{nullptr};
  QAction *m_sidebarSearchHintAct{nullptr};
  QPushButton *m_sidebarModeBtn{nullptr};
  QPushButton *m_btnSidebarNewNote{nullptr};
  QListWidget *m_navSidebar{nullptr};
  QListWidget *m_sidebarNotesList{nullptr};
  QListWidget *m_sidebarCloudList{nullptr};
  QFileSystemModel *m_fileModel{nullptr};
  QString m_pendingLibraryRootPath;
  QPushButton *m_closeSidebarBtn{nullptr};

  QPushButton *m_btnSidebarSettings{nullptr};

  /// Settings as full app shell (sidebar nav + right content), like Hauptmenü.
  bool m_settingsShellActive{false};
  bool m_settingsOpenFromRight{false};
  QWidget *m_settingsShellPage{nullptr};
  QWidget *m_settingsShellHost{nullptr};
  class SettingsDialog *m_settingsShellDlg{nullptr};
  QListWidget *m_settingsNavList{nullptr};

  QWidget *m_overviewContainer{nullptr};
  class DashboardPage *m_dashboardPage{nullptr};
  FreeGridView *m_fileListView{nullptr};
  QSortFilterProxyModel *m_libraryProxy{nullptr};
  QStandardItemModel *m_favoritesModel{nullptr};
  bool m_libraryFavoritesMode{false};
  QStandardItemModel *m_cloudNotesModel{nullptr};
  bool m_libraryCloudNotesMode{false};
  QString m_cloudNotesProviderType;
  QString m_cloudNotesDisplayName;
  QString m_cloudNotesFolderId; ///< empty = provider root
  QStringList m_cloudNotesFolderStack; ///< parent folder ids (root → …)
  QStringList m_cloudNotesFolderNames; ///< display names for stack + current
  LibraryTagsPanel *m_libraryTagsPanel{nullptr};
  LibraryDetailPanel *m_libraryDetail{nullptr};
  LibraryExplorerTree *m_libraryExplorer{nullptr};
  QWidget *m_libraryModeSwitch{nullptr};
  class QButtonGroup *m_libraryModeGroup{nullptr};
  bool m_libraryExplorerMode{false};
  /// One-shot folder for the next onNewPage() (explorer "Neue Notiz").
  QString m_noteCreateDir;
  PhoneLibraryNav *m_phoneLibraryNav{nullptr};
  PhoneShell *m_phoneShell{nullptr};
  LibraryOrgBar *m_libraryOrgBar{nullptr};
  LibraryListHeader *m_libraryListHeader{nullptr};
  QLineEdit *m_overviewSearchBar{nullptr};
  QPushButton *m_btnLibraryNewNote{nullptr};
  QPushButton *m_btnLibraryGrid{nullptr};
  QPushButton *m_btnLibraryList{nullptr};
  QPushButton *m_btnEmptyTrash{nullptr};
  QPushButton *m_btnLibraryDetailShow{nullptr};
  QWidget *m_libraryBulkBar{nullptr};
  QLabel *m_lblLibraryBulkCount{nullptr};
  QPushButton *m_btnLibraryBulkDelete{nullptr};
  QPushButton *m_btnLibraryBulkMove{nullptr};
  QPushButton *m_btnLibraryBulkTag{nullptr};
  QLabel *m_lblLibraryStatusFlash{nullptr};
  QLabel *m_lblLibraryShellHint{nullptr};
  bool m_libraryListMode{false};
  // 0 klein, 1 mittel, 2 groß — list row height and grid tile size.
  int m_libraryDensity{1};
  bool m_suppressLibraryClick{false};
  QLabel *m_lblLibraryTitle{nullptr};
  QLabel *m_lblLibrarySubtitle{nullptr};
  QLabel *m_lblCloudSyncStatus{nullptr};
  QWidget *m_libraryBusyOverlay{nullptr};
  QWidget *m_libraryLoadSkeleton{nullptr};
  int m_libraryLoadEpoch{0};
  bool m_libraryLoadWanted{false};
  QString m_openingNotePath;
  QVector<QShortcut *> m_toolHotkeys;
  QWidget *m_emptyStateHost{nullptr};
  QLabel *m_lblEmptyIcon{nullptr};
  QLabel *m_lblEmptyTitle{nullptr};
  QLabel *m_lblEmptySubtitle{nullptr};
  QPushButton *m_btnEmptyCta{nullptr};
  QPushButton *m_fabNote{nullptr};

  // Set true by AndroidTileDelegate when the user taps the three-dots
  // pill on a Welcome tile. Consumed by the QListView::clicked lambda
  // so that a single tap on the pill opens the context menu instead of
  // also auto-opening the underlying note. Defined unconditionally so
  // the inline setter above compiles on Windows too.
  bool m_androidPillClickPending{false};

  // v119 perf: dedupe QEvent::Move bursts on the floating toolbar
  // (eventFilter); only re-evaluate the dock condition when y crosses
  // an 8-px threshold instead of on every pixel of a drag.
  int m_lastDockCheckY{-1000};

  QWidget *m_editorContainer{nullptr};
  QWidget *m_editorCenterWidget{nullptr};
  QTabWidget *m_editorTabs{nullptr};

  /// Floating note page header (title, page count, metadata).
  QWidget *m_noteHeader{nullptr};
  QLabel *m_lblNoteHeaderTitle{nullptr};
  QLabel *m_lblNoteHeaderMeta{nullptr};
  ModernButton *m_btnNoteHeaderLayout{nullptr};

  /// Drawboard utilities bar: undo/redo · page · zoom (edge-dockable).
  QWidget *m_noteBottomChrome{nullptr};
  QBoxLayout *m_noteChromeLayout{nullptr};
  QPushButton *m_btnNoteChromeGrip{nullptr};
  QFrame *m_noteChromeSep1{nullptr};
  QFrame *m_noteChromeSep2{nullptr};
  NoteChromeEdge m_noteChromeEdge{NoteChromeEdge::Bottom};
  bool m_noteChromeDragging{false};
  /// Drawboard left icon strip + page manager preferences (desktop).
  bool m_noteLeftRailPrefVisible{true};
  bool m_pageRailOnRight{false};
  QPoint m_noteChromeDragHotspot;
  QPushButton *m_btnNoteUndo{nullptr};
  QPushButton *m_btnNoteRedo{nullptr};
  QPushButton *m_btnNotePagePrev{nullptr};
  QLabel *m_lblNotePage{nullptr};
  QPushButton *m_btnNotePageNext{nullptr};
  QPushButton *m_btnNoteZoomOut{nullptr};
  QLabel *m_lblNoteZoom{nullptr};
  QPushButton *m_btnNoteZoomIn{nullptr};
  QPushButton *m_btnNoteFitWidth{nullptr};
  QPushButton *m_btnNoteFitPage{nullptr};
  QPushButton *m_btnNewTab{nullptr};
  class NotePaperSlip *m_notePaperSlip{nullptr};
  QWidget *m_pageHud{nullptr};
  QWidget *m_zoomHud{nullptr};
  QLabel *m_lblPageHud{nullptr};
  QLabel *m_lblZoomHud{nullptr};
  QPushButton *m_btnZoomHudUndo{nullptr};
  QPushButton *m_btnZoomHudRedo{nullptr};
  class PenStudioPopover *m_penStudio{nullptr};
  void refreshNoteBottomChromeIcons();
  void refreshNoteTitleChrome(bool noteChrome);
  void refreshNoteLeftRailIcons();

  QWidget *m_pageSettingsOverlay{nullptr};
  QWidget *m_pageSettingsCard{nullptr};
  /// v3.17.0: BlopModal hosting the PageSettings card while visible. Null
  /// when the panel is dismissed. The card is reparented back to
  /// `m_pageSettingsOverlay` after dismissal so the next show finds it.
  class BlopModal *m_pageSettingsModal{nullptr};
  QLabel *m_lblActiveNote{nullptr};
  /// Large Seite & Notiz modal: left nav + stacked content (not QTabWidget).
  class QStackedWidget *m_pageSettingsTabs{nullptr};
  QWidget *m_pageSettingsTabOptions{nullptr};
  QWidget *m_pageSettingsTabTools{nullptr};
  QWidget *m_pageSettingsTabTags{nullptr};
  QPushButton *m_pageSettingsNavOptions{nullptr};
  QPushButton *m_pageSettingsNavTools{nullptr};
  QPushButton *m_pageSettingsNavTags{nullptr};

  // Quick-Tags Sidebar
  QWidget     *m_tagsContainer{nullptr};
  QHBoxLayout *m_tagsFlowLayout{nullptr};
  QLabel      *m_lblMetaCreated{nullptr};
  QLabel      *m_lblMetaModified{nullptr};
  QPushButton *m_btnFormatInfinite{nullptr};
  QPushButton *m_btnFormatA4{nullptr};
  QPushButton *m_btnColorWhite{nullptr};
  QPushButton *m_btnColorDark{nullptr};
  QPushButton *m_btnInputPen{nullptr};
  QPushButton *m_btnInputTouch{nullptr};
  QPushButton *m_btnUiDesktop{nullptr};
  QPushButton *m_btnUiTouch{nullptr};

  QButtonGroup *m_grpPageStyle{nullptr};
  QButtonGroup *m_grpPaperColor{nullptr};
  QPushButton *m_btnStyleBlank{nullptr};
  QPushButton *m_btnStyleLined{nullptr};
  QPushButton *m_btnStyleSquared{nullptr};
  QPushButton *m_btnStyleDotted{nullptr};
  QSlider *m_sliderGridSpacing{nullptr};

  QComboBox *m_comboProfiles{nullptr};
  QComboBox *m_comboToolbarStyle{nullptr};
  QSlider *m_sliderToolbarScale{nullptr};

  QWidget *m_floatingTools{nullptr};
  PenPresetBar *m_penPresetBar{nullptr};
#ifndef Q_OS_ANDROID
  StudioToolbarDebugPalette *m_toolbarDebugPalette{nullptr};
#endif

  PageManager *m_pageManager{nullptr};

  /// A4-Notiz: ⋯-Menü in der Desktop-Titelleiste (kein Floating-Button)
  ModernButton *m_btnEditorNoteOverflow{nullptr};
  /// Titelleiste: Lesezeichen-Menü + Notiz-Einstellungen (Desktop-Notechrome).
  ModernButton *m_btnNoteBookmark{nullptr};
  ModernButton *m_btnNoteSettings{nullptr};
  ModernButton *m_btnTitleBarBell{nullptr};
  /// A4-Notiz: Seitenmanager (gleiche Rolle wie Android-Topbar-Button)
  ModernButton *m_btnTitleBarPageManager{nullptr};
  ModernButton *btnBackOverview{nullptr};

  QString m_rootPath;
  QColor m_currentAccentColor;
  QColor m_penColor;
  int m_penWidth;

  // v3.17.5: applyTheme() no-op gating. See implementation comment.
  QRgb m_lastAppliedAccentRgb{0};
  int m_lastAppliedModeKey{-1};
  bool m_themeApplied{false};

  int m_currentItemSize;
  int m_currentSpacing;

  bool m_penOnlyMode;
  bool m_touchMode;

  QTimer *m_autoSaveTimer{nullptr};
  QTimer *m_gridSpacingTimer{nullptr};
  NoteManager m_noteManager;
  QTimer *m_a4SaveDebounce{nullptr};
  Note *m_pendingA4SaveNote{nullptr};
  QPointer<QObject> m_pendingA4SaveOwner; // editor that owns the pending note
  qint64 m_lastSaveFailMs{0};
  bool m_saveFailDialogOpen{false};
  QString m_pendingA4SavePath;
  /// When opening an A4 note from a Struktur embed, scroll to this page.
  int m_pendingOpenPageIndex{-1};

  CanvasView::ToolType m_activeToolType;

  QModelIndex m_indexToRename;
  /// Kept for API compatibility; rename UI is BlopModal-based now.
  QWidget *m_renameOverlay{nullptr};
  QLineEdit *m_renameInput{nullptr};

  QNetworkAccessManager *m_netManager{nullptr};
};

#endif // MAINWINDOW_H
