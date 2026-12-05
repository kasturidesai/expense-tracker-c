/*
 * Personal Expense Tracker
 * C Programming Microproject
 *
 * Features: add / view / search / edit / delete expenses,
 * category totals with text bar chart, monthly summary,
 * budget alert, sort by amount, data saved in files.
 *
 * Compile:  gcc expense_tracker.c -o expense_tracker
 * Run:      ./expense_tracker      (expense_tracker.exe on Windows)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_EXPENSES 500
#define MAX_CATEGORIES 50
#define DATA_FILE "expenses.txt"
#define BUDGET_FILE "budget.txt"

struct Expense {
    int id;
    char date[11];      /* DD-MM-YYYY */
    char category[20];
    char note[50];
    float amount;
};

struct Expense expenses[MAX_EXPENSES];
int count = 0;          /* number of expenses stored */
int nextId = 1;         /* id given to the next expense */
float budget = 0;       /* monthly budget (0 = not set) */

/* ---------- small input helpers ---------- */

void readLine(const char *prompt, char *buf, int size) {
    printf("%s", prompt);
    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }
    buf[strcspn(buf, "\n")] = '\0';
}

int readInt(const char *prompt) {
    char line[50];
    int value;
    while (1) {
        readLine(prompt, line, sizeof(line));
        if (sscanf(line, "%d", &value) == 1)
            return value;
        printf("  Please enter a valid whole number.\n");
    }
}

float readPositiveFloat(const char *prompt) {
    char line[50];
    float value;
    while (1) {
        readLine(prompt, line, sizeof(line));
        if (sscanf(line, "%f", &value) == 1 && value > 0)
            return value;
        printf("  Please enter an amount greater than 0.\n");
    }
}

/* '|' is used as the separator in the file, so remove it from text */
void sanitize(char *s) {
    int i;
    for (i = 0; s[i] != '\0'; i++)
        if (s[i] == '|')
            s[i] = '-';
}

