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
    int fd, sfd;
    char arr[20];
    socklen_t len;
    struct packet P;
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

                recvfrom(sfd, arr, 25, 0, (struct sockaddr *)&server, &len);
                printf("data : %s\n", arr);
                if(strcmp(arr, "success") != 0)
                {
                    break;
                }
                // struct packet P;

                P.body.data_pack.n_flag = 512;
                int packet_no = 0;
                int bytes = 1;
                while(bytes > 0)
                {
                    bytes = read(fd, P.body.data_pack.buffer, 512);

                    if(bytes == 0)
                    {
                        break;
                    }
                    packet_no++;
                    P.body.data_pack.pack_no = packet_no;
                    printf("\nbytes = %d\n", bytes);
                    
                    if(!(bytes > 512))
                    {
                        P.body.data_pack.n_flag = bytes;
                        printf("\nn_flag : sending bytes %d\n", P.body.data_pack.n_flag);

                    }
                    printf("\nn_flag : sending bytes %d\n", P.body.data_pack.n_flag);

                    int count = 0;
                    printf("\nSending packet %d\n", P.body.data_pack.pack_no);
                    do
                    {
                        printf("\nProcessing packet..\n");
                        P.opcode = DATA;
                        sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                        //ack
                        recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, &len);
                        if(P.opcode == ACK)
                        {
                            if((strcmp(P.body.ack_pack.ack,"Failure") == 0))
                            {
                                count = 1;
                                printf("\nPacket get corrupted ! \nsending packet again..\n");
                            }
                        }
                        
                        
                    } while (count == 1);
                    printf("\nPacket is sent without corruption!\n");
                    memset(P.body.data_pack.buffer, 0, 512);
                    printf("\nCleared buffer\n");
                }
                printf("\nDONE\n");
                break;
            case 3:
            printf("Enter filename : ");
            scanf("%s", file);
            sendto(sfd, "3", 2, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
            sendto(sfd, file, 25, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
            recvfrom(sfd, arr, 25, 0, (struct sockaddr *)&server, &len);
            printf("data : %s\n", arr);
            if(strcmp(arr, "success") != 0)
            {
                break;
            }
            // fd = open(file, O_CREAT | O_WRONLY | O_TRUNC, 0666);
            // if (fd == -1)
            // {
            //     perror("file");
            //     sendto(sfd, "failure", 20, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
            //     break;
            // }
            fd = open("draft1.txt", O_CREAT | O_WRONLY | O_TRUNC, 0666);
            if (fd == -1)
            {
                perror("draft1.txt");
                sendto(sfd, "failure", 20, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                continue;
            }
            sendto(sfd, "success", 20, 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
            int packet_count = 0;
            int b;
            while (1)
            {
                memset(&P, 0, sizeof(P)); // Clear whole packet first
                printf("\nreceiving packet\n");
                int recv_len = recvfrom(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, &len);
                if (recv_len <= 0)
                {
                    perror("recvfrom");
                    continue;
                }
                packet_count++;
                printf("\npacket received\n");
                printf("Received packet: opcode=%d,\npack_no=%d,\nn_flag=%d\n", P.opcode, P.body.data_pack.pack_no, P.body.data_pack.n_flag);
                if (P.opcode == DATA)
                {
                    int expected_no = packet_count;
                    b = P.body.data_pack.n_flag ? P.body.data_pack.n_flag : 512;
                    printf("\npacket_count = %d\n", packet_count);
                    sleep(10);
                    // P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                    if (P.body.data_pack.pack_no != expected_no)
                    {
                        printf("Packet out of order. Expected %d but got %d\n", expected_no, P.body.data_pack.pack_no);
                        sleep(10);
                        strcpy(P.body.ack_pack.ack, "Failure");
                        P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                        P.opcode = ACK;
                        printf("Failure Ack sent!");
                        P.body.data_pack.pack_no = packet_count;
                        sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                        continue;
                    }
                    printf("\n packet is not corrupted and writing the data to a file\n");
                    // packet_count++;
                    write(fd, P.body.data_pack.buffer, b);
                    strcpy(P.body.ack_pack.ack, "Success");
                    printf("\nData is successfly written to a file\n");
                    P.body.ack_pack.packet_no = P.body.data_pack.pack_no;
                    P.opcode = ACK;
                    printf("\nSuccess ACK sent!\n");
                    printf("\npacket count %d \n", packet_count);
                    P.body.data_pack.pack_no = packet_count;
                    sendto(sfd, &P, sizeof(P), 0, (struct sockaddr *)&server, sizeof(struct sockaddr_in));
                    if (b < 512)
                    {
                        printf("Last packet received. Ending transfer.\n");
                        break;
                    }
                }
            }
            break;
            }
    } while (opt != 5);

    close(sfd);
    return 0;
}