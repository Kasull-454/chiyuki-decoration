#include "kcm.h"

#include <KPluginMetaData>
#include <QObject>

#include "../InternalSettings.h"
#include "../SettingsProvider.h"

#include <ui_config.h>

#include "../TilingLayoutParser.h"
#include "TilingLayoutPreview.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QScrollArea>

#include <KLocalizedString>
#include <KPluginFactory>
#include <KWindowSystem>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDebug>
#include <QIcon>
#include <QLabel>
#include <QTabBar>
#include <QFontDatabase>


K_PLUGIN_CLASS_WITH_JSON(MaterialDecorationKCM, "chiyukidecoration_kcm.json")

MaterialDecorationKCM::MaterialDecorationKCM(QObject *parent, const KPluginMetaData &data)
    : KCModule(qobject_cast<QWidget*>(parent), data)
    , m_ui(std::make_unique<Ui::Config>())
    , m_settings(std::make_unique<Material::InternalSettings>())
{
    m_ui->setupUi(widget());
    if (KWindowSystem::isPlatformX11())
        m_ui->tabWidget->setTabVisible(m_ui->tabWidget->indexOf(m_ui->windowManagementTab), false);

    if (auto *bar = m_ui->tabWidget->findChild<QTabBar *>()) {
        bar->setExpanding(true);
    }

    // Populate combo boxes
    m_ui->kcfg_TitleAlignment->addItems({i18n("Left"),
                                         i18n("Center"),
                                         i18n("Center (Full Width)"),
                                         i18n("Right"),
                                         i18n("Hidden")});

    m_ui->kcfg_ShadowSize->addItems({i18n("None"),
                                     i18n("Small"),
                                     i18n("Medium"),
                                     i18n("Large"),
                                     i18n("Very Large")});
    
    connect(m_ui->kcfg_ShadowStrength, &QSlider::valueChanged, m_ui->spinShadowStrength, &QSpinBox::setValue);
    connect(m_ui->spinShadowStrength, qOverload<int>(&QSpinBox::valueChanged), m_ui->kcfg_ShadowStrength, &QSlider::setValue);

    m_ui->longPressInfoButton->setIcon(QIcon::fromTheme(QStringLiteral("dialog-information")));

    // Tiling layouts: live preview below the editor.
    m_tilingLayoutPreview = new Material::TilingLayoutPreview;
    auto *previewArea = new QScrollArea(m_ui->tilingLayoutsTab);
    previewArea->setWidget(m_tilingLayoutPreview);
    previewArea->setWidgetResizable(false);
    previewArea->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    previewArea->setFrameShape(QFrame::NoFrame);
    m_ui->tilingLayoutsLayout->insertWidget(m_ui->tilingLayoutsLayout->count() - 1, previewArea, 1);
    m_ui->importMouseTilerButton->setIcon(QIcon::fromTheme(QStringLiteral("document-import")));
    m_ui->resetTilingLayoutsButton->setIcon(QIcon::fromTheme(QStringLiteral("edit-reset")));
    QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    m_ui->kcfg_TilingLayouts->setFont(fixed);

    setupConnections();
}

MaterialDecorationKCM::~MaterialDecorationKCM() = default;

