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
#include <iostream>
#include <sstream>
#include <locale>
#include <iomanip>
#include <exception>

#include <string.h>
#include <math.h>
#include <stdint.h>

#include "logger.h"
#include "cfgmgr.h"
#include "money.h"


Money::Money() {
    this->representedValue = 0;
}

Money::Money(money_t amount) {
    _setValue(amount);
}

Money::Money(std::string & amount) {
    _setValue(amount.c_str());
}

Money::Money(const char * amount) {
    _setValue(amount);
}

int Money::findDecimalPointPos(const char * amount) {
    int decimalPointPos = DECIMAL_POINT_NOT_FOUND_VALUE;

    for (int i = 0;i < (int)strlen(amount);i++) {
        if (amount[i] == '.') {
            decimalPointPos = i;
            break;
        }
    }

    return decimalPointPos;
}

void Money::copyToDecimalPoint(char * targetBuffer, const char * amount, int targetBufferLen) {
    int decimalPointPos = findDecimalPointPos(amount);

    if (decimalPointPos > (targetBufferLen - 1)) {
        decimalPointPos = (targetBufferLen - 1);
    }

    int i;
    for (i = 0;i < decimalPointPos;i++) {
        targetBuffer[i] = amount[i];
    }

    targetBuffer[i] = 0;
}

void Money::copyAfterDecimalPoint(char * targetBuffer, const char * amount, int targetBufferLen) {
    int decimalPointPos = findDecimalPointPos(amount);

    int j = 0;
    for (int i = decimalPointPos + 1;i < (int)strlen(amount) && j < (targetBufferLen - 1);i++) {
        targetBuffer[j++] = amount[i];
    }

    targetBuffer[j] = 0;
}

money_t Money::makeRepresentedValue(money_t whole, money_t decimal) {
    int signMultiplier;

    if (whole < 0) {
        signMultiplier = -1;
    }
    else {
        signMultiplier = 1;
    }

    return (whole * 100) + (decimal * signMultiplier);
}

Money::Money(double amount) {
    _setValue(amount);
}

Money::Money(const Money & src) {
    _setValue(src._getValue());
}

money_t Money::_getValue() const {
    return representedValue;
}

money_t Money::getWholeValueFromString(const char * amount) {
    int decimalPointPos = findDecimalPointPos(amount);

    log.info("Money::getWholeValue(%s), decimal index %d", amount, decimalPointPos);

    char buffer[AMOUNT_BUFFER_LENGTH];
    int bufferPos = 0;

    for (int i = 0;amount[i] != 0 && amount[i] != '.' && bufferPos < (AMOUNT_BUFFER_LENGTH - 1);i++) {
        if (amount[i] != ',') {
            buffer[bufferPos++] = amount[i];
        }
    }
    
    buffer[bufferPos] = 0;

    log.info("Got whole number buffer '%s'", buffer);
    money_t whole = (money_t)strtol(buffer, NULL, 10);

    log.info("Money::getWholeValue() = %u", whole);

    return whole;
}

money_t Money::getDecimalValueFromString(const char * amount) {
    int decimalPointPos = findDecimalPointPos(amount);

    log.debug("Money::getDecimalValue(%s), decimal index %d", amount, decimalPointPos);
    
    money_t decimal;

    if (decimalPointPos == DECIMAL_POINT_NOT_FOUND_VALUE) {
        decimal = 0L;
    }
    else {
        char buffer[AMOUNT_BUFFER_LENGTH];

        copyAfterDecimalPoint(buffer, amount, AMOUNT_BUFFER_LENGTH);

        /*
        ** If the amount after the decimal point is only 1 char,
        ** e.g. 96.2, this is actually 96.20, not 96.02. This can
        ** happen if we are importing transactions for example from a
        ** spreadsheet...
        */
        if (strlen(buffer) == 1) {
            strncat(buffer, "0", AMOUNT_BUFFER_LENGTH - 1);
        }

        decimal = (money_t)strtol(buffer, NULL, 10);
    }

    log.debug("Money::getDecimalValue() = %u", decimal);

    return decimal;
}

void Money::_setValue(const char * amount) {
    money_t whole = getWholeValueFromString(amount);
    money_t decimal = getDecimalValueFromString(amount);

    money_t result = makeRepresentedValue(whole, decimal);

    _setValue(result);
}

void Money::_setValue(const std::string & amount) {
    _setValue(amount.c_str());
}

void Money::_setValue(double amount) {
    _setValue((money_t)round(amount * (double)100.0));
}

void Money::_setValue(money_t amount) {
    this->representedValue = amount;
}

double Money::doubleValue() {
    double value = (double)this->representedValue / (double)100.0;
    return value;
}

std::string Money::rawStringValue() const {
    money_t whole = this->representedValue / 100;
    money_t decimal = this->representedValue - (whole * 100);

    if (decimal < 0) {
        decimal = decimal * -1;
    }

    char buffer[AMOUNT_BUFFER_LENGTH];
    snprintf(buffer, AMOUNT_BUFFER_LENGTH, "%d.%02d", whole, decimal);
    std::string raw = buffer;

    return raw;
}

std::string Money::rawStringValue(std::string & currencySymbol) const {
    return currencySymbol + rawStringValue();
}

