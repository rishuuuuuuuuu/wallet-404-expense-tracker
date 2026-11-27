/*
 * Wallet 404 - Personal Expense Tracker  (C Programming Mini Hackathon - Problem 4)
 * Team 404: Not Found
 *
 * Concepts used: structures (nested), typedef, enum, arrays, strings,
 * pointers, functions, switch-case, loops, conditionals, #define,
 * dynamic memory (malloc / realloc / free), binary file handling,
 * input validation.
 *
 * Compile : gcc expense_tracker.c -o expense_tracker -Wall -Wextra
 * Run     : ./expense_tracker      (Windows: expense_tracker.exe)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ---------- Constants ---------- */
#define DATA_FILE        "expenses.dat"
#define INITIAL_CAPACITY 10
#define DESC_LEN         50
#define INPUT_LEN        100
#define MAX_AMOUNT       10000000.0

#ifdef _WIN32
#define CLEAR_CMD "cls"
#else
#define CLEAR_CMD "clear"
#endif

/* ---------- Data types ---------- */
typedef enum { FOOD, TRAVEL, BOOKS, ENTERTAINMENT, OTHER, CATEGORY_COUNT } Category;

const char *categoryNames[CATEGORY_COUNT] = {
    "Food", "Travel", "Books", "Entertainment", "Other"
};

typedef struct {
    int day, month, year;
} Date;

typedef struct {
    int      id;
    double   amount;
    Category category;
    char     description[DESC_LEN];
    Date     date;
} Expense;

/* Holds everything about the current session; the list grows dynamically. */
typedef struct {
    double   budget;     /* 0 means "not set yet" */
    int      count;      /* expenses stored */
    int      capacity;   /* slots allocated */
    Expense *list;       /* heap-allocated array */
} Tracker;

/* ---------- Input helpers ---------- */

/* Reads one line safely (no overflow), strips the newline, discards extras. */
static void readLine(const char *prompt, char *buf, int size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, size, stdin) == NULL) {
        printf("\nInput closed. Exiting.\n");
        exit(1);                       /* data is already saved after each change */
    }
    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {                           /* line was longer than buffer: discard the rest */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

static void trim(char *s)
{
    char *p = s;
    while (isspace((unsigned char)*p)) p++;
    memmove(s, p, strlen(p) + 1);
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) s[--n] = '\0';
}

/* Keeps asking until the user enters a whole number in [min, max]. */
static int getInt(const char *prompt, int min, int max)
{
    char buf[INPUT_LEN];
    char *end;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        long v = strtol(buf, &end, 10);
        int parsed = (end != buf);
        while (isspace((unsigned char)*end)) end++;
        if (!parsed || *end != '\0')
            printf("  [!] Invalid input. Please enter a whole number.\n");
        else if (v < min || v > max)
            printf("  [!] Out of range. Enter a number between %d and %d.\n", min, max);
        else
            return (int)v;
    }
}

/* Keeps asking until the user enters a positive amount. */
static double getAmount(const char *prompt)
{
    char buf[INPUT_LEN];
    char *end;
    while (1) {
        readLine(prompt, buf, sizeof buf);
        double v = strtod(buf, &end);
        int parsed = (end != buf);
        while (isspace((unsigned char)*end)) end++;
        if (!parsed || *end != '\0')
            printf("  [!] Invalid input. Please enter a number (e.g. 250.50).\n");
        else if (!(v > 0 && v <= MAX_AMOUNT))
            printf("  [!] Amount must be greater than 0 and at most %.0f.\n", MAX_AMOUNT);
        else
            return v;
    }
}

static int getYesNo(const char *prompt)
{
    char buf[INPUT_LEN];
    while (1) {
        readLine(prompt, buf, sizeof buf);
        trim(buf);
        if (strlen(buf) == 1 && (tolower((unsigned char)buf[0]) == 'y')) return 1;
        if (strlen(buf) == 1 && (tolower((unsigned char)buf[0]) == 'n')) return 0;
        printf("  [!] Please type y or n.\n");
    }
}

