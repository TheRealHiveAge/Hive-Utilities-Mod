#pragma once

#include <Geode/loader/Event.hpp>

namespace hive::menu {

class HotkeyController {
public:
    static HotkeyController& get();
    void initialize();
    void toggleMenu();

private:
    geode::ListenerHandle m_keybindListener;
};

}