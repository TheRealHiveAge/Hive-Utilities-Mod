#include "ModMenuLayer.hpp"
#include "../Localization.hpp"

#include <hive/api/MenuComponents.hpp>

#include "../icons/SingleIconCustomizer.hpp"
#include "../levels/LevelNameDeletionPopup.hpp"
#include "../notifications/NotificationToast.hpp"
#include "../presets/IconLoadoutManager.hpp"

#include <Geode/Geode.hpp>
#include <Geode/cocos/touch_dispatcher/CCTouchDispatcher.h>
#include <Geode/utils/file.hpp>
#include <Geode/ui/PopupManager.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace hive::menu {

namespace {

constexpr char kBackupFileName[] = "hive-utilities-backup.json";
constexpr char kBackupFormat[] = "hive-utilities-backup";

asp::fs::Path backupPath() {
    return Mod::get()->getSaveDir() / kBackupFileName;
}

bool exportBackup() {
    auto mod = Mod::get();
    auto path = backupPath();
    auto contents = fmt::format(
        "{{\"format\":\"{}\",\"version\":1,\"save\":{},\"settings\":{}}}",
        kBackupFormat,
        mod->getSaveContainerConst().dump(),
        mod->getSavedSettingsData().dump()
    );
    return geode::utils::file::writeStringSafe(path, contents).isOk();
}

bool restoreBackup() {
    auto parsed = geode::utils::file::readJson(backupPath());
    if (!parsed.isOk()) {
        return false;
    }

    auto const& backup = parsed.unwrap();
    if (!backup.isObject()) {
        return false;
    }
    auto format = backup.get("format");
    auto save = backup.get("save");
    auto settings = backup.get("settings");
    if (!format.isOk() || !save.isOk() || !settings.isOk()) {
        return false;
    }
    auto formatText = format.unwrap().asString();
    if (!formatText.isOk() || formatText.unwrap() != kBackupFormat
        || !save.unwrap().isObject() || !settings.unwrap().isObject()) {
        return false;
    }

    auto mod = Mod::get();
    mod->getSaveContainer() = save.unwrap();
    mod->getSavedSettingsData() = settings.unwrap();
    return mod->saveData().isOk();
}

void showNotice(std::string const& title, std::string const& message) {
    if (auto alert = FLAlertLayer::create(title.c_str(), message, "OK")) {
        alert->show();
    }
}

void showDiagnostics() {
    auto mod = Mod::get();
    auto api = Loader::get()->getLoadedMod("hivedot.hive-api");
    auto viewSize = CCDirector::sharedDirector()->getWinSize();
    showNotice(
        std::string(hive::i18n::text(hive::i18n::Text::Diagnostics)),
        fmt::format(
            "Utilities: {} {}\nHive API: {}\nViewport: {:.0f} x {:.0f}\nText scale: {:.2f}\nControl scale: {:.2f}\nContrast: {}",
            mod->getName(),
            mod->getVersion().toVString(),
            api ? "loaded" : "missing",
            viewSize.width,
            viewSize.height,
            mod->getSettingValue<float>("menu-text-scale"),
            mod->getSettingValue<float>("menu-control-scale"),
            mod->getSettingValue<std::string>("menu-contrast")
        )
    );
}

}

bool ModMenuLayer::init() {
    if (!CCLayer::init()) {
        return false;
    }

    auto viewSize = CCDirector::sharedDirector()->getWinSize();
    this->setContentSize(viewSize);
    this->setAnchorPoint({0.f, 0.f});
    this->setPosition({0.f, 0.f});
    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    this->setTouchPriority(0);
    this->setKeypadEnabled(true);
    this->setID("local.geode-mods-workspace/hive-menu");

    auto dimmer = CCLayerColor::create({0, 0, 0, 150}, viewSize.width, viewSize.height);
    if (dimmer) {
        dimmer->setAnchorPoint({0.f, 0.f});
        dimmer->setPosition({0.f, 0.f});
        this->addChild(dimmer);
    }

    m_panelSize = cocos2d::CCSize{
        std::min(450.f, std::max(1.f, viewSize.width - 36.f)),
        std::min(420.f, std::max(1.f, viewSize.height - 36.f)),
    };
    this->showMainMenu();
    return m_panel != nullptr;
}

void ModMenuLayer::registerWithTouchDispatcher() {
    CCTouchDispatcher::get()->addTargetedDelegate(this, this->getTouchPriority(), true);
}

bool ModMenuLayer::ccTouchBegan(CCTouch*, CCEvent*) {
    return m_panel != nullptr;
}

bool ModMenuLayer::canClose() const noexcept {
    return true;
}

void ModMenuLayer::close() {
    if (this->canClose()) {
        this->removeFromParentAndCleanup(true);
    }
}

void ModMenuLayer::keyBackClicked() {
    this->close();
}

