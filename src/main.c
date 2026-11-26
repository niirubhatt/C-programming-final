#define _CRT_SECURE_NO_WARNINGS   /* lets Visual Studio accept fopen/sscanf */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* ---------------------------- Constants ---------------------------- */
#define MAX_TRANSACTIONS 500
#define DATE_LEN         11      /* "YYYY-MM-DD" + '\0' */
#define CATEGORY_LEN     20
#define DESC_LEN         50
#define INPUT_LEN        128
#define DATA_FILE        "budget_data.txt"
#define BAR_WIDTH        30      /* max width of the text bar chart */

#define TYPE_INCOME  'I'
#define TYPE_EXPENSE 'E'

/* ---------------------------- Structure ---------------------------- */
typedef struct {
    int    id;                       /* unique number for each record   */
    char   type;                     /* 'I' = income, 'E' = expense     */
    char   date[DATE_LEN];           /* YYYY-MM-DD                      */
    char   category[CATEGORY_LEN];   /* e.g. Food, Salary               */
    char   description[DESC_LEN];    /* short note from the user        */
    double amount;                   /* always stored as a positive num */
} Transaction;

/* -------------------------- Category lists ------------------------- */
const char *INCOME_CATEGORIES[]  = { "Salary", "Part-time", "Scholarship",
                                     "Allowance", "Other" };
const char *EXPENSE_CATEGORIES[] = { "Food", "Transport", "Rent", "Bills",
                                     "Shopping", "Education", "Health",
                                     "Entertainment", "Other" };
#define NUM_INCOME_CAT  (int)(sizeof(INCOME_CATEGORIES)  / sizeof(INCOME_CATEGORIES[0]))
#define NUM_EXPENSE_CAT (int)(sizeof(EXPENSE_CATEGORIES) / sizeof(EXPENSE_CATEGORIES[0]))

/* ------------------------- Global program data --------------------- */
Transaction records[MAX_TRANSACTIONS];  /* array that holds all records */
int    recordCount   = 0;               /* how many records are used    */
int    nextId        = 1;               /* id for the next new record   */
double monthlyBudget = 0.0;             /* 0 means "no budget set"      */
int    unsavedChanges = 0;              /* 1 if data changed since save */

/* ------------------------ Function prototypes ---------------------- */
/* input helpers */
void   readLine(const char *prompt, char *buffer, int size);
int    readInt(const char *prompt, int min, int max);
double readAmount(const char *prompt);
void   readDate(const char *prompt, char *date);
int    isValidDate(const char *date);
int    chooseCategory(char type, char *category);
void   waitForEnter(void);

/* features */
void   addTransaction(char type);
void   viewAll(void);
void   showSummary(void);
void   monthlyReport(void);
void   searchTransactions(void);
void   deleteTransaction(void);
void   setBudget(void);
void   checkBudget(const char *month);

/* utilities */
void   printHeader(void);
void   printRow(const Transaction *t);
void   formatMoney(double value, char *out);
void   printBar(double value, double maxValue);
void   toLowerCopy(const char *src, char *dst, int size);
void   sortByDate(void);
double monthExpense(const char *month);

/* file I/O */
int    saveToFile(void);
void   loadFromFile(void);

/* =================================================================== */
int main(void)
{
    int choice;

    loadFromFile();

    do {
        printf("\n==============================================\n");
        printf("          PERSONAL BUDGET TRACKER\n");
        printf("==============================================\n");
        printf("  1. Add income\n");
        printf("  2. Add expense\n");
        printf("  3. View all transactions\n");
        printf("  4. Summary & category statistics\n");
        printf("  5. Monthly report\n");
        printf("  6. Search transactions\n");
        printf("  7. Delete a transaction\n");
        printf("  8. Set monthly budget limit\n");
        printf("  9. Save data\n");
        printf("  0. Save & exit\n");
        printf("----------------------------------------------\n");
        printf("  Records: %d%s\n", recordCount,
               unsavedChanges ? "   (unsaved changes)" : "");

        choice = readInt("  Select menu (0-9): ", 0, 9);

        switch (choice) {
            case 1: addTransaction(TYPE_INCOME);  break;
            case 2: addTransaction(TYPE_EXPENSE); break;
            case 3: viewAll();                    break;
            case 4: showSummary();                break;
            case 5: monthlyReport();              break;
            case 6: searchTransactions();         break;
            case 7: deleteTransaction();          break;
            case 8: setBudget();                  break;
            case 9:
                if (saveToFile())
                    printf("\n  [OK] Data saved to %s\n", DATA_FILE);
                break;
            case 0:
                if (saveToFile())
                    printf("\n  [OK] Data saved. Goodbye!\n");
                break;
        }
        if (choice != 0)
            waitForEnter();
    } while (choice != 0);

    return 0;
}