void MaterialDecorationKCM::setupConnections()
{
    connect(m_ui->kcfg_TitleAlignment, &QComboBox::currentIndexChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonBaseSize, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TitleBarTopMargin, &QDoubleSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TitleBarBottomMargin, &QDoubleSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_PercentMaximizedTopBottomMargins, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonWidthMarginLeft, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonWidthMarginRight, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonSpacingLeft, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonSpacingRight, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TitleBarLeftMargin, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TitleBarRightMargin, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonCornerRadius, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ButtonBackgroundVerticalInset, &QDoubleSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ActiveOpacity, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_InactiveOpacity, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_CornerRadius, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_OutlineActive, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_UseSystemColors, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_UseCustomBorderColors, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ActiveBorderColor, &KColorButton::changed, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_InactiveBorderColor, &KColorButton::changed, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_MenuAlwaysShow, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_MenuAlwaysShow, &QCheckBox::toggled, this, [this](bool checked) {
        if (!checked) {
            m_ui->kcfg_ShowCaptionOnHover->setChecked(false);
            m_ui->kcfg_ShowCaptionOnHover->setEnabled(false);
        } else {
            m_ui->kcfg_ShowCaptionOnHover->setEnabled(true);
        }
    });
    connect(m_ui->kcfg_SearchEnabled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_SearchEnabled, &QCheckBox::toggled, m_ui->kcfg_ShowDisabledActions, &QWidget::setEnabled);
    connect(m_ui->kcfg_SearchEnabled, &QCheckBox::toggled, m_ui->kcfg_SearchIgnoreTopLevel, &QWidget::setEnabled);
    connect(m_ui->kcfg_SearchEnabled, &QCheckBox::toggled, m_ui->kcfg_SearchIgnoreSubMenus, &QWidget::setEnabled);
    connect(m_ui->kcfg_SearchEnabled, &QCheckBox::toggled, m_ui->kcfg_SearchFuzzyMatching, &QWidget::setEnabled);

    connect(m_ui->kcfg_SearchIgnoreSubMenus, &QCheckBox::toggled, this, [this](bool checked) {
        if (checked) {
            m_ui->kcfg_SearchIgnoreTopLevel->setChecked(true);
        }
        updateChanged();
    });
    connect(m_ui->kcfg_SearchIgnoreTopLevel, &QCheckBox::toggled, this, [this](bool checked) {
        if (!checked) {
            m_ui->kcfg_SearchIgnoreSubMenus->setChecked(false);
        }
        updateChanged();
    });

    const auto updateBorderStuff = [this] {
        const bool useCustom = m_ui->kcfg_UseCustomBorderColors->isChecked();
        m_ui->kcfg_ActiveBorderUsesAccent->setEnabled(useCustom);
        m_ui->kcfg_ActiveBorderColor->setEnabled(useCustom && !m_ui->kcfg_ActiveBorderUsesAccent->isChecked());
        m_ui->label_11->setEnabled(useCustom && !m_ui->kcfg_ActiveBorderUsesAccent->isChecked());
        m_ui->label_12->setEnabled(useCustom);
        m_ui->kcfg_InactiveBorderColor->setEnabled(useCustom);
    };
    connect(m_ui->kcfg_UseCustomBorderColors, &QCheckBox::toggled, this, updateBorderStuff);
    connect(m_ui->kcfg_ActiveBorderUsesAccent, &QCheckBox::toggled, this, updateBorderStuff);
    connect(m_ui->kcfg_ActiveBorderUsesAccent, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);

    connect(m_ui->kcfg_HamburgerMenu, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ShowDisabledActions, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_SearchFuzzyMatching, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_MenuButtonHorzPadding, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_UseSystemMenuFont, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ShadowSize, &QComboBox::currentIndexChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ShadowColor, &KColorButton::changed, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ShadowStrength, &QSlider::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_AnimationsEnabled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_AnimationsDuration, &QSpinBox::valueChanged, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_BottomCorners, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_MenusFollowDecorationColors, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_SquareCornersTiled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_HideCaptionWhenLimitedSpace, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_HideCaptionWhenLimitedSpace, &QCheckBox::toggled, m_ui->kcfg_MinWidthForCaption, &QWidget::setEnabled);
    connect(m_ui->kcfg_HideCaptionWhenLimitedSpace, &QCheckBox::toggled, m_ui->label_minWidthForCaption, &QWidget::setEnabled);
    connect(m_ui->kcfg_MinWidthForCaption, qOverload<int>(&QSpinBox::valueChanged), this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ShowCaptionOnHover, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);

    connect(m_ui->kcfg_TilingPopupHoverEnabled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TilingPopupHoverEnabled, &QCheckBox::toggled, m_ui->kcfg_TilingPopupHoverDelay, &QWidget::setEnabled);
    connect(m_ui->kcfg_TilingPopupHoverDelay, qOverload<int>(&QSpinBox::valueChanged), this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_TilingLayouts, &QPlainTextEdit::textChanged, this, [this] {
        updateTilingLayoutPreview();
        updateChanged();
    });
    connect(m_ui->kcfg_TilingLayoutColumns, qOverload<int>(&QSpinBox::valueChanged), this, [this] {
        updateTilingLayoutPreview();
        updateChanged();
    });
    connect(m_ui->importMouseTilerButton, &QPushButton::clicked, this, &MaterialDecorationKCM::importMouseTilerLayouts);
    connect(m_ui->resetTilingLayoutsButton, &QPushButton::clicked, this, [this] {
        m_ui->kcfg_TilingLayouts->setPlainText(Material::defaultTilingLayouts());
        m_ui->kcfg_TilingLayoutColumns->setValue(2);
    });
    connect(m_ui->kcfg_LongPressEnabled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_LongPressEnabled, &QCheckBox::toggled, m_ui->kcfg_LongPressDuration, &QWidget::setEnabled);
    connect(m_ui->kcfg_LongPressDuration, qOverload<int>(&QSpinBox::valueChanged), this, &MaterialDecorationKCM::updateChanged);

    connect(m_ui->kcfg_DragFromButtonsEnabled, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_RememberWindowState, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_RememberWindowState, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateWindowManagementAvailability);
    connect(m_ui->kcfg_RememberWindowScreen, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_RememberWindowDesktop, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_RestoreWindowTiling, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_ResizeOtherTiledWindows, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);
    connect(m_ui->kcfg_UseKWinPlacementForAdditionalWindows, &QCheckBox::toggled, this, &MaterialDecorationKCM::updateChanged);

    connect(Material::SettingsProvider::self(), &Material::SettingsProvider::configChanged, this, &MaterialDecorationKCM::updateWindowManagementAvailability);
    connect(m_ui->exceptionsWidget, &Material::ExceptionListWidget::changed, this, &MaterialDecorationKCM::updateChanged);
}

