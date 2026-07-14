#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_t reminder_thread;
pthread_t main_thread;
char CURRENT_USER[50] = "";

/* DATE PARSER (ONLY DATE) */
time_t parse_date(const char* input) {
    struct tm t = {0};
    sscanf(input, "%d-%d-%d", &t.tm_year, &t.tm_mon, &t.tm_mday);

    t.tm_year -= 1900;
    t.tm_mon  -= 1;
    t.tm_hour  = 0;
    t.tm_min   = 0;
    t.tm_sec   = 0;

    return mktime(&t);
}

/* SIGNAL HANDLER */
void reminder_signal_handler(int sig) {
    printf("\n⚠️  Reminder: A bill is due today or tomorrow!\n> ");
    fflush(stdout);
}

/* USER SYSTEM */
int validate_user(const char* username, const char* password) {
    FILE* f = fopen("users.db", "r");
    if (!f) return 0;

    char u[50], p[50];
    while (fscanf(f, "%[^:]:%s\n", u, p) != EOF) {
        if (strcmp(u, username) == 0 && strcmp(p, password) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int user_exists(const char* username) {
    FILE* f = fopen("users.db", "r");
    if (!f) return 0;

    char u[50], p[50];
    while (fscanf(f, "%[^:]:%s\n", u, p) != EOF) {
        if (strcmp(username, u) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int is_registered_user(const char* name) {
    FILE* f = fopen("users.db", "r");
    if (!f) return 0;

    char u[50], p[50];
    while (fscanf(f, "%[^:]:%s\n", u, p) != EOF) {
        if (strcmp(u, name) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

void register_user() {
    char username[50], password[50];
    printf("New username: ");
    scanf("%s", username);

    if (user_exists(username)) {
        printf("❌ Username already exists!\n");
        return;
    }

    printf("Password: ");
    scanf("%s", password);

    FILE* f = fopen("users.db", "a");
    fprintf(f, "%s:%s\n", username, password);
    fclose(f);

    char file[100];
    sprintf(file, "bills_%s.db", username);
    FILE* fb = fopen(file, "w");
    fclose(fb);

    printf("✅ Registered successfully!\n");
}

int login_user() {
    char u[50], p[50];
    printf("Username: ");
    scanf("%s", u);
    printf("Password: ");
    scanf("%s", p);

    if (validate_user(u, p)) {
        strcpy(CURRENT_USER, u);
        printf("🔓 Login successful!\n");
        return 1;
    }

    printf("❌ Wrong username or password.\n");
    return 0;
}

/*PERSONAL BILLS */
// Format in file: name,amount,date
void add_personal_bill() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    pthread_mutex_lock(&lock);

    char bill[100], date[50];
    double amount;

    printf("Bill name: ");
    scanf("%s", bill);

    printf("Amount (₹): ");
    scanf("%lf", &amount);

    printf("Due date (YYYY-MM-DD): ");
    scanf("%s", date);

    char filename[100];
    sprintf(filename, "bills_%s.db", CURRENT_USER);

    FILE* f = fopen(filename, "a");
    if (!f) {
        pthread_mutex_unlock(&lock);
        printf("❌ Could not open bills file.\n");
        return;
    }

    fprintf(f, "%s,%.2f,%s\n", bill, amount, date);
    fclose(f);

    pthread_mutex_unlock(&lock);

    printf("✔ Bill added.\n");
}

void view_personal_bills() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    char filename[100];
    sprintf(filename, "bills_%s.db", CURRENT_USER);

    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("No bills.\n");
        return;
    }

    char bill[100], date[50];
    double amount;

    printf("\n📄 Your Bills:\n");
    while (fscanf(f, "%[^,],%lf,%s\n", bill, &amount, date) != EOF) {
        printf("- %s  |  ₹%.2f  |  Due: %s\n", bill, amount, date);
    }

    fclose(f);
}

void mark_bill_paid() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    char filename[100];
    sprintf(filename, "bills_%s.db", CURRENT_USER);

    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("No bills.\n");
        return;
    }

    char bill[100], date[50];
    double amount;

    char bills_name[200][100];
    char bills_date[200][50];
    double bills_amount[200];
    int count = 0;

    printf("\n📄 Your Bills:\n");
    while (fscanf(f, "%[^,],%lf,%s\n", bill, &amount, date) != EOF) {
        strcpy(bills_name[count], bill);
        strcpy(bills_date[count], date);
        bills_amount[count] = amount;
        printf("%d. %s  |  ₹%.2f  |  Due: %s\n", count + 1, bill, amount, date);
        count++;
    }
    fclose(f);

    if (count == 0) {
        printf("No bills.\n");
        return;
    }

    int choice;
    printf("Select bill number to MARK PAID: ");
    scanf("%d", &choice);

    if (choice < 1 || choice > count) {
        printf("❌ Invalid choice.\n");
        return;
    }

    FILE* fw = fopen(filename, "w");
    if (!fw) {
        printf("❌ Error updating bills file.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (i != choice - 1)
            fprintf(fw, "%s,%.2f,%s\n", bills_name[i], bills_amount[i], bills_date[i]);
    }

    fclose(fw);

    printf("✔ Bill marked PAID and removed.\n");
}

/* REMINDER THREAD */
void* reminder_loop(void* arg) {
    while (1) {

        if (strlen(CURRENT_USER) == 0) {
            sleep(3);
            continue;
        }

        pthread_mutex_lock(&lock);

        char filename[100];
        sprintf(filename, "bills_%s.db", CURRENT_USER);

        FILE* f = fopen(filename, "r");
        if (f) {
            char bill[100], date[50];
            double amount;
            time_t now = time(NULL);

            while (fscanf(f, "%[^,],%lf,%s\n", bill, &amount, date) != EOF) {
                time_t due = parse_date(date);
                double days = difftime(due, now) / 86400.0;

                // Trigger reminder if bill is due today (0 days) or tomorrow (1 day)
                if (days <= 1.0 && days >= 0.0) {
                    pthread_kill(main_thread, SIGUSR1);
                }
            }
            fclose(f);
        }

        pthread_mutex_unlock(&lock);

        sleep(60); // check once every minute
    }
}

/*GROUP SYSTEM*/
int is_member_of_group(const char* group, const char* user) {
    char file[100];
    sprintf(file, "groups/%s_members.db", group);

    FILE* f = fopen(file, "r");
    if (!f) return 0;

    char u[50];
    while (fscanf(f, "%s", u) != EOF) {
        if (strcmp(u, user) == 0) {
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

void create_group() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    mkdir("groups", 0777);

    char group[50];
    printf("Group name: ");
    scanf("%s", group);

    char file[100];
    sprintf(file, "groups/%s_members.db", group);

    FILE* f = fopen(file, "w");
    if (!f) {
        printf("❌ Could not create group.\n");
        return;
    }

    int count;
    printf("How many members? ");
    scanf("%d", &count);

    printf("Enter usernames (must be registered):\n");
    for (int i = 0; i < count; i++) {
        char name[50];
        scanf("%s", name);

        if (!is_registered_user(name)) {
            printf("❌ '%s' is not registered. Cancelling.\n", name);
            fclose(f);
            remove(file);
            return;
        }
        fprintf(f, "%s\n", name);
    }

    fclose(f);
    printf("✔ Group created successfully!\n");
}

void add_group_expense() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    char group[50];
    printf("Group name: ");
    scanf("%s", group);

    if (!is_member_of_group(group, CURRENT_USER)) {
        printf("❌ You are NOT a member of this group.\n");
        return;
    }

    char member_file[100];
    sprintf(member_file, "groups/%s_members.db", group);

    FILE* f = fopen(member_file, "r");
    if (!f) {
        printf("❌ Group not found.\n");
        return;
    }

    char members[20][50];
    int count = 0;

    while (fscanf(f, "%s", members[count]) != EOF) count++;
    fclose(f);

    double amount;
    printf("Total amount: ");
    scanf("%lf", &amount);

    char payer[50];
    printf("Paid by: ");
    scanf("%s", payer);

    if (!is_member_of_group(group, payer)) {
        printf("❌ '%s' is not a member of this group.\n", payer);
        return;
    }

    int mode;
    printf("1. Equal split\n2. Custom split\nChoose: ");
    scanf("%d", &mode);

    double share[20];

    if (mode == 1) {
        double eq = amount / count;
        for (int i = 0; i < count; i++)
            share[i] = eq;
    } else {
        double sum = 0;
        for (int i = 0; i < count; i++) {
            printf("Amount for %s: ", members[i]);
            scanf("%lf", &share[i]);
            sum += share[i];
        }
        if (sum != amount) {
            printf("❌ Split mismatch! Cancelling.\n");
            return;
        }
    }

    char ledger[100];
    sprintf(ledger, "groups/%s_ledger.db", group);

    FILE* lf = fopen(ledger, "a");
    if (!lf) {
        printf("❌ Could not open ledger.\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        if (strcmp(members[i], payer) != 0)
            fprintf(lf, "%s->%s=%.2lf\n", members[i], payer, share[i]);
    }
    fclose(lf);

    printf("✔ Expense added successfully!\n");
}

void view_group_balances() {
    if (strlen(CURRENT_USER) == 0) {
        printf("❌ Login first!\n");
        return;
    }

    char group[50];
    printf("Group: ");
    scanf("%s", group);

    if (!is_member_of_group(group, CURRENT_USER)) {
        printf("❌ You are NOT a member of this group.\n");
        return;
    }

    char ledger[100];
    sprintf(ledger, "groups/%s_ledger.db", group);

    FILE* f = fopen(ledger, "r");
    if (!f) {
        printf("No balances.\n");
        return;
    }

    char from[50], to[50];
    double amt;

    printf("\n--- BALANCES FOR %s ---\n", CURRENT_USER);

    rewind(f);
    printf("\nWho owes YOU:\n");
    int found1 = 0;
    while (fscanf(f, "%[^-]->%[^=]=%lf\n", from, to, &amt) != EOF) {
        if (strcmp(to, CURRENT_USER) == 0) {
            printf("- %s owes you ₹%.2lf\n", from, amt);
            found1 = 1;
        }
    }

    rewind(f);
    printf("\nYou OWE:\n");
    int found2 = 0;
    while (fscanf(f, "%[^-]->%[^=]=%lf\n", from, to, &amt) != EOF) {
        if (strcmp(from, CURRENT_USER) == 0) {
            printf("- You owe %s ₹%.2lf\n", to, amt);
            found2 = 1;
        }
    }

    if (!found1 && !found2)
        printf("No balances.\n");

    fclose(f);
}

/* MENU */
void menu() {
    int ch;

    while (1) {
        printf("\n=== BILL + SPLITWISE SYSTEM ===\n");
        printf("1. Register\n");
        printf("2. Login\n");
        printf("3. Add Personal Bill\n");
        printf("4. View Personal Bills\n");
        printf("5. Mark Bill as PAID\n");
        printf("6. Create Group\n");
        printf("7. Add Group Expense\n");
        printf("8. View Group Balances\n");
        printf("9. Logout\n");
        printf("10. Exit\n> ");

        scanf("%d", &ch);

        switch (ch) {
            case 1: register_user(); break;
            case 2: login_user(); break;
            case 3: add_personal_bill(); break;
            case 4: view_personal_bills(); break;
            case 5: mark_bill_paid(); break;
            case 6: create_group(); break;
            case 7: add_group_expense(); break;
            case 8: view_group_balances(); break;
            case 9: strcpy(CURRENT_USER, ""); printf("Logged out.\n"); break;
            case 10: exit(0);
            default: printf("Invalid.\n");
        }
    }
}

/* MAIN */
int main() {
    mkdir("groups", 0777);

    main_thread = pthread_self();
    signal(SIGUSR1, reminder_signal_handler);

    pthread_create(&reminder_thread, NULL, reminder_loop, NULL);

    menu();
    return 0;
}