/* =================================================================== */
/*                          INPUT HELPERS                              */
/* =================================================================== */

/* Reads a whole line safely (no buffer overflow) and removes '\n'. */
void readLine(const char *prompt, char *buffer, int size)
{
    printf("%s", prompt);
    if (fgets(buffer, size, stdin) == NULL) {   /* end of input (Ctrl+Z/D) */
        buffer[0] = '\0';
        printf("\n  Input closed. Saving and exiting.\n");
        saveToFile();
        exit(0);
    }
    /* if the line was too long, throw away the rest of it */
    if (strchr(buffer, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
    buffer[strcspn(buffer, "\r\n")] = '\0';
}

/* Keeps asking until the user types a whole number between min and max. */
int readInt(const char *prompt, int min, int max)
{
    char line[INPUT_LEN];
    int  value;
    char extra;

    while (1) {
        readLine(prompt, line, sizeof(line));
        /* sscanf returns 1 only if there is a number and nothing else */
        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= min && value <= max) {
            return value;
        }
        printf("  [!] Please enter a number from %d to %d.\n", min, max);
    }
}

/* Keeps asking until the user types a positive amount. */
double readAmount(const char *prompt)
{
    char   line[INPUT_LEN];
    double value;
    char   extra;

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (sscanf(line, "%lf %c", &value, &extra) == 1 &&
            value > 0 && value < 1e12) {
            return value;
        }
        printf("  [!] Amount must be a positive number (e.g. 15000).\n");
    }
}

/* Checks "YYYY-MM-DD" format and real calendar dates (leap years too). */
int isValidDate(const char *date)
{
    int y, m, d, i;
    int daysInMonth[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };

    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-')
        return 0;
    for (i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (!isdigit((unsigned char)date[i])) return 0;
    }
    sscanf(date, "%d-%d-%d", &y, &m, &d);
    if (y < 1900 || y > 2100 || m < 1 || m > 12) return 0;

    if ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)
        daysInMonth[1] = 29;                       /* leap year */

    return d >= 1 && d <= daysInMonth[m - 1];
}

/* Asks for a date. Pressing Enter uses today's date. */
void readDate(const char *prompt, char *date)
{
    char line[INPUT_LEN];

    while (1) {
        readLine(prompt, line, sizeof(line));
        if (line[0] == '\0') {                     /* empty -> today */
            time_t now = time(NULL);
            strftime(date, DATE_LEN, "%Y-%m-%d", localtime(&now));
            return;
        }
        if (isValidDate(line)) {
            strcpy(date, line);
            return;
        }
        printf("  [!] Invalid date. Use YYYY-MM-DD (e.g. 2026-11-25).\n");
    }
}

/* Shows the category list for the given type and copies the choice. */
int chooseCategory(char type, char *category)
{
    const char **list = (type == TYPE_INCOME) ? INCOME_CATEGORIES
                                              : EXPENSE_CATEGORIES;
    int count = (type == TYPE_INCOME) ? NUM_INCOME_CAT : NUM_EXPENSE_CAT;
    int i, pick;

    printf("  Categories:\n");
    for (i = 0; i < count; i++)
        printf("    %d. %s\n", i + 1, list[i]);

    pick = readInt("  Choose category: ", 1, count);
    strcpy(category, list[pick - 1]);
    return pick;
}

void waitForEnter(void)
{
    char tmp[INPUT_LEN];
    readLine("\n  Press Enter to continue...", tmp, sizeof(tmp));
}

/* =================================================================== */
/*                             FEATURES                                */
/* =================================================================== */

