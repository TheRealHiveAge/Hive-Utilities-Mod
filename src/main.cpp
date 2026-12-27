#include <Geode/Geode.hpp>

#include "menu/HotkeyController.hpp"
#include "notifications/NotificationMonitor.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
    hive::menu::HotkeyController::get().initialize();
    hive::notifications::NotificationMonitor::initialize();
    log::info("Hive's Utilities carregado");
}