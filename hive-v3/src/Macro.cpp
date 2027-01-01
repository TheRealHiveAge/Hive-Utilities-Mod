#include "Macro.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <fstream>
#include <vector>

using namespace geode::prelude;

namespace {
    struct Input {
        unsigned int tick;
        int button;
        bool down;
        bool player1;
    };

    hive::macro::Mode selected = hive::macro::Mode::Off;
    hive::macro::Mode active = hive::macro::Mode::Off; // modo da tentativa atual
    std::vector<Input> inputs;
    size_t nextInput = 0;
    bool injecting = false;

    std::filesystem::path macroPath(GJGameLevel* level) {
        const int id = level->m_levelID.value();
        auto name = id > 0 ? fmt::format("{}", id) : std::string(level->m_levelName);
        for (auto& c : name) {
            if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
        }
        return Mod::get()->getSaveDir() / fmt::format("macro-{}.txt", name);
    }

    void save(GJGameLevel* level) {
        if (active != hive::macro::Mode::Record || inputs.empty()) return;
        std::ofstream file(macroPath(level), std::ios::trunc);
        for (auto const& input : inputs) {
            file << input.tick << ' ' << input.button << ' ' << input.down << ' ' << input.player1 << '\n';
        }
    }

    void load(GJGameLevel* level) {
        inputs.clear();
        std::ifstream file(macroPath(level));
        Input input{};
        while (file >> input.tick >> input.button >> input.down >> input.player1) {
            inputs.push_back(input);
        }
    }
}

namespace hive::macro {
    Mode mode() { return selected; }
    void setMode(Mode value) { selected = value; }
}

class $modify(HiveMacroGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto play = PlayLayer::get();
        if (play && static_cast<GJBaseGameLayer*>(play) == this) {
            // Durante a reproducao, so os inputs da macro valem.
            if (active == hive::macro::Mode::Play && !injecting) return;
            if (active == hive::macro::Mode::Record) {
                inputs.push_back({m_gameState.m_currentProgress, button, down, isPlayer1});
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto play = PlayLayer::get();
        if (active == hive::macro::Mode::Play && play && static_cast<GJBaseGameLayer*>(play) == this) {
            while (nextInput < inputs.size() && inputs[nextInput].tick <= m_gameState.m_currentProgress) {
                const auto input = inputs[nextInput++];
                injecting = true;
                this->handleButton(input.down, input.button, input.player1);
                injecting = false;
            }
        }
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);
    }
};

class $modify(HiveMacroPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        active = hive::macro::Mode::Off;
        inputs.clear();
        return PlayLayer::init(level, useReplay, dontCreateObjects);
    }

    void resetLevel() {
        const bool sameRecording = active == hive::macro::Mode::Record
            && selected == hive::macro::Mode::Record;
        active = hive::macro::Mode::Off; // ignora inputs gerados pelo proprio reset
        PlayLayer::resetLevel();

        const auto tick = m_gameState.m_currentProgress;
        nextInput = 0;
        if (selected == hive::macro::Mode::Record) {
            // No practice, descarta o que veio depois do checkpoint.
            if (!sameRecording) inputs.clear();
            std::erase_if(inputs, [tick](Input const& input) { return input.tick >= tick; });
        } else if (selected == hive::macro::Mode::Play) {
            load(m_level);
            // Modo de teste: a reproducao nunca salva progresso.
            m_isTestMode = true;
        }
        active = selected;
    }

    void levelComplete() {
        save(m_level);
        PlayLayer::levelComplete();
    }

    void onQuit() {
        save(m_level);
        active = hive::macro::Mode::Off;
        // Depois de reproduzir, a fase continua em modo de teste ate sair.
        PlayLayer::onQuit();
    }
};
