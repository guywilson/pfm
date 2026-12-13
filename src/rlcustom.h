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

#pragma once

#include <string>
#include <vector>
#include <stdio.h>
#include <stdint.h>

#include "logger.h"

#define DEFAULT_LINE_LENGTH                     384
#define CANCEL_READLINE_KEYSEQ                  "\\C-x"

class rl_utils {
    public:
        static void loadShortcuts(std::vector<std::pair<std::string, std::string>> & shortcutPairs);
        static void setup();
        static uint16_t getLineLength();
        static void setLineLength(uint16_t length);
};
