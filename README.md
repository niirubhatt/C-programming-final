# Personal Budget Tracker (C)

**2026 Fall Semester · Computer Programming Final Project**

| | |
|---|---|
| **Student** | Kapadi Nirmala |
| **Student ID** | 202605123 |
| **Project type** | Individual project |
| **Language / IDE** | C (C99) · Visual Studio 2022 (also builds with GCC / Clang) |
| **Repository** | https://github.com/Nageshwar0/C-Programming-Project |

---

## 1. Project Purpose

Many students, especially international students living alone, receive money from several sources (part-time job, scholarship, family support) and spend on rent, food, and transport without knowing where the money goes. By the end of the month the balance is often lower than expected.

**Personal Budget Tracker** is a menu-based console program that records every income and expense, shows clear statistics (totals, balance, savings rate, spending by category, monthly report), and **warns the user when a monthly budget limit is exceeded**. All data is saved to a text file, so records are kept between runs.

---

## 2. Main Features

| # | Feature | Description |
|---|---------|-------------|
| 1 | **Add income** | Date, source category (Salary, Part-time, Scholarship, Allowance, Other), amount, description |
| 2 | **Add expense** | Date, category (Food, Transport, Rent, Bills, Shopping, Education, Health, Entertainment, Other), amount, description — budget check runs automatically |
| 3 | **View all transactions** | Table sorted by date, with totals and current balance |
| 4 | **Summary & statistics** | Total income/expense, balance, savings rate, average expense, income by source, spending by category with **text bar chart**, biggest spending category |
| 5 | **Monthly report** | All records of one month (`YYYY-MM`), monthly balance, average daily spending, budget status |
| 6 | **Search** | Case-insensitive search by category, description, or date |
| 7 | **Delete** | Delete a record by ID, with confirmation |
| 8 | **Monthly budget limit** | Set a limit; shows progress bar and warns at 80% and when over budget |
| 9 | **Save / Load** | Data saved to `budget_data.txt` and loaded automatically at start |

**Error handling:** every input is validated — non-numbers, out-of-range menu numbers, negative amounts, impossible dates (e.g. `2026-02-30`, leap years checked), empty search keywords, unknown IDs, a full storage array, and broken lines in the data file are all handled without crashing.

---

## 3. C Programming Concepts Used