void MaterialDecorationKCM::load()
{
    m_settings->load();
    m_ui->exceptionsWidget->load();
    updateUI();
    updateChanged();
}

void MaterialDecorationKCM::loadUIFromSettings(const Material::InternalSettings &settings)
{
    m_ui->kcfg_TitleAlignment->setCurrentIndex(settings.titleAlignment());
    m_ui->kcfg_ButtonBaseSize->setValue(settings.buttonBaseSize());
    m_ui->kcfg_TitleBarTopMargin->setValue(settings.titleBarTopMargin());
    m_ui->kcfg_TitleBarBottomMargin->setValue(settings.titleBarBottomMargin());
    m_ui->kcfg_PercentMaximizedTopBottomMargins->setValue(settings.percentMaximizedTopBottomMargins());
    m_ui->kcfg_ButtonWidthMarginLeft->setValue(settings.buttonWidthMarginLeft());
    m_ui->kcfg_ButtonWidthMarginRight->setValue(settings.buttonWidthMarginRight());
    m_ui->kcfg_ButtonSpacingLeft->setValue(settings.buttonSpacingLeft());
    m_ui->kcfg_ButtonSpacingRight->setValue(settings.buttonSpacingRight());
    m_ui->kcfg_TitleBarLeftMargin->setValue(settings.titleBarLeftMargin());
    m_ui->kcfg_TitleBarRightMargin->setValue(settings.titleBarRightMargin());
    m_ui->kcfg_ButtonCornerRadius->setValue(settings.buttonCornerRadius());
    m_ui->kcfg_ButtonBackgroundVerticalInset->setValue(settings.buttonBackgroundVerticalInset());
    m_ui->kcfg_ActiveOpacity->setValue(qRound(settings.activeOpacity() * 100));
    m_ui->kcfg_InactiveOpacity->setValue(qRound(settings.inactiveOpacity() * 100));
    m_ui->kcfg_CornerRadius->setValue(settings.cornerRadius());
    m_ui->kcfg_UseSystemColors->setChecked(settings.useSystemColors());
    m_ui->kcfg_UseCustomBorderColors->setChecked(settings.useCustomBorderColors());
    m_ui->kcfg_ActiveBorderUsesAccent->setChecked(settings.activeBorderUsesAccent());
    m_ui->kcfg_ActiveBorderColor->setColor(settings.activeBorderColor());
    m_ui->kcfg_InactiveBorderColor->setColor(settings.inactiveBorderColor());
    const bool useCustom = m_ui->kcfg_UseCustomBorderColors->isChecked();
    m_ui->kcfg_ActiveBorderUsesAccent->setEnabled(useCustom);
    m_ui->kcfg_ActiveBorderColor->setEnabled(useCustom && !settings.activeBorderUsesAccent());
    m_ui->label_11->setEnabled(useCustom && !settings.activeBorderUsesAccent());
    m_ui->label_12->setEnabled(useCustom);
    m_ui->kcfg_InactiveBorderColor->setEnabled(useCustom);
    m_ui->kcfg_MenuAlwaysShow->setChecked(settings.menuAlwaysShow());
    m_ui->kcfg_ShowCaptionOnHover->setChecked(settings.showCaptionOnHover());
    m_ui->kcfg_ShowCaptionOnHover->setEnabled(settings.menuAlwaysShow());
    m_ui->kcfg_SearchEnabled->setChecked(settings.searchEnabled());
    m_ui->kcfg_ShowDisabledActions->setEnabled(settings.searchEnabled());
    m_ui->kcfg_SearchIgnoreTopLevel->setEnabled(settings.searchEnabled());
    m_ui->kcfg_SearchIgnoreSubMenus->setEnabled(settings.searchEnabled());
    m_ui->kcfg_SearchFuzzyMatching->setEnabled(settings.searchEnabled());
    m_ui->kcfg_HamburgerMenu->setChecked(settings.hamburgerMenu());
    m_ui->kcfg_ShowDisabledActions->setChecked(settings.showDisabledActions());
    m_ui->kcfg_SearchIgnoreTopLevel->setChecked(settings.searchIgnoreTopLevel());
    m_ui->kcfg_SearchIgnoreSubMenus->setChecked(settings.searchIgnoreSubMenus());
    m_ui->kcfg_SearchFuzzyMatching->setChecked(settings.searchFuzzyMatching());
    m_ui->kcfg_MenuButtonHorzPadding->setValue(settings.menuButtonHorzPadding());
    m_ui->kcfg_UseSystemMenuFont->setChecked(settings.useSystemMenuFont());
    m_ui->kcfg_ShadowSize->setCurrentIndex(settings.shadowSize());
    m_ui->kcfg_ShadowColor->setColor(settings.shadowColor());
    m_ui->kcfg_ShadowStrength->setValue(settings.shadowStrength());
    m_ui->kcfg_AnimationsEnabled->setChecked(settings.animationsEnabled());
    m_ui->kcfg_AnimationsDuration->setValue(settings.animationsDuration());
    m_ui->kcfg_BottomCorners->setChecked(settings.bottomCornerRadiusFlag());
    m_ui->kcfg_SquareCornersTiled->setChecked(settings.squareCornersTiled());
    m_ui->kcfg_MenusFollowDecorationColors->setChecked(settings.menusFollowDecorationColors());
    m_ui->kcfg_OutlineActive->setChecked(settings.outlineActive());
    m_ui->kcfg_HideCaptionWhenLimitedSpace->setChecked(settings.hideCaptionWhenLimitedSpace());
    m_ui->kcfg_MinWidthForCaption->setValue(settings.minWidthForCaption());
    m_ui->kcfg_MinWidthForCaption->setEnabled(settings.hideCaptionWhenLimitedSpace());
    m_ui->label_minWidthForCaption->setEnabled(settings.hideCaptionWhenLimitedSpace());

    m_ui->kcfg_TilingPopupHoverEnabled->setChecked(settings.tilingPopupHoverEnabled());
    m_ui->kcfg_TilingPopupHoverDelay->setValue(settings.tilingPopupHoverDelay());
    m_ui->kcfg_TilingLayouts->setPlainText(Material::tilingLayoutsForEditing(settings.tilingLayouts()));
    m_ui->kcfg_TilingLayoutColumns->setValue(settings.tilingLayoutColumns());
    updateTilingLayoutPreview();
    m_ui->kcfg_TilingPopupHoverDelay->setEnabled(settings.tilingPopupHoverEnabled());
    m_ui->kcfg_LongPressEnabled->setChecked(settings.longPressEnabled());
    m_ui->kcfg_LongPressDuration->setValue(settings.longPressDuration());
    m_ui->kcfg_LongPressDuration->setEnabled(settings.longPressEnabled());

    m_ui->kcfg_DragFromButtonsEnabled->setChecked(settings.dragFromButtonsEnabled());
    m_ui->kcfg_RememberWindowState->setChecked(settings.rememberWindowState());
    m_ui->kcfg_RememberWindowScreen->setChecked(settings.rememberWindowScreen());
    m_ui->kcfg_RememberWindowDesktop->setChecked(settings.rememberWindowDesktop());
    m_ui->kcfg_RestoreWindowTiling->setChecked(settings.restoreWindowTiling());
    m_ui->kcfg_ResizeOtherTiledWindows->setChecked(settings.resizeOtherTiledWindows());
    m_ui->kcfg_UseKWinPlacementForAdditionalWindows->setChecked(settings.useKWinPlacementForAdditionalWindows());
    updateWindowManagementAvailability();
}

