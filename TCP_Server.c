/**********************************************
*  Filename: TCP Server.c
*  Description: Basic TCP comms
*  Author: Bob Turney
*  Date: 3/7/2024
*  Note: gcc -o Server TCP_Server.c -lm
*        ./Client
*        ./Server
***********************************************/  
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/ip.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h> 
#include <time.h> 
#include <math.h> 

// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "192.168.193.167" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234


struct account
{
  char account_number[128];
  double balance; 
};



char line[BUFLEN];
struct sockaddr_in server_addr, client_addr;
int mysock, csock, r, len, n;

int server_init();

int transfer(int fd, char *buffer, int sending)
{
  int total = 0;
  while (total < MAX)
  {
    int count = sending ? write(fd, buffer + total, MAX - total)
                        : read(fd, buffer + total, MAX - total);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) return 0;
    total += count;
  }
  return 1;
}

void log_transaction(FILE *log, const char *account, const char *action,
                     double amount, double balance, const char *status)
{
  time_t now = time(NULL);
  char timestamp[32];
  strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));
  fprintf(log, "%s | %s | %s | %.2f | %.2f | %s\n",
          timestamp, account, action, amount, balance, status);
  fflush(log);
}

int main (void)
{
  char line[MAX], ans[MAX], action[32];
  char account[128];
  size_t i;
  double amount;
  struct account *accounts = NULL;
  size_t count = 0;
  if (server_init() != 0) return 1;
  FILE *log = fopen("transactions.log", "a");
  if (!log) { printf("Cannot open log\n"); close(mysock); return 1; }
  while (1)
  {
    printf("server: accepting new connection ...\n");
    socklen_t address_len = sizeof(client_addr);
    csock = accept(mysock, (struct sockaddr *)&client_addr, &address_len);
    if (csock < 0) continue;
    printf("Client: IP= %s port=%d\n", inet_ntoa(client_addr.sin_addr),
           ntohs(client_addr.sin_port));

    while (transfer(csock, line, 0))
    {
      line[MAX - 1] = 0;
      memset(ans, 0, MAX);
      printf("server read %s\n", line);

      if (strcmp(line, "exit") == 0)
      {
        strcpy(ans, "Goodbye!");
        transfer(csock, ans, 1);
        close(csock);
        close(mysock);
        free(accounts);
        fclose(log);
        return 0;
      }

      if (sscanf(line, "%127[0-9] %31s %lf", account, action, &amount) != 3)
        strcpy(ans, "Rejected: invalid request");
      else
      {
        for (i = 0; i < count; i++)
          if (strcmp(accounts[i].account_number, account) == 0) break;

        if (i == count)
        {
          struct account *updated = realloc(accounts, (count + 1) * sizeof(*accounts));
          if (updated)
          {
            accounts = updated;
            strcpy(accounts[i].account_number, account);
            accounts[i].balance = 1000.00;
            count++;
          }
        }

        if (i == count)
          strcpy(ans, "Rejected: unable to create account");
        else
        {
          const char *status = "Accepted";
          if (strcmp(action, "balance") == 0)
            amount = 0;
          else if (strcmp(action, "deposit") == 0 ||
                   strcmp(action, "withdrawal") == 0 || strcmp(action, "withdraw") == 0)
          {
            if (!isfinite(amount) || amount <= 0 || amount > 1e12 ||
                round(amount * 100) / 100 != amount)
              status = "Rejected: invalid amount";
            else if (strcmp(action, "deposit") == 0)
              accounts[i].balance = round((accounts[i].balance + amount) * 100) / 100;
            else if (amount > accounts[i].balance)
              status = "Rejected: insufficient funds";
            else
              accounts[i].balance = round((accounts[i].balance - amount) * 100) / 100;
          }
          else
            status = "Rejected: invalid action";

          if (strcmp(status, "Accepted") == 0 && strcmp(action, "balance") == 0)
            snprintf(ans, MAX, "Current balance: $%.2f", accounts[i].balance);
          else if (strcmp(status, "Accepted") == 0)
            snprintf(ans, MAX, "%s of $%.2f successful. New balance: $%.2f",
                     strcmp(action, "deposit") == 0 ? "Deposit" : "Withdrawal",
                     amount, accounts[i].balance);
          else
            snprintf(ans, MAX, "%s | Balance: $%.2f", status, accounts[i].balance);
          log_transaction(log, account, action, amount, accounts[i].balance, status);
        }
      }

      if (!transfer(csock, ans, 1)) break;
      printf("server wrote %s\n", ans);
    }
    close(csock);
    printf("Connection lost\n");
  }
}

int server_init()
{
  printf("create stream socket\n");
  mysock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (mysock < 0)
  {
    printf("socket call failed\n");
    return 1; 
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("bind the socket");
  r = bind(mysock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("bind failed\n");
    close(mysock);
    return 1; 
  }
  printf("server is listening  ...\n");
  if (listen(mysock, 5) < 0) { close(mysock); return 1; } 
  printf("server init done\n");
  return 0; 
}