void ModMenuLayer::FLAlert_Clicked(FLAlertLayer*, bool btn2) {
    if (!m_restoreBackupPending) {
        return;
    }
    m_restoreBackupPending = false;
    if (!btn2) {
        return;
    }
    auto language = hive::i18n::currentLanguage();
    showNotice(
        std::string(hive::i18n::text(hive::i18n::Text::BackupRestore, language)),
        restoreBackup()
            ? std::string(hive::i18n::text(hive::i18n::Text::BackupRestored, language))
            : std::string(hive::i18n::text(hive::i18n::Text::BackupInvalid, language))
    );
}

void ModMenuLayer::clearPanel() {
    m_optionsContainer = nullptr;
    if (m_panel) {
        m_panel->removeFromParentAndCleanup(true);
        m_panel = nullptr;
    }
}

void ModMenuLayer::showMainMenu() {
    this->clearPanel();
    if (m_panelSize.width < 1.f || m_panelSize.height < 1.f) {
        auto viewSize = CCDirector::sharedDirector()->getWinSize();
        m_panelSize = cocos2d::CCSize{
            std::min(450.f, std::max(1.f, viewSize.width - 36.f)),
            std::min(420.f, std::max(1.f, viewSize.height - 36.f)),
        };
    }

    m_panel = hive::api::createPanel(this, m_panelSize, {0.f, 0.f});
    if (!m_panel) {
        return;
    }

    auto language = hive::i18n::currentLanguage();
    auto panelWidth = m_panelSize.width;
    auto panelHeight = m_panelSize.height;
    if (auto title = hive::api::createGameLabel(
        m_panel,
        "Hive's Utilities",
        {0.f, panelHeight * .39f},
        .88f,
        hive::api::MenuPalette::text,
        false,
        panelWidth - 36.f,
        "goldFont.fnt"
    )) {
    }
    if (auto subtitle = hive::api::createGameLabel(
        m_panel,
        hive::i18n::text(hive::i18n::Text::MenuSubtitle, language),
        {0.f, panelHeight * .30f},
        .52f,
        hive::api::MenuPalette::muted,
        true,
        panelWidth - 32.f
    )) {
    }


    auto close = hive::api::createNavigationButton(
        m_panel,
        "×",
        {panelWidth * .5f - 28.f, panelHeight * .5f - 26.f},
        {38.f, 38.f},
        false,
        [this] { this->close(); }
    );
    if (close) {
    }
    this->updateOptions();
}

