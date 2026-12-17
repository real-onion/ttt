#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#include "../base/base.h"

#pragma comment (lib, "Ws2_32.lib")
#pragma comment (lib, "Mswsock.lib")
#pragma comment (lib, "AdvApi32.lib")

// static b32 RecieveFullGetRequest(array_view buffer, SOCKET sock)
// {
//     i32 bytes_received;
//     u32 total_received = 0;
//     do {
//         u32 scan_start = total_received - 1;
//         bytes_received = recv(sock, (char*)buffer.data + total_received, buffer.count - total_received, 0);
//         if (bytes_received > 0) {
//             builder.count += bytes_received;
//         } else if (bytes_received == 0) {
//             printf("\nConnection closed by server.\n");
//         } else {
//             printf("recv failed: %d\n", WSAGetLastError());
//         }
//     } while (bytes_received > 0 && buffer.count < total_received);
    
//     ASSERT(buffer.count <= total_received);
//     // TODO: return false if something goes wrong.
    
//     return true;
// }

static void SendString(SOCKET sock, string str)
{
    u32 total_bytes_sent = 0;
    while (total_bytes_sent < str.count)
    {
        i64 send_result = send(sock, (char*)str.data, str.count, 0);
        if (send_result == SOCKET_ERROR)
        {
            printf("Send failed: %d\n", WSAGetLastError());
            //closesocket(sock);
            //WSACleanup();
            //return 1;
            ASSERT(0);
        }
        total_bytes_sent += send_result;
    }
}

string ReadEntireFile(MemoryArena *arena, const char *filename)
{
    string result = {};

    FILE *file = fopen(filename, "rb");
    ASSERT(file);
    fseek(file, 0, SEEK_END);
    result.count = ftell(file);
    rewind(file);

    result.data = ArenaPushArray(arena, result.count, u8);
    u32 bytes_read = fread(result.data, 1, result.count, file);
    ASSERT(bytes_read == result.count);
    
    fclose(file);

    return result;
}

int main()
{
    u32 port = 6767;
    
    MemoryArena arena;
    u32 arena_size = MEGABYTES(100);
    InitializeArena(&arena, arena_size, malloc(arena_size));

    WORD wVersionRequested = 0x02'02;
    WSADATA wsaData;
    int err = WSAStartup(wVersionRequested, &wsaData);
    ASSERT(err == 0);
    ASSERT(wsaData.wVersion == 0x02'02);

    SOCKET listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    ASSERT(listen_socket != SOCKET_ERROR);

    sockaddr_in server_addr = {};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    u32 bind_result = bind(listen_socket, (sockaddr *)&server_addr, sizeof(server_addr));
    ASSERT(listen_socket != SOCKET_ERROR);

    u32 listen_result = listen(listen_socket, SOMAXCONN);
    ASSERT(listen_socket != SOCKET_ERROR);

    
    printf("The survur is running on http://localhost:%d\n", port);

    u8 buffer[KILOBYTES(16)];

    for (;;)
    {
        SOCKET client_socket = accept(listen_socket, 0, 0);
        if (client_socket == INVALID_SOCKET)
        {
            printf("Accept failed. Error Code: %d\n", WSAGetLastError());
            continue;
        }

        // TODO: we have to make sure we get full request but assume it is full for now
        int bytes_received = recv(client_socket, (char*)buffer, sizeof(buffer)-1, 0);
        if (bytes_received > 0)
        {
            TempMemory temp = BeginTempMemory(&arena);
            
            buffer[bytes_received] = 0;
            // Optional: Print the request header to console
            printf("==================got one==================\n");
            printf("%s\n", (char*)buffer);

            string request = String(bytes_received, buffer);
            string_node *word = SplitString(&arena, request);
            ASSERT(AreStringsEqual(word->str, STRING("GET")));
            word = word->next;

            string response = STRING( 
                "HTTP/1.1 200 OK\r\n"
                "Content-Type: text/html\r\n"
                "Connection: close\r\n"
                "\r\n"
                "<html><body><h1>I have no idea what you want from me! :)</h1></body></html>");
            
            if (AreStringsEqual(word->str, STRING("/")))
            {
                string main_page = ReadEntireFile(&arena, "../wasm/index.html");
                string prefix = STRING( 
                            "HTTP/1.1 200 OK\r\n"
                            "Content-Type: text/html\r\n"
                            "Connection: close\r\n"
                            "\r\n");
                string main_response = Concat(&arena, prefix, main_page);
                response = main_response;
            }
            else if (AreStringsEqual(word->str, STRING("/wasm_main_ttt.wasm")))
            {
                string wasm = ReadEntireFile(&arena, "../wasm/wasm_main_ttt.wasm");
                string prefix = STRING( 
                                "HTTP/1.1 200 OK\r\n"
                                "Content-Type: application/wasm\r\n"
                                "Connection: close\r\n"
                                "\r\n");
                string wasm_response = Concat(&arena, prefix, wasm);
                response = wasm_response;
            }
            else if (StartsWith(word->str, STRING("/assets/")))
            {
                string asset_path = Concat(&arena, STRING(".."), word->str);
                string prefix = STRING( 
                                "HTTP/1.1 200 OK\r\n"
                                "Content-Type: application/octet-stream\r\n"
                                "Connection: close\r\n"
                                "\r\n");
                string asset_contents = ReadEntireFile(&arena, StringToCString(&arena, asset_path));
                response = Concat(&arena, prefix, asset_contents);
            }

            SendString(client_socket, response);

            EndTempMemory(temp);
        }

        // Close the connection with this specific client
        closesocket(client_socket);
    }
}
