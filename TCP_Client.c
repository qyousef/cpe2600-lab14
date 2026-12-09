/**********************************************
*  Filename: TCP Client.c
*  Description: Basic TCP comms
*  Author: Bob Turney
*  Date: 3/7/2024
*  Note: gcc -o Client TCP_Client.c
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
// define some constants 
#define MAX 256
#define SERVER_HOST "localhost"
#define SERVER_IP "127.0.0.1"//"192.168.24.27" //"127.0.0.1" $hostname -I
#define BUFLEN 256
#define SERVER_PORT 1234

char line[BUFLEN];
struct sockaddr_in server_addr;
int sock, r;

int client_init();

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

int main (void)
{
  char line[MAX], ans[MAX], input[MAX], action[32];
  char account[128];
  double amount;
  if (client_init() != 0) return 1;

  char extra;
  while (1)
  {
    printf("Enter account number: ");
    if (!fgets(input, MAX, stdin)) { close(sock); return 0; }
    if (sscanf(input, "%127[0-9] %c", account, &extra) == 1) break;
    printf("Invalid account number\n");
  }

  while (1)
  {
    printf("Enter command (withdraw <amount>, deposit <amount>, balance, exit): ");
    if (!fgets(input, MAX, stdin)) break;
    amount = 0;
    int fields = sscanf(input, "%31s %lf %c", action, &amount, &extra);
    if (fields < 1) continue;
    memset(line, 0, MAX);
    if (strcmp(action, "exit") == 0 || strcmp(action, "balance") == 0)
    {
      if (sscanf(input, "%31s %c", action, &extra) != 1)
      {
        printf("Enter the command by itself\n");
        continue;
      }
      if (strcmp(action, "exit") == 0) strcpy(line, "exit");
      else snprintf(line, MAX, "%s balance 0", account);
    }
    else
    {
      if (fields != 2)
      {
        printf("Enter a command and amount, for example: withdraw 100\n");
        continue;
      }
      snprintf(line, MAX, "%s %s %.17g", account, action, amount);
    }
    if (!transfer(sock, line, 1) || !transfer(sock, ans, 0)) break;
    if (strcmp(line, "exit") == 0) break;
    ans[MAX - 1] = 0;
    printf("Server response: %s\n", ans);
  }
  close(sock); 
  return 0;
}

int client_init()
{
  printf("create stream socket\n");
  sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (sock < 0)
  {
    printf("socket call failed\n");
    return 1; 
  }
  printf("fill server address with host IP and Port number\n");
  server_addr.sin_family = AF_INET;
  inet_pton(AF_INET, SERVER_IP, &server_addr.sin_addr);
  server_addr.sin_port = htons(SERVER_PORT);
  printf("connect to server");
  r = connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
  if (r<0)
  {
    printf("connect failed\n");
    close(sock);
    return 1; 
  }
  
  printf("connected ok  ...\n");
  printf("client init done\n");
  return 0;
}
