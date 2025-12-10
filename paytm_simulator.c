
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define USERS_FILE "users.txt"
#define TXNS_FILE  "transactions.txt"
#define MAX_USERS 1000
#define NAME_LEN 50
#define LINE_LEN 256

typedef struct {
    char username[NAME_LEN];
    char pin[8]; // store as string
    double balance;
} User;

User users[MAX_USERS];
int user_count = 0;

/* Utility: trim newline */
void trim_newline(char *s){
    size_t n = strlen(s);
    if(n>0 && s[n-1]=='\n') s[n-1]=0;
}

/* Load users from USERS_FILE */
void load_users(){
    FILE *f = fopen(USERS_FILE, "r");
    if(!f) return; // no users yet
    char line[LINE_LEN];
    while(fgets(line, sizeof(line), f)){
        trim_newline(line);
        if(strlen(line)==0) continue;
        // format: username|pin|balance
        char *u = strtok(line, "|");
        char *p = strtok(NULL, "|");
        char *b = strtok(NULL, "|");
        if(u && p && b){
            strncpy(users[user_count].username, u, NAME_LEN-1);
            users[user_count].username[NAME_LEN-1]=0;
            strncpy(users[user_count].pin, p, 7);
            users[user_count].pin[7]=0;
            users[user_count].balance = atof(b);
            user_count++;
            if(user_count>=MAX_USERS) break;
        }
    }
    fclose(f);
}

/* Save users to USERS_FILE */
void save_users(){
    FILE *f = fopen(USERS_FILE, "w");
    if(!f){
        printf("Error saving users.\n");
        return;
    }
    for(int i=0;i<user_count;i++){
        fprintf(f, "%s|%s|%.2f\n", users[i].username, users[i].pin, users[i].balance);
    }
    fclose(f);
}

/* Append a transaction line */
void add_transaction(const char *from, const char *to, double amount){
    FILE *f = fopen(TXNS_FILE, "a");
    if(!f) return;
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm);
    fprintf(f, "%s|%s|%.2f|%s\n", from, to, amount, buf);
    fclose(f);
}

/* Print transactions for a username */
void show_transactions(const char *username){
    FILE *f = fopen(TXNS_FILE, "r");
    if(!f){
        printf("No transactions yet.\n");
        return;
    }
    char line[LINE_LEN];
    int found = 0;
    printf("\nTransactions for %s:\n", username);
    printf("Type\tCounterparty\tAmount\tTimestamp\n");
    while(fgets(line, sizeof(line), f)){
        trim_newline(line);
        if(strlen(line)==0) continue;
        // format: from|to|amount|timestamp
        char *from = strtok(line, "|");
        char *to = strtok(NULL, "|");
        char *amt = strtok(NULL, "|");
        char *ts = strtok(NULL, "|");
        if(from && to && amt && ts){
            if(strcmp(from, username)==0){
                printf("Sent\t%s\t-%.2f\t%s\n", to, atof(amt), ts);
                found = 1;
            } else if(strcmp(to, username)==0){
                printf("Recv\t%s\t+%.2f\t%s\n", from, atof(amt), ts);
                found = 1;
            }
        }
    }
    if(!found) printf("  No transactions found.\n");
    fclose(f);
}

/* Find user index by username */
int find_user(const char *username){
    for(int i=0;i<user_count;i++){
        if(strcmp(users[i].username, username)==0) return i;
    }
    return -1;
}

/* Register a new user */
void register_user(){
    char username[NAME_LEN];
    char pin[8];
    printf("Choose a username: ");
    if(!fgets(username, sizeof(username), stdin)) return;
    trim_newline(username);
    if(strlen(username)==0){
        printf("Invalid username.\n");
        return;
    }
    if(find_user(username)!=-1){
        printf("Username already exists.\n");
        return;
    }
    printf("Choose a 4-digit PIN: ");
    if(!fgets(pin, sizeof(pin), stdin)) return;
    trim_newline(pin);
    if(strlen(pin)<4){
        printf("PIN must be at least 4 digits.\n");
        return;
    }
    // create user
    strncpy(users[user_count].username, username, NAME_LEN-1);
    strncpy(users[user_count].pin, pin, 7);
    users[user_count].balance = 0.0;
    user_count++;
    save_users();
    printf("User '%s' created with balance 0.00\n", username);
}