/* Feature 1 & 2: add income or expense */
void addTransaction(char type)
{
    Transaction t;
    char money[32];

    if (recordCount >= MAX_TRANSACTIONS) {
        printf("\n  [!] Storage full (%d records). Delete some first.\n",
               MAX_TRANSACTIONS);
        return;
    }

    printf("\n--- Add %s ---\n", type == TYPE_INCOME ? "Income" : "Expense");

    t.id   = nextId;
    t.type = type;
    readDate("  Date (YYYY-MM-DD, Enter = today): ", t.date);
    chooseCategory(type, t.category);
    t.amount = readAmount("  Amount (KRW): ");

    readLine("  Description: ", t.description, DESC_LEN);
    if (t.description[0] == '\0')
        strcpy(t.description, "-");
    /* '|' is our file separator, so replace it if the user typed one */
    {
        char *p;
        for (p = t.description; *p; p++)
            if (*p == '|') *p = '/';
    }

    records[recordCount] = t;
    recordCount++;
    nextId++;
    unsavedChanges = 1;

    formatMoney(t.amount, money);
    printf("\n  [OK] %s of %s KRW added (ID %d).\n",
           type == TYPE_INCOME ? "Income" : "Expense", money, t.id);

    if (type == TYPE_EXPENSE) {
        char month[8];
        strncpy(month, t.date, 7);
        month[7] = '\0';
        checkBudget(month);
    }
}

/* Feature 3: list every record, sorted by date */
void viewAll(void)
{
    int i;
    double income = 0, expense = 0;
    char a[32], b[32], c[32];

    printf("\n--- All Transactions ---\n");
    if (recordCount == 0) {
        printf("  No transactions yet. Add some from the menu.\n");
        return;
    }

    sortByDate();
    printHeader();
    for (i = 0; i < recordCount; i++) {
        printRow(&records[i]);
        if (records[i].type == TYPE_INCOME) income  += records[i].amount;
        else                                expense += records[i].amount;
    }
    printf("--------------------------------------------------------------------------------\n");

    formatMoney(income, a);
    formatMoney(expense, b);
    formatMoney(income - expense, c);
    printf("  Income: %s   Expense: %s   Balance: %s KRW\n", a, b, c);
}

/* Feature 4: totals, balance, savings rate, and spending per category */
void showSummary(void)
{
    double income = 0, expense = 0;
    double catTotal[NUM_EXPENSE_CAT] = { 0 };
    double incTotal[NUM_INCOME_CAT]  = { 0 };
    double maxCat = 0;
    int i, j, incCount = 0, expCount = 0;
    char money[32];

    printf("\n--- Summary & Statistics ---\n");
    if (recordCount == 0) {
        printf("  No data to analyze yet.\n");
        return;
    }

    /* add up totals and per-category amounts */
    for (i = 0; i < recordCount; i++) {
        if (records[i].type == TYPE_INCOME) {
            income += records[i].amount;
            incCount++;
            for (j = 0; j < NUM_INCOME_CAT; j++)
                if (strcmp(records[i].category, INCOME_CATEGORIES[j]) == 0)
                    incTotal[j] += records[i].amount;
        } else {
            expense += records[i].amount;
            expCount++;
            for (j = 0; j < NUM_EXPENSE_CAT; j++)
                if (strcmp(records[i].category, EXPENSE_CATEGORIES[j]) == 0)
                    catTotal[j] += records[i].amount;
        }
    }

    formatMoney(income, money);
    printf("  Total income   : %15s KRW  (%d records)\n", money, incCount);
    formatMoney(expense, money);
    printf("  Total expense  : %15s KRW  (%d records)\n", money, expCount);
    formatMoney(income - expense, money);
    printf("  Balance        : %15s KRW\n", money);

    if (income > 0)
        printf("  Savings rate   : %14.1f %%\n",
               (income - expense) / income * 100.0);
    if (expCount > 0) {
        formatMoney(expense / expCount, money);
        printf("  Avg. expense   : %15s KRW per record\n", money);
    }

    /* income by source */
    if (income > 0) {
        printf("\n  Income by source:\n");
        for (j = 0; j < NUM_INCOME_CAT; j++) {
            if (incTotal[j] <= 0) continue;
            formatMoney(incTotal[j], money);
            printf("    %-14s %12s  (%5.1f%%)\n", INCOME_CATEGORIES[j],
                   money, incTotal[j] / income * 100.0);
        }
    }

    /* expense by category with a text bar chart */
    if (expense > 0) {
        int top = 0;
        for (j = 0; j < NUM_EXPENSE_CAT; j++) {
            if (catTotal[j] > maxCat) {
                maxCat = catTotal[j];
                top = j;
            }
        }
        printf("\n  Spending by category:\n");
        for (j = 0; j < NUM_EXPENSE_CAT; j++) {
            if (catTotal[j] <= 0) continue;
            formatMoney(catTotal[j], money);
            printf("    %-14s %12s  (%5.1f%%) ", EXPENSE_CATEGORIES[j],
                   money, catTotal[j] / expense * 100.0);
            printBar(catTotal[j], maxCat);
            printf("\n");
        }
        printf("\n  >> Biggest spending category: %s\n", EXPENSE_CATEGORIES[top]);
    }

    if (expense > income)
        printf("  >> Warning: you are spending more than you earn!\n");
}