static int isLeap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int isValidDate(int d, int m, int y)
{
    int days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (y < 2000 || y > 2100 || m < 1 || m > 12 || d < 1) return 0;
    if (m == 2 && isLeap(y)) return d <= 29;
    return d <= days[m - 1];
}

static Date getDate(void)
{
    char buf[INPUT_LEN];
    Date dt;
    while (1) {
        readLine("  Date (DD/MM/YYYY): ", buf, sizeof buf);
        int n = 0;
        if (sscanf(buf, "%d/%d/%d%n", &dt.day, &dt.month, &dt.year, &n) != 3) {
            printf("  [!] Invalid format. Use DD/MM/YYYY, e.g. 05/11/2026.\n");
            continue;
        }
        while (isspace((unsigned char)buf[n])) n++;
        if (buf[n] != '\0')
            printf("  [!] Invalid format. Use DD/MM/YYYY, e.g. 05/11/2026.\n");
        else if (!isValidDate(dt.day, dt.month, dt.year))
            printf("  [!] That date does not exist. Try again.\n");
        else
            return dt;
    }
}

static void getDescription(char *out)
{
    char buf[INPUT_LEN];
    while (1) {
        readLine("  Description: ", buf, sizeof buf);
        trim(buf);
        if (buf[0] == '\0') {
            printf("  [!] Description cannot be empty.\n");
            continue;
        }
        strncpy(out, buf, DESC_LEN - 1);
        out[DESC_LEN - 1] = '\0';
        return;
    }
}

static Category getCategory(void)
{
    printf("  Categories:\n");
    for (int i = 0; i < CATEGORY_COUNT; i++)
        printf("    %d. %s\n", i + 1, categoryNames[i]);
    return (Category)(getInt("  Choose category (1-5): ", 1, CATEGORY_COUNT) - 1);
}

static void waitForEnter(void)
{
    char buf[INPUT_LEN];
    readLine("\nPress Enter to continue...", buf, sizeof buf);
}

/* ---------- Data handling (file + memory) ---------- */

static void initTracker(Tracker *t)
{
    t->budget   = 0;
    t->count    = 0;
    t->capacity = INITIAL_CAPACITY;
    t->list     = malloc(t->capacity * sizeof(Expense));
    if (t->list == NULL) {
        printf("Fatal: out of memory.\n");
        exit(1);
    }
}

/* File layout: [double budget][int count][Expense x count] */
static int saveData(const Tracker *t)
{
    FILE *fp = fopen(DATA_FILE, "wb");
    if (fp == NULL) return 0;
    int ok = fwrite(&t->budget, sizeof(double), 1, fp) == 1
          && fwrite(&t->count,  sizeof(int),    1, fp) == 1
          && (t->count == 0 ||
              fwrite(t->list, sizeof(Expense), t->count, fp) == (size_t)t->count);
    fclose(fp);
    return ok;
}

/* Returns 1 if data was loaded, 0 if no file / unreadable (tracker stays empty). */
static int loadData(Tracker *t)
{
    FILE *fp = fopen(DATA_FILE, "rb");
    if (fp == NULL) return 0;

    double budget;
    int count;
    if (fread(&budget, sizeof(double), 1, fp) != 1 ||
        fread(&count,  sizeof(int),    1, fp) != 1 ||
        count < 0 || count > 1000000) {
        fclose(fp);
        return 0;
    }

    int capacity = (count > INITIAL_CAPACITY) ? count * 2 : INITIAL_CAPACITY;
    Expense *list = malloc(capacity * sizeof(Expense));
    if (list == NULL) { fclose(fp); return 0; }

    if (count > 0 && fread(list, sizeof(Expense), count, fp) != (size_t)count) {
        free(list);
        fclose(fp);
        return 0;
    }
    fclose(fp);

    free(t->list);                      /* replace the empty starter array */
    t->list = list;
    t->capacity = capacity;
    t->count = count;
    t->budget = budget;
    return 1;
}

