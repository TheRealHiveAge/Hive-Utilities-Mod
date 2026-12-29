#pragma once

#include <string>

namespace hive::creator {
    int currentLevelId();
    std::string currentLevelName();
    int taskCount();
    int checkpointCount();
    int historyCount();
    void openEditor();
}