/* Feature 5: income/expense for one month, plus daily average */
void monthlyReport(void)
{
    char month[INPUT_LEN];
    int  i, found = 0, y, m;
    double income = 0, expense = 0;
    char a[32];

    printf("\n--- Monthly Report ---\n");
    while (1) {
        readLine("  Enter month (YYYY-MM): ", month, sizeof(month));
        if (strlen(month) == 7 && month[4] == '-' &&
            sscanf(month, "%4d-%2d", &y, &m) == 2 && m >= 1 && m <= 12)
            break;
        printf("  [!] Use the format YYYY-MM (e.g. 2026-11).\n");
    }

    sortByDate();
    for (i = 0; i < recordCount; i++) {
        if (strncmp(records[i].date, month, 7) != 0) continue;
        if (found == 0) printHeader();
        printRow(&records[i]);
        found++;
        if (records[i].type == TYPE_INCOME) income  += records[i].amount;
        else                                expense += records[i].amount;
    }

    if (found == 0) {
        printf("  No transactions in %s.\n", month);
        return;
    }
    printf("--------------------------------------------------------------------------------\n");
    formatMoney(income, a);           printf("  Income  : %15s KRW\n", a);
    formatMoney(expense, a);          printf("  Expense : %15s KRW\n", a);
    formatMoney(income - expense, a); printf("  Balance : %15s KRW\n", a);
    {
        /* number of days in this month (February checks leap year) */
        int days[] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
        int dim = days[m - 1];
        if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) dim = 29;
        formatMoney(expense / dim, a);
        printf("  Avg. daily spending (%d days): %s KRW\n", dim, a);
    }
    checkBudget(month);
}

/* Feature 6: case-insensitive search in category or description */
void searchTransactions(void)
{
    char keyword[INPUT_LEN], key[INPUT_LEN], cat[CATEGORY_LEN], desc[DESC_LEN];
    int  i, found = 0;
    double total = 0;
    char money[32];

    printf("\n--- Search ---\n");
    readLine("  Keyword (category, description, or date like 2026-11): ",
             keyword, sizeof(keyword));
    if (keyword[0] == '\0') {
        printf("  [!] Keyword cannot be empty.\n");
        return;
    }
    toLowerCopy(keyword, key, sizeof(key));

    sortByDate();
    for (i = 0; i < recordCount; i++) {
        toLowerCopy(records[i].category, cat, sizeof(cat));
        toLowerCopy(records[i].description, desc, sizeof(desc));
        if (strstr(cat, key) || strstr(desc, key) ||
            strstr(records[i].date, keyword)) {
            if (found == 0) printHeader();
            printRow(&records[i]);
            found++;
            total += (records[i].type == TYPE_INCOME) ? records[i].amount
                                                      : -records[i].amount;
        }
    }

    if (found == 0) {
        printf("  No match for \"%s\".\n", keyword);
    } else {
        formatMoney(total, money);
        printf("--------------------------------------------------------------------------------\n");
        printf("  %d result(s). Net amount: %s KRW\n", found, money);
    }
}

