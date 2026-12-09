# Lab 14 - Networking Banking Application

This TCP banking app accepts any numeric account number up to 127 digits. Each new account starts with $1000.00. The server tracks balances, rejects withdrawals that exceed the balance, and records transactions in `transactions.log`.

## Build and run

1. Run `make`.
2. Start `./Server` in one terminal.
3. Start `./Client` in a second terminal and enter an account number.

## Example commands

    withdraw 100
    deposit 200
    balance
    exit

The example ends with a balance of $1100.00. The `exit` command stops both programs. Balances reset when the server restarts.

Run `make clean` to remove the executables.