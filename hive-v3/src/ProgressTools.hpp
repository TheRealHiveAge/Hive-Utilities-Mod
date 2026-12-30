#pragma once

#include <string>
#include <vector>

namespace hive::progress {
    bool saveBookmark();
    std::vector<int> bookmarks();
    void clearBookmarks();
    void openBookmarks();
    std::string exportReport();
}
