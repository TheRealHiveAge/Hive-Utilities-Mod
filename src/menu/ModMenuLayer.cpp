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
#include <Geode/utils/cocos.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/PopupManager.hpp>

#include <algorithm>
#include <array>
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

constexpr float kWidth = 440.f;
constexpr float kHeight = 270.f;
constexpr float kSidebar = 132.f;

// Retangulo arredondado; position e o centro.
CCNode* roundedBox(CCNode* parent, CCSize size, CCPoint position, ccColor3B color, GLubyte opacity) {
    auto box = NineSlice::create("square02b_001.png");
    box->setContentSize(size * 2.f);
    box->setScale(.5f);
    box->setAnchorPoint({.5f, .5f});
    box->setColor(color);
    box->setOpacity(opacity);
    box->setPosition(position);
    parent->addChild(box);
    return box;
}

void addText(CCNode* parent, std::string_view text, CCPoint position, float size, float maxWidth, bool centered = false, GLubyte opacity = 255) {
    auto label = CCLabelTTF::create(std::string(text).c_str(), "Arial", size * 2.f);
    auto width = label->getContentSize().width;
    label->setScale(width * .5f > maxWidth ? maxWidth / width : .5f);
    label->setAnchorPoint({centered ? .5f : 0.f, .5f});
    label->setOpacity(opacity);
    label->setPosition(position);
    parent->addChild(label);
}

void addButton(CCNode* parent, CCNode* face, CCPoint position, std::function<void()> callback) {
    auto item = CCMenuItemExt::createSpriteExtra(face, [callback = std::move(callback)](auto) { callback(); });
    item->m_scaleMultiplier = 1.04f;
    item->setPosition(position);
    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    menu->addChild(item);
    parent->addChild(menu);
}

CCNode* face(CCSize size) {
    auto node = CCNode::create();
    node->setContentSize(size);
    return node;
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
    if (!CCLayer::init()) return false;

    auto viewSize = CCDirector::sharedDirector()->getWinSize();
    this->setContentSize(viewSize);
    this->setTouchEnabled(true);
    this->setTouchMode(kCCTouchesOneByOne);
    this->setTouchPriority(0);
    this->setKeypadEnabled(true);
    this->setID("local.geode-mods-workspace/hive-menu");
    this->addChild(CCLayerColor::create({0, 0, 0, 110}, viewSize.width, viewSize.height));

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
    if (m_panel) {
        m_panel->removeFromParentAndCleanup(true);
        m_panel = nullptr;
    }
}

