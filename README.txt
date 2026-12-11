PROJECT 9: DIGITAL WALLET & PAYMENT GATEWAY SIMULATOR
Language: C (C11)

FILES
- digital_wallet.c : Complete program source code.
- users.dat        : Created automatically; stores registered users and wallet balances.
- transactions.dat : Created automatically; stores transaction records.

FEATURES
1. Register a user account.
2. Login and logout.
3. Add money to a wallet (simulated deposit).
4. Withdraw money from a wallet.
5. Transfer money between registered users.
6. Display wallet balance.
7. View transaction history.
8. Generate a transaction report (received, sent/withdrawn, balance, count).
9. Display registered users and balances.
10. Validate amounts, credentials, recipients and available balance.
11. Persist users and transactions in local files.

COMPILE
GCC:
    gcc -std=c11 -Wall -Wextra -pedantic digital_wallet.c -o digital_wallet

RUN (Linux/macOS):
    ./digital_wallet

RUN (Windows MinGW):
    gcc -std=c11 -Wall -Wextra -pedantic digital_wallet.c -o digital_wallet.exe
    digital_wallet.exe

IMPORTANT
- Run the executable from the project folder so the .dat files remain together.
- Do not delete users.dat or transactions.dat if you want to retain saved data.
- Amounts are stored as integer paise to avoid floating-point money errors.
- Passwords are stored as a simple educational FNV-1a hash. This is NOT secure enough
  for real applications. The project is only a local academic simulation.
- The project does not connect to a bank, UPI, card network, or real payment gateway.

SUGGESTED TEST
1. Register user alice with password pass123.
2. Register user bob with password pass456.
3. Login as alice and add Rs. 1000.00.
4. Transfer Rs. 250.50 to bob's User ID.
5. Check alice's balance: Rs. 749.50.
6. Login as bob and check balance: Rs. 250.50.
7. Open transaction history and report for both users.
8. Exit and restart the program; balances and history should remain saved.