void ModMenuLayer::updateOptions() {
    if (!m_panel) {
        return;
    }
    if (m_optionsContainer) {
        m_optionsContainer->removeFromParentAndCleanup(true);
        m_optionsContainer = nullptr;
    }

    m_optionsContainer = cocos2d::CCNode::create();
    if (!m_optionsContainer) {
        return;
    }
    m_optionsContainer->setContentSize(m_panelSize);
    m_optionsContainer->setAnchorPoint({0.f, 0.f});
    m_optionsContainer->setPosition({0.f, 0.f});
    m_panel->addChild(m_optionsContainer, 2);

    auto language = hive::i18n::currentLanguage();
    if (m_showContributions) {
        auto listWidth = m_panelSize.width - 36.f;
        if (auto heading = hive::api::createGameLabel(
            m_optionsContainer,
            hive::i18n::text(hive::i18n::Text::Contributions, language),
            {0.f, 0.f},
            .76f,
            hive::api::MenuPalette::accentText,
            false,
            listWidth,
            "goldFont.fnt"
        )) {
        }
        auto contributorPanel = hive::api::createPanel(
            m_optionsContainer,
            {listWidth, std::min(78.f, m_panelSize.height * .25f)},
            {0.f, -m_panelSize.height * .13f}
        );
        if (contributorPanel) {
        }
        if (auto contributor = hive::api::createGameLabel(
            m_optionsContainer,
            "wChoc",
            {0.f, -m_panelSize.height * .08f},
            .78f,
            hive::api::MenuPalette::text
        )) {
            contributor->setSkewX(-12.f);
        }
        if (auto role = hive::api::createGameLabel(
            m_optionsContainer,
            hive::i18n::text(hive::i18n::Text::ContributorRole, language),
            {0.f, -m_panelSize.height * .17f},
            .5f,
            hive::api::MenuPalette::muted
        )) {
        }
        auto back = hive::api::createNavigationButton(
            m_optionsContainer,
            hive::i18n::text(hive::i18n::Text::Back, language),
            {0.f, -m_panelSize.height * .36f},
            {std::min(listWidth, 240.f), 46.f},
            false,
            [this] {
                m_showContributions = false;
                this->updateOptions();
            }
        );
        if (back) {
        }
        return;
    }

    struct MenuAction {
        std::string label;
        std::string description;
        std::function<void()> callback;
        bool enabled;
    };
    std::vector<MenuAction> actions{
        {
            std::string(hive::i18n::text(hive::i18n::Text::OptionIndividualTitle, language)),
            std::string(hive::i18n::text(hive::i18n::Text::OptionIndividualDescription, language)),
            [] {
                if (auto customizer = hive::icons::SingleIconCustomizer::create()) {
                    PopupManager::get().manage(customizer).showInstant();
                }
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::OptionLoadoutsTitle, language)),
            std::string(hive::i18n::text(hive::i18n::Text::OptionLoadoutsDescription, language)),
            [] {
                if (auto manager = hive::presets::IconLoadoutManager::create()) {
                    PopupManager::get().manage(manager).showInstant();
                }
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::DeleteLevels, language)),
            std::string(hive::i18n::text(hive::i18n::Text::DeleteLocalOnly, language)),
            [] {
                if (auto popup = hive::levels::LevelNameDeletionPopup::create()) {
                    PopupManager::get().manage(popup).showInstant();
                }
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::NotificationTestTitle, language)),
            std::string(hive::i18n::text(hive::i18n::Text::NotificationTestDetail, language)),
            [] { hive::notifications::NotificationToast::showTestNotification(); },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::BackupExport, language)),
            std::string(hive::i18n::text(hive::i18n::Text::BackupExportDescription, language)),
            [] {
                auto path = backupPath();
                auto language = hive::i18n::currentLanguage();
                showNotice(
                    std::string(hive::i18n::text(hive::i18n::Text::BackupExport, language)),
                    exportBackup()
                        ? fmt::format("Backup saved to:\n{}", path.string())
                        : "Could not write the backup file."
                );
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::BackupRestore, language)),
            std::string(hive::i18n::text(hive::i18n::Text::BackupRestoreDescription, language)),
            [this] {
                m_restoreBackupPending = true;
                auto language = hive::i18n::currentLanguage();
                auto alert = FLAlertLayer::create(
                    this,
                    std::string(hive::i18n::text(hive::i18n::Text::BackupConfirm, language)).c_str(),
                    fmt::format(
                        fmt::runtime(std::string(
                            hive::i18n::text(hive::i18n::Text::BackupConfirmMessage, language)
                        )),
                        backupPath().string()
                    ),
                    std::string(hive::i18n::text(hive::i18n::Text::Cancel, language)).c_str(),
                    std::string(hive::i18n::text(hive::i18n::Text::BackupRestore, language)).c_str()
                );
                if (alert) {
                    alert->show();
                } else {
                    m_restoreBackupPending = false;
                }
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::Diagnostics, language)),
            std::string(hive::i18n::text(hive::i18n::Text::DiagnosticsDescription, language)),
            [] { showDiagnostics(); },
            true,
        },
        {
            fmt::format(
                "{}: {}",
                hive::i18n::text(hive::i18n::Text::LanguageHeader, language),
                hive::i18n::languageName(language, language)
            ),
            std::string(hive::i18n::text(hive::i18n::Text::LanguageDescription, language)),
            [this, language] {
                auto nextLanguage = language == hive::i18n::Language::English
                    ? hive::i18n::Language::Portuguese
                    : language == hive::i18n::Language::Portuguese
                        ? hive::i18n::Language::Spanish
                        : hive::i18n::Language::English;
                Mod::get()->setSettingValue<std::string>(
                    "language", std::string(hive::i18n::settingValue(nextLanguage))
                );
                this->updateOptions();
            },
            true,
        },
        {
            std::string(hive::i18n::text(hive::i18n::Text::Contributions, language)),
            std::string(hive::i18n::text(hive::i18n::Text::ContributionsDescription, language)),
            [this] {
                m_showContributions = true;
                this->updateOptions();
            },
            true,
        },
    };

    auto listWidth = m_panelSize.width - 32.f;
    auto listHeight = std::max(64.f, m_panelSize.height - 142.f);
    constexpr float rowSpacing = 62.f;
    constexpr float contentPadding = 14.f;
    auto contentHeight = std::max(
        listHeight,
        contentPadding * 2.f + static_cast<float>(actions.size()) * rowSpacing
    );
    auto scroll = hive::api::createScrollArea(
        m_panel,
        {listWidth, listHeight},
        {0.f, -m_panelSize.height * .14f},
        contentHeight
    );
    if (!scroll.view || !scroll.content) {
        return;
    }
    m_optionNodes.push_back(scroll.view);

    auto rowTop = contentHeight - contentPadding - 28.f;
    for (auto& action : actions) {
        hive::api::createActionRow(
            scroll.content,
            action.label,
            action.description,
            {0.f, rowTop - contentHeight * .5f},
            listWidth - 4.f,
            std::move(action.callback),
            action.enabled
        );
        rowTop -= rowSpacing;
    }
}

ModMenuLayer* ModMenuLayer::create() {
    auto ret = new ModMenuLayer();
    if (ret->init()) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

}
