# Bill & Splitwise Management System 

A lightweight, multithreaded command-line application written in C for managing personal bills and splitting group expenses. It features a file-based storage system, multi-user authentication, and real-time background notifications for upcoming bill due dates.

## ✨ Features

### 👤 User Management

* **Registration & Login**: Secure user sessions using a basic text-based database (`users.db`).
* **Session Tracking**: Actions are isolated to the currently logged-in user.

### 🧾 Personal Bill Tracking

* **Add Bills**: Store bill name, amount, and a due date (YYYY-MM-DD format).
* **View Bills**: Display all pending bills associated with the logged-in user.
* **Mark as Paid**: Remove settled bills from your personal database.
* **Smart Reminders**: A background thread checks bill due dates every 60 seconds and sends a system signal (`SIGUSR1`) to alert you if a bill is due today or tomorrow.

### 🤝 Group Expense Splitting (Splitwise Clone)

* **Create Groups**: Form groups with registered users.
* **Add Expenses**: Log group payments and split them in two ways:
* *Equal Split*: Automatically divides the total amount equally among all members.
* *Custom Split*: Allows you to manually specify the exact amount each member owes.


* **View Balances**: See a detailed ledger of exactly who owes you, and who you owe within a specific group.

---

## 🛠 Prerequisites

This program utilizes POSIX-specific libraries (`pthread.h`, `unistd.h`, `sys/stat.h`, `signal.h`). It is designed to run on **Linux** or **macOS**.

* **Compiler**: GCC or Clang
* **Libraries**: POSIX Threads (`pthread`)

---

## 🚀 Compilation & Execution

1. **Save the code** to a file, for example, `main.c`.
2. **Open your terminal** and navigate to the directory containing the file.
3. **Compile the code** using `gcc` and link the pthread library:
```bash
gcc main.c -o bill_manager -lpthread

```


4. **Run the executable**:
```bash
./bill_manager

```



---

## 📂 File Structure

The application uses local text files to persist data. Running the program will generate the following:

* `users.db` — Stores all registered usernames and passwords (stored as plaintext `username:password`).
* `bills_<username>.db` — Stores the personal bills for a specific user (format: `name,amount,date`).
* `groups/` — A directory automatically created to house group data.
* `groups/<groupname>_members.db` — Lists the registered users that belong to a group.
* `groups/<groupname>_ledger.db` — Tracks all transactions and debts within the group (format: `debtor->creditor=amount`).



---

## 📖 Usage Guide

When you launch the program, you will be presented with the main menu:

1. **Register**: Create a new account. You must do this before logging in.
2. **Login**: Enter your credentials to access your personal bills and groups.
3. **Add Personal Bill**: Enter the bill name, amount, and due date. *(Format must strictly be YYYY-MM-DD)*.
4. **View Personal Bills**: Lists all your pending bills.
5. **Mark Bill as PAID**: Select a bill by its number to clear it from your list.
6. **Create Group**: Name a group and add existing registered usernames to it.
7. **Add Group Expense**: Select a group, declare who paid the total, and choose whether to split it equally or manually.
8. **View Group Balances**: Check your debts and credits for a specific group.
9. **Logout**: End your current session.
10. **Exit**: Safely terminate the application and background threads.

---

## ⚠️ Notes & Limitations

* **Security**: Passwords and financial data are stored in plain text. This is a toy application and should not be used for sensitive real-world financial data.
* **Date Formatting**: The date parser expects exactly `YYYY-MM-DD`. Entering invalid formats may cause undefined behavior in the reminder thread.
* **Thread Safety**: File writes for personal bills are protected by mutexes, but concurrent modifications to the same group ledger across multiple instances are not strictly locked.
