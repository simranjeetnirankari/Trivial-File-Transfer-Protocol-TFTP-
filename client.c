#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio_ext.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>


// TFTP OpCodes
typedef enum {
    RRQ = 1,  // Read Request
    WRQ = 2,  // Write Request
    DATA = 3, // Data Packet
    ACK = 4,  // Acknowledgment
    ERROR = 5 // Error Packet
} tftp_opcode;

// TFTP Packet Structure
struct packet{
    uint16_t opcode; // Operation code (RRQ/WRQ/DATA/ACK/ERROR)
    union {
        struct {
            char filename[256];
            char mode[8];  // Typically "octet"
        } request;  // RRQ and WRQ
        struct {
            int pack_no;
            int n_flag;
            char buffer[512];
        } data_pack; // DATA
        struct {
            char ack[64];
            int packet_no;
        } ack_pack; // ACK
        struct {
            uint16_t error_code;
            char error_msg[512];
        } error_pack; // ERROR
    } body;
};

// struct packet
// {
//     int opcode;
//     union
//     {
//         struct
//         {
//             char buffer[512];
//             int n_flag;
//             int pack_no;
//         }data_pack;
//         struct
//         {
//             char ack[64];
//             int packet_no;
//         }ack_pack;
//     }body;
// };

int validate_ip(char *ip)
{
    int count_ch = 0, i = 0, count_dot = 0;
    while (ip[i] != '\0')
    {
        if (ip[i] == '.')
        {
            if (!(count_ch <= 3 && count_ch > 0))
            {
                return -1;
            }
            count_ch = 0;
            count_dot++;
        }
        else
        {
            count_ch++;
        }
        i++;
    }
    if (count_dot != 3)
    {
        return -1;
    }
    return 0;
}

int main()
{
    int opt;
    char ip[20];
    char file[25];
    int fd;
    char arr[20];
    socklen_t len;
    do
    {
        printf("1. Connect\n");
        printf("2. Put\n");
        printf("3. Get\n");
        printf("4. Mode\n");
        printf("5. Exit\n");

        scanf("%d", &opt);

        switch (opt)
        {
            case 1:
                printf("Enter the IP Address : ");
                scanf("%s", ip);
                __fpurge(stdin);
                if (validate_ip(ip) == -1)
                {
                    printf("Error : Enter valid ip address\n");
                }
                int sfd;
                sfd = socket(AF_INET, SOCK_DGRAM, 0);
                struct sockaddr_in server, client;
                server.sin_family = AF_INET;
                server.sin_port = 7000;
                server.sin_addr.s_addr = inet_addr(ip);
                memset(&(server.sin_zero), '\0', 8);
                len = sizeof(struct sockaddr_in);
                break;
            case 2:
                printf("Enter filename : ");
                scanf("%s", file);
                fd = open(file, O_RDONLY);
                if (fd == -1)
                {
                    perror("file");
                    break;
                }
                
                sendto(sfd, "2", 2, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                sendto(sfd, file, 25, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));

                recvfrom(sfd, arr, 25, 0, (struct sockaddr *)&client, &len);
                // sleep(10);
                printf("data : %s\n", arr);
                if(strcmp(arr, "success") != 0)
                {
                    break;
                }
                // char buffer[512];
                struct packet P;
                P.body.data_pack.pack_no = 0;
                int bytes = 1;
                while(bytes >= 0)
                {
                    bytes = read(fd, P.body.data_pack.buffer, 512);
                    P.body.data_pack.pack_no++;
                    if(bytes < 512)
                    {
                        P.body.data_pack.n_flag = bytes;
                        printf("\nn_flag : sending bytes %d \n", P.body.data_pack.n_flag);
                    }

                    int count = 0;
                    printf("\nSending packet %d\n", P.body.data_pack.pack_no);
                    do
                    {
                        printf("\nProcessing packet..\n");
                        P.opcode = DATA;
                        sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                        //ack
                        recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, &len);
                        // sleep(10);
                        if(P.opcode == ACK)
                        {
                            if((strcmp(P.body.ack_pack.ack,"Failure") == 0))
                            {
                                count = 1;
                                printf("\nPacket get corrupted ! \nsending packet again..\n");
                            }
                        }
                        
                        
                    } while (count == 1);
                    printf("\nPacket is not corrupted!\n");
                    memset(P.body.data_pack.buffer, 0, 512);
                    printf("\nCleared buffer\n");
                }
                printf("\nSending the processed packet..\n");






















                // sendto(sfd, "2", 2, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                // sendto(sfd, file, 25, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));

                // recvfrom(sfd, arr, 25, 0, (struct sockaddr *)&client, &len);
                // printf("data : %s\n", arr);
                // if(strcmp(arr, "success") != 0)
                // {
                //     break;
                // }
                // // char buffer[512];
                // struct packet P;
                // P.body.data_pack.pack_no = 0;
                // int bytes = 1;
                // while(bytes > 0)
                // {
                //     bytes = read(fd, P.body.data_pack.buffer, 512);
                //     P.body.data_pack.pack_no++;
                //     if(bytes < 512)
                //     {
                //         P.body.data_pack.n_flag = bytes;
                //     }
                //     int count = 0;
                //     printf("\nsending packet\n");
                //     do
                //     {
                //         printf("\n1\n");
                //         sendto(sfd, &P.body.data_pack, sizeof(P.body.data_pack), 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                //         recvfrom(sfd, &P.body.ack_pack, sizeof(P.body.ack_pack), 0, (struct sockaddr *)&client, &len);
                //         if((strcmp(P.body.ack_pack.ack,"Failure") == 0) && (P.body.data_pack.pack_no == P.body.ack_pack.packet_no))
                //         {
                //             count = 1;
                //             printf("\npacket corrupted! \n sending packet again..\n");
                //         }
                        
                //     } while (count == 1);
                //     printf("\npacket is not corrupted\n");
                //     memset(P.body.data_pack.buffer, 0, 512);
                //     printf("\npacket is not sent yet..\n");
                // }
                // printf("\npacket sent sucessfully\n");
                sendto(sfd, "done", 5, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                break;
            // case 3:
                // printf("Enter filename : ");
                // scanf("%s", file);
                // fd = open(file, O_RDONLY);
                // if (fd == -1)
                // {
                //     perror("file");
                //     break;
                // }
                // close(fd);
                
                // sendto(sfd, "2", 2, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                // sendto(sfd, file, 25, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));

                // recvfrom(sfd, arr, 25, 0, (struct sockaddr *)&client, &len);
                // printf("data : %s\n", arr);

                // break;
            }
    } while (opt != 5);
    // char arr[20];
    // int sfd, nsfd;
    // sfd = socket(AF_INET, SOCK_DGRAM, 0);
    // struct sockaddr_in server, client;
    // server.sin_family = AF_INET;
    // server.sin_port = 7500;
    // server.sin_addr.s_addr = inet_addr("127.0.0.1");
    // memset(&(server.sin_zero), '\0', 8);
    // socklen_t len = sizeof(struct sockaddr_in);
    // sendto(sfd, "hello world", 20, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
    // recvfrom(sfd, arr, 20, 0, (struct sockaddr *)&client, &len);
    // printf("data : %s\n", arr);
    // close(sfd);
    // return 0;
}