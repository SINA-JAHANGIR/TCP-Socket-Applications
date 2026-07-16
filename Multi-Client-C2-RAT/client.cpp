#include <iostream>
using namespace std;
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

#define HOST "127.0.1.1" // Server's IP address 
#define PORT 65432        // Server's port
#define FORMAT "UTF-8"   // Message format
#define BUFFERSIZE 1024

int main()
{
    // Creating a socket :
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == -1) 
    {
        cerr << "Socket creation error !" << endl;
        return 1;
    }


    // Setting up server address :
    struct sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    inet_pton(AF_INET, HOST, &server_address.sin_addr);


    // Connecting to the server :
    if (connect(client_socket, (struct sockaddr *)&server_address,
     sizeof(server_address)) == -1) 
     {
        cerr << "Connection error !" << endl;
        return 2;
    }

    char buffer[BUFFERSIZE] = {0};
    while (true)
    {        
        recv(client_socket, buffer, BUFFERSIZE, 0);    
        if ((string)buffer == "SERVER-CLOSE")
        {
            send(client_socket, "CLIENT-CLOSE", strlen("CLIENT-CLOSE"), 0);
            break;
        }
        else if ((string)buffer == "SERVER-SESSION")
        {
            send(client_socket, "CLIENT-SESSION", strlen("CLIENT-SESSION"), 0);
            while(true)
            {
                memset(buffer,0,sizeof(buffer));
                recv(client_socket, buffer, BUFFERSIZE, 0);

                if((string)buffer == "SERVER-END")
                {
                    send(client_socket, "CLIENT-END", strlen("CLIENT-END"), 0);
                    break;
                }
                else if((string)buffer == "SERVER-DOWNLOAD")
                {
                    send(client_socket, "CLIENT-DOWNLOAD", strlen("CLIENT-DOWNLOAD"), 0);
                    memset(buffer,0,sizeof(buffer));
                    recv(client_socket, buffer, BUFFERSIZE, 0);
                    FILE* file = fopen(buffer,"rb");
                    if (file == NULL) 
                    {
                        cerr << "Download error !" << endl;
                        send(client_socket, "EOF", strlen("EOF"), 0);
                        break;
                    }
                    while (fgets(buffer, sizeof(buffer), file) != nullptr) 
                    {
                        send(client_socket, buffer, BUFFERSIZE, 0);
                    }
                    send(client_socket, "EOF", strlen("EOF"), 0);
                    fclose(file);
                }
                else if((string)buffer == "SERVER-UPLOAD")
                {
                    send(client_socket, "CLIENT-UPLOAD", strlen("CLIENT-UPLOAD"), 0);
                    memset(buffer,0,sizeof(buffer));
                    recv(client_socket, buffer, BUFFERSIZE, 0);
                    FILE* file = fopen(buffer,"wb");
                    if (file == NULL) 
                    {
                        cerr << "Upload error !" << endl;
                        send(client_socket, "EOF", strlen("EOF"), 0);
                        break;
                    }
                    memset(buffer,0,sizeof(buffer));
                    send(client_socket, "13", strlen("13"), 0);
                    recv(client_socket, buffer, BUFFERSIZE, 0);
                        while (true) 
                        {
                            if((string)buffer == "EOF")
                            {
                                break;
                            }
                            fputs(buffer,file);
                            memset(buffer,0,sizeof(buffer));
                            recv(client_socket, buffer, BUFFERSIZE, 0);
                        }
                    fclose(file);
                }
                else
                {
                    FILE* fp = popen(buffer , "r");
                    if (fp == nullptr) {
                        cerr << "Command error !" << endl;
                        return 3;
                    }

                    while (fgets(buffer, sizeof(buffer), fp) != nullptr) 
                    {
                        send(client_socket, buffer, BUFFERSIZE, 0);
                    }
                    send(client_socket, "EOC", strlen("EOC"), 0);

                    pclose(fp);
                }
                
            }
        }
        
    }
    


    // Closing the socket
    close(client_socket);
    return 0;
}