void ModMenuLayer::showMainMenu() {
    this->clearPanel();
    auto viewSize = CCDirector::sharedDirector()->getWinSize();
    auto language = hive::i18n::currentLanguage();
    auto tr = [language](hive::i18n::Text key) { return std::string(hive::i18n::text(key, language)); };
    auto pick = [language](char const* en, char const* pt, char const* es) {
        return std::string(language == hive::i18n::Language::Portuguese ? pt
            : language == hive::i18n::Language::Spanish ? es : en);
    };

    m_panel = CCNode::create();
    m_panel->setContentSize({kWidth, kHeight});
    m_panel->setAnchorPoint({.5f, .5f});
    m_panel->setPosition(viewSize / 2.f);
    m_panel->setScale(std::min({1.f, (viewSize.width - 20.f) / kWidth, (viewSize.height - 20.f) / kHeight}));
    this->addChild(m_panel);

    roundedBox(m_panel, {kWidth, kHeight}, {kWidth / 2.f, kHeight / 2.f}, {18, 18, 24}, 230);
    roundedBox(m_panel, {kSidebar, kHeight}, {kSidebar / 2.f, kHeight / 2.f}, {255, 255, 255}, 12);
    addText(m_panel, "Hive", {18.f, kHeight - 28.f}, 22.f, kSidebar - 30.f);

    std::array<std::string, 5> tabs{
        pick("Icons", "Icones", "Iconos"),
        pick("Levels", "Niveis", "Niveles"),
        std::string("Backup"),
        pick("Settings", "Ajustes", "Ajustes"),
        tr(hive::i18n::Text::Contributions),
    };
    // Recria o menu no proximo frame, para nao apagar o botao durante o toque.
    auto refresh = [this] {
        queueInMainThread([self = Ref(this)] {
            if (self->getParent()) self->showMainMenu();
        });
    };
    for (int i = 0; i < static_cast<int>(tabs.size()); ++i) {
        CCSize size{kSidebar - 16.f, 28.f};
        auto node = face(size);
        if (i == m_tab) roundedBox(node, size, size / 2.f, {255, 255, 255}, 40);
        addText(node, tabs[i], {12.f, size.height / 2.f}, 13.f, size.width - 20.f, false, i == m_tab ? 255 : 170);
        addButton(m_panel, node, {kSidebar / 2.f, kHeight - 66.f - i * 33.f}, [this, i, refresh] {
            m_tab = i;
            refresh();
        });
    }

    auto left = kSidebar + 18.f;
    auto width = kWidth - kSidebar - 36.f;
    addText(m_panel, tabs[m_tab], {left, kHeight - 28.f}, 18.f, width - 30.f);
    roundedBox(m_panel, {width, 2.f}, {left + width / 2.f, kHeight - 50.f}, {255, 255, 255}, 30);

    CCSize closeSize{24.f, 24.f};
    auto closeNode = face(closeSize);
    addText(closeNode, "X", closeSize / 2.f, 14.f, 20.f, true, 180);
    addButton(m_panel, closeNode, {kWidth - 22.f, kHeight - 26.f}, [this] {
        queueInMainThread([self = Ref(this)] { self->close(); });
    });

    auto y = kHeight - 78.f;
    auto row = [&](std::string const& title, std::string const& detail, std::function<void()> callback) {
        CCSize size{width, 40.f};
        auto node = face(size);
        roundedBox(node, size, size / 2.f, {255, 255, 255}, 24);
        addText(node, title, {12.f, 27.f}, 12.f, width - 24.f);
        addText(node, detail, {12.f, 12.f}, 9.f, width - 24.f, false, 150);
        addButton(m_panel, node, {left + width / 2.f, y}, std::move(callback));
        y -= 48.f;
    };
    using T = hive::i18n::Text;

    if (m_tab == 0) {
        row(tr(T::OptionIndividualTitle), tr(T::OptionIndividualDescription), [] {
            if (auto popup = hive::icons::SingleIconCustomizer::create()) PopupManager::get().manage(popup).showInstant();
        });
        row(tr(T::OptionLoadoutsTitle), tr(T::OptionLoadoutsDescription), [] {
            if (auto popup = hive::presets::IconLoadoutManager::create()) PopupManager::get().manage(popup).showInstant();
        });
    }
    else if (m_tab == 1) {
        row(tr(T::DeleteLevels), tr(T::DeleteLocalOnly), [] {
            if (auto popup = hive::levels::LevelNameDeletionPopup::create()) PopupManager::get().manage(popup).showInstant();
        });
    }
    else if (m_tab == 2) {
        row(tr(T::BackupExport), tr(T::BackupExportDescription), [] {
            showNotice("Backup", exportBackup()
                ? fmt::format("Backup: {}", backupPath().string())
                : std::string("Could not write the backup file."));
        });
        row(tr(T::BackupRestore), tr(T::BackupRestoreDescription), [this] {
            auto language = hive::i18n::currentLanguage();
            auto text = [language](hive::i18n::Text key) { return std::string(hive::i18n::text(key, language)); };
            auto alert = FLAlertLayer::create(
                this,
                text(T::BackupConfirm).c_str(),
                fmt::format(fmt::runtime(text(T::BackupConfirmMessage)), backupPath().string()),
                text(T::Cancel).c_str(),
                text(T::BackupRestore).c_str()
            );
            if (alert) {
                m_restoreBackupPending = true;
                alert->show();
            }
        });
    }
    else if (m_tab == 3) {
        row(
            fmt::format("{}: {}", hive::i18n::text(T::LanguageHeader, language), hive::i18n::languageName(language, language)),
            tr(T::LanguageDescription),
            [language, refresh] {
                auto next = language == hive::i18n::Language::English ? hive::i18n::Language::Portuguese
                    : language == hive::i18n::Language::Portuguese ? hive::i18n::Language::Spanish
                    : hive::i18n::Language::English;
                Mod::get()->setSettingValue<std::string>("language", std::string(hive::i18n::settingValue(next)));
                refresh();
            }
        );
        row(tr(T::NotificationTestTitle), tr(T::NotificationTestDetail), [] {
            hive::notifications::NotificationToast::showTestNotification();
        });
        row(tr(T::Diagnostics), tr(T::DiagnosticsDescription), [] { showDiagnostics(); });
    }
    else {
        addText(m_panel, "wChoc", {left, y}, 16.f, width);
        addText(m_panel, tr(T::ContributorRole), {left, y - 22.f}, 11.f, width, false, 160);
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