/* Feature 7: delete one record by its ID (with confirmation) */
void deleteTransaction(void)
{
    int id, i, index = -1;
    char answer[INPUT_LEN];

    printf("\n--- Delete Transaction ---\n");
    if (recordCount == 0) {
        printf("  Nothing to delete.\n");
        return;
    }
    viewAll();
    id = readInt("\n  Enter ID to delete (0 = cancel): ", 0, 1000000);
    if (id == 0) {
        printf("  Cancelled.\n");
        return;
    }

    for (i = 0; i < recordCount; i++) {
        if (records[i].id == id) { index = i; break; }
    }
    if (index == -1) {
        printf("  [!] No transaction with ID %d.\n", id);
        return;
    }

    printHeader();
    printRow(&records[index]);
    readLine("  Delete this record? (y/n): ", answer, sizeof(answer));
    if (tolower((unsigned char)answer[0]) != 'y') {
        printf("  Cancelled.\n");
        return;
    }

    /* shift every later record one place to the left */
    for (i = index; i < recordCount - 1; i++)
        records[i] = records[i + 1];
    recordCount--;
    unsavedChanges = 1;
    printf("  [OK] Transaction %d deleted.\n", id);
}

/* Feature 8: set a monthly spending limit */
void setBudget(void)
{
    char line[INPUT_LEN], money[32];
    double value;
    char extra;

    printf("\n--- Monthly Budget Limit ---\n");
    if (monthlyBudget > 0) {
        formatMoney(monthlyBudget, money);
        printf("  Current limit: %s KRW\n", money);
    } else {
        printf("  No limit set.\n");
    }

    while (1) {
        readLine("  New monthly limit in KRW (0 = remove limit): ",
                 line, sizeof(line));
        if (sscanf(line, "%lf %c", &value, &extra) == 1 && value >= 0)
            break;
        printf("  [!] Enter 0 or a positive number.\n");
    }

    monthlyBudget = value;
    unsavedChanges = 1;
    if (value == 0) {
        printf("  [OK] Budget limit removed.\n");
    } else {
        time_t now = time(NULL);
        char thisMonth[8];
        strftime(thisMonth, sizeof(thisMonth), "%Y-%m", localtime(&now));
        formatMoney(value, money);
        printf("  [OK] Monthly limit set to %s KRW.\n", money);
        checkBudget(thisMonth);
    }
}

/* Compares a month's spending with the budget and prints a warning. */
void checkBudget(const char *month)
{
    double spent, percent;
    char a[32], b[32];

    if (monthlyBudget <= 0) return;

    spent   = monthExpense(month);
    percent = spent / monthlyBudget * 100.0;
    formatMoney(spent, a);
    formatMoney(monthlyBudget, b);

    printf("\n  Budget for %s: %s / %s KRW (%.1f%%)\n  ", month, a, b, percent);
    printBar(spent > monthlyBudget ? monthlyBudget : spent, monthlyBudget);
    printf("\n");

    if (percent > 100.0) {
        formatMoney(spent - monthlyBudget, a);
        printf("  >> OVER BUDGET by %s KRW!\n", a);
    } else if (percent >= 80.0) {
        formatMoney(monthlyBudget - spent, a);
        printf("  >> Careful: only %s KRW left this month.\n", a);
    } else {
        formatMoney(monthlyBudget - spent, a);
        printf("  >> On track. %s KRW remaining.\n", a);
    }
}

/* =================================================================== */
/*                             UTILITIES                               */
/* =================================================================== */

void printHeader(void)
{
    printf("--------------------------------------------------------------------------------\n");
    printf(" %-4s %-10s %-8s %-14s %-24s %14s\n",
           "ID", "Date", "Type", "Category", "Description", "Amount(KRW)");
    printf("--------------------------------------------------------------------------------\n");
}

void printRow(const Transaction *t)
{
    char money[32], shown[40];
    formatMoney(t->amount, money);
    /* show expenses with a minus sign so they are easy to spot */
    sprintf(shown, "%s%s", t->type == TYPE_INCOME ? "+" : "-", money);
    printf(" %-4d %-10s %-8s %-14s %-24.24s %14s\n",
           t->id, t->date,
           t->type == TYPE_INCOME ? "Income" : "Expense",
           t->category, t->description, shown);
}

