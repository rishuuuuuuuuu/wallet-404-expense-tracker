# Personal Expense Tracker

**C Programming Mini Hackathon: Problem 4**

## Team Details

| | |
|---|---|
| Team name | `404 : NOT FOUND` |
| Member 1 | `<RISHU RAJ>` (`<590036748>`) B-39 |
| Member 2 | `<Raghav Agarwal>` (`<590037039>`) B-40|

## Problem Statement

Build a simple expense tracker to help a student manage a monthly budget. The program must accept a monthly budget, record multiple expenses, categorize them (food, travel, books, entertainment), calculate total spending and remaining budget, display the category with the highest spending, and warn the user if the budget is exceeded.

## Objectives

- Help a student record and monitor spending against a monthly budget.
- Apply core C concepts in a practical, menu-driven program.
- Keep data safe between runs, with robust input validation throughout.

## Features

- **Set monthly budget** with validated input.
- **Add expense** with amount, category, description and date.
- **View all expenses** in a formatted table with a running total.
- **Delete an expense** by ID, with confirmation.
- **Category-wise summary** showing totals and percentage share.
- **Budget status** showing total spent, remaining budget, top category, and a warning if exceeded (plus a caution at 80% usage).
- **Persistent storage**: data is saved to `expenses.dat` after every change and loaded on startup.
- **Input validation**: every prompt re-asks until the input is valid, and every action prints a confirmation or an error message.

## C Concepts Used

| Concept | Where it is used |
|---|---|
| Structures (nested) | `Expense` contains a `Date`; `Tracker` groups budget, count, capacity and list |
| `typedef` and `enum` | `Category` enum (Food, Travel, Books, Entertainment, Other) |
| Arrays | `categoryNames[]`, per-category `totals[]`, the expense list |
| Strings | `fgets`, `strlen`, `strncpy`, `memmove`, input trimming |
| Dynamic memory allocation | `malloc` for the list, `realloc` to double it when full, `free` on exit |
| File handling | `fopen`, `fwrite`, `fread`, `fclose` on a binary file |
| Pointers | Passing `Tracker *` and `const Tracker *` to functions |
| Functions | One function per feature plus input helpers |
| `switch-case` | Main menu |
| Loops | `do-while` menu loop, `for` loops for totals and display, `while` loops for validation |
| Conditionals | Budget checks, date validation, leap year logic |
| Preprocessor | `#define` constants, `#ifdef _WIN32` for clear-screen portability |

## How to Compile and Run

```bash
gcc expense_tracker.c -o expense_tracker
./expense_tracker          # on Windows: expense_tracker.exe
```

The program creates `expenses.dat` in the working directory the first time data is saved.

## Algorithm / Pseudocode

```
START
  allocate expense array (capacity 10)
  IF expenses.dat exists THEN load budget, count and expenses
  REPEAT
    clear screen, display menu
    choice <- read integer in [1, 7]   (re-ask until valid)
    SWITCH choice
      1: budget <- read positive amount; save
      2: IF array full THEN double its size (realloc)
         read amount, category, description, date (each validated)
         append expense; save
         IF total spent > budget THEN print warning
      3: IF no expenses THEN print message
         ELSE print table and total
      4: show table; read ID
         IF ID found AND user confirms THEN
            remove expense, shift the rest left; save
      5: add up amounts per category; print totals and % share
      6: IF budget not set THEN print message
         ELSE remaining <- budget - total spent
              find category with highest total
              print summary
              IF remaining < 0 THEN warning
              ELSE IF spent >= 80% of budget THEN caution
              ELSE print within budget
      7: save data
    END SWITCH
  UNTIL choice = 7
  free memory
STOP
```

## Flowchart

```mermaid
flowchart TD
    A([Start]) --> B[Allocate array with malloc]
    B --> C{expenses.dat exists?}
    C -- Yes --> D[Load budget and expenses]
    C -- No --> E[Start empty]
    D --> F[Display menu]
    E --> F
    F --> G[/Read choice 1-7/]
    G --> H{Valid?}
    H -- No --> I[Print error] --> G
    H -- Yes --> J{Choice}
    J -- 1 --> K[Set budget]
    J -- 2 --> L[Add expense<br/>realloc if full]
    J -- 3 --> M[View all expenses]
    J -- 4 --> N[Delete expense]
    J -- 5 --> O[Category summary]
    J -- 6 --> P[Budget status<br/>warn if exceeded]
    J -- 7 --> Q[Save data]
    K --> R[Save to file]
    L --> R
    N --> R
    R --> F
    M --> F
    O --> F
    P --> F
    Q --> S[free memory]
    S --> T([End])
```

## Sample Test Cases

Actual outputs below are from running the program (Linux, gcc).

| # | Input | Expected | Actual |
|---|---|---|---|
| 1 | Menu choice `abc` | Error, re-prompt | `[!] Invalid input. Please enter a whole number.` |
| 2 | Menu choice `9` | Out-of-range error, re-prompt | `[!] Out of range. Enter a number between 1 and 7.` |
| 3 | Budget `-5` | Error, re-prompt | `[!] Amount must be greater than 0 and at most 10000000.` |
| 4 | Budget `xyz` | Error, re-prompt | `[!] Invalid input. Please enter a number (e.g. 250.50).` |
| 5 | Budget `1000` | Budget saved | `[OK] Budget set to Rs. 1000.00` |
| 6 | Option 3 with no data | Friendly message | `No expenses recorded yet.` |
| 7 | Option 6 with no budget | Prompt to set budget | `No budget set yet. Use option 1 to set one.` |
| 8 | Add: 250.50, Food, "Lunch", 05/11/2026 | Expense added | `[OK] Expense #1 added: Rs. 250.50 on Food.` |
| 9 | Date `31/02/2026` | Rejected, re-prompt | `[!] That date does not exist. Try again.` |
| 10 | Category `9` | Rejected, re-prompt | `[!] Out of range. Enter a number between 1 and 5.` |
| 11 | Empty description | Rejected, re-prompt | `[!] Description cannot be empty.` |
| 12 | Add: 800, Books, "Textbook", 10/11/2026 (budget 1000) | Added, budget exceeded warning | `[OK] Expense #2 added: Rs. 800.00 on Books.` then `[WARNING] You have exceeded your budget by Rs. 50.50!` |
| 13 | Option 5 (category summary) | Totals and shares | Food 250.50 (23.8%), Books 800.00 (76.2%), TOTAL 1050.50 |
| 14 | Option 6 (budget status) | Status, top category, warning | Spent Rs. 1050.50 (105.0%), Remaining -Rs. 50.50, Top category Books (Rs. 800.00), `[WARNING] Budget exceeded by Rs. 50.50!` |
| 15 | Delete ID `1`, confirm `y` | Expense removed | `[OK] Expense #1 deleted.` |
| 16 | Add 12 expenses (more than the initial 10 slots) | Array grows, no crash | All 12 stored correctly (`realloc` doubles capacity) |
| 17 | Exit, then run again | Data restored | Budget and all expenses reloaded from `expenses.dat` |

## Repository Contents

- `expense_tracker.c`: complete source code
- `README.md`: this document
