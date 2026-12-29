
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
    #include <windows.h>
#else
    #include <dirent.h>
#endif

#include "cartridge_io.h"

// Skip hidden files, such as the "._" metadata files macOS Finder writes next
// to copied files on FAT drives (SD cards, USB sticks): they end in .tb.png too
#ifdef _WIN32
static bool is_game_file(const WIN32_FIND_DATA *f) {
    // the "*.tb.png" search pattern already matched the extension
    if (f->dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) return false;
    return f->cFileName[0] != '.';
}
#else
static bool is_game_file(const char *name) {
    size_t len = strlen(name);
    if (name[0] == '.') return false;
    return len >= 7 && strcmp(name + len - 7, ".tb.png") == 0;
}
#endif

int count_games() {
    int count = 0;
#ifdef _WIN32
    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFileA("games\\*.tb.png", &findFileData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (is_game_file(&findFileData)) {
                count++;
            }
        } while (FindNextFileA(hFind, &findFileData) != 0);
        FindClose(hFind);
    }
#else
    DIR *dir = opendir("./games/");
    if (dir == NULL) {
        perror("opendir");
        return 0;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (is_game_file(entry->d_name)) {
            count++;
        }
    }
    closedir(dir);
#endif
    return count;
}

void load_game_by_index(int index) {
    char filepath[256] = {0};
    int count = 0;

#ifdef _WIN32
    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFileA("games\\*.tb.png", &findFileData);
    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    bool found = false;
    do {
        if (!is_game_file(&findFileData)) {
            continue; // jumps to the FindNextFileA condition
        }
        if (count == index) {
            snprintf(filepath, sizeof(filepath), "games\\%s", findFileData.cFileName);
            found = true;
            break;
        }
        count++;
    } while (FindNextFileA(hFind, &findFileData) != 0);
    FindClose(hFind);

    if (!found) {
        return;
    }
#else
    DIR *dir = opendir("./games/");
    if (dir == NULL) {
        perror("opendir");
        return;
    }

    struct dirent *entry;
    bool found = false;
    while ((entry = readdir(dir)) != NULL) {
        const char *name = entry->d_name;
        if (is_game_file(name)) {
            if (count == index) {
                snprintf(filepath, sizeof(filepath), "./games/%s", name);
                found = true;
                break;
            }
            count++;
        }
    }
    closedir(dir);

    if (!found) {
        printf("Game index %d not found\n", index);
        return;
    }
#endif

    load_game(filepath);
}
