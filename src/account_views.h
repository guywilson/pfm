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

#include <iostream>
#include <string>
#include <string.h>
#include <vector>

#include "pfm_error.h"
#include "cli_widget.h"
#include "terminal.h"
#include "custom_widgets.h"
#include "db_account.h"
#include "custom_modifiers.h"


class AddAccountView : public CLIView {
    private:
        CLITextField nameField = CLITextField("Name: ");
        CLITextField codeField = CLITextField("Code (max. 5 chars): ");
        DateField openingDateField = DateField("Opening date [today]: ");
        CLITextField openingBalanceField = CLITextField("Opening balance [0.00]: ");
        CLITextField balanceLimitField = CLITextField("Balance limit [0.00]: ");

    public:
        AddAccountView() : AddAccountView("Add account") {}

        AddAccountView(const char * title) : CLIView(title) {
            nameField.setLengthLimit(FIELD_STRING_LEN);
            codeField.setLengthLimit(CODE_FIELD_MAX_LENGTH);

            openingDateField.setLengthLimit(DATE_FIELD_LENGTH);
            openingDateField.setDefaultValue(StrDate::today());

            openingBalanceField.setDefaultValue("0.00");
            openingBalanceField.setLengthLimit(AMOUNT_FIELD_STRING_LEN);
            
            balanceLimitField.setDefaultValue("0.00");
            balanceLimitField.setLengthLimit(AMOUNT_FIELD_STRING_LEN);
        }

        void show() override {
            CLIView::show();

            nameField.show();
            codeField.show();
            openingDateField.show();
            openingBalanceField.show();
            balanceLimitField.show();
        }

        DBAccount getAccount() {
            DBAccount account;

            account.name = nameField.getValue();
            account.code = codeField.getValue();
            account.openingDate = openingDateField.getValue();
            account.openingBalance = openingBalanceField.getValue();
            account.balanceLimit = balanceLimitField.getValue();

            return account;
        }
};

class ChooseAccountView : public CLIView {
    private:
        CLITextField codeField = CLITextField("Code (max. 5 chars): ");

    public:
        ChooseAccountView() : ChooseAccountView("Use account") {}
        
        ChooseAccountView(const char * title) : CLIView(title) {
            codeField.setLengthLimit(CODE_FIELD_MAX_LENGTH);
        }

        void show() override {
            CLIView::show();

            codeField.show();
        }

        std::string getCode() {
            return codeField.getValue();
        }
};

class AccountDetailsView : public CLIView {
    private:
        DBAccount account;

        void printHorizontalLine() {
            std::cout << "+--------------------------------+----------------+" << std::endl;
        }

        void printRow(const std::string & label, const Money & amount) {
            std::string amountStr = amount.localeFormattedStringValue();
            int amountWidth = cli::text::calculateFieldWidth(amountStr, LIST_VIEW_AMOUNT_WIDTH);

            Money amnt = amount;

            Colour colour = amnt < 0.0 ? Colour::Yellow : Colour::Green;

            std::cout
                << std::left
                << "| "
                << std::right
                << std::setw(30)
                << label 
                << std::left
                << " | "
                << std::right
                << set_style(TextStyle::Bold, colour) 
                << std::setw(amountWidth)
                << amountStr 
                << set_style(TextStyle::Reset) 
                << std::left
                << " |"
                << std::endl;
        }

    public:
        void setAccount(DBAccount & account) {
            this->account = account;
        }

        void show() override {
            std::cout
                << std::endl << std::endl
                << set_style(TextStyle::Bold, Colour::Cyan) 
                << account.name 
                << set_style(TextStyle::Reset)
                << " [" << account.code << "]" 
                << (account.isPrimary() ? " - primary" : "") 
                << std::endl
                << std::endl
                << "Opened on " 
                << account.openingDate.longDate()
                << " with balance: " 
                << account.openingBalance.localeFormattedStringValue() 
                << std::endl
                << std::endl;

            account.doBalancePrerequisites();
            
            Money currentBalance = account.calculateCurrentBalance();
            Money reconciledBalance = account.calculateReconciledBalance();
            Money balanceAfterBills = account.calculateBalanceAfterBills();
            Money remainingBalance = account.calculateRemainingBalance(balanceAfterBills);

            printHorizontalLine();

            printRow("limit:", account.balanceLimit);
            printRow("current balance:", currentBalance);
            printRow("reconciled balance:", reconciledBalance);
            printRow("balance after bills:", balanceAfterBills);
            printRow("remaining balance:", remainingBalance);

            printHorizontalLine();

            std::cout << std::endl;
        }
};

class AccountListView : public CLIListView {
    public:
        AccountListView() : CLIListView() {
        }