| Concept | Where it is used |
|---|---|
| Variables, data types, operators | `int`, `char`, `double`, `long long`; arithmetic for totals, percentages, averages |
| Input / output | `printf`, `fgets`, `sscanf`, `sprintf`, formatted table output (`%-14s`, `%15s`) |
| Conditional statements | `if / else` for validation and budget warnings, `switch` for the main menu |
| Loops | `do-while` main menu loop, `while(1)` input-retry loops, `for` loops over records |
| Arrays & strings | `Transaction records[500]`, category name arrays, `strcpy`, `strcmp`, `strncmp`, `strstr`, `strcspn` |
| User-defined functions | 25+ functions (e.g. `addTransaction`, `showSummary`, `readAmount`, `isValidDate`, `formatMoney`) |
| **Structures** *(advanced)* | `typedef struct Transaction` groups id, type, date, category, description, amount |
| **Pointers** *(advanced)* | `const Transaction *t` in `printRow`, string pointers, pointer loop to clean input |
| **File I/O** *(advanced)* | `fopen`, `fprintf`, `fgets`, `fclose` — save and load `budget_data.txt` |
| Sorting algorithm | Bubble sort by date in `sortByDate()` |
| Standard library | `time.h` (today's date), `ctype.h` (`tolower`, `isdigit`) |

---

## 4. How to Run

### Option A — VS Code (Windows with MinGW)
1. Install Microsoft's **C/C++** extension and MinGW, then open the project folder in VS Code (not just `main.c`).
2. Click the Code Runner play button to run the full file in the terminal, or select **Run and Debug → Debug budget tracker** and press **F5** to debug.
3. Exit the program through menu option `0` before building it again; Windows cannot overwrite an executable while it is still running.

The included VS Code configuration expects MinGW at `C:\MinGW`. If MinGW is installed elsewhere, update the compiler and debugger paths in `.vscode/tasks.json` and `.vscode/launch.json`.

### Option B — Visual Studio (Windows)
1. **File → New → Project → Empty Project (C++)**, name it `BudgetTracker`.
2. Right-click **Source Files → Add → Existing Item…** and choose `src/main.c`.
3. Press **Ctrl + F5** (Start Without Debugging).
   `_CRT_SECURE_NO_WARNINGS` is already defined at the top of the file, so no warnings stop the build.

### Option C — GCC (Windows MinGW / Linux / macOS)
```bash
cd src
gcc -std=c99 -Wall -o budget main.c
./budget          # Windows: budget.exe
```

### Try it with sample data
Copy `sample_data/budget_data.txt` into the same folder as the program before running. The program will load 13 example records and a 700,000 KRW monthly budget.

### Data file format
```
BUDGET|700000.00
1|I|2026-11-01|Salary|Monthly salary|1800000.00
3|E|2026-11-02|Rent|Dormitory rent|450000.00
```
`I` = income, `E` = expense. Fields are separated by `|`.

---

## 5. Program Structure

```
main()
 ├─ loadFromFile()
 └─ do-while menu loop  ── switch(choice)
     ├─ 1/2 addTransaction(type) ─ readDate, chooseCategory, readAmount, checkBudget
     ├─ 3   viewAll()            ─ sortByDate, printHeader, printRow
     ├─ 4   showSummary()        ─ formatMoney, printBar
     ├─ 5   monthlyReport()      ─ checkBudget
     ├─ 6   searchTransactions() ─ toLowerCopy, strstr
     ├─ 7   deleteTransaction()  ─ shift array left
     ├─ 8   setBudget()          ─ checkBudget, monthExpense
     └─ 9/0 saveToFile()
```

---

## 6. Screenshots

| Main menu | Add expense + budget warning |
|---|---|
| ![](screenshots/screen1_main_menu.png) | ![](screenshots/screen2_add_expense.png) |

| All transactions | Statistics with bar chart |
|---|---|
| ![](screenshots/screen3_view_all.png) | ![](screenshots/screen4_statistics.png) |

| Monthly report | Search |
|---|---|
| ![](screenshots/screen5_monthly_report.png) | ![](screenshots/screen6_search.png) |

| Input validation (error handling) | Budget limit |
|---|---|
| ![](screenshots/screen7_input_validation.png) | ![](screenshots/screen8_budget_limit.png) |

---

## 7. AI Usage

| Tool | How it was used |
|---|---|
| Claude (Anthropic) | Feature planning, menu design, first draft of the C code, input-validation ideas, README and presentation drafts |
| (Self) | Compiled and tested every feature in Visual Studio, tested wrong inputs, read and understood each function, adjusted categories and messages |

All AI-generated code was compiled, tested, and reviewed by me. I can explain how each function works.

---

## 8. Challenges and Solutions

| Challenge | Solution |
|---|---|
| `scanf("%d")` went into an infinite loop when a letter was typed | Read the whole line with `fgets`, then check it with `sscanf(line, "%d %c", ...) == 1` |
| Users could type impossible dates like `2026-02-30` | Wrote `isValidDate()` that checks format, month range, days per month, and leap years |
| Visual Studio gave C4996 errors for `fopen` / `sscanf` | Added `#define _CRT_SECURE_NO_WARNINGS` before the includes |
| Big numbers like `1800000` were hard to read | Wrote `formatMoney()` to print `1,800,000` with commas |
| A `|` in the description broke the save file | Replace `|` with `/` before storing |
| Deleting from the middle of an array | Shift all later elements one position left, then decrease `recordCount` |
| Records added out of order looked messy | Bubble sort by date before printing |

---

## 9. Reflections

- I learned that **input validation is most of the work** in a real program — the core calculations are short, but making the program safe against wrong input took much more code and testing.
- Using a `struct` made the code much cleaner than keeping six separate arrays.
- File I/O made the program actually useful, because data no longer disappears when it closes.
- AI was very helpful for getting started quickly, but I still needed to test everything myself; several edge cases (leap years, `|` in descriptions) only appeared during testing.
- **Future improvements:** edit an existing record, recurring monthly expenses, CSV export for Excel, per-category budget limits, and a simple password for privacy.

---

## 10. Repository Structure

```
C-Programming-Project/
├── README.md
├── src/
│   └── main.c
├── sample_data/
│   └── budget_data.txt
├── docs/
│   ├── project_plan.pdf
│   ├── presentation.pdf
│   └── presentation.pptx
└── screenshots/
    └── screen1 ... screen8 (.png)
```
