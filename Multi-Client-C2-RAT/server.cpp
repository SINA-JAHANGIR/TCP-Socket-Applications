#include <iostream>
using namespace std;
#include <arpa/inet.h>
#include <vector>
#include <thread>
#include <unistd.h>
#include <sstream>
#include <cstring>

#define PORT 65432      // Server's port
#define FORMAT "UTF-8" // Message format
#define BUFFERSIZE 1024
void help();
void accept_client(int server_socket,vector<pair<int,sockaddr_in>>* client)
{
    // Accepting client connections :
    while (true) {
        sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        int client_socket = accept(server_socket,
         (struct sockaddr *)&client_address, &client_len);
        if (client_socket == -1) {
            cerr << "Acceptance error !" << endl;
            continue;
        }
        client->push_back(make_pair(client_socket,client_address));
        cout << endl << "[NEW CONNECTION] Client connected." << endl;
    }
}


int main()
{
    // Creating server socket :
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        cerr << "Socket creation error !" << endl;
        return 1;
    }


    // Setting up server address :
    sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = INADDR_ANY;
    server_address.sin_port = htons(PORT);


    // Binding socket to address :
    if (bind(server_socket, (struct sockaddr *)&server_address,
     sizeof(server_address)) == -1) {
        cerr << "Binding error !" << endl;
        return 2;
    }


    // Listening for connections :
    if (listen(server_socket, 5) == -1) {
        cerr << "Listening error !" << endl;
        return 3;
    }


    // Server started :
    cout << "[STARTING] Server is starting..." << endl;
    cout << "[LISTENING] Server is listening on port " << PORT << endl;

    vector<pair<int,sockaddr_in>> client;
    // Handling client connection in a separate thread :
    thread(accept_client,server_socket,&client).detach();
    
    help();

    string input , command = " ";
    char buffer[BUFFERSIZE] = {0};
    while (command != "exit")
    {
        cout << endl << "#TMCC: ";
        getline(cin, input);
        stringstream sinput(input);
        sinput >> command;
        if (command == "targets")
        {
            for (int i = 0; i< client.size(); i++)
            {
                char ipStr[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(client[i].second.sin_addr), ipStr, INET_ADDRSTRLEN);
                cout << endl << "target "<< i << " => "<< "[ "  << client[i].first << " : " << ipStr
                << " : " << ntohs(client[i].second.sin_port) << " ]" << endl;
            }
        }
        else if (command == "target")
        {
            int par;
            sinput >> par;
            send(client[par].first, "SERVER-SESSION", strlen("SERVER-SESSION"), 0);
            recv(client[par].first, buffer, BUFFERSIZE, 0);
            if ((string)buffer == "CLIENT-SESSION") 
            {
                char ipStr[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(client[par].second.sin_addr), ipStr, INET_ADDRSTRLEN);
                string input2 , command2;
                while(true)
                {
                    cout << endl << "#" << ipStr << ":" << ntohs(client[par].second.sin_port) << "@"<< client[par].first << "$ ";
                    getline(cin, input2);
                    stringstream sinput2(input2);
                    sinput2 >> command2;
                    if(command2 == "END")
                    {
                        send(client[par].first, "SERVER-END" , strlen("SERVER-END") , 0);
                        memset(buffer,0,sizeof(buffer));
                        recv(client[par].first, buffer, BUFFERSIZE, 0);
                        if ((string)buffer == "CLIENT-END")
                        {  
                            break;
                        }
                        else
                        {
                            cerr << "End error !";
                        }

                    }
                    else if(command2 == "DOWNLOAD")
                    {
                        send(client[par].first, "SERVER-DOWNLOAD" , strlen("SERVER-DOWNLOAD") , 0);
                        memset(buffer,0,sizeof(buffer));
                        recv(client[par].first, buffer, BUFFERSIZE, 0);
                        
                        if((string)buffer == "CLIENT-DOWNLOAD")
                        {
                            string filename, destination , temp;
                            sinput2 >> temp;
                            sinput2 >> destination;
                            size_t found = temp.find_last_of("/");
                            if (found != string::npos) 
                            {
                                filename = temp.substr(found + 1);
                            }
                            else 
                            {
                                filename = temp;
                            }

                            FILE* file;
                            if(destination == "")
                            {
                                file = fopen((filename).c_str(),"w");
                                if (file == NULL) {
                                    cerr << "Download error ![1]" << endl;
                                    break;
                                }
                            }
                            else
                            {
                                file = fopen((destination + filename).c_str(),"wb");
                                if (file == NULL) {
                                    cerr << "Download error ![2]" << endl;
                                    break;
                                }
                            }
                            send(client[par].first, temp.c_str() , temp.size() , 0);
                            memset(buffer,0,sizeof(buffer));

                            recv(client[par].first, buffer, BUFFERSIZE, 0);
                            while (true) 
                            {
                                if((string)buffer == "EOF")
                                {
                                    break;
                                }
                                fputs(buffer,file);
                                memset(buffer,0,sizeof(buffer));
                                recv(client[par].first, buffer, BUFFERSIZE, 0);
                            }
                            fclose(file);
                        }
                        else
                        {
                            cout << "Download error ![0]" << endl;
                        }
                        
                    }
                    else if(command2 == "UPLOAD")
                    {
                        send(client[par].first, "SERVER-UPLOAD" , strlen("SERVER-UPLOAD") , 0);
                        memset(buffer,0,sizeof(buffer));
                        recv(client[par].first, buffer, BUFFERSIZE, 0);
                        
                        if((string)buffer == "CLIENT-UPLOAD")
                        {
                            string address, filename, destination , temp;
                            sinput2 >> temp;
                            sinput2 >> destination;
                            size_t found = temp.find_last_of("/");
                            if (found != string::npos) 
                            {
                                address = temp.substr(0, found + 1); 
                                filename = temp.substr(found + 1);
                            }
                            else 
                            {
                                address = "";
                                filename = temp;
                            }

                            FILE* file;
                            if(address == "")
                            {
                                file = fopen((filename).c_str(),"rb");
                                if (file == NULL) {
                                    cerr << "Upload error ![1]" << endl;
                                    break;
                                }
                            }
                            else
                            {
                                file = fopen((address + filename).c_str(),"rb");
                                if (file == NULL) {
                                    cerr << "Upload error ![2]" << endl;
                                    break;
                                }
                            }

                            temp = destination + filename;

                            send(client[par].first, temp.c_str() , temp.size() , 0);
                            memset(buffer,0,sizeof(buffer));
                            recv(client[par].first, buffer, BUFFERSIZE, 0);
                            while (fgets(buffer, sizeof(buffer), file) != nullptr) 
                            {
                                send(client[par].first, buffer, BUFFERSIZE ,0);
                            }
                            send(client[par].first, "EOF", strlen("EOF"), 0);
                            fclose(file);
                        }
                        else
                        {
                            cout << "Upload error ![0]" << endl;
                        }
                        
                    }
                    else
                    {
                        send(client[par].first, input2.c_str() , input2.size() , 0);
                        memset(buffer,0,sizeof(buffer));
                        recv(client[par].first, buffer, BUFFERSIZE, 0);

                        while (true) 
                        {
                            if((string)buffer == "EOC")
                            {
                                break;
                            }
                            cout << buffer;
                            memset(buffer,0,sizeof(buffer));
                            recv(client[par].first, buffer, BUFFERSIZE, 0);
                        }
                    }  
                }
            }
            else {
                cerr << "Session error !" << endl;
            }
        }
        else if (input == "send all")
        {
            int i = 0;
            cout << endl << "#All targets : ";
            string command3;
            getline(cin, command3);
            
            while(i < client.size())
            {
                memset(buffer,0,sizeof(buffer));
                send(client[i].first, "SERVER-SESSION", strlen("SERVER-SESSION"), 0);
                recv(client[i].first, buffer, BUFFERSIZE, 0);

                if ((string)buffer == "CLIENT-SESSION") 
                { 
                    if(command3 == "END")
                    {
                        send(client[i].first, "SERVER-END" , strlen("SERVER-END") , 0);
                        if ((string)buffer == "CLIENT-END")
                        {  
                            break;
                        }
                        else
                        {
                            cerr << "End error !";
                        }
                    }
                    else
                    {
                        send(client[i].first, command3.c_str() , command3.size() , 0);
                        memset(buffer,0,sizeof(buffer));
                        recv(client[i].first, buffer, BUFFERSIZE, 0);

                        if((string)buffer != "EOC")
                        {
                            cout << endl << "session " << i << " : " << endl;
                        }

                        while (true) 
                        {
                            if((string)buffer == "EOC")
                            {
                                break;
                            }
                            cout << buffer;
                            memset(buffer,0,sizeof(buffer));
                            recv(client[i].first, buffer, BUFFERSIZE, 0);
                        } 
                    }                    
                }
                else
                {
                    cout << "Session error !" << endl;
                }

                send(client[i].first, "SERVER-END" , strlen("SERVER-END") , 0);
                memset(buffer,0,sizeof(buffer));
                recv(client[i].first, buffer, BUFFERSIZE, 0);
                if ((string)buffer != "CLIENT-END")
                {
                    cerr << "End error !";
                }
                i++;
            }
        }
        else if (command == "kill")
        {
            int par , i = 0;
            sinput >> par;
            memset(buffer,0,sizeof(buffer));
            send(client[par].first, "SERVER-CLOSE", strlen("SERVER-CLOSE"), 0);
            recv(client[par].first, buffer, BUFFERSIZE, 0);
            if ((string)buffer == "CLIENT-CLOSE") 
            {
                vector<pair<int,sockaddr_in>>::iterator it;
                for (it = client.begin() ; it != client.end() ; it++)
                {
                    if (par == i)
                    {
                        client.erase(it);
                        break;
                    }
                    i++;
                }            
            }
            else
            {
                cerr << "Killing error !" << endl;
            }
        }
        else if (command == "help")
        {
            help();
        }
        else if (command != "exit")
        {
            cout << endl << "Invalid command !" << endl
            << "Write 'help' for help" << endl;
        }
    }

    while (client.size() > 0 )
    {
        memset(buffer,0,sizeof(buffer));
        send(client[0].first, "SERVER-CLOSE", strlen("SERVER-CLOSE"), 0);
        recv(client[0].first, buffer, BUFFERSIZE, 0);
        if ((string)buffer == "CLIENT-CLOSE") {
            client.erase(client.begin());
        }
    }

    // Closing server socket :
    close(server_socket);
    return 0;
}

void help()
{
    cout << endl << "Commands :" << endl
    << "    targets : To show the all targets" << endl
    << "    target < int > : To create a session with a target" << endl
    << "    send all : To send the message to all targets" << endl
    << "    kill < int > : To remove a target" << endl 
    << "    exit : Close every thing and exit" << endl;
}