/* Turns 1234567.0 into "1,234,567" (rounded, with commas). */
void formatMoney(double value, char *out)
{
    char digits[32];
    int  len, i, j = 0, negative = value < 0;
    long long whole;

    if (negative) value = -value;
    whole = (long long)(value + 0.5);
    sprintf(digits, "%lld", whole);
    len = (int)strlen(digits);

    if (negative) out[j++] = '-';
    for (i = 0; i < len; i++) {
        out[j++] = digits[i];
        /* put a comma after every group of 3 digits from the right */
        if ((len - i - 1) % 3 == 0 && i != len - 1)
            out[j++] = ',';
    }
    out[j] = '\0';
}

/* Draws a bar of '#' whose length is proportional to value/maxValue. */
void printBar(double value, double maxValue)
{
    int i, len = 0;
    if (maxValue > 0)
        len = (int)(value / maxValue * BAR_WIDTH + 0.5);
    if (len == 0 && value > 0) len = 1;
    for (i = 0; i < len; i++) putchar('#');
}

void toLowerCopy(const char *src, char *dst, int size)
{
    int i;
    for (i = 0; src[i] != '\0' && i < size - 1; i++)
        dst[i] = (char)tolower((unsigned char)src[i]);
    dst[i] = '\0';
}

/* Bubble sort by date (then by id) so lists appear in time order. */
void sortByDate(void)
{
    int i, j;
    Transaction temp;
    for (i = 0; i < recordCount - 1; i++) {
        for (j = 0; j < recordCount - 1 - i; j++) {
            int cmp = strcmp(records[j].date, records[j + 1].date);
            if (cmp > 0 || (cmp == 0 && records[j].id > records[j + 1].id)) {
                temp = records[j];
                records[j] = records[j + 1];
                records[j + 1] = temp;
            }
        }
    }
}

/* Total expenses whose date starts with "YYYY-MM". */
double monthExpense(const char *month)
{
    int i;
    double sum = 0;
    for (i = 0; i < recordCount; i++)
        if (records[i].type == TYPE_EXPENSE &&
            strncmp(records[i].date, month, 7) == 0)
            sum += records[i].amount;
    return sum;
}

/* =================================================================== */
/*                            FILE  I/O                                */
/* =================================================================== */
/*
 * File format (plain text, one record per line, '|' separated):
 *   BUDGET|300000
 *   1|E|2026-11-03|Food|Lunch with friends|12000.00
 */
int saveToFile(void)
{
    FILE *fp = fopen(DATA_FILE, "w");
    int i;

    if (fp == NULL) {
        printf("  [!] Could not open %s for writing.\n", DATA_FILE);
        return 0;
    }
    fprintf(fp, "BUDGET|%.2f\n", monthlyBudget);
    for (i = 0; i < recordCount; i++) {
        fprintf(fp, "%d|%c|%s|%s|%s|%.2f\n",
                records[i].id, records[i].type, records[i].date,
                records[i].category, records[i].description,
                records[i].amount);
    }
    fclose(fp);
    unsavedChanges = 0;
    return 1;
}

void loadFromFile(void)
{
    FILE *fp = fopen(DATA_FILE, "r");
    char line[256];
    int  skipped = 0;

    if (fp == NULL) {
        printf("  No saved data found. Starting a new budget book.\n");
        return;
    }

    while (fgets(line, sizeof(line), fp) != NULL) {
        Transaction t;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        if (strncmp(line, "BUDGET|", 7) == 0) {
            monthlyBudget = atof(line + 7);
            continue;
        }
        if (recordCount >= MAX_TRANSACTIONS) { skipped++; continue; }

        /* %[^|] means "read everything up to the next '|'" */
        if (sscanf(line, "%d|%c|%10[^|]|%19[^|]|%49[^|]|%lf",
                   &t.id, &t.type, t.date, t.category,
                   t.description, &t.amount) == 6 &&
            (t.type == TYPE_INCOME || t.type == TYPE_EXPENSE) &&
            isValidDate(t.date) && t.amount > 0) {
            records[recordCount++] = t;
            if (t.id >= nextId) nextId = t.id + 1;
        } else {
            skipped++;                        /* broken line: ignore it */
        }
    }
    fclose(fp);

    printf("  Loaded %d record(s) from %s.\n", recordCount, DATA_FILE);
    if (skipped > 0)
        printf("  [!] %d invalid line(s) were skipped.\n", skipped);
}