static double totalSpent(const Tracker *t)
{
    double sum = 0;
    for (int i = 0; i < t->count; i++) sum += t->list[i].amount;
    return sum;
}

/* ---------- Features ---------- */

static void setBudget(Tracker *t)
{
    printf("\n--- SET MONTHLY BUDGET ---\n");
    if (t->budget > 0) printf("  Current budget: Rs. %.2f\n", t->budget);
    t->budget = getAmount("  Enter new monthly budget (Rs.): ");
    if (saveData(t))
        printf("\n  [OK] Budget set to Rs. %.2f\n", t->budget);
    else
        printf("\n  [!] Budget set, but could not save to file.\n");
}

static void addExpense(Tracker *t)
{
    printf("\n--- ADD EXPENSE ---\n");

    if (t->count == t->capacity) {                 /* array full: grow it */
        int newCap = t->capacity * 2;
        Expense *bigger = realloc(t->list, newCap * sizeof(Expense));
        if (bigger == NULL) {
            printf("  [!] Not enough memory to add more expenses.\n");
            return;
        }
        t->list = bigger;
        t->capacity = newCap;
    }

    Expense *e = &t->list[t->count];
    e->id       = (t->count == 0) ? 1 : t->list[t->count - 1].id + 1;
    e->amount   = getAmount("  Amount (Rs.): ");
    e->category = getCategory();
    getDescription(e->description);
    e->date     = getDate();
    t->count++;

    if (saveData(t))
        printf("\n  [OK] Expense #%d added: Rs. %.2f on %s.\n",
               e->id, e->amount, categoryNames[e->category]);
    else
        printf("\n  [!] Expense added, but could not save to file.\n");

    if (t->budget > 0 && totalSpent(t) > t->budget)
        printf("  [WARNING] You have exceeded your budget by Rs. %.2f!\n",
               totalSpent(t) - t->budget);
}

static void viewExpenses(const Tracker *t)
{
    printf("\n--- ALL EXPENSES ---\n");
    if (t->count == 0) {
        printf("  No expenses recorded yet.\n");
        return;
    }
    printf("  %-4s %-11s %-14s %12s  %s\n", "ID", "Date", "Category", "Amount (Rs.)", "Description");
    printf("  ----------------------------------------------------------------------\n");
    for (int i = 0; i < t->count; i++) {
        const Expense *e = &t->list[i];
        printf("  %-4d %02d/%02d/%04d  %-14s %12.2f  %s\n",
               e->id, e->date.day, e->date.month, e->date.year,
               categoryNames[e->category], e->amount, e->description);
    }
    printf("  ----------------------------------------------------------------------\n");
    printf("  Total: Rs. %.2f  (%d expense%s)\n",
           totalSpent(t), t->count, t->count == 1 ? "" : "s");
}

static void deleteExpense(Tracker *t)
{
    printf("\n--- DELETE EXPENSE ---\n");
    if (t->count == 0) {
        printf("  Nothing to delete. No expenses recorded yet.\n");
        return;
    }
    viewExpenses(t);
    int id = getInt("\n  Enter ID to delete (0 to cancel): ", 0, 1000000);
    if (id == 0) {
        printf("  Cancelled.\n");
        return;
    }

    int idx = -1;
    for (int i = 0; i < t->count; i++)
        if (t->list[i].id == id) { idx = i; break; }

    if (idx == -1) {
        printf("  [!] No expense found with ID %d.\n", id);
        return;
    }
    if (!getYesNo("  Are you sure? (y/n): ")) {
        printf("  Cancelled.\n");
        return;
    }

    for (int i = idx; i < t->count - 1; i++)       /* shift remaining items left */
        t->list[i] = t->list[i + 1];
    t->count--;

    if (saveData(t))
        printf("  [OK] Expense #%d deleted.\n", id);
    else
        printf("  [!] Deleted, but could not save to file.\n");
}

