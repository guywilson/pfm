/*
 * Copyright (C) 2025-2026 Guy Wilson
 *
 * This file is part of PFM.
 *
 * PFM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PFM is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with PFM. If not, see <https://www.gnu.org/licenses/>.
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <stdio.h>
#include <stdint.h>

#include <readline/readline.h>
#include <readline/history.h>

#include "logger.h"
#include "pfm_error.h"
#include "command_table.h"
#include "rlcustom.h"


uint16_t _lineLength = DEFAULT_LINE_LENGTH;
std::unordered_map<std::string, std::string> shortcuts;
static std::vector<std::string> matches;
static size_t matchIndex;

static int handle_cancel_key(int count, int key) {
    throw pfm_field_cancel_error();
}

static int expand_shortcut(int count, int key) {
    int cursor = rl_point;

    int start = cursor - 1;
    while (start >= 0 && !isspace(static_cast<unsigned char>(rl_line_buffer[start]))) {
        --start;
    }
    start++; // move to first char of the word

    int end = cursor;

    if (start < end) {
        std::string word(rl_line_buffer + start, rl_line_buffer + end);

        auto it = shortcuts.find(word);
        if (it != shortcuts.end()) {
            const std::string & replacement = it->second;

            // Remove the original word
            rl_delete_text(start, end);
            rl_point = start; // move cursor to start of word

            // Insert the replacement text
            rl_insert_text(replacement.c_str());
            rl_point = start + replacement.size();
        }
    }

    rl_redisplay();

    return 0;
}

static char *nextCommandMatch(const char * text, int state) {
    Logger & log = Logger::getInstance();

    log.entry("nextCommandMatch()");

    if (matchIndex >= matches.size()) {
        return nullptr; // Readline owns and frees each returned string
    }

    log.exit("nextCommandMatch()");

    return strdup(matches[matchIndex++].c_str());
}

static char **completeCommand(const char *text, int start, int end) {
    matches.clear();
    matchIndex = 0;

    Logger & log = Logger::getInstance();

    log.entry("completeCommand()");

    const std::string prefix(rl_line_buffer);

    log.debug("completeCommand() : text '%s', start %d, end %d", text, start, end);

    if (prefix.starts_with("add")) {
        size_t colonPos = prefix.find_last_of(':');

        if (colonPos != std::string::npos) {
            if (prefix[colonPos - 1] == 'c' && (int)colonPos != end) {
                DBCategory category;
                DBResult<DBCategory> categories = category.retrieveMatchesByCode(prefix.substr(colonPos + 1));

                if (categories.empty()) {
                    return nullptr;
                }

                for (size_t i = 0;i < categories.size();i++) {
                    matches.push_back("c:" + categories[i].code);
                }
            }
        }
    }

    log.exit("completeCommand()");

    return rl_completion_matches(text, nextCommandMatch);
}

static int limited_insert(int count, int key) {
    char insertBuffer[2] = {0, 0};

    if (rl_end >= rl_utils::getLineLength()) {
        rl_ding();
        return 0;
    }
    
    // Insert the character normally
    insertBuffer[0] = (char)key;
    rl_insert_text(insertBuffer);
    return 0;
}

void rl_utils::loadShortcuts(std::vector<std::pair<std::string, std::string>> & shortcutPairs) {
    shortcuts.clear();
    
    for (std::pair<std::string, std::string> & p : shortcutPairs) {
        shortcuts.insert({p.first, p.second});
    }
}

void rl_utils::setup() {
    for (int c = 32; c <= 126; c++) {
        rl_bind_key(c, limited_insert);
    }

    rl_attempted_completion_function = completeCommand;

    rl_bind_key('\t', rl_complete);
    rl_bind_key('\\', expand_shortcut);
    rl_bind_keyseq(CANCEL_READLINE_KEYSEQ, handle_cancel_key);

    using_history();
}

uint16_t rl_utils::getLineLength() {
    return _lineLength;
}

void rl_utils::setLineLength(uint16_t length) {
    _lineLength = length;
}
