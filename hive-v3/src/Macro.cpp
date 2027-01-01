#include "Macro.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CheckpointObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <array>
#include <fstream>
#include <vector>

using namespace geode::prelude;

namespace {
    using hive::macro::Mode;

    struct Input {
        unsigned int frame;
        int button;
        bool down;
        bool player1;
    };

    Mode selected = Mode::Off;
    Mode active = Mode::Off; // modo da tentativa atual
    std::vector<Input> inputs;
    size_t nextInput = 0;
    unsigned int frame = 0; // passos de fisica desde o inicio da tentativa
    bool injecting = false;

    bool isPlayLayer(GJBaseGameLayer* layer) {
        auto play = PlayLayer::get();
        return play && static_cast<GJBaseGameLayer*>(play) == layer;
    }

    std::filesystem::path saveDir() {
        return std::filesystem::path(Mod::get()->getSaveDir().native());
    }

    std::filesystem::path macroPath(GJGameLevel* level) {
        const int id = level->m_levelID.value();
        auto name = id > 0 ? fmt::format("{}", id) : std::string(level->m_levelName);
        for (auto& c : name) {
            if (!std::isalnum(static_cast<unsigned char>(c))) c = '_';
        }
        return saveDir() / fmt::format("macro-{}.txt", name);
    }

    void save(GJGameLevel* level) {
        if (active != Mode::Record || inputs.empty()) return;
        std::ofstream file(macroPath(level), std::ios::trunc);
        for (auto const& input : inputs) {
            file << input.frame << ' ' << input.button << ' ' << input.down << ' ' << input.player1 << '\n';
        }
    }

    void load(GJGameLevel* level) {
        inputs.clear();
        std::ifstream file(macroPath(level));
        Input input{};
        while (file >> input.frame >> input.button >> input.down >> input.player1) {
            inputs.push_back(input);
        }
    }

    // Solta no ponto de retorno o que ainda estava apertado na gravacao.
    void releaseHeld() {
        std::array<std::array<bool, 4>, 2> held{};
        for (auto const& input : inputs) {
            if (input.button > 0 && input.button < 4) held[input.player1][input.button] = input.down;
        }
        for (int player = 0; player < 2; ++player) {
            for (int button = 1; button < 4; ++button) {
                if (held[player][button]) inputs.push_back({frame, button, false, player == 1});
            }
        }
    }
}

namespace hive::macro {
    Mode mode() { return selected; }
    void setMode(Mode value) { selected = value; }
    std::size_t inputCount() { return inputs.size(); }

    std::size_t savedCount() {
        std::error_code error;
        std::size_t count = 0;
        for (auto const& entry : std::filesystem::directory_iterator(saveDir(), error)) {
            if (entry.path().filename().string().starts_with("macro-")) ++count;
        }
        return count;
    }
}

class $modify(HiveMacroCheckpoint, CheckpointObject) {
    struct Fields {
        unsigned int frame = 0;
    };
};

class $modify(HiveMacroGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (isPlayLayer(this)) {
            // Durante a reproducao, so os inputs da macro valem.
            if (active == Mode::Play && !injecting) return;
            if (active == Mode::Record) inputs.push_back({frame, button, down, isPlayer1});
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processQueuedButtons(float dt, bool clearInputQueue) {
        const bool step = dt > 0.f && isPlayLayer(this) && !m_levelEndAnimationStarted;
        if (step && active == Mode::Play) {
            while (nextInput < inputs.size() && inputs[nextInput].frame <= frame) {
                const auto input = inputs[nextInput++];
                injecting = true;
                this->handleButton(input.down, input.button, input.player1);
                injecting = false;
            }
        }
        GJBaseGameLayer::processQueuedButtons(dt, clearInputQueue);
        if (step) ++frame;
    }
};

class $modify(HiveMacroPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        active = Mode::Off;
        inputs.clear();
        frame = 0;
        return PlayLayer::init(level, dontCreateObjects);
    }

    void resetLevel() {
        const bool sameRecording = active == Mode::Record && selected == Mode::Record;
        active = Mode::Off; // ignora inputs gerados pelo proprio reset
        auto checkpoint = m_isPracticeMode ? this->getLastCheckpoint() : nullptr;
        PlayLayer::resetLevel();

        frame = checkpoint ? static_cast<HiveMacroCheckpoint*>(checkpoint)->m_fields->frame : 0;
        nextInput = 0;
        if (selected == Mode::Record) {
            if (!sameRecording) inputs.clear();
            std::erase_if(inputs, [](Input const& input) { return input.frame >= frame; });
            releaseHeld();
        } else if (selected == Mode::Play) {
            load(m_level);
            while (nextInput < inputs.size() && inputs[nextInput].frame < frame) ++nextInput;
            // Modo de teste ate sair da fase: a reproducao nunca salva progresso.
            m_isTestMode = true;
        }
        active = selected;

        this->removeChildByID("hive-macro-status"_spr);
        if (active != Mode::Off) {
            auto label = CCLabelBMFont::create(active == Mode::Record ? "REC" : "BOT", "bigFont.fnt");
            label->setScale(.35f);
            label->setOpacity(160);
            label->setPosition({CCDirector::sharedDirector()->getWinSize().width - 24.f, 12.f});
            label->setID("hive-macro-status"_spr);
            this->addChild(label, 1000);
        }
    }

    CheckpointObject* createCheckpoint() {
        auto checkpoint = PlayLayer::createCheckpoint();
        if (checkpoint) static_cast<HiveMacroCheckpoint*>(checkpoint)->m_fields->frame = frame;
        return checkpoint;
    }

    void levelComplete() {
        save(m_level);
        // Gravacao pronta: desliga para a proxima tentativa nao sobrescrever.
        if (active == Mode::Record) selected = active = Mode::Off;
        PlayLayer::levelComplete();
    }

    void onQuit() {
        // Gravacao incompleta so substitui uma macro salva se for do practice.
        std::error_code error;
        if (m_isPracticeMode || !std::filesystem::exists(macroPath(m_level), error)) save(m_level);
        active = Mode::Off;
        PlayLayer::onQuit();
    }
};