        void addResults(DBResult<DBAccount> & result) {
            char szTitle[TITLE_BUFFER_LEN];

            snprintf(szTitle, TITLE_BUFFER_LEN, "Accounts (%zu)", result.size());
            setTitle(szTitle);

            reserveRows(result.size());
            
            unsigned long terminalWidth = Terminal::getWidth();

            if (terminalWidth > LIST_VIEW_THRESHOLD_WIDTH) {
                setColumns({
                    CLIListColumn("Code", 5, CLIListColumn::leftAligned),
                    CLIListColumn("Name", 20, CLIListColumn::leftAligned),
                    CLIListColumn("Balance", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("Reconciled", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("After Bills", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("Remaining", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("P", 1, CLIListColumn::leftAligned)
                });
            }
            else {
                setColumns({
                    CLIListColumn("Code", 5, CLIListColumn::leftAligned),
                    CLIListColumn("Name", 20, CLIListColumn::leftAligned),
                    CLIListColumn("Balance", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("Remaining", LIST_VIEW_AMOUNT_WIDTH, CLIListColumn::rightAligned),
                    CLIListColumn("P", 1, CLIListColumn::leftAligned)
                });
            }

            for (size_t i = 0;i < result.size();i++) {
                DBAccount account = result[i];

                CLIListRow row(getNumColumns());

                account.doBalancePrerequisites();
                
                Money currentBalance = account.calculateCurrentBalance();
                Money balanceAfterBills = account.calculateBalanceAfterBills();
                Money remainingBalance = account.calculateRemainingBalance(balanceAfterBills);
                Money reconciledBalance = account.calculateReconciledBalance();

                if (terminalWidth > LIST_VIEW_THRESHOLD_WIDTH) {
                    row.addCell(account.code);
                    row.addCell(account.name);
                    row.addCell(currentBalance);
                    row.addCell(reconciledBalance);
                    row.addCell(balanceAfterBills);
                    row.addCell(remainingBalance);
                    row.addCell((account.isPrimary() ? std::string("*") : std::string("")));
                }
                else {
                    row.addCell(account.code);
                    row.addCell(account.name);
                    row.addCell(currentBalance);
                    row.addCell(remainingBalance);
                    row.addCell((account.isPrimary() ? std::string("*") : std::string("")));
                }

                addRow(row);
            }
        }
};

class UpdateAccountView : public CLIView {
    private:
        pfm_id_t accountId;

        CLITextField nameField;
        CLITextField codeField;
        DateField openingDateField;
        CLICurrencyField openingBalanceField;
        CLICurrencyField balanceLimitField;

    public:
        UpdateAccountView() : UpdateAccountView("Update account") {}

        UpdateAccountView(const char * title) : CLIView(title) {}

        void setAccount(DBAccount & account) {
            char szPrompt[MAX_PROMPT_LENGTH];

            accountId = account.id;

            snprintf(szPrompt, MAX_PROMPT_LENGTH, "Name ['%s']: ", account.name.c_str());
            nameField.setLabel(szPrompt);
            nameField.setDefaultValue(account.name);
            nameField.setLengthLimit(FIELD_STRING_LEN);

            snprintf(szPrompt, MAX_PROMPT_LENGTH, "Code ['%s']: ", account.code.c_str());
            codeField.setLabel(szPrompt);
            codeField.setDefaultValue(account.code);
            codeField.setLengthLimit(CODE_FIELD_MAX_LENGTH);

            snprintf(szPrompt, MAX_PROMPT_LENGTH, "Opening date ['%s']: ", account.openingDate.shortDate().c_str());
            openingDateField.setLabel(szPrompt);
            openingDateField.setDefaultValue(account.openingDate.shortDate());
            openingDateField.setLengthLimit(DATE_FIELD_LENGTH);

            snprintf(szPrompt, MAX_PROMPT_LENGTH, "Opening balance [%s]: ", account.openingBalance.rawStringValue().c_str());
            openingBalanceField.setLabel(szPrompt);
            openingBalanceField.setDefaultValue(account.openingBalance.rawStringValue());

            snprintf(szPrompt, MAX_PROMPT_LENGTH, "Balance limit [%s]: ", account.balanceLimit.rawStringValue().c_str());
            balanceLimitField.setLabel(szPrompt);
            balanceLimitField.setDefaultValue(account.balanceLimit.rawStringValue());
        }

        void show() override {
            CLIView::show();

            nameField.show();
            codeField.show();
            openingDateField.show();
            openingBalanceField.show();
            balanceLimitField.show();
        }

        DBAccount getAccount() {
            DBAccount account;

            account.id = accountId;

            account.name = nameField.getValue();
            account.code = codeField.getValue();
            account.openingDate = openingDateField.getValue();
            account.openingBalance = openingBalanceField.getValue();
            account.balanceLimit = balanceLimitField.getValue();

            if (account.code.length() == 0) {
                throw pfm_error("Account code must have a value");
            }

            return account;
        }
};