void MaterialDecorationKCM::updateWindowManagementAvailability()
{
    const bool conflict = Material::SettingsProvider::self()->rememberWindowPositionsEnabled();
    m_ui->windowManagementConflictLabel->setVisible(conflict);
    m_ui->kcfg_RememberWindowState->setEnabled(!conflict);
    m_ui->windowRestorationOptions->setEnabled(!conflict && m_ui->kcfg_RememberWindowState->isChecked());
}

void MaterialDecorationKCM::updateUI()
{
    loadUIFromSettings(*m_settings);
}

void MaterialDecorationKCM::save()
{
    m_ui->exceptionsWidget->save();

    m_settings->setTitleAlignment(m_ui->kcfg_TitleAlignment->currentIndex());
    m_settings->setButtonBaseSize(m_ui->kcfg_ButtonBaseSize->value());
    m_settings->setTitleBarTopMargin(m_ui->kcfg_TitleBarTopMargin->value());
    m_settings->setTitleBarBottomMargin(m_ui->kcfg_TitleBarBottomMargin->value());
    m_settings->setPercentMaximizedTopBottomMargins(m_ui->kcfg_PercentMaximizedTopBottomMargins->value());
    m_settings->setButtonWidthMarginLeft(m_ui->kcfg_ButtonWidthMarginLeft->value());
    m_settings->setButtonWidthMarginRight(m_ui->kcfg_ButtonWidthMarginRight->value());
    m_settings->setButtonSpacingLeft(m_ui->kcfg_ButtonSpacingLeft->value());
    m_settings->setButtonSpacingRight(m_ui->kcfg_ButtonSpacingRight->value());
    m_settings->setTitleBarLeftMargin(m_ui->kcfg_TitleBarLeftMargin->value());
    m_settings->setTitleBarRightMargin(m_ui->kcfg_TitleBarRightMargin->value());
    m_settings->setButtonCornerRadius(m_ui->kcfg_ButtonCornerRadius->value());
    m_settings->setButtonBackgroundVerticalInset(m_ui->kcfg_ButtonBackgroundVerticalInset->value());
    m_settings->setActiveOpacity(static_cast<double>(m_ui->kcfg_ActiveOpacity->value()) / 100.0);
    m_settings->setInactiveOpacity(static_cast<double>(m_ui->kcfg_InactiveOpacity->value()) / 100.0);
    m_settings->setCornerRadius(m_ui->kcfg_CornerRadius->value());
    m_settings->setUseSystemColors(m_ui->kcfg_UseSystemColors->isChecked());
    m_settings->setUseCustomBorderColors(m_ui->kcfg_UseCustomBorderColors->isChecked());
    m_settings->setActiveBorderUsesAccent(m_ui->kcfg_ActiveBorderUsesAccent->isChecked());
    m_settings->setActiveBorderColor(m_ui->kcfg_ActiveBorderColor->color());
    m_settings->setInactiveBorderColor(m_ui->kcfg_InactiveBorderColor->color());
    m_settings->setMenuAlwaysShow(m_ui->kcfg_MenuAlwaysShow->isChecked());
    m_settings->setShowCaptionOnHover(m_ui->kcfg_ShowCaptionOnHover->isChecked());
    m_settings->setSearchEnabled(m_ui->kcfg_SearchEnabled->isChecked());
    m_settings->setHamburgerMenu(m_ui->kcfg_HamburgerMenu->isChecked());
    m_settings->setShowDisabledActions(m_ui->kcfg_ShowDisabledActions->isChecked());
    m_settings->setSearchIgnoreTopLevel(m_ui->kcfg_SearchIgnoreTopLevel->isChecked());
    m_settings->setSearchIgnoreSubMenus(m_ui->kcfg_SearchIgnoreSubMenus->isChecked());
    m_settings->setSearchFuzzyMatching(m_ui->kcfg_SearchFuzzyMatching->isChecked());
    m_settings->setMenuButtonHorzPadding(m_ui->kcfg_MenuButtonHorzPadding->value());
    m_settings->setUseSystemMenuFont(m_ui->kcfg_UseSystemMenuFont->isChecked());
    m_settings->setShadowSize(m_ui->kcfg_ShadowSize->currentIndex());
    m_settings->setShadowColor(m_ui->kcfg_ShadowColor->color());
    m_settings->setShadowStrength(m_ui->kcfg_ShadowStrength->value());
    m_settings->setAnimationsEnabled(m_ui->kcfg_AnimationsEnabled->isChecked());
    m_settings->setAnimationsDuration(m_ui->kcfg_AnimationsDuration->value());
    m_settings->setBottomCornerRadiusFlag(m_ui->kcfg_BottomCorners->isChecked());
    m_settings->setSquareCornersTiled(m_ui->kcfg_SquareCornersTiled->isChecked());
    m_settings->setMenusFollowDecorationColors(m_ui->kcfg_MenusFollowDecorationColors->isChecked());
    m_settings->setOutlineActive(m_ui->kcfg_OutlineActive->isChecked());
    m_settings->setHideCaptionWhenLimitedSpace(m_ui->kcfg_HideCaptionWhenLimitedSpace->isChecked());
    m_settings->setMinWidthForCaption(m_ui->kcfg_MinWidthForCaption->value());

    m_settings->setTilingPopupHoverEnabled(m_ui->kcfg_TilingPopupHoverEnabled->isChecked());
    m_settings->setTilingPopupHoverDelay(m_ui->kcfg_TilingPopupHoverDelay->value());
    m_settings->setTilingLayouts(Material::tilingLayoutsForEditing(m_ui->kcfg_TilingLayouts->toPlainText()));
    m_settings->setTilingLayoutColumns(m_ui->kcfg_TilingLayoutColumns->value());
    m_settings->setLongPressEnabled(m_ui->kcfg_LongPressEnabled->isChecked());
    m_settings->setLongPressDuration(m_ui->kcfg_LongPressDuration->value());

    m_settings->setDragFromButtonsEnabled(m_ui->kcfg_DragFromButtonsEnabled->isChecked());
    m_settings->setRememberWindowState(m_ui->kcfg_RememberWindowState->isChecked());
    m_settings->setRememberWindowScreen(m_ui->kcfg_RememberWindowScreen->isChecked());
    m_settings->setRememberWindowDesktop(m_ui->kcfg_RememberWindowDesktop->isChecked());
    m_settings->setRestoreWindowTiling(m_ui->kcfg_RestoreWindowTiling->isChecked());
    m_settings->setResizeOtherTiledWindows(m_ui->kcfg_ResizeOtherTiledWindows->isChecked());
    m_settings->setUseKWinPlacementForAdditionalWindows(m_ui->kcfg_UseKWinPlacementForAdditionalWindows->isChecked());

    m_settings->save();
    const auto message = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/KWin"),
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("reconfigure"));
    auto *watcher = new QDBusPendingCallWatcher(
        QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished,
            this, [](QDBusPendingCallWatcher *finished) {
        const QDBusPendingReply<> reply = *finished;
        if (reply.isError()) {
            qWarning() << "Material Decoration: failed to notify KWin to reconfigure:"
                       << reply.error().name()
                       << reply.error().message();
        }
        finished->deleteLater();
    });
    updateChanged();
}