/* Login: returns user index or -1 */
int login_user(){
    char username[NAME_LEN];
    char pin[8];
    printf("Username: ");
    if(!fgets(username, sizeof(username), stdin)) return -1;
    trim_newline(username);
    printf("PIN: ");
    if(!fgets(pin, sizeof(pin), stdin)) return -1;
    trim_newline(pin);
    int idx = find_user(username);
    if(idx==-1){
        printf("No such user.\n");
        return -1;
    }
    if(strcmp(users[idx].pin, pin)!=0){
        printf("Incorrect PIN.\n");
        return -1;
    }
    printf("Login successful. Welcome, %s!\n", users[idx].username);
    return idx;
}

/* Add money */
void add_money(int idx){
    char amt_s[32];
    printf("Amount to add (e.g., 100.50): ");
    if(!fgets(amt_s, sizeof(amt_s), stdin)) return;
    double amt = atof(amt_s);
    if(amt<=0){
        printf("Amount must be positive.\n");
        return;
    }
    users[idx].balance += amt;
    save_users();
    add_transaction("BANK", users[idx].username, amt);
    printf("Added %.2f to your wallet. New balance: %.2f\n", amt, users[idx].balance);
}

/* Send money */
void send_money(int idx){
    char to[NAME_LEN];
    char amt_s[32];
    printf("Send to (username): ");
    if(!fgets(to, sizeof(to), stdin)) return;
    trim_newline(to);
    int to_idx = find_user(to);
    if(to_idx==-1){
        printf("User '%s' not found.\n", to);
        return;
    }
    printf("Amount to send: ");
    if(!fgets(amt_s, sizeof(amt_s), stdin)) return;
    double amt = atof(amt_s);
    if(amt<=0){
        printf("Amount must be positive.\n");
        return;
    }
    if(users[idx].balance < amt){
        printf("Insufficient balance. Your balance: %.2f\n", users[idx].balance);
        return;
    }
    users[idx].balance -= amt;
    users[to_idx].balance += amt;
    save_users();
    add_transaction(users[idx].username, users[to_idx].username, amt);
    printf("Sent %.2f to %s. Your new balance: %.2f\n", amt, users[to_idx].username, users[idx].balance);
}

/* Show wallet menu for logged-in user */
void wallet_menu(int idx){
    while(1){
        printf("\n--- Wallet Menu (%s) ---\n", users[idx].username);
        printf("1. Check balance\n");
        printf("2. Add money\n");
        printf("3. Send money\n");
        printf("4. Transaction history\n");
        printf("5. Logout\n");
        printf("Choose option: ");
        char opt[8];
        if(!fgets(opt, sizeof(opt), stdin)) return;
        int o = atoi(opt);
        if(o==1){
            printf("Balance: %.2f\n", users[idx].balance);
        } else if(o==2){
            add_money(idx);
        } else if(o==3){
            send_money(idx);
        } else if(o==4){
            show_transactions(users[idx].username);
        } else if(o==5){
            printf("Logging out...\n");
            break;
        } else {
            printf("Invalid option.\n");
        }
    }
}

/* Seed sample data (optional) */
void seed_sample(){
    if(user_count==0){
        strcpy(users[0].username, "alice");
        strcpy(users[0].pin, "1234");
        users[0].balance = 500.0;
        strcpy(users[1].username, "bob");
        strcpy(users[1].pin, "1111");
        users[1].balance = 300.0;
        user_count = 2;
        save_users();
    }
}

/* Main menu */
int main(){
    load_users();
    // seed_sample(); // uncomment to auto-create sample users on first run
    while(1){
        printf("\n=== Paytm Simulator ===\n");
        printf("1. Register\n");
        printf("2. Login\n");
        printf("3. Exit\n");
        printf("Choose option: ");
        char opt[8];
        if(!fgets(opt, sizeof(opt), stdin)) break;
        int o = atoi(opt);
        if(o==1){
            register_user();
        } else if(o==2){
            int idx = login_user();
            if(idx!=-1) wallet_menu(idx);
        } else if(o==3){
            printf("Exiting... Goodbye.\n");
            break;
        } else {
            printf("Invalid option.\n");
        }
    }
    return 0;
}