static void categorySummary(const Tracker *t)
{
    printf("\n--- CATEGORY-WISE SUMMARY ---\n");
    if (t->count == 0) {
        printf("  No expenses recorded yet.\n");
        return;
    }
    double totals[CATEGORY_COUNT] = { 0 };
    for (int i = 0; i < t->count; i++)
        totals[t->list[i].category] += t->list[i].amount;

    double sum = totalSpent(t);
    printf("  %-14s %14s %8s\n", "Category", "Total (Rs.)", "Share");
    printf("  ------------------------------------\n");
    for (int c = 0; c < CATEGORY_COUNT; c++)
        printf("  %-14s %14.2f %7.1f%%\n", categoryNames[c], totals[c], totals[c] / sum * 100);
    printf("  ------------------------------------\n");
    printf("  %-14s %14.2f\n", "TOTAL", sum);
}

static void budgetStatus(const Tracker *t)
{
    printf("\n--- BUDGET STATUS ---\n");
    if (t->budget <= 0) {
        printf("  No budget set yet. Use option 1 to set one.\n");
        return;
    }
    double spent = totalSpent(t);
    double remaining = t->budget - spent;

    printf("  Monthly budget : Rs. %.2f\n", t->budget);
    printf("  Total spent    : Rs. %.2f (%.1f%% of budget)\n", spent, spent / t->budget * 100);

    if (remaining >= 0)
        printf("  Remaining      : Rs. %.2f\n", remaining);
    else
        printf("  Remaining      : -Rs. %.2f\n", -remaining);

    if (t->count > 0) {
        double totals[CATEGORY_COUNT] = { 0 };
        for (int i = 0; i < t->count; i++)
            totals[t->list[i].category] += t->list[i].amount;
        int top = 0;
        for (int c = 1; c < CATEGORY_COUNT; c++)
            if (totals[c] > totals[top]) top = c;
        printf("  Top category   : %s (Rs. %.2f)\n", categoryNames[top], totals[top]);
    } else {
        printf("  Top category   : none yet\n");
    }

    if (remaining < 0)
        printf("\n  [WARNING] Budget exceeded by Rs. %.2f!\n", -remaining);
    else if (spent >= 0.8 * t->budget)
        printf("\n  [CAUTION] You have used 80%% or more of your budget.\n");
    else
        printf("\n  [OK] You are within budget.\n");
}

/* ---------- Menu ---------- */

static void showMenu(const Tracker *t)
{
    printf("+==========================================+\n");
    printf("|       WALLET 404 - EXPENSE TRACKER       |\n");
    printf("|           Team 404: Not Found            |\n");
    printf("+==========================================+\n");
    if (t->budget > 0)
        printf("| Budget: Rs. %-10.2f Spent: Rs. %-8.2f|\n", t->budget, totalSpent(t));
    else
        printf("| Budget: not set    Expenses: %-12d|\n", t->count);
    printf("+------------------------------------------+\n");
    printf("|  1. Set monthly budget                   |\n");
    printf("|  2. Add expense                          |\n");
    printf("|  3. View all expenses                    |\n");
    printf("|  4. Delete an expense                    |\n");
    printf("|  5. Category-wise summary                |\n");
    printf("|  6. Budget status                        |\n");
    printf("|  7. Save and exit                        |\n");
    printf("+==========================================+\n");
}

int main(void)
{
    Tracker t;
    initTracker(&t);
    loadData(&t);

    int choice;
    do {
        system(CLEAR_CMD);
        showMenu(&t);
        choice = getInt("Enter your choice (1-7): ", 1, 7);

        switch (choice) {
            case 1: setBudget(&t);        break;
            case 2: addExpense(&t);       break;
            case 3: viewExpenses(&t);     break;
            case 4: deleteExpense(&t);    break;
            case 5: categorySummary(&t);  break;
            case 6: budgetStatus(&t);     break;
            case 7:
                if (saveData(&t)) printf("\nData saved. Goodbye!\n");
                else              printf("\n[!] Could not save data. Goodbye!\n");
                break;
            default:
                printf("\n[!] Invalid choice.\n");
        }
        if (choice != 7) waitForEnter();
    } while (choice != 7);

    free(t.list);
    t.list = NULL;
    return 0;
}