void MaterialDecorationKCM::defaults()
{
    m_ui->exceptionsWidget->defaults();

    Material::InternalSettings s;
    s.setDefaults();

    loadUIFromSettings(s);

    updateChanged();
}

bool MaterialDecorationKCM::isChanged() const
{
    if (Material::tilingLayoutsForEditing(m_ui->kcfg_TilingLayouts->toPlainText()) != Material::tilingLayoutsForEditing(m_settings->tilingLayouts())) return true;
    if (m_ui->kcfg_TilingLayoutColumns->value() != m_settings->tilingLayoutColumns()) return true;
    if (m_ui->kcfg_TitleAlignment->currentIndex() != m_settings->titleAlignment()) return true;
    if (m_ui->kcfg_ButtonBaseSize->value() != m_settings->buttonBaseSize()) return true;
    if (!qFuzzyCompare(m_ui->kcfg_TitleBarTopMargin->value(), m_settings->titleBarTopMargin())) return true;
    if (!qFuzzyCompare(m_ui->kcfg_TitleBarBottomMargin->value(), m_settings->titleBarBottomMargin())) return true;
    if (m_ui->kcfg_PercentMaximizedTopBottomMargins->value() != m_settings->percentMaximizedTopBottomMargins()) return true;
    if (m_ui->kcfg_ButtonWidthMarginLeft->value() != m_settings->buttonWidthMarginLeft()) return true;
    if (m_ui->kcfg_ButtonWidthMarginRight->value() != m_settings->buttonWidthMarginRight()) return true;
    if (m_ui->kcfg_ButtonSpacingLeft->value() != m_settings->buttonSpacingLeft()) return true;
    if (m_ui->kcfg_ButtonSpacingRight->value() != m_settings->buttonSpacingRight()) return true;
    if (m_ui->kcfg_TitleBarLeftMargin->value() != m_settings->titleBarLeftMargin()) return true;
    if (m_ui->kcfg_TitleBarRightMargin->value() != m_settings->titleBarRightMargin()) return true;
    if (m_ui->kcfg_ButtonCornerRadius->value() != m_settings->buttonCornerRadius()) return true;
    if (!qFuzzyCompare(m_ui->kcfg_ButtonBackgroundVerticalInset->value(), m_settings->buttonBackgroundVerticalInset())) return true;
    if (m_ui->kcfg_ActiveOpacity->value() != qRound(m_settings->activeOpacity() * 100)) return true;
    if (m_ui->kcfg_InactiveOpacity->value() != qRound(m_settings->inactiveOpacity() * 100)) return true;
    if (m_ui->kcfg_CornerRadius->value() != m_settings->cornerRadius()) return true;
    if (m_ui->kcfg_UseSystemColors->isChecked() != m_settings->useSystemColors()) return true;
    if (m_ui->kcfg_UseCustomBorderColors->isChecked() != m_settings->useCustomBorderColors()) return true;
    if (m_ui->kcfg_ActiveBorderUsesAccent->isChecked() != m_settings->activeBorderUsesAccent()) return true;
    if (m_ui->kcfg_ActiveBorderColor->color() != m_settings->activeBorderColor()) return true;
    if (m_ui->kcfg_InactiveBorderColor->color() != m_settings->inactiveBorderColor()) return true;
    if (m_ui->kcfg_MenuAlwaysShow->isChecked() != m_settings->menuAlwaysShow()) return true;
    if (m_ui->kcfg_ShowCaptionOnHover->isChecked() != m_settings->showCaptionOnHover()) return true;
    if (m_ui->kcfg_SearchEnabled->isChecked() != m_settings->searchEnabled()) return true;
    if (m_ui->kcfg_HamburgerMenu->isChecked() != m_settings->hamburgerMenu()) return true;
    if (m_ui->kcfg_ShowDisabledActions->isChecked() != m_settings->showDisabledActions()) return true;
    if (m_ui->kcfg_SearchIgnoreTopLevel->isChecked() != m_settings->searchIgnoreTopLevel()) return true;
    if (m_ui->kcfg_SearchIgnoreSubMenus->isChecked() != m_settings->searchIgnoreSubMenus()) return true;
    if (m_ui->kcfg_SearchFuzzyMatching->isChecked() != m_settings->searchFuzzyMatching()) return true;
    if (m_ui->kcfg_MenuButtonHorzPadding->value() != m_settings->menuButtonHorzPadding()) return true;
    if (m_ui->kcfg_UseSystemMenuFont->isChecked() != m_settings->useSystemMenuFont()) return true;
    if (m_ui->kcfg_ShadowSize->currentIndex() != m_settings->shadowSize()) return true;
    if (m_ui->kcfg_ShadowColor->color() != m_settings->shadowColor()) return true;
    if (m_ui->kcfg_ShadowStrength->value() != m_settings->shadowStrength()) return true;
    if (m_ui->kcfg_AnimationsEnabled->isChecked() != m_settings->animationsEnabled()) return true;
    if (m_ui->kcfg_AnimationsDuration->value() != m_settings->animationsDuration()) return true;
    if (m_ui->kcfg_BottomCorners->isChecked() != m_settings->bottomCornerRadiusFlag()) return true;
    if (m_ui->kcfg_SquareCornersTiled->isChecked() != m_settings->squareCornersTiled()) return true;
    if (m_ui->kcfg_MenusFollowDecorationColors->isChecked() != m_settings->menusFollowDecorationColors()) return true;
    if (m_ui->kcfg_OutlineActive->isChecked() != m_settings->outlineActive()) return true;
    if (m_ui->kcfg_HideCaptionWhenLimitedSpace->isChecked() != m_settings->hideCaptionWhenLimitedSpace()) return true;
    if (m_ui->kcfg_MinWidthForCaption->value() != m_settings->minWidthForCaption()) return true;
    if (m_ui->kcfg_TilingPopupHoverEnabled->isChecked() != m_settings->tilingPopupHoverEnabled()) return true;
    if (m_ui->kcfg_TilingPopupHoverDelay->value() != m_settings->tilingPopupHoverDelay()) return true;
    if (m_ui->kcfg_LongPressEnabled->isChecked() != m_settings->longPressEnabled()) return true;
    if (m_ui->kcfg_LongPressDuration->value() != m_settings->longPressDuration()) return true;
    if (m_ui->kcfg_DragFromButtonsEnabled->isChecked() != m_settings->dragFromButtonsEnabled()) return true;
    if (m_ui->kcfg_RememberWindowState->isChecked() != m_settings->rememberWindowState()) return true;
    if (m_ui->kcfg_RememberWindowScreen->isChecked() != m_settings->rememberWindowScreen()) return true;
    if (m_ui->kcfg_RememberWindowDesktop->isChecked() != m_settings->rememberWindowDesktop()) return true;
    if (m_ui->kcfg_RestoreWindowTiling->isChecked() != m_settings->restoreWindowTiling()) return true;
    if (m_ui->kcfg_ResizeOtherTiledWindows->isChecked() != m_settings->resizeOtherTiledWindows()) return true;
    if (m_ui->kcfg_UseKWinPlacementForAdditionalWindows->isChecked() != m_settings->useKWinPlacementForAdditionalWindows()) return true;

    if (m_ui->exceptionsWidget->isChanged()) return true;

    return false;
}

