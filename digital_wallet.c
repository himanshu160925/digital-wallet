/*
 * Project 9: Digital Wallet & Payment Gateway Simulator
 * Language: C (C11)
 * Console-based academic simulation. No real banking integration.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>

#define USERS_FILE "users.dat"
#define TX_FILE "transactions.dat"
#define MAX_USERS 500
#define NAME_LEN 32
#define PASS_LEN 64
#define LINE_LEN 256

typedef struct {
    int id;
    char username[NAME_LEN];
    uint64_t password_hash; /* Educational hash only; not production-grade security. */
    long long balance_paise;
} User;

typedef struct {
    long long id;
    int from_id; /* 0 means system deposit; -1 means cash withdrawal */
    int to_id;
    char type[16];
    long long amount_paise;
    long long timestamp;
} Transaction;

static User users[MAX_USERS];
static int user_count = 0;
static long long next_tx_id = 1;
static int current_user_id = 0;

static void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) s[--n] = '\0';
}

static void read_line(const char *prompt, char *buffer, size_t size) {
    for (;;) {
        printf("%s", prompt);
        if (!fgets(buffer, (int)size, stdin)) {
            printf("\nInput ended. Exiting.\n");
            exit(0);
        }
        if (strchr(buffer, '\n') == NULL) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            printf("Input too long. Try again.\n");
            continue;
        }
        trim_newline(buffer);
        return;
    }
}

static int read_int(const char *prompt) {
    char line[LINE_LEN], *end;
    long value;
    for (;;) {
        read_line(prompt, line, sizeof line);
        errno = 0;
        value = strtol(line, &end, 10);
        while (*end == ' ' || *end == '\t') end++;
        if (errno == 0 && end != line && *end == '\0' && value >= INT_MIN && value <= INT_MAX)
            return (int)value;
        printf("Invalid choice. Enter a whole number.\n");
    }
}

/* Convert a positive decimal amount to paise without floating-point rounding. */
static int parse_amount(const char *s, long long *paise) {
    const char *p = s;
    long long rupees = 0, cents = 0;
    int digits = 0;
    if (!s || !*s || *s == '-') return 0;
    while (*p >= '0' && *p <= '9') {
        int d = *p++ - '0';
        if (rupees > (LLONG_MAX / 100 - d) / 10) return 0;
        rupees = rupees * 10 + d;
        digits++;
    }
    if (digits == 0) return 0;
    if (*p == '.') {
        p++;
        if (*p < '0' || *p > '9') return 0;
        cents = (*p++ - '0') * 10;
        if (*p >= '0' && *p <= '9') cents += *p++ - '0';
        if (*p >= '0' && *p <= '9') return 0;
    }
    if (*p != '\0' || rupees > (LLONG_MAX - cents) / 100) return 0;
    *paise = rupees * 100 + cents;
    return *paise > 0;
}

static long long read_amount(void) {
    char line[LINE_LEN];
    long long amount;
    for (;;) {
        read_line("Enter amount (e.g. 250 or 250.50): Rs. ", line, sizeof line);
        if (parse_amount(line, &amount)) return amount;
        printf("Invalid amount. Enter a positive amount with up to 2 decimal places.\n");
    }
}

static void print_money(long long paise) {
    printf("Rs. %lld.%02lld", paise / 100, paise % 100);
}

