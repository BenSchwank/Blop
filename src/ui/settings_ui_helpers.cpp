#include "settings_ui_helpers.h"

#include "blop_theme.h"
#include "blopmotionfx.h"
#include "blopripple.h"
#include "blopstyle.h"
#include "uiscale.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPaintEvent>
#include <QPushButton>
#include <QVariantAnimation>
#include <QVBoxLayout>

namespace SettingsUi {


constexpr const char *kRawQssProp = "blopRawQss";
constexpr const char *kTokenQssProp = "blopTokenQss";
constexpr const char *kSurfaceNameProp = "blopSurfaceName";


constexpr const char *kSearchKeysProp = "blopSearchKeys";

void tagSearchKeys(QWidget *w, const QString &keys) {
    if (!w)
        return;
    w->setProperty(kSearchKeysProp, keys);
}

bool widgetMatchesSearch(QWidget *w, const QString &needle) {
    if (!w || needle.isEmpty())
        return true;
    const QString keys = w->property(kSearchKeysProp).toString().toLower();
    if (!keys.isEmpty() && keys.contains(needle))
        return true;
    if (auto *lbl = qobject_cast<QLabel *>(w)) {
        if (lbl->text().toLower().contains(needle))
            return true;
    }
    if (auto *btn = qobject_cast<QPushButton *>(w)) {
        if (btn->text().toLower().contains(needle))
            return true;
    }
    if (auto *edit = qobject_cast<QLineEdit *>(w)) {
        if (edit->placeholderText().toLower().contains(needle)
            || edit->text().toLower().contains(needle))
            return true;
    }
    return false;
}

bool sectionMatchesSearch(QWidget *sectionRoot, const QString &needle,
                          const QString &title, const QString &subtitle,
                          const QString &sectionKeywords) {
    if (needle.isEmpty())
        return true;
    if (title.toLower().contains(needle) || subtitle.toLower().contains(needle))
        return true;
    if (sectionKeywords.toLower().contains(needle))
        return true;
    if (!sectionRoot)
        return false;
    const auto kids = sectionRoot->findChildren<QWidget *>();
    for (QWidget *w : kids) {
        if (widgetMatchesSearch(w, needle))
            return true;
    }
    return false;
}

void applyRowSearchFilter(QWidget *sectionRoot, const QString &needle,
                          bool sectionTitleHit) {
    if (!sectionRoot)
        return;
    const auto allRows = sectionRoot->findChildren<QWidget *>(
        QStringLiteral("SettingsPropRow"));
    for (QWidget *row : allRows) {
        if (needle.isEmpty() || sectionTitleHit) {
            row->setVisible(true);
            continue;
        }
        bool hit = widgetMatchesSearch(row, needle);
        if (!hit) {
            const auto kids = row->findChildren<QWidget *>();
            for (QWidget *k : kids) {
                if (widgetMatchesSearch(k, needle)) {
                    hit = true;
                    break;
                }
            }
        }
        if (!hit && row->property(kSearchKeysProp).toString().isEmpty()) {
            const auto kids = row->findChildren<QWidget *>();
            for (QWidget *k : kids) {
                if (widgetMatchesSearch(k, needle)) {
                    hit = true;
                    break;
                }
            }
        }
        row->setVisible(hit);
    }
}

#ifndef Q_OS_ANDROID
// Desktop Settings: Notion paper in Light, Obsidian content in Dark (follows Modus).
bool useSettingsPaper() { return !BlopTheme::instance().isDark(); }
#else
// Android: Paper in Light, Obsidian/theme tokens in Dark (matches desktop language).
bool useSettingsPaper() { return !BlopTheme::instance().isDark(); }
#endif

QColor settingsContentBg() {
    // Chrome-like settings page: one continuous surface, not a floating card.
    return useSettingsPaper() ? BlopStyle::paperBg()
                              : BlopStyle::obsidianContent();
}

QColor settingsContentRowBg() {
    return useSettingsPaper() ? BlopStyle::paperRowBg()
                              : BlopStyle::obsidianContent();
}

void paintSettingsContentSurface(QWidget *w, const QString &objectName) {
    if (!w)
        return;
    if (!objectName.isEmpty())
        w->setObjectName(objectName);
    w->setAttribute(Qt::WA_StyledBackground, true);
    w->setAutoFillBackground(true);
    w->setProperty("blopOwnsBackground", true);
    const QColor bg = settingsContentBg();
    const QColor ink = useSettingsPaper() ? BlopStyle::paperInk()
                                          : BlopTheme::textPrimary();
    QPalette pal = w->palette();
    pal.setColor(QPalette::Window, bg);
    pal.setColor(QPalette::Base, bg);
    pal.setColor(QPalette::Text, ink);
    pal.setColor(QPalette::WindowText, ink);
    w->setPalette(pal);
    const QString name =
        w->objectName().isEmpty() ? QStringLiteral("BlopSettingsSurf")
                                  : w->objectName();
    w->setStyleSheet(
        QStringLiteral("QWidget#%1 { background-color: %2; color: %3; }")
            .arg(name, bg.name(QColor::HexRgb), ink.name(QColor::HexRgb)));
}

void applyStoredQss(QWidget *w) {
    if (!w)
        return;
    // Desktop Settings nav-panel pages stay on Notion paper — never re-apply
    // dark BlopStyle::surfaceStyle after setNavPanelMode cleared the look.
    if (w->property("blopNavPaper").toBool())
        return;
    const QString surface = w->property(kSurfaceNameProp).toString();
    if (!surface.isEmpty()) {
        w->setStyleSheet(BlopStyle::surfaceStyle(surface));
        return;
    }
    const QByteArray token = w->property(kTokenQssProp).toByteArray();
    if (token == "input") {
        w->setStyleSheet(useSettingsPaper() ? BlopStyle::paperInputQss()
                                            : BlopTheme::inputQss());
        return;
    }
    if (token == "primary") {
        w->setStyleSheet(useSettingsPaper() ? BlopStyle::paperPrimaryButtonQss()
                                            : BlopTheme::primaryButtonQss());
        return;
    }
    if (token == "secondary") {
        w->setStyleSheet(useSettingsPaper() ? BlopStyle::paperSecondaryButtonQss()
                                            : BlopTheme::secondaryButtonQss());
        return;
    }
    if (token == "destructive") {
        w->setStyleSheet(useSettingsPaper() ? BlopStyle::paperDestructiveButtonQss()
                                            : BlopTheme::secondaryButtonQss());
        return;
    }
    if (token == "tertiary") {
        w->setStyleSheet(BlopTheme::tertiaryButtonQss());
        return;
    }
    const QVariant raw = w->property(kRawQssProp);
    if (raw.isValid())
        w->setStyleSheet(BlopTheme::themed(raw.toString()));
}

void setThemedQss(QWidget *w, const QString &raw) {
    if (!w)
        return;
    w->setProperty(kRawQssProp, raw);
    w->setStyleSheet(BlopTheme::themed(raw));
}

void setTokenQss(QWidget *w, const char *kind) {
    if (!w)
        return;
    w->setProperty(kTokenQssProp, QByteArray(kind));
    // Motion FX #3: Primaer-CTAs bekommen den magnetischen Hover-Pull.
    w->setProperty("blopMagnetic",
                   QByteArray(kind) == "primary" ? true : false);
    applyStoredQss(w);
}

/// Literal QSS (never BlopTheme::themed) — for Notion paper / Obsidian chrome.
void setLiteralQss(QWidget *w, const QString &raw) {
    if (!w)
        return;
    w->setProperty(kRawQssProp, QVariant()); // clear so refreshTheme won't re-theme
    w->setStyleSheet(raw);
}

void setSurfaceQss(QWidget *w, const QString &name) {
    if (!w)
        return;
    w->setObjectName(name);
    w->setProperty(kSurfaceNameProp, name);
    w->setStyleSheet(BlopStyle::surfaceStyle(name));
}

QString accentRgba(int alpha) {
    const QColor c = BlopTheme::accentPrimary();
    return QStringLiteral("rgba(%1,%2,%3,%4)")
        .arg(c.red())
        .arg(c.green())
        .arg(c.blue())
        .arg(alpha);
}

QString settingsInk() {
    return useSettingsPaper() ? BlopStyle::paperInk().name(QColor::HexRgb)
                              : BlopTheme::textPrimary().name(QColor::HexRgb);
}
QString settingsInkMuted() {
    return useSettingsPaper() ? BlopStyle::paperInkMuted().name(QColor::HexRgb)
                              : BlopTheme::textSecondary().name(QColor::HexRgb);
}
QString settingsChipBg() {
    return useSettingsPaper() ? BlopStyle::paperChipBg().name(QColor::HexRgb)
                              : BlopTheme::surfaceMuted().name(QColor::HexRgb);
}

QString segmentedControlQss() {
    // Soft borderless pills — seamless track feel without hard outlines.
    if (UiScale::isAndroidPhoneUi(nullptr)) {
        return useSettingsPaper() ? BlopStyle::paperSegmentQss()
                                  : BlopStyle::segmentQss();
    }
    const QColor acc = BlopTheme::accentPrimary();
    if (useSettingsPaper()) {
        return QStringLiteral(
                   "QPushButton {"
                   "  background: transparent;"
                   "  color: %1;"
                   "  border: none;"
                   "  border-radius: 8px;"
                   "  padding: 0px 14px;"
                   "  min-height: %4px;"
                   "  max-height: %4px;"
                   "  font-size: %5px;"
                   "  font-weight: 550;"
                   "}"
                   "QPushButton:checked {"
                   "  background: %2;"
                   "  color: %3;"
                   "  font-weight: 650;"
                   "}"
                   "QPushButton:hover:!checked { background: rgba(55,53,47,0.05); }"
                   "QPushButton:pressed { background: %2; }"
                   "QPushButton[blopGlide=\"true\"]:checked,"
                   "QPushButton[blopGlide=\"true\"]:pressed { background: "
                   "transparent; }")
            .arg(BlopStyle::paperInk().name(QColor::HexRgb),
                 QStringLiteral("rgba(%1,%2,%3,0.16)")
                     .arg(acc.red())
                     .arg(acc.green())
                     .arg(acc.blue()),
                 BlopStyle::paperInk().name(QColor::HexRgb),
                 QString::number(settingsSegmentMinHeight()),
                 QString::number(UiScale::dp(14)));
    }
    // Dark Settings: soft pills on Obsidian content.
    return QStringLiteral(
               "QPushButton {"
               "  background: transparent;"
               "  color: %1;"
               "  border: none;"
               "  border-radius: 8px;"
               "  padding: 0px 14px;"
               "  min-height: %4px;"
               "  max-height: %4px;"
               "  font-size: %5px;"
               "  font-weight: 550;"
               "}"
               "QPushButton:checked {"
               "  background: %2;"
               "  color: %3;"
               "  font-weight: 650;"
               "}"
               "QPushButton:hover:!checked { background: rgba(255,255,255,0.06); }"
               "QPushButton:pressed { background: %2; }"
               "QPushButton[blopGlide=\"true\"]:checked,"
               "QPushButton[blopGlide=\"true\"]:pressed { background: "
               "transparent; }")
        .arg(BlopTheme::textSecondary().name(QColor::HexRgb),
             QStringLiteral("rgba(%1,%2,%3,0.22)")
                 .arg(acc.red())
                 .arg(acc.green())
                 .arg(acc.blue()),
             BlopTheme::textPrimary().name(QColor::HexRgb),
             QString::number(settingsSegmentMinHeight()),
             QString::number(UiScale::dp(14)));
}

/// Fill der gleitenden Segment-Pill (gleiche Farbe wie :checked im
/// segmentedControlQss des aktuellen Kontexts).
QColor segmentCheckedFill() {
    const QColor acc = BlopTheme::accentPrimary();
    if (UiScale::isAndroidPhoneUi(nullptr))
        return BlopStyle::segmentCheckedFill();
    const qreal alpha = useSettingsPaper() ? 0.16 : 0.22;
    return QColor(acc.red(), acc.green(), acc.blue(), int(alpha * 255));
}

/// Desktop settings segments stay mouse-sized; phone keeps the touch target.
int settingsSegmentMinHeight() {
    if (UiScale::isAndroidPhoneUi(nullptr))
        return UiScale::dp(BlopStyle::touchTargetMinDp());
    return UiScale::dp(32);
}

void styleSegmentTrack(QWidget *track) {
    if (!track || UiScale::isAndroidPhoneUi(track))
        return;
    track->setObjectName(QStringLiteral("SettingsSegmentTrack"));
    track->setAttribute(Qt::WA_StyledBackground, true);
    const QString trackBg = useSettingsPaper()
                                ? QStringLiteral("rgba(0,0,0,0.06)")
                                : QStringLiteral("rgba(255,255,255,0.06)");
    track->setStyleSheet(QStringLiteral(
                             "QWidget {"
                             "  background: %1;"
                             "  border: none;"
                             "  border-radius: 10px;"
                             "}")
                             .arg(trackBg));
    // Gleitende Pill (Tap-Glide) hinter den Segment-Buttons.
    if (!track->property("blopGlideAttached").toBool()) {
        track->setProperty("blopGlideAttached", true);
        BlopSegmentGlide::attach(
            track, []() { return segmentCheckedFill(); }, UiScale::dp(8));
    }
}

void retintSettingsControls(QWidget *root) {
    if (!root)
        return;
    const QString segQss = segmentedControlQss();
    for (QWidget *track : root->findChildren<QWidget *>(
             QStringLiteral("SettingsSegmentTrack"))) {
        styleSegmentTrack(track);
        for (QPushButton *b : track->findChildren<QPushButton *>()) {
            if (!b)
                continue;
            setLiteralQss(b, segQss);
        }
    }
    for (QWidget *row : root->findChildren<QWidget *>(
             QStringLiteral("SettingsPropRow"))) {
        if (!row)
            continue;
        const bool last = row->property("blopPropLast").toBool();
        row->setStyleSheet(propertyRowShellQss(last));
        for (QLabel *lbl : row->findChildren<QLabel *>()) {
            if (!lbl)
                continue;
            if (lbl->objectName() == QLatin1String("PropStatus") ||
                lbl->objectName() == QLatin1String("PropDesc")) {
                setLiteralQss(lbl,
                              QStringLiteral("color: %1; font-size: %2px; "
                                             "font-weight: 400; background: "
                                             "transparent;")
                                  .arg(settingsInkMuted())
                                  .arg(UiScale::dp(13)));
            } else {
                setLiteralQss(lbl,
                              QStringLiteral("color: %1; font-size: %2px; "
                                             "font-weight: 500; background: "
                                             "transparent;")
                                  .arg(settingsInk())
                                  .arg(UiScale::dp(15)));
            }
        }
    }
    for (QPushButton *b : root->findChildren<QPushButton *>()) {
        if (!b || !b->property("blopQuietAction").isValid())
            continue;
        setLiteralQss(b, propertyActionQss(b->property("blopQuietAction").toBool()));
    }
}

/// Chrome-style settings rows: hairline rules, no boxed cards.
QString propertyRowShellQss(bool last) {
    const QString rule = useSettingsPaper()
                             ? QStringLiteral("1px solid #E6E6E6")
                             : QStringLiteral("1px solid rgba(255,255,255,0.10)");
    const QString hover = useSettingsPaper()
                              ? QStringLiteral("rgba(0,0,0,0.03)")
                              : QStringLiteral("rgba(255,255,255,0.04)");
    const QString press = useSettingsPaper()
                              ? QStringLiteral("rgba(0,0,0,0.05)")
                              : QStringLiteral("rgba(255,255,255,0.07)");
    return QStringLiteral(
               "QWidget#SettingsPropRow {"
               "  background: transparent;"
               "  border: none;"
               "  border-bottom: %1;"
               "  border-radius: 0px;"
               "  margin: 0px;"
               "}"
               "QWidget#SettingsPropRow:hover {"
               "  background: %2;"
               "  border-radius: 0px;"
               "}"
               "QWidget#SettingsPropRow:pressed { background: %3; }")
        .arg(last ? QStringLiteral("none") : rule, hover, press);
}

QString propertyActionQss(bool destructive) {
    if (destructive) {
        return QStringLiteral(
            "QPushButton {"
            "  background: transparent; color: #C0392B; border: none;"
            "  text-align: right; font-size: 11px; font-weight: 600;"
            "  padding: 0px 4px; min-height: 22px; max-height: 22px;"
            "  border-radius: 4px;"
            "}"
            "QPushButton:hover { color: #A93226; background: rgba(192,57,43,0.08); }"
            "QPushButton:pressed { background: rgba(192,57,43,0.14); }");
    }
    return QStringLiteral(
               "QPushButton {"
               "  background: %1; color: %2;"
               "  border: 1px solid %3; border-radius: 6px;"
               "  text-align: center; font-size: 13px; font-weight: 600;"
               "  padding: 0 12px; min-height: %5px; max-height: %5px;"
               "}"
               "QPushButton:hover { background: %4; }"
               "QPushButton:pressed { background: %4; }"
               "QPushButton:checked { background: %4; color: %2; }")
        .arg(BlopTheme::instance().isDark() ? QStringLiteral("#1C2028")
                                            : QStringLiteral("#FFFFFF"),
             settingsInk(),
             BlopTheme::instance().isDark()
                 ? QStringLiteral("rgba(255,255,255,0.12)")
                 : QStringLiteral("#E5E7EB"),
             BlopTheme::instance().isDark() ? QStringLiteral("#262B34")
                                            : QStringLiteral("#F9FAFB"))
        .arg(settingsSegmentMinHeight());
}

QWidget *makePropertyRow(QWidget *parent, const QString &label,
                         QWidget *action, bool last, const QString &searchKeys,
                         const QString &description) {
    auto *row = new QWidget(parent);
    row->setObjectName(QStringLiteral("SettingsPropRow"));
    row->setProperty("blopPropLast", last);
    QString keys = label;
    if (!searchKeys.isEmpty())
        keys += QLatin1Char(' ') + searchKeys;
    if (!description.isEmpty())
        keys += QLatin1Char(' ') + description;
    tagSearchKeys(row, keys);
    row->setAttribute(Qt::WA_StyledBackground, true);
    row->setAttribute(Qt::WA_Hover, true);
    const bool phoneStack = UiScale::isAndroidPhoneUi(parent);
    const int rowH = phoneStack
                         ? UiScale::dp(BlopStyle::touchTargetMinDp())
                         : UiScale::dp(description.isEmpty() ? 56 : 68);
    row->setMinimumHeight(rowH);
    row->setMaximumHeight(QWIDGETSIZE_MAX);
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    row->setCursor(Qt::PointingHandCursor);
    row->setStyleSheet(propertyRowShellQss(last));

    auto *textCol = new QWidget(row);
    textCol->setAttribute(Qt::WA_StyledBackground, true);
    textCol->setStyleSheet(QStringLiteral("background: transparent; border: none;"));
    auto *textLay = new QVBoxLayout(textCol);
    textLay->setContentsMargins(0, 0, 0, 0);
    textLay->setSpacing(UiScale::dp(2));
    auto *lbl = new QLabel(label, textCol);
    lbl->setObjectName(QStringLiteral("PropLabel"));
    lbl->setWordWrap(false);
    lbl->setStyleSheet(QStringLiteral(
                           "color: %1; font-size: %2px; font-weight: 500;"
                           "background: transparent;")
                           .arg(settingsInk())
                           .arg(UiScale::dp(phoneStack ? 13 : 15)));
    textLay->addWidget(lbl);
    if (!description.isEmpty()) {
        auto *desc = new QLabel(description, textCol);
        desc->setObjectName(QStringLiteral("PropDesc"));
        desc->setWordWrap(true);
        desc->setStyleSheet(QStringLiteral(
                                "color: %1; font-size: %2px; font-weight: 400;"
                                "background: transparent;")
                                .arg(settingsInkMuted())
                                .arg(UiScale::dp(13)));
        textLay->addWidget(desc);
    }

    if (phoneStack) {
        auto *lay = new QVBoxLayout(row);
        lay->setContentsMargins(UiScale::dp(12), UiScale::dp(8), UiScale::dp(12),
                                UiScale::dp(8));
        lay->setSpacing(UiScale::dp(6));
        lay->addWidget(textCol);
        if (action) {
            action->setParent(row);
            action->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            if (auto *btn = qobject_cast<QPushButton *>(action)) {
                btn->setCursor(Qt::PointingHandCursor);
                btn->setFlat(true);
                BlopRipple::attachPressFeedback(btn, 0.96);
            }
            lay->addWidget(action);
        }
    } else {
        auto *lay = new QHBoxLayout(row);
        lay->setContentsMargins(0, UiScale::dp(12), 0, UiScale::dp(12));
        lay->setSpacing(UiScale::dp(16));
        lay->addWidget(textCol, 1, Qt::AlignVCenter);
        if (action) {
            action->setParent(row);
            if (auto *btn = qobject_cast<QPushButton *>(action)) {
                btn->setCursor(Qt::PointingHandCursor);
                btn->setFlat(false);
                BlopRipple::attachPressFeedback(btn, 0.96);
            }
            lay->addWidget(action, 0, Qt::AlignVCenter | Qt::AlignRight);
        }
    }
    return row;
}

/// Notion-style row with title + muted status on the left, quiet actions right.
QWidget *makeNamedPropertyRow(QWidget *parent, const QString &title,
                              const QString &status, QWidget *actions,
                              bool last, const QString &searchKeys) {
    auto *row = new QWidget(parent);
    row->setObjectName(QStringLiteral("SettingsPropRow"));
    row->setProperty("blopPropLast", last);
    tagSearchKeys(row, searchKeys.isEmpty()
                           ? (title + QLatin1Char(' ') + status)
                           : (title + QLatin1Char(' ') + status + QLatin1Char(' ')
                              + searchKeys));
    row->setAttribute(Qt::WA_StyledBackground, true);
    row->setAttribute(Qt::WA_Hover, true);
    const bool phoneStack = UiScale::isAndroidPhoneUi(parent);
    row->setMinimumHeight(phoneStack ? UiScale::dp(44) : UiScale::dp(68));
    row->setMaximumHeight(QWIDGETSIZE_MAX);
    row->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    row->setStyleSheet(propertyRowShellQss(last));

    auto *textCol = new QVBoxLayout();
    textCol->setContentsMargins(0, 0, 0, 0);
    textCol->setSpacing(0);
    auto *titleLbl = new QLabel(title, row);
    titleLbl->setWordWrap(false);
    titleLbl->setStyleSheet(QStringLiteral(
        "color: %1; font-size: %2px; font-weight: 600;"
        "background: transparent;")
                                .arg(settingsInk())
                                .arg(UiScale::dp(15)));
    textCol->addWidget(titleLbl);
    if (!status.isEmpty()) {
        auto *st = new QLabel(status, row);
        st->setObjectName(QStringLiteral("PropStatus"));
        st->setWordWrap(true);
        st->setStyleSheet(QStringLiteral(
            "color: %1; font-size: 13px; font-weight: 400;"
            "background: transparent; padding-bottom: 1px;")
                              .arg(settingsInkMuted()));
        textCol->addWidget(st);
    }

    if (phoneStack) {
        auto *lay = new QVBoxLayout(row);
        lay->setContentsMargins(UiScale::dp(12), UiScale::dp(6), UiScale::dp(10),
                                UiScale::dp(6));
        lay->setSpacing(UiScale::dp(4));
        lay->addLayout(textCol);
        if (actions) {
            actions->setParent(row);
            actions->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
            lay->addWidget(actions);
        }
    } else {
        auto *lay = new QHBoxLayout(row);
        lay->setContentsMargins(0, UiScale::dp(12), 0, UiScale::dp(12));
        lay->setSpacing(UiScale::dp(16));
        lay->addLayout(textCol, 1);
        if (actions) {
            actions->setParent(row);
            lay->addWidget(actions, 0, Qt::AlignVCenter);
        }
    }
    return row;
}

QPushButton *makeQuietAction(QWidget *parent, const QString &text,
                             bool destructive) {
    auto *b = new QPushButton(text, parent);
    b->setCursor(Qt::PointingHandCursor);
    b->setFlat(true);
    b->setProperty("blopQuietAction", destructive);
    setLiteralQss(b, propertyActionQss(destructive));
    return b;
}

void refreshThemedTree(QWidget *root) {
    if (!root)
        return;
    applyStoredQss(root);
    const auto kids = root->findChildren<QWidget *>();
    for (QWidget *w : kids) {
        applyStoredQss(w);
        w->update();
    }
}

} // namespace SettingsUi