void MaterialDecorationKCM::updateChanged()
{
    setNeedsSave(isChanged());
}

#include "kcm.moc"

void MaterialDecorationKCM::updateTilingLayoutPreview()
{
    if (!m_tilingLayoutPreview) return;
    const QString text = m_ui->kcfg_TilingLayouts->toPlainText();
    m_tilingLayoutPreview->setLayouts(text, m_ui->kcfg_TilingLayoutColumns->value());
    m_tilingLayoutPreview->adjustSize();

    int lines = 0;
    for (const auto &line : Material::tilingLayoutsForEditing(text).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        if (!line.startsWith(QLatin1Char('#'))) ++lines;
    }
    const int valid = m_tilingLayoutPreview->layoutCount();
    if (valid == 0) {
        m_ui->tilingLayoutsStatus->setText(i18nd("materialdecoration", "No valid layout: the popup will use the defaults."));
    } else if (valid < lines) {
        m_ui->tilingLayoutsStatus->setText(i18nd("materialdecoration", "%1 of %2 lines are valid layouts; the others are ignored.", valid, lines));
    } else {
        m_ui->tilingLayoutsStatus->setText(i18ndp("materialdecoration", "%1 layout", "%1 layouts", valid));
    }
}

void MaterialDecorationKCM::importMouseTilerLayouts()
{
    const auto group = KSharedConfig::openConfig(QStringLiteral("kwinrc"))->group(QStringLiteral("Script-mousetiler"));
    const QString source = group.readEntry("popupLayout", QString());
    QStringList imported;
    for (const auto &line : source.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        // Keep plain zone layouts only; MouseTiler actions have no equivalent here.
        if (!Material::parseTilingLayouts(line).isEmpty()) imported.append(line.trimmed());
    }
    if (imported.isEmpty()) {
        m_ui->tilingLayoutsStatus->setText(i18nd("materialdecoration", "No MouseTiler popup layouts found in kwinrc."));
        return;
    }
    // Keep KWin's live custom layout available after the import.
    imported.append(QStringLiteral("SPECIAL_KWIN_CUSTOM"));
    m_ui->kcfg_TilingLayouts->setPlainText(imported.join(QLatin1Char('\n')));
}