static uint64_t hash_password(const char *password) {
    /* FNV-1a: adequate only for a classroom demonstration, not real authentication. */
    uint64_t hash = UINT64_C(14695981039346656037);
    while (*password) {
        hash ^= (unsigned char)*password++;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static User *find_user_by_id(int id) {
    for (int i = 0; i < user_count; i++) if (users[i].id == id) return &users[i];
    return NULL;
}

static User *find_user_by_name(const char *name) {
    for (int i = 0; i < user_count; i++)
        if (strcmp(users[i].username, name) == 0) return &users[i];
    return NULL;
}

static int save_users(void) {
    FILE *fp = fopen(USERS_FILE, "w");
    if (!fp) { perror("Could not save users"); return 0; }
    for (int i = 0; i < user_count; i++)
        fprintf(fp, "%d|%s|%llu|%lld\n", users[i].id, users[i].username,
                (unsigned long long)users[i].password_hash, users[i].balance_paise);
    if (fclose(fp) != 0) { perror("Could not finish saving users"); return 0; }
    return 1;
}

static int append_transaction(const Transaction *tx) {
    FILE *fp = fopen(TX_FILE, "a");
    if (!fp) { perror("Could not save transaction"); return 0; }
    fprintf(fp, "%lld|%d|%d|%s|%lld|%lld\n", tx->id, tx->from_id, tx->to_id,
            tx->type, tx->amount_paise, tx->timestamp);
    if (fclose(fp) != 0) { perror("Could not finish saving transaction"); return 0; }
    return 1;
}

static void load_data(void) {
    FILE *fp = fopen(USERS_FILE, "r");
    if (fp) {
        char line[LINE_LEN];
        while (fgets(line, sizeof line, fp) && user_count < MAX_USERS) {
            User u;
            unsigned long long hash;
            trim_newline(line);
            if (sscanf(line, "%d|%31[^|]|%llu|%lld", &u.id, u.username, &hash, &u.balance_paise) == 4
                && u.id > 0 && u.balance_paise >= 0) {
                u.password_hash = (uint64_t)hash;
                users[user_count++] = u;
            }
        }
        fclose(fp);
    }
    fp = fopen(TX_FILE, "r");
    if (fp) {
        char line[LINE_LEN];
        long long id;
        while (fgets(line, sizeof line, fp)) {
            if (sscanf(line, "%lld|", &id) == 1 && id >= next_tx_id) next_tx_id = id + 1;
        }
        fclose(fp);
    }
}

static void add_transaction(int from, int to, const char *type, long long amount) {
    Transaction tx;
    tx.id = next_tx_id++;
    tx.from_id = from;
    tx.to_id = to;
    snprintf(tx.type, sizeof tx.type, "%s", type);
    tx.amount_paise = amount;
    tx.timestamp = (long long)time(NULL);
    if (!append_transaction(&tx)) {
        printf("Warning: transaction record could not be written. Please contact the project operator.\n");
    }
}

static void register_user(void) {
    char name[NAME_LEN], password[PASS_LEN], confirm[PASS_LEN];
    if (user_count >= MAX_USERS) { printf("User limit reached.\n"); return; }
    read_line("Choose username (3-31 characters, no spaces): ", name, sizeof name);
    if (strlen(name) < 3 || strchr(name, ' ') || strchr(name, '|') || find_user_by_name(name)) {
        printf("Username is invalid or already registered.\n"); return;
    }
    read_line("Choose password (minimum 4 characters): ", password, sizeof password);
    if (strlen(password) < 4 || strchr(password, '|')) { printf("Password is too short or contains an invalid character.\n"); return; }
    read_line("Confirm password: ", confirm, sizeof confirm);
    if (strcmp(password, confirm) != 0) { printf("Passwords do not match.\n"); return; }
    User u;
    int max_id = 0;
    for (int i = 0; i < user_count; i++) if (users[i].id > max_id) max_id = users[i].id;
    u.id = max_id + 1;
    snprintf(u.username, sizeof u.username, "%s", name);
    u.password_hash = hash_password(password);
    u.balance_paise = 0;
    users[user_count++] = u;
    if (!save_users()) { user_count--; return; }
    printf("Registration successful. Your User ID is %d. Please log in.\n", u.id);
}

static void login_user(void) {
    char name[NAME_LEN], password[PASS_LEN];
    read_line("Username: ", name, sizeof name);
    read_line("Password: ", password, sizeof password);
    User *u = find_user_by_name(name);
    if (!u || u->password_hash != hash_password(password)) {
        printf("Invalid username or password.\n"); return;
    }
    current_user_id = u->id;
    printf("Login successful. Welcome, %s!\n", u->username);
}

static User *logged_in_user(void) {
    User *u = find_user_by_id(current_user_id);
    if (!u) printf("Please log in first.\n");
    return u;
}

static void show_balance(void) {
    User *u = logged_in_user();
    if (!u) return;
    printf("Wallet balance for %s: ", u->username); print_money(u->balance_paise); printf("\n");
}

static void add_money(void) {
    User *u = logged_in_user();
    if (!u) return;
    long long amount = read_amount();
    if (u->balance_paise > LLONG_MAX - amount) { printf("Balance limit exceeded.\n"); return; }
    u->balance_paise += amount;
    if (!save_users()) { u->balance_paise -= amount; return; }
    add_transaction(0, u->id, "DEPOSIT", amount);
    printf("Deposit successful. New balance: "); print_money(u->balance_paise); printf("\n");
}

static void withdraw_money(void) {
    User *u = logged_in_user();
    if (!u) return;
    long long amount = read_amount();
    if (amount > u->balance_paise) { printf("Transaction declined: insufficient balance.\n"); return; }
    u->balance_paise -= amount;
    if (!save_users()) { u->balance_paise += amount; return; }
    add_transaction(u->id, -1, "WITHDRAW", amount);
    printf("Withdrawal successful. New balance: "); print_money(u->balance_paise); printf("\n");
}

static void transfer_money(void) {
    User *sender = logged_in_user();
    if (!sender) return;
    int recipient_id = read_int("Enter recipient User ID: ");
    User *recipient = find_user_by_id(recipient_id);
    if (!recipient || recipient->id == sender->id) { printf("Invalid recipient.\n"); return; }
    long long amount = read_amount();
    if (amount > sender->balance_paise) { printf("Transfer declined: insufficient balance.\n"); return; }
    if (recipient->balance_paise > LLONG_MAX - amount) { printf("Recipient balance limit exceeded.\n"); return; }
    sender->balance_paise -= amount;
    recipient->balance_paise += amount;
    if (!save_users()) {
        sender->balance_paise += amount;
        recipient->balance_paise -= amount;
        return;
    }
    add_transaction(sender->id, recipient->id, "TRANSFER", amount);
    printf("Transfer successful to %s (User ID %d).\n", recipient->username, recipient->id);
    printf("Your new balance: "); print_money(sender->balance_paise); printf("\n");
}

static const char *user_name_or_system(int id, char *buffer, size_t size) {
    if (id == 0) return "SYSTEM";
    if (id == -1) return "CASH";
    User *u = find_user_by_id(id);
    if (u) return u->username;
    snprintf(buffer, size, "User#%d", id);
    return buffer;
}

static void print_transaction_row(const Transaction *tx) {
    char from_buf[32], to_buf[32];
    time_t raw = (time_t)tx->timestamp;
    struct tm *tm_info = localtime(&raw);
    char date[32] = "Unknown";
    if (tm_info) strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S", tm_info);
    printf("%-5lld %-10s %-12s %-12s ", tx->id, tx->type,
           user_name_or_system(tx->from_id, from_buf, sizeof from_buf),
           user_name_or_system(tx->to_id, to_buf, sizeof to_buf));
    print_money(tx->amount_paise);
    printf("  %s\n", date);
}

static void transaction_history(int report_mode) {
    User *u = logged_in_user();
    if (!u) return;
    FILE *fp = fopen(TX_FILE, "r");
    if (!fp) { printf("No transaction records found yet.\n"); return; }
    char line[LINE_LEN];
    Transaction tx;
    int found = 0;
    long long total_in = 0, total_out = 0;
    printf("\n%-5s %-10s %-12s %-12s %-14s %s\n", "ID", "TYPE", "FROM", "TO", "AMOUNT", "DATE/TIME");
    printf("-------------------------------------------------------------------------------\n");
    while (fgets(line, sizeof line, fp)) {
        if (sscanf(line, "%lld|%d|%d|%15[^|]|%lld|%lld", &tx.id, &tx.from_id, &tx.to_id,
                   tx.type, &tx.amount_paise, &tx.timestamp) != 6) continue;
        if (tx.from_id != u->id && tx.to_id != u->id) continue;
        print_transaction_row(&tx);
        found++;
        if (tx.to_id == u->id && total_in <= LLONG_MAX - tx.amount_paise) total_in += tx.amount_paise;
        if (tx.from_id == u->id && total_out <= LLONG_MAX - tx.amount_paise) total_out += tx.amount_paise;
    }
    fclose(fp);
    if (!found) printf("No transactions for this account.\n");
    if (report_mode) {
        printf("\nTRANSACTION REPORT FOR %s (ID: %d)\n", u->username, u->id);
        printf("Total received: "); print_money(total_in);
        printf("\nTotal sent/withdrawn: "); print_money(total_out);
        printf("\nCurrent balance: "); print_money(u->balance_paise);
        printf("\nNumber of transactions: %d\n", found);
    }
}

static void list_users(void) {
    if (!logged_in_user()) return;
    printf("\nREGISTERED USERS\n%-8s %-24s %s\n", "USER ID", "USERNAME", "WALLET BALANCE");
    printf("------------------------------------------------\n");
    for (int i = 0; i < user_count; i++) {
        printf("%-8d %-24s ", users[i].id, users[i].username);
        print_money(users[i].balance_paise);
        printf("\n");
    }
}

static void user_menu(void) {
    int choice;
    do {
        User *u = find_user_by_id(current_user_id);
        if (!u) { current_user_id = 0; return; }
        printf("\n========== DIGITAL WALLET: %s =========\n", u->username);
        printf("1. Add Money\n2. Withdraw Money\n3. Transfer Funds\n4. Check Balance\n");
        printf("5. Transaction History\n6. Generate Transaction Report\n7. Display Registered Users\n8. Logout\n0. Exit\n");
        choice = read_int("Enter your choice: ");
        switch (choice) {
            case 1: add_money(); break;
            case 2: withdraw_money(); break;
            case 3: transfer_money(); break;
            case 4: show_balance(); break;
            case 5: transaction_history(0); break;
            case 6: transaction_history(1); break;
            case 7: list_users(); break;
            case 8: current_user_id = 0; printf("Logged out successfully.\n"); break;
            case 0: printf("Thank you for using Digital Wallet Simulator.\n"); exit(0);
            default: printf("Invalid menu choice.\n");
        }
    } while (current_user_id != 0);
}

int main(void) {
    load_data();
    printf("\n===============================================\n");
    printf("       DIGITAL WALLET & PAYMENT GATEWAY        \n");
    printf("                  SIMULATOR                    \n");
    printf("===============================================\n");
    printf("Academic simulation only - no real bank link.\n");
    for (;;) {
        if (current_user_id) { user_menu(); continue; }
        printf("\n--------------- MAIN MENU --------------------\n");
        printf("1. Register New User\n2. Login\n0. Exit\n");
        int choice = read_int("Enter your choice: ");
        switch (choice) {
            case 1: register_user(); break;
            case 2: login_user(); break;
            case 0: printf("Goodbye.\n"); return 0;
            default: printf("Invalid menu choice.\n");
        }
    }
}