int equalsIgnoreCase(const char *a, const char *b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return 0;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

/* checks the format DD-MM-YYYY and sensible ranges */
int isValidDate(const char *d) {
    int day, month, year;
    if (strlen(d) != 10 || d[2] != '-' || d[5] != '-')
        return 0;
    if (sscanf(d, "%d-%d-%d", &day, &month, &year) != 3)
        return 0;
    return day >= 1 && day <= 31 && month >= 1 && month <= 12 &&
           year >= 2000 && year <= 2100;
}

/* ---------- file handling ---------- */

void saveData(void) {
    int i;
    FILE *fp = fopen(DATA_FILE, "w");
    if (fp == NULL) {
        printf("  Error: could not save data!\n");
        return;
    }
    for (i = 0; i < count; i++)
        fprintf(fp, "%d|%s|%s|%.2f|%s\n", expenses[i].id, expenses[i].date,
                expenses[i].category, expenses[i].amount, expenses[i].note);
    fclose(fp);
}

void loadData(void) {
    char line[200];
    struct Expense e;
    int fields;
    FILE *fp = fopen(DATA_FILE, "r");
    if (fp == NULL)
        return;     /* first run: no file yet */

    while (count < MAX_EXPENSES && fgets(line, sizeof(line), fp) != NULL) {
        strcpy(e.note, "-");
        fields = sscanf(line, "%d|%10[^|]|%19[^|]|%f|%49[^\n]",
                        &e.id, e.date, e.category, &e.amount, e.note);
        if (fields >= 4) {
            expenses[count++] = e;
            if (e.id >= nextId)
                nextId = e.id + 1;
        }
    }
    fclose(fp);
}

void saveBudget(void) {
    FILE *fp = fopen(BUDGET_FILE, "w");
    if (fp == NULL)
        return;
    fprintf(fp, "%.2f\n", budget);
    fclose(fp);
}

void loadBudget(void) {
    FILE *fp = fopen(BUDGET_FILE, "r");
    if (fp == NULL)
        return;
    if (fscanf(fp, "%f", &budget) != 1)
        budget = 0;
    fclose(fp);
}

/* ---------- core logic ---------- */

int findIndexById(int id) {
    int i;
    for (i = 0; i < count; i++)
        if (expenses[i].id == id)
            return i;
    return -1;
}

/* total spending in one month; monthYear is "MM-YYYY" */
float monthTotal(const char *monthYear) {
    int i;
    float total = 0;
    for (i = 0; i < count; i++)
        if (strncmp(expenses[i].date + 3, monthYear, 7) == 0)
            total += expenses[i].amount;
    return total;
}

void checkBudget(const char *date) {
    char monthYear[8];
    float total;
    if (budget <= 0)
        return;
    strncpy(monthYear, date + 3, 7);
    monthYear[7] = '\0';
    total = monthTotal(monthYear);
    if (total > budget)
        printf("  WARNING: You have crossed your budget for %s! "
               "(Spent %.2f of %.2f)\n", monthYear, total, budget);
    else if (total > 0.8f * budget)
        printf("  Heads up: you have used %.0f%% of your budget for %s.\n",
               total / budget * 100, monthYear);
}

void printHeader(void) {
    printf("\n%-4s %-11s %-15s %10s  %s\n", "ID", "Date", "Category",
           "Amount", "Note");
    printf("---------------------------------------------------------\n");
}

void printExpense(const struct Expense *e) {
    printf("%-4d %-11s %-15s %10.2f  %s\n", e->id, e->date, e->category,
           e->amount, e->note);
}

void addExpense(void) {
    struct Expense e;
    char note[50];

    if (count >= MAX_EXPENSES) {
        printf("  Storage full!\n");
        return;
    }
    do {
        readLine("Date (DD-MM-YYYY): ", e.date, sizeof(e.date));
        if (!isValidDate(e.date))
            printf("  Invalid date. Example: 05-11-2026\n");
    } while (!isValidDate(e.date));

    do {
        readLine("Category (Food, Travel, Study...): ", e.category,
                 sizeof(e.category));
    } while (e.category[0] == '\0');
    sanitize(e.category);

    e.amount = readPositiveFloat("Amount: ");

    readLine("Note (optional): ", note, sizeof(note));
    if (note[0] == '\0')
        strcpy(note, "-");
    sanitize(note);
    strcpy(e.note, note);

    e.id = nextId++;
    expenses[count++] = e;
    saveData();
    printf("  Expense added (ID %d).\n", e.id);
    checkBudget(e.date);
}

void viewAll(void) {
    int i;
    float total = 0;
    if (count == 0) {
        printf("  No expenses recorded yet.\n");
        return;
    }
    printHeader();
    for (i = 0; i < count; i++) {
        printExpense(&expenses[i]);
        total += expenses[i].amount;
    }
    printf("---------------------------------------------------------\n");
    printf("Total: %.2f   (%d expenses)\n", total, count);
}

void searchExpenses(void) {
    char key[20];
    int choice, i, found = 0;
    printf("\n1. Search by category\n2. Search by date\n");
    choice = readInt("Choice: ");

    if (choice == 1)
        readLine("Category: ", key, sizeof(key));
    else if (choice == 2)
        readLine("Date (DD-MM-YYYY): ", key, sizeof(key));
    else {
        printf("  Invalid choice.\n");
        return;
    }

    for (i = 0; i < count; i++) {
        int match = (choice == 1) ? equalsIgnoreCase(expenses[i].category, key)
                                  : strcmp(expenses[i].date, key) == 0;
        if (match) {
            if (!found)
                printHeader();
            printExpense(&expenses[i]);
            found = 1;
        }
    }
    if (!found)
        printf("  No matching expenses found.\n");
}

void editExpense(void) {
    int id, idx;
    char buf[50];
    float amt;

    id = readInt("Enter ID of the expense to edit: ");
    idx = findIndexById(id);
    if (idx == -1) {
        printf("  No expense with that ID.\n");
        return;
    }
    printHeader();
    printExpense(&expenses[idx]);
    printf("(Press Enter to keep the current value)\n");

    readLine("New date: ", buf, sizeof(buf));
    if (buf[0] != '\0') {
        if (isValidDate(buf))
            strcpy(expenses[idx].date, buf);
        else
            printf("  Invalid date, kept the old one.\n");
    }
    readLine("New category: ", buf, sizeof(buf));
    if (buf[0] != '\0') {
        sanitize(buf);
        strncpy(expenses[idx].category, buf, sizeof(expenses[idx].category) - 1);
        expenses[idx].category[sizeof(expenses[idx].category) - 1] = '\0';
    }
    readLine("New amount: ", buf, sizeof(buf));
    if (buf[0] != '\0') {
        if (sscanf(buf, "%f", &amt) == 1 && amt > 0)
            expenses[idx].amount = amt;
        else
            printf("  Invalid amount, kept the old one.\n");
    }
    readLine("New note: ", buf, sizeof(buf));
    if (buf[0] != '\0') {
        sanitize(buf);
        strncpy(expenses[idx].note, buf, sizeof(expenses[idx].note) - 1);
        expenses[idx].note[sizeof(expenses[idx].note) - 1] = '\0';
    }
    saveData();
    printf("  Expense updated.\n");
}

void deleteExpense(void) {
    int id, idx, i;
    char confirm[10];

    id = readInt("Enter ID of the expense to delete: ");
    idx = findIndexById(id);
    if (idx == -1) {
        printf("  No expense with that ID.\n");
        return;
    }
    printHeader();
    printExpense(&expenses[idx]);
    readLine("Delete this expense? (y/n): ", confirm, sizeof(confirm));
    if (tolower((unsigned char)confirm[0]) != 'y') {
        printf("  Cancelled.\n");
        return;
    }
    for (i = idx; i < count - 1; i++)     /* shift the rest one step left */
        expenses[i] = expenses[i + 1];
    count--;
    saveData();
    printf("  Expense deleted.\n");
}

void categoryTotals(void) {
    char names[MAX_CATEGORIES][20];
    float totals[MAX_CATEGORIES];
    int n = 0, i, j, k, bar;
    float max = 0;

    if (count == 0) {
        printf("  No expenses recorded yet.\n");
        return;
    }
    for (i = 0; i < count; i++) {
        for (j = 0; j < n; j++)
            if (equalsIgnoreCase(names[j], expenses[i].category))
                break;
        if (j == n && n < MAX_CATEGORIES) {     /* new category */
            strcpy(names[n], expenses[i].category);
            totals[n] = 0;
            n++;
        }
        if (j < n)
            totals[j] += expenses[i].amount;
    }
    for (i = 0; i < n; i++)
        if (totals[i] > max)
            max = totals[i];

    printf("\nCategory-wise spending\n");
    printf("---------------------------------------------------------\n");
    for (i = 0; i < n; i++) {
        bar = (int)(totals[i] / max * 30);
        printf("%-15s %10.2f  ", names[i], totals[i]);
        for (k = 0; k < bar; k++)
            printf("*");
        printf("\n");
    }
}

void monthlySummary(void) {
    char monthYear[20];
    int i, n = 0, maxIdx = -1;
    float total;

    readLine("Month (MM-YYYY): ", monthYear, sizeof(monthYear));
    if (strlen(monthYear) != 7 || monthYear[2] != '-') {
        printf("  Invalid format. Example: 11-2026\n");
        return;
    }
    total = monthTotal(monthYear);
    for (i = 0; i < count; i++) {
        if (strncmp(expenses[i].date + 3, monthYear, 7) == 0) {
            n++;
            if (maxIdx == -1 || expenses[i].amount > expenses[maxIdx].amount)
                maxIdx = i;
        }
    }
    if (n == 0) {
        printf("  No expenses in %s.\n", monthYear);
        return;
    }
    printf("\nSummary for %s\n", monthYear);
    printf("  Number of expenses : %d\n", n);
    printf("  Total spent        : %.2f\n", total);
    printf("  Average per expense: %.2f\n", total / n);
    printf("  Highest expense    : %.2f (%s, %s)\n", expenses[maxIdx].amount,
           expenses[maxIdx].category, expenses[maxIdx].date);
    if (budget > 0) {
        printf("  Budget             : %.2f\n", budget);
        if (total > budget)
            printf("  Over budget by %.2f\n", total - budget);
        else
            printf("  Remaining budget   : %.2f\n", budget - total);
    }
}

void setBudget(void) {
    budget = readPositiveFloat("Enter monthly budget: ");
    saveBudget();
    printf("  Budget set to %.2f\n", budget);
}

void sortByAmount(void) {
    struct Expense sorted[MAX_EXPENSES], temp;
    int i, j;

    if (count == 0) {
        printf("  No expenses recorded yet.\n");
        return;
    }
    for (i = 0; i < count; i++)             /* sort a copy, keep the original */
        sorted[i] = expenses[i];
    for (i = 0; i < count - 1; i++)         /* bubble sort, highest first */
        for (j = 0; j < count - i - 1; j++)
            if (sorted[j].amount < sorted[j + 1].amount) {
                temp = sorted[j];
                sorted[j] = sorted[j + 1];
                sorted[j + 1] = temp;
            }
    printf("\nExpenses sorted by amount (highest first)");
    printHeader();
    for (i = 0; i < count; i++)
        printExpense(&sorted[i]);
}

/* ---------- main menu ---------- */

void showMenu(void) {
    printf("\n========== PERSONAL EXPENSE TRACKER ==========\n");
    printf(" 1. Add expense\n");
    printf(" 2. View all expenses\n");
    printf(" 3. Search expenses\n");
    printf(" 4. Edit an expense\n");
    printf(" 5. Delete an expense\n");
    printf(" 6. Category-wise totals\n");
    printf(" 7. Monthly summary\n");
    printf(" 8. Set monthly budget\n");
    printf(" 9. Sort by amount\n");
    printf(" 0. Exit\n");
    printf("==============================================\n");
}

int main(void) {
    int choice;

    loadData();
    loadBudget();

    do {
        showMenu();
        choice = readInt("Enter your choice: ");
        switch (choice) {
            case 1: addExpense();      break;
            case 2: viewAll();         break;
            case 3: searchExpenses();  break;
            case 4: editExpense();     break;
            case 5: deleteExpense();   break;
            case 6: categoryTotals();  break;
            case 7: monthlySummary();  break;
            case 8: setBudget();       break;
            case 9: sortByAmount();    break;
            case 0: printf("Goodbye! Your data has been saved.\n"); break;
            default: printf("  Invalid choice, try again.\n");
        }
    } while (choice != 0);

    return 0;
}