std::string Money::localeFormattedStringValue() const {
    return localeFormattedStringValue(cfg.getValue(CONFIG_LOCALE_KEY));
}

std::string Money::localeFormattedStringValue(const std::string & localeString) const {
    std::string raw = std::to_string(this->representedValue);

    std::stringstream s;

    try {
        s.imbue(std::locale(localeString));
        s << std::showbase << std::put_money(raw);
    }
    catch (std::exception & e) {
        log.error(
            "Money::localeFormattedStringValue(): Failed to apply locale '%s', reverting to default system locale", 
            localeString.c_str());

        s.clear();
        s.imbue(std::locale(""));
        s << std::showbase << std::put_money(raw);
    }

#ifndef RUN_IN_DEBUGGER
    if (std::abs(this->representedValue) < 100) {
        /*
        ** The locale formatted string should have a leading zero before
        ** the decimal point if the value is less than 100, e.g. $0.71
        **
        ** However, there is a bug in in the libstdc++ library with GCC, 
        ** whereby the leading zero is dropped when the value is less 
        ** than 100: https://gcc.gnu.org/bugzilla/show_bug.cgi?id=81138
        **
        ** This works fine in CLANG, for example, on macOS.
        **
        ** Here we will check for the bug, and fix it if it exists...
        */
        std::string value = s.str();

        for (size_t i = (value.length() - 1);i >= 0;i--) {
            char c = value[i];

            if (c == '.') {
                /*
                ** The char immediately before the decimal point should be a '0'...
                */
                if (value[i - 1] != '0') {
                    value.insert(i, "0");
                }
                return value;
            }
        }
    }
#endif

    return s.str();
}

Money & Money::operator=(const Money & rhs) {
    if (this == &rhs) {
        return *this;
    }

    this->_setValue(rhs._getValue());

    return *this;
}

Money & Money::operator=(const std::string & rhs) {
    this->_setValue(rhs);
    return *this;
}

Money & Money::operator=(const char * rhs) {
    this->_setValue(rhs);
    return *this;
}

Money & Money::operator=(const double rhs) {
    this->_setValue(rhs);
    return *this;
}

const Money Money::operator+(const Money & rhs) {
    Money result = *this;
    result += rhs;
    return result;
}

Money & Money::operator+=(const Money & rhs) {
    this->representedValue += rhs.representedValue;
    return *this;
}

const Money Money::operator-(const Money & rhs) {
    Money result = *this;
    result -= rhs;
    return result;
}

Money & Money::operator-=(const Money & rhs) {
    this->representedValue -= rhs.representedValue;
    return *this;
}

const Money Money::operator*(const int rhs) {
    Money result = *this;
    result *= rhs;
    return result;
}

const Money Money::operator*(const Money & rhs) {
    Money result = *this;
    result *= rhs;
    return result;
}

Money & Money::operator*=(const int rhs) {
    this->representedValue *= rhs;
    return *this;
}

Money & Money::operator*=(const Money & rhs) {
    /*
    ** Both operands are stored in hundredths. Multiplying the represented
    ** values therefore introduces an extra factor of 100, which must be
    ** removed before storing the result. Use a wider intermediate so the
    ** multiplication does not overflow money_t before it is rescaled.
    */
    int64_t product = (int64_t)this->representedValue *
                      (int64_t)rhs.representedValue;
    int64_t result = product / 100;
    int64_t remainder = product % 100;

    /* Match the round-half-away-from-zero behaviour used by _setValue(). */
    if (remainder >= 50) {
        result++;
    }
    else if (remainder <= -50) {
        result--;
    }

    this->representedValue = (money_t)result;
    return *this;
}

const Money Money::operator/(const int rhs) {
    Money result = *this;
    result /= rhs;
    return result;
}

const Money Money::operator/(const Money & rhs) {
    Money result = *this;
    result /= rhs;
    return result;
}

Money & Money::operator/=(const int rhs) {
    double result = (double)this->representedValue;
    result /= (double)rhs;
    this->representedValue = (money_t)round(result);
    return *this;
}

Money & Money::operator/=(const Money & rhs) {
    double result = (double)this->representedValue;
    result /= (((double)rhs.representedValue) / ((double)100.0));
    this->representedValue = (money_t)round(result);
    return *this;
}

const Money Money::operator%(const int rhs) {
    Money result = *this;
    result %= rhs;
    return result;
}

const Money Money::operator%(const Money & rhs) {
    Money result = *this;
    result %= rhs;
    return result;
}

Money & Money::operator%=(const int rhs) {
    this->representedValue %= rhs;
    return *this;
}

Money & Money::operator%=(const Money & rhs) {
    this->representedValue %= rhs.representedValue;
    return *this;
}

bool Money::operator==(const Money & rhs) {
    return (this->representedValue == rhs._getValue());
}

bool Money::operator!=(const Money & rhs) {
    return !(*this == rhs);
}

bool Money::operator<(const Money & src) {
    return (this->representedValue < src._getValue());
}

bool Money::operator<=(const Money & src) {
    return (this->representedValue <= src._getValue());
}

bool Money::operator>(const Money & src) {
    return (this->representedValue > src._getValue());
}

bool Money::operator>=(const Money & src){
    return (this->representedValue >= src._getValue());
}
