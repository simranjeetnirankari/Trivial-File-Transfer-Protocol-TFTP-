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
#include <stdint.h>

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
    uint16_t opcode;
    union
    {
        struct
        {
            char filename[256];
            char mode[8]; // Typically "octet"
        } request;
        struct
        {
            int pack_no;
            int n_flag;
            char buffer[512];
        } data_pack;
        struct
        {
            char ack[64];
            int packet_no;
        } ack_pack;
        struct
        {
            uint16_t error_code;
            char error_msg[512];
        } error_pack;
    } body;
};

int main()
{
    char file[25];
    char op[2];
    int sfd, st;
    int fd1;
    struct sockaddr_in server, client;
    socklen_t len = sizeof(struct sockaddr_in);

    // Create socket
    sfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sfd < 0)
    {
        perror("socket");
        return -1;
    }

    // Bind
    server.sin_family = AF_INET;
    server.sin_port = htons(7800);
    server.sin_addr.s_addr = INADDR_ANY;
    memset(&(server.sin_zero), '\0', 8);

    st = bind(sfd, (struct sockaddr *)&server, sizeof(server));
    if (st == -1)
    {
        perror("bind");
        return -1;
    }

    // Receive operation code
    recvfrom(sfd, op, sizeof(op), 0, (struct sockaddr *)&client, &len);
    recvfrom(sfd, file, sizeof(file), 0, (struct sockaddr *)&client, &len);

    printf("Operation: %s\n", op);
    printf("Filename: %s\n", file);

    // Open file to write incoming data
    fd1 = open("draft.txt", O_CREAT | O_WRONLY | O_TRUNC, 0666);
    if (fd1 == -1)
    {
        perror("draft.txt");
        return -1;
    }

    // Send response to client
    sendto(sfd, "success", 20, 0, (struct sockaddr *)&client, len);

    struct packet P;
    int packet_count = 0;
    int b; // bytes to write

    if (strcmp(op, "2") == 0) // WRQ (Put)
    {
        while (1)
        {
            memset(&P, 0, sizeof(P));
            int recv_bytes = recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&client, &len);
            if (recv_bytes < 0)
            {
                perror("recvfrom");
                break;
            }

            if (P.opcode == DATA)
            {
                printf("Received packet: opcode=%d, pack_no=%d, n_flag=%d\n",
                       P.opcode, P.body.data_pack.pack_no, P.body.data_pack.n_flag);

                if (P.body.data_pack.n_flag)
                    b = P.body.data_pack.n_flag;
                else
                    b = 512;

                if (packet_count + 1 != P.body.data_pack.pack_no)
                {
                    printf("Packet out of order. Expected %d but got %d \n", packet_count + 1, P.body.data_pack.pack_no);
                    
                    struct packet ack_pkt;
                    memset(&ack_pkt, 0, sizeof(ack_pkt));
                    ack_pkt.opcode = ACK;
                    ack_pkt.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                    strcpy(ack_pkt.body.ack_pack.ack, "Failure");

                    sendto(sfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&client, len);
                    continue;
                }

                packet_count++;
                printf("Writing %d bytes from packet %d\n", b, P.body.data_pack.pack_no);
                write(fd1, P.body.data_pack.buffer, b);

                struct packet ack_pkt;
                memset(&ack_pkt, 0, sizeof(ack_pkt));
                ack_pkt.opcode = ACK;
                ack_pkt.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                strcpy(ack_pkt.body.ack_pack.ack, "Success");

                sendto(sfd, &ack_pkt, sizeof(ack_pkt), 0, (struct sockaddr *)&client, len);

                if (b < 512)
                {
                    printf("Final packet received. Closing file.\n");
                    break;
                }
            }
        }
    }

    close(fd1);
    close(sfd);
    return 0;
}
