#include <stdio.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// TFTP OpCodes
typedef enum
{
    RRQ = 1,  // Read Request
    WRQ = 2,  // Write Request
    DATA = 3, // Data Packet
    ACK = 4,  // Acknowledgment
    ERROR = 5 // Error Packet
} tftp_opcode;

// TFTP Packet Structure
struct packet
{
    uint16_t opcode; // Operation code (RRQ/WRQ/DATA/ACK/ERROR)
    union
    {
        struct
        {
            char filename[256];
            char mode[8]; // Typically "octet"
        } request;        // RRQ and WRQ
        struct
        {
            int pack_no;
            int n_flag;
            char buffer[512];
        } data_pack; // DATA
        struct
        {
            char ack[64];
            int packet_no;
        } ack_pack; // ACK
        struct
        {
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

int main()
{
    char file[25];
    int rb;
    char buffer[512];
    char op[2];
    int sfd, st;
    int fd, fd1;
    sfd = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in server, client;
    server.sin_family = AF_INET;
    server.sin_port = 7000;
    server.sin_addr.s_addr = INADDR_ANY;
    memset(&(server.sin_zero), '\0', 8);
    st = bind(sfd, (struct sockaddr *)&server, sizeof(struct sockaddr));
    if (st == -1)
    {
        perror("");
        return -1;
    }
    socklen_t len = sizeof(struct sockaddr_in);

    recvfrom(sfd, op, 2, 0, (struct sockaddr *)&client, &len);
    recvfrom(sfd, file, 25, 0, (struct sockaddr *)&client, &len);
    printf("Operation: %s\nFilename: %s\n", op, file);

    fd1 = open("draft.txt", O_CREAT | O_WRONLY | O_TRUNC, 0666);
    if (fd1 == -1)
    {
        perror("open");
        return -1;
    }

    sendto(sfd, "success", 20, 0, (struct sockaddr *)&client, sizeof(client));
    struct packet P;

    // struct packet ack_pkt;

    // int packet_count = 0;
    // while (1)
    // {
    //     memset(&P, 0, sizeof(P)); // Clear whole packet first

    //     int recv_len = recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, &len);
    //     if (recv_len <= 0)
    //     {
    //         perror("recvfrom");
    //         continue;
    //     }

    //     printf("Received packet: opcode=%d, pack_no=%d, n_flag=%d\n",
    //            P.opcode, P.body.data_pack.pack_no, P.body.data_pack.n_flag);

    //     if (P.opcode == DATA)
    //     {
    //         int expected_no = packet_count + 1;
    //         int bytes_to_write = P.body.data_pack.n_flag ? P.body.data_pack.n_flag : 512;

    //         if (P.body.data_pack.pack_no != expected_no)
    //         {
    //             printf("Packet out of order. Expected %d but got %d\n", expected_no, P.body.data_pack.pack_no);

    //             // Send Failure ACK
    //             ack_pkt.opcode = ACK;
    //             ack_pkt.body.ack_pack.packet_no = P.body.data_pack.pack_no;
    //             strcpy(ack_pkt.body.ack_pack.ack, "Failure");
    //             sendto(sfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&client, sizeof(client));
    //             // P.opcode = ACK;
    //             // strcpy(P.body.ack_pack.ack, "Failure");
    //             // P.body.ack_pack.packet_no = P.body.data_pack.pack_no;

    //             // sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, sizeof(client));
    //             continue;
    //         }

    //         // Correct packet
    //         write(fd1, P.body.data_pack.buffer, bytes_to_write);
    //         packet_count++;

    //         printf("Writing %d bytes from packet %d\n", bytes_to_write, P.body.data_pack.pack_no);

    //         ack_pkt.opcode = ACK;
    //         ack_pkt.body.ack_pack.packet_no = P.body.data_pack.pack_no;
    //         strcpy(ack_pkt.body.ack_pack.ack, "Success");
    //         sendto(sfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&client, sizeof(client));

    //         // P.opcode = ACK;
    //         // strcpy(P.body.ack_pack.ack, "Success");
    //         // P.body.ack_pack.packet_no = P.body.data_pack.pack_no;

    //         // sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, sizeof(client));

    //         if (bytes_to_write < 512)
    //         {
    //             printf("Last packet received. Ending transfer.\n");
    //             break;
    //         }
    //     }
    // }

    // close(fd1);

    recvfrom(sfd, op, 2, 0, (struct sockaddr *)&client, &len);
    recvfrom(sfd, file, 25, 0, (struct sockaddr *)&client, &len);
    printf("Received operation : %s\n", op);
    printf("Received filename : %s\n", file);
    // fd = open(file, O_CREAT | O_WRONLY | O_TRUNC, 0666);
    // if(fd == -1)
    // {
    //     perror("file");
    // }

    fd1 = open("draft.txt", O_CREAT | O_WRONLY | O_TRUNC, 0666);
    if (fd1 == -1)
    {
        perror("draft.txt");
    }

    // close(fd);
    sendto(sfd, "success", 20, 0, (struct sockaddr *)&client, sizeof(struct sockaddr_in));
    // struct packet P;
    int packet_count = 0;
    int b; // bytes_received to write
    if (strcmp(op, "2") == 0)
    {
        while (1)
        {
            memset(P.body.data_pack.buffer, 0, 512);
            printf("\nreceiving packet\n");
            recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, &len);
            // sleep(10);
            printf("\npacket received\n");
            if (P.opcode == DATA)
            {
                // packet_count++;
                if (P.body.data_pack.n_flag)
                {
                    b = P.body.data_pack.n_flag;

                }
                else
                {
                    b = 512;
                }
                // P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                if (packet_count + 1 != P.body.data_pack.pack_no)
                {
                    printf("\npacket get corrupted!\n");
                    strcpy(P.body.ack_pack.ack, "Failure");
                    P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                    P.opcode = ACK;
                    printf("Failure Ack sent!");
                    sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, sizeof(struct sockaddr_in));
                    continue;
                }
                // else
                // {
                    printf("\n packet is not corrupted and writing the data to a file\n");
                    packet_count++;
                    write(fd1, P.body.data_pack.buffer, b);
                    // if (b < 512)
                    // {
                    //     break;
                    // }
                    strcpy(P.body.ack_pack.ack, "Success");
                    printf("\nData is successfly written to a file\n");
                    P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                    P.opcode = ACK;
                    printf("\nSuccess ACK sent!\n");
                    sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, sizeof(struct sockaddr_in));
                    if (b < 512)
                    {
                        break;
                    }
                }
            }
    }

    // while(1)
    // {
    //     memset(P.body.data_pack.buffer, 0, 512);
    //     rb = recvfrom(sfd, &P.body.data_pack, sizeof(P.body.data_pack), 0, (struct sockaddr *)&client, &len);
    //     if(P.body.data_pack.n_flag)
    //     {
    //         b = P.body.data_pack.n_flag;
    //     }
    //     else
    //     {
    //         b = 512;
    //     }
    //     P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
    //     if(strlen(P.body.data_pack.buffer) != b)
    //     {
    //         strcpy(P.body.ack_pack.ack,"Failure");
    //         sendto(sfd,&P.body.ack_pack, sizeof(P.body.ack_pack), 0, (struct sockaddr *)&client, sizeof(struct sockaddr_in));
    //         // continue;
    //     }
    //     else
    //     {
    //         write(fd1, P.body.data_pack.buffer, b);
    //         if(b < 512)
    //         {
    //             break;
    //         }
    //         strcpy(P.body.ack_pack.ack,"Success");
    //         sendto(sfd,&P.body.ack_pack, sizeof(P.body.ack_pack), 0, (struct sockaddr *)&client, sizeof(struct sockaddr_in));
    //     }
    // }

    // sleep(3);
    close(sfd);
    return 0;
}