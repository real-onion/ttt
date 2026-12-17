#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

#define ASSERT(x) assert(x)

#include "../src/simple_types.h"
#include "../src/memory_arena.h"
#include "simple_string.h"
#include "simple_crypto.h"

// Need to link with Ws2_32.lib, Mswsock.lib, and Advapi32.lib
#pragma comment (lib, "Ws2_32.lib")
#pragma comment (lib, "Mswsock.lib")
#pragma comment (lib, "AdvApi32.lib")

#define DEFAULT_BUFLEN 512
#define DEFAULT_PORT "443"

#define PORT 443
#define HOSTNAME "google.com"
#define BUFFER_SIZE 4096


typedef struct sockaddr_in sockaddr_in;
typedef struct addrinfo addrinfo;

#pragma pack(push, 1)
typedef struct raw_tls_record_header
{
    u8 type;
    u16 protocol_version;
    u16 length_of_following_message;
} tls_record_header;


typedef struct u24
{
    u8 bytes[3];
} u24;

u32 U24BigEndianToU32(u24 value)
{
    u32 result = ((u32)value.bytes[0] << 16) | ((u32)value.bytes[1] << 8) | value.bytes[2];
    return result;
}

u32 U24ToU32(u24 value)
{
    u32 result = ((u32)value.bytes[2] << 16) | ((u32)value.bytes[1] << 8) | value.bytes[0];
    return result;
}

typedef struct raw_tls_handshake_header
{
    u8 type;
    u24 length_of_following_message;
} tls_handshake_header;
#pragma pack(pop)


typedef struct tls_extension_renegotiation_info
{
    u16 extension_value;
    u16 length_of_following_message;
    u8 length_of_renegotioation_data;
} tls_extension_renegotiation_info;

typedef struct server_hello
{
    tls_record_header record_header;
    tls_handshake_header handshake_header;
    u16 protocol_version;
    u8 random_bytes[32];
    u8 session_id_length;
    u16 selected_cipher_suite;
    u8 compression_method;
    u16 extensions_length;
} server_hello;

typedef struct server_certificate
{
    tls_record_header record_header;
    tls_handshake_header handshake_header;
    u24 certificates_length;
    u24 certificate_length;
    u8* certificate;
} server_certificate;

typedef struct tls_curve_info
{
    u8 value;
    u16 curve_id;
} tls_curve_info;

typedef struct tls_public_key
{
    u8 length;
    u8 *key_bytes;
} tls_public_key;

typedef struct tls_signature
{
    u16 reserved_for_rsa_signature;
    u16 length_of_signature;
    u8 *signature_bytes;
} tls_signature;

typedef struct server_key_exchange
{
    tls_record_header record_header;
    tls_handshake_header handshake_header;
    tls_curve_info curve_info;
    tls_public_key public_key;
    tls_signature signature;
} server_key_exchange;

typedef struct server_hello_done
{
    tls_record_header record_header;
    tls_handshake_header handshake_header;
} server_hello_done;

enum TlsRecordLayerType : u8
{
    TlsRecordHeaderType_ChangeCipherSpec = 20,
    TlsRecordHeaderType_Alert = 21,
    TlsRecordHeaderType_Handshake = 22,
    TlsRecordHeaderType_AppData = 23
};

enum TlsHandshakeType : u8
{
    TlsHandshakeType_HelloRequest_RESERVED = 0,
    TlsHandshakeType_ClientHello = 1,
    TlsHandshakeType_ServerHello = 2,
    TlsHandshakeType_NewSessionTicket = 4,
    TlsHandshakeType_EndOfEarlyData = 5,
    TlsHandshakeType_EncryptedExtensions = 8,
    TlsHandshakeType_Certificate = 11,
    TlsHandshakeType_CertificateRequest = 13,
    TlsHandshakeType_CertificateVerify = 15,
    TlsHandshakeType_ClientKeyExchange = 0x10,
    TlsHandshakeType_Finished = 20,
    TlsHandshakeType_KeyUpdate = 24,
    TlsHandshakeType_MessageHash = 254,
    // TODO: add missing types
};

enum TlsCypherSuiteType : u16
{
    TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256   = 0xCC'A8,
    TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256 = 0xCC'A9,
    TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256         = 0xC0'2F,
    TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384         = 0xC0'30,
    TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256       = 0xC0'2B,
    TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384       = 0xC0'2C,
    TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA            = 0xC0'13,
    TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA          = 0xC0'09,
    TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA            = 0xC0'14,
    TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA          = 0xC0'0A,
    TLS_RSA_WITH_AES_128_GCM_SHA256               = 0x00'9C,
    TLS_RSA_WITH_AES_256_GCM_SHA384               = 0x00'9D,
    TLS_RSA_WITH_AES_128_CBC_SHA                  = 0x00'2F,
    TLS_RSA_WITH_AES_256_CBC_SHA                  = 0x00'35,
    TLS_ECDHE_RSA_WITH_3DES_EDE_CBC_SHA           = 0xC0'12,
    TLS_RSA_WITH_3DES_EDE_CBC_SHA                 = 0x00'0A,
};

enum TlsSignatureAlgorithmType : u16
{
    SignatureType_RSA_PKCS1_SHA256       = 0x04'01,
    SignatureType_ECDSA_SECP256r1_SHA256 = 0x04'03,
    SignatureType_RSA_PKCS1_SHA384       = 0x05'01,
    SignatureType_ECDSA_SECP384r1_SHA384 = 0x05'03,
    SignatureType_RSA_PKCS1_SHA512       = 0x06'01,
    SignatureType_ECDSA_SECP521r1_SHA512 = 0x06'03,
    SignatureType_RSA_PKCS1_SHA1         = 0x02'01,
    SignatureType_ECDSA_SHA1             = 0x02'03,
};

enum TlsExtensionType : u16
{
    TlsExtensionType_ServerName                 = 0x00'00,
    TlsExtensionType_StatusRequest              = 0x00'05,
    TlsExtensionType_SupportedGrops             = 0x00'0A,
    TlsExtensionType_EcPointsFormat             = 0x00'0B,
    TlsExtensionType_SignatureAlgorithms        = 0x00'0D,
    TlsExtensionType_SignedCertificateTimestamp = 0x00'12,
    TlsExtensionType_RenegotiationInfo          = 0xFF'01,
};

struct TlsExtensionHeader
{
    TlsExtensionType type;
    u16 count;
};

struct ServerNameEntry
{
    // NOTE: type field is pretty much always 0, which stands for DNS host_name.
    // Why does it even exist, I do not know
    u8 type;
    u16 count;
    char *server_name;
};


static void ParseTlsMessage(u8 *buffer, u32 buffer_length)
{
    u32 remaining_buffer_length = buffer_length;
    uptr marker = (uptr)buffer;
    
    ASSERT(sizeof(tls_record_header) <= remaining_buffer_length);
    tls_record_header *record_header = (tls_record_header *)marker;
    remaining_buffer_length -= sizeof(*record_header);
    marker += sizeof(*record_header);
    ASSERT(record_header->length_of_following_message == remaining_buffer_length);
    
    printf("TlsRecordLayerType: %d\n", record_header->type);
    
    ASSERT(sizeof(tls_handshake_header) <= remaining_buffer_length);
    tls_handshake_header *handshake_header = (tls_handshake_header *)marker;
    remaining_buffer_length -= sizeof(*handshake_header);
    marker += sizeof(*handshake_header);
    ASSERT(U24ToU32(handshake_header->length_of_following_message) == remaining_buffer_length);
    
    printf("TlsHandshakeType: %d\n", handshake_header->type);
}

#define AppendObject(builder, object) Append(builder, sizeof(object), (u8*)&(object))
#define AppendObjectReversed(builder, object) AppendReverseEndian(builder, sizeof(object), (u8*)&(object))

b32 IsMemoryEqual(u8 *memory_a, u8 *memory_b, u32 size)
{
    b32 result = true;
    for (u32 i = 0; i < size; i++)
    {
        if (memory_a[i] != memory_b[i])
        {
            result = false;
            break;
        }
    }
    return result;
}

u24 U16ToU24(u16 value)
{
    u24 result = {};
    u16 *p = (u16*)&result;
    *p = value;
    return result;
}

inline void ReverseEndianness(u32 count, u8 *dest, u8 *src)
{
    for (u32 index = 0; index < count; index++)
    {
        dest[index] = src[count-1-index];
    }
}

inline u8 ReverseEndianness(u8 input)
{
    u8 result = input;
    return result;
}

inline u16 ReverseEndianness(u16 input)
{
    u16 result;
    ReverseEndianness(sizeof(result), (u8*)&result, (u8*)&input);
    return result;
}

inline u24 ReverseEndianness(u24 input)
{
    u24 result;
    ReverseEndianness(sizeof(result), (u8*)&result, (u8*)&input);
    return result;
}

inline void ReverseEndiannessInPlace(u16 *data)
{
    u16 d = *data;
    *data = (u16)((d >> 8) | (d << 16));
}

inline void ReverseEndiannessInPlace(u24 *data)
{
    u8 tmp = data->bytes[0];
    data->bytes[0] = data->bytes[2];
    data->bytes[2] = data->bytes[0];
}

inline void ReverseEndiannessInPlace(u32 *data)
{
    u32 value = *data;
    *data =
        ((value >> 24) & 0x00'00'00'FF) |
        ((value >>  8) & 0x00'00'FF'00) |
        ((value >>  8) & 0x00'FF'00'00) |
        ((value << 24) & 0xFF'00'00'00);
}

#define ARRAY_LENGTH(a) (sizeof(a) / sizeof(a[0]))

#define ASSIGN_VAR_AND_MOVE_PTR(type, varname, ptr) type varname = *(type*)(ptr); ptr += sizeof(type)

#define ASSIGN_VAR_AND_MOVE_PTR_RE(type, varname, parser) type varname = ReverseEndianness(*(type*)(parser->at)); parser->at += sizeof(type); parser->remaining_size -= sizeof(type)

#define ASSERT_AND_MOVE_PTR_RE(type, value, parser) ASSERT(ReverseEndianness(*(type*)(parser->at)) == value); parser->at += sizeof(type); parser->remaining_size -= sizeof(type)

// NOTE: 0 = least significant byte
static u8 U64ExtractByte(u64 num, u32 byte)
{
    u8 result = (u8)(num >> (byte * 8)); // truncate
    return result;
}

static string ReverseString(MemoryArena *arena, string str)
{
    string result;
    result.data = ArenaPushArray(arena, str.count, u8);
    result.count = str.count;
    for (u32 i = 0; i < str.count; i++)
    {
        result.data[str.count-1-i] = str.data[i];
    }
    return result;
}
static string U64AsStringBigEndian(MemoryArena *arena, u64 num)
{
    string result = ReverseString(arena, String(sizeof(num), (u8*)&num));
    return result;
}
static string U16AsStringBigEndian(MemoryArena *arena, u16 num)
{
    string result = ReverseString(arena, String(sizeof(num), (u8*)&num));
    return result;
}

struct parser_state
{
    u8 *at;
    u32 remaining_size;
};

static void SkipBytes(parser_state *parser, u32 count)
{
    ASSERT(parser->remaining_size >= count);
    parser->at += count;
    parser->remaining_size -= count;
}

static string DecryptMessage(MemoryArena *arena, string write_key, /*string write_mac_key,*/ string message)
{
    parser_state state = {.at = message.data, .remaining_size = message.count};
    parser_state *parser = &state;
    ASSERT_AND_MOVE_PTR_RE(u8, 0x17, parser);
    ASSERT_AND_MOVE_PTR_RE(u16, 0x0303, parser);
    SkipBytes(parser, 2); //
    string iv = String(16, parser->at);
    SkipBytes(parser, 16);

    string encrypted = String(parser->remaining_size, parser->at);
    string decrypted = InvAes128Cbc(arena, iv, write_key, encrypted);

    // TODO: check mac correctness
    
    string result = String(decrypted.count - 20, decrypted.data);
    
    return result;
}


static string BuildEncryptedMessage(MemoryArena *arena, string iv, string client_write_key, string client_write_mac_key, string message, u64 sequence_number)
{
    string_list list = {};

    // produce encrypted data
    string seq = U64AsStringBigEndian(arena, sequence_number);
    string header = TextBytesToMemory(arena, STRING("17 03 03"));
    string message_length = U16AsStringBigEndian(arena, (u16)message.count);
    
    StringListAppend(arena, &list, seq);
    StringListAppend(arena, &list, header);
    StringListAppend(arena, &list, message_length);
    StringListAppend(arena, &list, message);
    
    string mac_data = HmacSha1(arena, client_write_mac_key, ListCompleteString(&list, arena));

    StringListAppend(arena, &list, message);
    StringListAppend(arena, &list, mac_data);
    string decrypted = ListCompleteString(&list, arena);
    string encrypted = Aes128Cbc(arena, iv, client_write_key, decrypted);
    
    // now we can produce the whole message: header -> iv -> encrypted data
    string record_length = U16AsStringBigEndian(arena, (u16)(encrypted.count+iv.count));
    
    StringListAppend(arena, &list, header);
    StringListAppend(arena, &list, record_length);
    StringListAppend(arena, &list, iv);
    StringListAppend(arena, &list, encrypted);
    
    string_view result = ListCompleteString(&list, arena);
    return result;
}

static string_view BuildClientHandshakeFinished(MemoryArena *arena, string iv, string all_messages_hash, string master_secret, string client_write_key, string client_write_mac_key)
{
    string_list list = {};

    // produce encrypted data
    string prefix2 = TextBytesToMemory(arena, STRING("14 00 00 0c"));
    string mac_prefix = TextBytesToMemory(arena, STRING("0000000000000000 16 03 03 00 10"));
    string seed = Concat(arena, STRING("client finished"), all_messages_hash);
    string a0 = seed;
    string a1 = HmacSha256(arena, master_secret, a0);
    string p1 = HmacSha256(arena, master_secret, Concat(arena, a1, seed));
    string verify_data = FirstNBytes(p1, 12);
    string prefix3 = Concat(arena, prefix2, verify_data);
    string mac_data = HmacSha1(arena, client_write_mac_key, Concat(arena, mac_prefix, prefix3));

    StringListAppend(arena, &list, prefix3);
    StringListAppend(arena, &list, mac_data);
    string decrypted = ListCompleteString(&list, arena);
    string encrypted = Aes128Cbc(arena, iv, client_write_key, decrypted);
    
    // now we can produce the whole message: header -> iv -> encrypted data
    string prefix = TextBytesToMemory(arena, STRING("16 03 03 00 40"));
    StringListAppend(arena, &list, prefix);
    StringListAppend(arena, &list, iv);
    StringListAppend(arena, &list, encrypted);
    
    string_view result = ListCompleteString(&list, arena);
    return result;
}

static void BuildClientKeyExchange(string_builder *builder, string_view client_public_key)
{
    ASSERT(client_public_key.count == 32);
    raw_tls_record_header record_header = {};
    record_header.type = TlsRecordHeaderType_Handshake;
    record_header.protocol_version = 0x03'03;
    record_header.length_of_following_message = 0x00'25;

    raw_tls_handshake_header handshake_header = {};
    handshake_header.type = TlsHandshakeType_ClientKeyExchange;
    handshake_header.length_of_following_message = U16ToU24(0x21);
    
    u8 public_key_len = client_public_key.count;

    AppendObjectReversed(builder, record_header.type);
    AppendObjectReversed(builder, record_header.protocol_version);
    AppendObjectReversed(builder, record_header.length_of_following_message);
    
    AppendObjectReversed(builder, handshake_header.type);
    AppendObjectReversed(builder, handshake_header.length_of_following_message);

    
    AppendObjectReversed(builder, public_key_len);
    for (i32 i = 0; i < public_key_len; i++)
    {
        AppendObjectReversed(builder, client_public_key.data[i]);
    }
    

    ASSERT(builder->count == 0x2A);
}

void BuildClientHello(string_builder *builder, string_view client_random)
{
    // TLS 1.2 connection begins with the Client Hello, which contains:
    // - protocol version
    // - client random data
    // - optional session id
    // - a list of cipher suites
    // - a list of compression methods
    // - a list of extensions
    //
    // Source: https://tls12.xargs.org/#client-hello/annotated

    u32 known_ahead_of_time_byte_count = 0;

    raw_tls_record_header record_header = {};
    record_header.type = TlsRecordHeaderType_Handshake;
    record_header.protocol_version = 0x03'01;
    record_header.length_of_following_message = 0; // length calculation is deferred

    raw_tls_handshake_header handshake_header = {};
    handshake_header.type = TlsHandshakeType_ClientHello;
    handshake_header.length_of_following_message = U16ToU24(0); // length calculation is deferred
    
    u16 client_version = 0x03'03; // ssl 3.3 aka tls 1.2
    
    u8 random_data[32];
    for (i32 i = 0; i < 32; i++)
    {
        random_data[i] = client_random.data[i];
    }

    u8 session_id_length = 0;

    u16 cypher_suites[] =
    {
        // TLS_ECDHE_RSA_WITH_CHACHA20_POLY1305_SHA256,
        // TLS_ECDHE_ECDSA_WITH_CHACHA20_POLY1305_SHA256,
        // TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256,
        // TLS_ECDHE_RSA_WITH_AES_256_GCM_SHA384,
        // TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256,
        // TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384,
        TLS_ECDHE_RSA_WITH_AES_128_CBC_SHA,
        // TLS_ECDHE_ECDSA_WITH_AES_128_CBC_SHA,
        // TLS_ECDHE_RSA_WITH_AES_256_CBC_SHA,
        // TLS_ECDHE_ECDSA_WITH_AES_256_CBC_SHA,
        // TLS_RSA_WITH_AES_128_GCM_SHA256,
        // TLS_RSA_WITH_AES_256_GCM_SHA384,
        // TLS_RSA_WITH_AES_128_CBC_SHA,
        // TLS_RSA_WITH_AES_256_CBC_SHA,
        // TLS_ECDHE_RSA_WITH_3DES_EDE_CBC_SHA,
        // TLS_RSA_WITH_3DES_EDE_CBC_SHA
    };
    u16 cypher_suites_size = sizeof(cypher_suites);

    u8 compression_size = 1;
    u8 compression = 0;

    u16 extensions_length = 0; // length calculation is deferred

    TlsExtensionHeader server_name_extension;
    server_name_extension.type = TlsExtensionType_ServerName;
    server_name_extension.count = 0; // length calculation is deferred
    u16 first_entry_length = 0; // length calculation is deferred
    u8 entry_type = 0; // DNS hostname
    // string_view hostname = STRING_VIEW("example.ulfheim.net");
    string_view hostname = STRING_VIEW("telegram.org");
    u16 hostname_length = hostname.count;
    u8 *hostname_data = (u8*)hostname.data;
    first_entry_length = hostname_length + sizeof(hostname_length) + sizeof(entry_type);
    server_name_extension.count = first_entry_length + sizeof(first_entry_length);


    known_ahead_of_time_byte_count += sizeof(record_header);
    known_ahead_of_time_byte_count += sizeof(handshake_header);
    known_ahead_of_time_byte_count += sizeof(client_version);
    known_ahead_of_time_byte_count += sizeof(random_data);
    known_ahead_of_time_byte_count += sizeof(session_id_length);
    known_ahead_of_time_byte_count += sizeof(cypher_suites_size);
    known_ahead_of_time_byte_count += cypher_suites_size;
    known_ahead_of_time_byte_count += sizeof(compression_size);
    known_ahead_of_time_byte_count += sizeof(compression);
    known_ahead_of_time_byte_count += sizeof(extensions_length);
    //known_ahead_of_time_byte_count += sizeof(server_name_extension);

    builder->count += known_ahead_of_time_byte_count;
    AppendObjectReversed(builder, server_name_extension.type);
    AppendObjectReversed(builder, server_name_extension.count);
    AppendObjectReversed(builder, first_entry_length);
    AppendObjectReversed(builder, entry_type);
    AppendObjectReversed(builder, hostname_length);
    Append(builder, hostname_length, hostname_data);

    

    // The client provides permission for the server to provide OCSP
    // information in its response. OCSP can be used to check whether
    // a certificate has been revoked.
    TlsExtensionHeader status_request_extension;
    status_request_extension.type = TlsExtensionType_StatusRequest;
    status_request_extension.count = 5;
    u8 ocsp_satus_type = 1;
    u16 responder_id_length = 0;
    u16 request_extension_info_length = 0;

    AppendObjectReversed(builder, status_request_extension.type);
    AppendObjectReversed(builder, status_request_extension.count);
    AppendObjectReversed(builder, ocsp_satus_type);
    AppendObjectReversed(builder, responder_id_length);
    AppendObjectReversed(builder, request_extension_info_length);

    u16 supported_groups_extension_type = TlsExtensionType_SupportedGrops;
    u16 supported_groups_length = 10;
    u16 curves_length = 8;
    u16 curves[] =
    {
        0x1D, // x25519
        0x17, // secp256r1
        0x18, // secp384r1
        0x19, // secp521r1
    };
    //curves_length = sizeof(curves);

    AppendObjectReversed(builder, supported_groups_extension_type);
    AppendObjectReversed(builder, supported_groups_length);
    AppendObjectReversed(builder, curves_length);
    for (i32 i = 0; i < ARRAY_LENGTH(curves); i++)
    {
        AppendObjectReversed(builder, curves[i]);
    }

    u16 ec_points_format_extension_type = TlsExtensionType_EcPointsFormat;
    u16 ec_points_format_following_bytes = 2;
    u8 ec_points_length = 1;
    u8 ec_points_data = 0; // uncompressed form

    AppendObjectReversed(builder, ec_points_format_extension_type);
    AppendObjectReversed(builder, ec_points_format_following_bytes);
    AppendObjectReversed(builder, ec_points_length);
    AppendObjectReversed(builder, ec_points_data);

    u16 signature_algorithms_extension_type = TlsExtensionType_SignatureAlgorithms;
    u16 signature_algorithms_following_bytes = 18;
    u16 signature_data_length = 16;
    u16 signature_types[] =
    {
        SignatureType_RSA_PKCS1_SHA256,
        SignatureType_ECDSA_SECP256r1_SHA256,
        SignatureType_RSA_PKCS1_SHA384,
        SignatureType_ECDSA_SECP384r1_SHA384,
        SignatureType_RSA_PKCS1_SHA512,
        SignatureType_ECDSA_SECP521r1_SHA512,
        SignatureType_RSA_PKCS1_SHA1,
        SignatureType_ECDSA_SHA1,
    };

    AppendObjectReversed(builder, signature_algorithms_extension_type);
    AppendObjectReversed(builder, signature_algorithms_following_bytes);
    AppendObjectReversed(builder, signature_data_length);
    for (i32 i = 0; i < ARRAY_LENGTH(signature_types); i++)
    {
        AppendObjectReversed(builder, signature_types[i]);
    }
    

    u16 renegotiation_info_extension_type = TlsExtensionType_RenegotiationInfo;
    u16 renegotiation_info_following_bytes = 1;
    u8 renegotiation_info_data = 0; // this is a new connection, so no info

    AppendObjectReversed(builder, renegotiation_info_extension_type);
    AppendObjectReversed(builder, renegotiation_info_following_bytes);
    AppendObjectReversed(builder, renegotiation_info_data);

    u16 signed_certificate_timestamp_extension_type = TlsExtensionType_SignedCertificateTimestamp;
    u16 signed_certificate_timestamp_bytes_follow = 0;

    AppendObjectReversed(builder, signed_certificate_timestamp_extension_type);
    AppendObjectReversed(builder, signed_certificate_timestamp_bytes_follow);

    extensions_length = builder->count - known_ahead_of_time_byte_count;
    record_header.length_of_following_message = builder->count - sizeof(record_header);
    handshake_header.length_of_following_message = U16ToU24(record_header.length_of_following_message - sizeof(handshake_header));


    // hackE stuff - we go back to the beginning and fill now known structs
    u32 builder_count = builder->count;
    builder->count = 0;
    AppendObjectReversed(builder, record_header.type);
    AppendObjectReversed(builder, record_header.protocol_version);
    AppendObjectReversed(builder, record_header.length_of_following_message);
    AppendObjectReversed(builder, handshake_header.type);
    AppendObjectReversed(builder, handshake_header.length_of_following_message);
    AppendObjectReversed(builder, client_version);
    AppendObject(builder, random_data);
    AppendObjectReversed(builder, session_id_length);
    AppendObjectReversed(builder, cypher_suites_size);
    for (i32 i = 0; i < ARRAY_LENGTH(cypher_suites); i++)
    {
        AppendObjectReversed(builder, cypher_suites[i]);
    }
    AppendObjectReversed(builder, compression_size);
    AppendObjectReversed(builder, compression);
    AppendObjectReversed(builder, extensions_length);
    builder->count = builder_count; // don't forget to restore original count
}



struct parsed_server_hello
{
    // assumed tls 1.2, no compression, no renegotiation info, no session id
    u8 random_bytes[32];
    u16 selected_cypher_suite;
    //string_view session_id;
};

struct parsed_certificate
{
    u8 placeholder;
};

struct parsed_server_certificate
{
    u32 certificate_count;
    parsed_certificate *certificates;
};

struct parsed_server_key_exchange
{
    string_view server_public_key;
};

static void ParseRecordHeader(parser_state *parser)
{
    ASSERT_AND_MOVE_PTR_RE(u8, 0x16, parser);
    ASSERT_AND_MOVE_PTR_RE(u16, 0x0303, parser);
    ASSIGN_VAR_AND_MOVE_PTR_RE(u16, rest_count, parser);
    ASSERT(rest_count == parser->remaining_size);
}

static void ParseU24RemainingLength(parser_state *parser)
{
    ASSIGN_VAR_AND_MOVE_PTR_RE(u24, rest_count2, parser);
    u32 temp = U24ToU32(rest_count2);
    ASSERT(temp == parser->remaining_size);
}

static u32 ParseU24ReturnU32(parser_state *parser)
{
    ASSIGN_VAR_AND_MOVE_PTR_RE(u24, rest_count2, parser);
    u32 result = U24ToU32(rest_count2);
    return result;
}

static u8 ParseU8(parser_state *parser)
{
    ASSIGN_VAR_AND_MOVE_PTR_RE(u8, result, parser);
    return result;
}
static u16 ParseU16(parser_state *parser)
{
    ASSIGN_VAR_AND_MOVE_PTR_RE(u16, result, parser);
    return result;
}


static parsed_server_hello* ParseServerHello(MemoryArena *arena, string_view data)
{
    parsed_server_hello *result = ArenaPushType(arena, parsed_server_hello);
    parser_state state = {.at = data.data, .remaining_size = data.count};
    parser_state *parser = &state;
    ParseRecordHeader(parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x02, parser);
    ParseU24RemainingLength(parser);
    
    ASSERT_AND_MOVE_PTR_RE(u16, 0x0303, parser);

    ASSERT(parser->remaining_size >= 32);
    string_view random_src = {.count = 32, .data = (u8*)parser->at};
    string_view random_dest = {.count = 32, .data = (u8*)&result->random_bytes};
    CopyString(random_src, random_dest);
    SkipBytes(parser, 32);

    // session id
    ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);
     
    ASSIGN_VAR_AND_MOVE_PTR_RE(u16, cypher_suite, parser);
    result->selected_cypher_suite = cypher_suite;

    ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);

    ASSIGN_VAR_AND_MOVE_PTR_RE(u16, extensions_length, parser);
    ASSERT(extensions_length == parser->remaining_size);

    while (parser->remaining_size >= 2)
    {
        ASSIGN_VAR_AND_MOVE_PTR_RE(u16, extension_type, parser);
        switch(extension_type)
        {
            case TlsExtensionType_RenegotiationInfo:
            {
                ASSERT_AND_MOVE_PTR_RE(u16, 0x00'01, parser);
                ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);
            } break;
            
            case TlsExtensionType_EcPointsFormat:
            {
                ASSERT_AND_MOVE_PTR_RE(u16, 0x00'02, parser);
                ASSERT_AND_MOVE_PTR_RE(u8, 0x01, parser);
                ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);
            } break;
            
            default:
            {
                ASSERT(0);
            } break;
        }
    }

    ASSERT(parser->remaining_size == 0);
    
    return result;
}

// NOTE: DER (Distinguished Encoding Rules) refers to a specific serialization
// implementation of the ASN.1 (Abstract Syntax Notation One) standard
static u32 ParseDerLength(parser_state *parser)
{
    u32 length = ParseU8(parser);
    if (length >= 0x80)
    {
        switch (length)
        {
            case 0x81:
            {
                length = ParseU8(parser);
            } break;
            case 0x82:
            {
                length = ParseU16(parser);
            } break;
            case 0x83:
            {
                length = ParseU24ReturnU32(parser);
            } break;
            default:
            {
                ASSERT(0);
            }
        }
    }
    return length;
}

parsed_certificate* ParseSingleCertificate(MemoryArena *arena, parser_state *parser)
{
    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 length = ParseDerLength(parser);
    ASSERT(length == parser->remaining_size);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 certificate_info_length = ParseDerLength(parser); // TODO: verify length

    ASSERT_AND_MOVE_PTR_RE(u8, 0xA0, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x03, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x02, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x01, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x02, parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x02, parser);
    u32 serial_number_length = ParseDerLength(parser);
    SkipBytes(parser, serial_number_length); // TODO: parse serial number

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x0D, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x06, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x09, parser);
    string_view expected = STRING_VIEW("\x2A\x86\x48\x86\xF7\x0D\x01\x01\x0B");
    string_view actual = {.count = expected.count, .data = (u8*)parser->at};
    ASSERT(AreStringsEqual(actual, expected));
    SkipBytes(parser, expected.count);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x05, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 issuer_length = ParseDerLength(parser);
    SkipBytes(parser, issuer_length); // TODO: parse issuer info

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 validity_length = ParseDerLength(parser);
    ASSERT(validity_length == 30);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x17, parser);
    u32 utctime1_length = ParseDerLength(parser);
    ASSERT(utctime1_length == 13);
    SkipBytes(parser, utctime1_length); // TODO: valid from
    ASSERT_AND_MOVE_PTR_RE(u8, 0x17, parser);
    u32 utctime2_length = ParseDerLength(parser);
    ASSERT(utctime2_length == 13);
    SkipBytes(parser, utctime1_length); // TODO: valid to
    

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 subject_length = ParseDerLength(parser);
    SkipBytes(parser, subject_length); // TODO: parse subject info

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 public_key_sequence_length = ParseDerLength(parser);
    SkipBytes(parser, public_key_sequence_length); // TODO: public key

    ASSERT_AND_MOVE_PTR_RE(u8, 0xA3, parser);
    u32 extensions_length = ParseDerLength(parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    u32 extensions_length2 = ParseDerLength(parser);
    SkipBytes(parser, extensions_length2); // TODO: extensions

    ASSERT_AND_MOVE_PTR_RE(u8, 0x30, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x0D, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x06, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x09, parser);
    expected = STRING_VIEW("\x2A\x86\x48\x86\xF7\x0D\x01\x01\x0B");
    actual = {.count = expected.count, .data = (u8*)parser->at};
    ASSERT(AreStringsEqual(actual, expected));
    SkipBytes(parser, expected.count);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x05, parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x03, parser);
    u32 signature_length = ParseDerLength(parser);
    ASSERT_AND_MOVE_PTR_RE(u8, 0x00, parser);
    // rest is signature
    SkipBytes(parser, parser->remaining_size);

    return 0;
}

parsed_server_certificate* ParseServerCertificate(MemoryArena *arena, u32 data_count, u8 *data)
{
    parsed_server_certificate *result = ArenaPushType(arena, parsed_server_certificate);
    parser_state state = {.at = data, .remaining_size = data_count};
    parser_state *parser = &state;
    ParseRecordHeader(parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x0b, parser);
    ASSIGN_VAR_AND_MOVE_PTR_RE(u24, rest_count2, parser);
    u32 temp = U24ToU32(rest_count2);
    ASSERT(temp == parser->remaining_size);

    ParseU24RemainingLength(parser);

    result->certificate_count = 0;
    result->certificates = (parsed_certificate*)((u8*)arena->base + arena->used);
    while (parser->remaining_size >= 3)
    {
        u32 cert_length = ParseU24ReturnU32(parser);
        parser_state sub_parser = *parser;
        sub_parser.remaining_size = cert_length;
        ASSERT(parser->remaining_size >= cert_length);
        parser->remaining_size -= cert_length;
        ParseSingleCertificate(arena, &sub_parser);
        parser->at = sub_parser.at;
        result->certificate_count++;
    }

    ASSERT(parser->remaining_size == 0);
    
    return result;
}

static parsed_server_key_exchange* ParseServerKeyExchange(MemoryArena *arena, string data)
{
    parsed_server_key_exchange *result = ArenaPushType(arena, parsed_server_key_exchange);
    parser_state state = {.at = data.data, .remaining_size = data.count};
    parser_state *parser = &state;
    ParseRecordHeader(parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x0C, parser);
    ParseU24RemainingLength(parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x03, parser);
    ASSERT_AND_MOVE_PTR_RE(u16, 0x00'1D, parser);

    u32 public_key_length = ParseU8(parser);
    result->server_public_key = String(public_key_length, parser->at);
    SkipBytes(parser, public_key_length);//

    ASSERT_AND_MOVE_PTR_RE(u16, 0x04'01, parser);
    u32 signature_length = ParseU16(parser);
    SkipBytes(parser, signature_length);//

    ASSERT(parser->remaining_size == 0);
    
    return result;
}

static void ParseServerHelloDone(u32 data_count, u8 *data)
{
    parser_state state = {.at = data, .remaining_size = data_count};
    parser_state *parser = &state;
    ParseRecordHeader(parser);

    ASSERT_AND_MOVE_PTR_RE(u8, 0x0E, parser);
    ASSIGN_VAR_AND_MOVE_PTR_RE(u24, rest_count2, parser);
    u32 temp = U24ToU32(rest_count2);
    ASSERT(temp == parser->remaining_size);

    ASSERT(parser->remaining_size == 0);
}


// main2 - parse arbitrary tls records/messages
int main2()
{
    FILE *file = fopen("server_hello.bin", "rb");
    ASSERT(file);

    fseek(file, 0, SEEK_END);
    u64 file_size = ftell(file);
    rewind(file);

    const u32 buffer_size = MEGABYTES(1);
    ASSERT(file_size < buffer_size);

    u8 buffer[buffer_size];

    size_t bytes_read = fread(buffer, 1, file_size, file);
    ASSERT(bytes_read == file_size);
    fclose(file);

    u32 arena_size = MEGABYTES(1);
    void *arena_memory = malloc(arena_size);
    MemoryArena arena;
    InitializeArena(&arena, arena_size, arena_memory);

    parsed_server_hello *server_hello = ParseServerHello(&arena, String(bytes_read, (u8*)&buffer));

    string_view expected_random = STRING_VIEW(
        "\x6A\x6A\x9A\xB9\x30\x75\xC0\x68"
        "\xB3\xD6\x0F\x1E\xDD\x27\xA3\x06"
        "\x4D\x96\xFC\xCC\xBC\x6D\x7B\x20"
        "\x44\x4F\x57\x4E\x47\x52\x44\x01");
    string_view result_random = {.count = 32, .data = (u8*)&server_hello->random_bytes};
    ASSERT(AreStringsEqual(result_random, expected_random));
    ASSERT(server_hello->selected_cypher_suite == 0xCCA8);


    file = fopen("server_certificate.bin", "rb");
    ASSERT(file);
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    bytes_read = fread(buffer, 1, file_size, file);
    ASSERT(bytes_read == file_size);
    fclose(file);
    parsed_server_certificate *server_certificate = ParseServerCertificate(&arena, bytes_read, (u8*)&buffer);

    file = fopen("server_key.bin", "rb");
    ASSERT(file);
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    bytes_read = fread(buffer, 1, file_size, file);
    ASSERT(bytes_read == file_size);
    fclose(file);
    parsed_server_key_exchange *server_key = ParseServerKeyExchange(&arena, String(bytes_read, (u8*)&buffer));

    file = fopen("server_hello_done.bin", "rb");
    ASSERT(file);
    fseek(file, 0, SEEK_END);
    file_size = ftell(file);
    rewind(file);
    bytes_read = fread(buffer, 1, file_size, file);
    ASSERT(bytes_read == file_size);
    fclose(file);
    ParseServerHelloDone(bytes_read, (u8*)&buffer);

    printf("SUCCESS\n");
    
    return 0;
}

static void AssertBytesEqual(u8 *b1, u8 *b2, u32 count)
{
    for (i32 i = 0; i < count; i++)
    {
        ASSERT(b1[i] == b2[i]);
    }
}

// NOTE: Here we try to recieve network socket data until builder.count == target_length
static b32 RecieveUntilTargetLengthHit(string_builder *builder, u32 target_length, SOCKET sock)
{
    i32 bytes_received;
    do {
        bytes_received = recv(sock, (char*)builder->buffer + builder->count, target_length - builder->count, 0);
        if (bytes_received > 0) {
            builder->count += bytes_received;
        } else if (bytes_received == 0) {
            printf("\nConnection closed by server.\n");
        } else {
            printf("recv failed: %d\n", WSAGetLastError());
        }
    } while (bytes_received > 0 && builder->count < target_length);
    
    ASSERT(builder->count == target_length);
    // TODO: return false if something goes wrong.
    
    return true;
}

static string_view RecieveNextRecord(MemoryArena *arena, SOCKET sock)
{
    string_builder builder = {};
    
    u32 target_length = sizeof(raw_tls_record_header);
    ASSERT(target_length == 5);
    RecieveUntilTargetLengthHit(&builder, target_length, sock);

    u8 *response_pointer = (u8*)builder.buffer;
    raw_tls_record_header record = *(raw_tls_record_header*)response_pointer;
    response_pointer += sizeof(record);
    record.length_of_following_message = ReverseEndianness(record.length_of_following_message);
    record.protocol_version = ReverseEndianness(record.protocol_version);
    // TODO: assert protocol version?
    target_length = record.length_of_following_message + 5;
    
    RecieveUntilTargetLengthHit(&builder, target_length, sock);
    string_view result = BuilderCompleteString(&builder, arena);
    
    return result;
}

static void WriteStringToFile(string_view str, const char *filename)
{
    FILE *file = fopen(filename, "wb");
    ASSERT(file);
    size_t bytes_written = fwrite(str.data, 1, str.count, file);
    ASSERT(str.count == bytes_written);
    fclose(file);
}

// main3 - public and secret key generation, hash functions
int main3()
{
    // try the baby curve first: y^2 = x^3 + 9x + 1
    u32 field_length = 61;
    u32 base_x = 5;
    //u32 base_y = f(base_x, field_length);
    u32 base_y = 7;
    v2i base_point = {5, 7};
    v2i new_point = DoublePoint(base_point, field_length); // 26, 50
    v2i final1 = AddPoints(base_point, new_point, field_length); // 27, 38
    v2i final2 = DoublePoint(final1, field_length); // 7, 23
    
    u8 private_key[32];
    StringViewToBytes(STRING_VIEW("202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"), private_key, 32);
    u8 expected[32];
    StringViewToBytes(STRING_VIEW("358072d6365880d1aeea329adf9121383851ed21a28e3b75e965d0d2cd166254"), expected, 32);
    u8 basepoint[32] = {9}; // base point for curve25519
    u8 public_key[32] = {};
    crypto_scalarmult(public_key, private_key, basepoint);
    AssertBytesEqual(public_key, expected, 32);


    MemoryArena arena;
    u32 arena_size = MEGABYTES(1);
    InitializeArena(&arena, arena_size, malloc(arena_size));
    

    string_view test_empty = Sha256(&arena, STRING_VIEW(""));
    string_view test_abc = Sha256(&arena, STRING_VIEW("abc"));
    string_view test1 = HmacSha256(&arena, STRING_VIEW("key"), STRING_VIEW("The quick brown fox jumps over the lazy dog"));
    string_view test2 = HmacSha256(&arena, STRING_VIEW(""), STRING_VIEW(""));


    u8 client_random[32];
    for (i32 i = 0; i < 32; i++)
	{
		client_random[i] = i;
	}

    // string_view server_random = STRING_VIEW(
    //     "\x6A\x6A\x9A\xB9\x30\x75\xC0\x68"
    //     "\xB3\xD6\x0F\x1E\xDD\x27\xA3\x06"
    //     "\x4D\x96\xFC\xCC\xBC\x6D\x7B\x20"
    //     "\x44\x4F\x57\x4E\x47\x52\x44\x01");

    string_view server_random = STRING_VIEW(
        "\x70\x71\x72\x73\x74\x75\x76\x77"
        "\x78\x79\x7a\x7b\x7c\x7d\x7e\x7f"
        "\x80\x81\x82\x83\x84\x85\x86\x87"
        "\x88\x89\x8a\x8b\x8c\x8d\x8e\x8f");

    u8 expected_pre_master_secret[32];
    StringViewToBytes(STRING_VIEW("df4a291baa1eb7cfa6934b29b474baad2697e29f1f920dcc77c8a0a088447624"), expected_pre_master_secret, 32);

    u8 server_public_key[32];
    StringViewToBytes(STRING_VIEW("9fd7ad6dcff4298dd3f96d5b1b2af910a0535b1488d7f8fabb349a982880b615"), server_public_key, 32);
    
    u8 pre_master_secret[32];
    crypto_scalarmult(pre_master_secret, private_key, server_public_key);
    AssertBytesEqual(pre_master_secret, expected_pre_master_secret, 32);

    

    string_builder builder;
    Append(&builder, STRING("master secret"));
    Append(&builder, 32, (u8*)client_random);
    Append(&builder, server_random);

    string_view pre_master_secret_string = {.count = 32, .data = (u8*)pre_master_secret};
    string_view seed = BuilderCompleteString(&builder, &arena);
    string_view a0 = seed;
    string_view a1 = HmacSha256(&arena, pre_master_secret_string, a0);
    string_view a2 = HmacSha256(&arena, pre_master_secret_string, a1);
    string_view a1_seed = Concat(&arena, a1, seed);
    string_view a2_seed = Concat(&arena, a2, seed);
    
    string_view p1 = HmacSha256(&arena, pre_master_secret_string, a1_seed);
    string_view p2 = HmacSha256(&arena, pre_master_secret_string, a2_seed);
    
    string_view master_secret = Concat(&arena, p1, StringView(16, p2.data));


    Append(&builder, STRING_VIEW("key expansion"));
    Append(&builder, server_random);
    Append(&builder, 32, (u8*)client_random);
    seed = BuilderCompleteString(&builder, &arena);

    a0 = seed;
    a1 = HmacSha256(&arena, master_secret, a0);
    a2 = HmacSha256(&arena, master_secret, a1);
    string_view a3 = HmacSha256(&arena, master_secret, a2);
    string_view a4 = HmacSha256(&arena, master_secret, a3);
    p1 = HmacSha256(&arena, master_secret, Concat(&arena, a1, seed));
    p2 = HmacSha256(&arena, master_secret, Concat(&arena, a2, seed));
    string_view p3 = HmacSha256(&arena, master_secret, Concat(&arena, a3, seed));
    string_view p4 = HmacSha256(&arena, master_secret, Concat(&arena, a4, seed));

    Append(&builder, p1);
    Append(&builder, p2);
    Append(&builder, p3);
    Append(&builder, p4);
    string p = BuilderCompleteString(&builder, &arena);

    string client_write_mac_key = StringView(20, p.data);
    string server_write_mac_key = StringView(20, client_write_mac_key.data+20);
    string client_write_key = StringView(16, server_write_mac_key.data+20);
    string server_write_key = StringView(16, client_write_key.data+16);
    string client_write_iv = StringView(16, server_write_key.data+16);
    string server_write_iv = StringView(16, client_write_iv.data+16);
    

    string_view test_empty2 = Sha1(&arena, STRING_VIEW(""));
    string_view test_abc2 = Sha1(&arena, STRING_VIEW("abc"));

    array_view aes_iv = {.count = 16, .data = ArenaPushArray(&arena, 16, u8)};
    StringViewToBytes(STRING_VIEW("40 41 42 43 44 45 46 47 48 49 4a 4b 4c 4d 4e 4f"), aes_iv);
    array_view aes_input = {.count = 16, .data = ArenaPushArray(&arena, 16, u8)};
    StringViewToBytes(STRING_VIEW("14 00 00 0c cf 91 96 26 f1 36 0c 53 6a aa d7 3a"), aes_input);
    string_view encrypted = Aes128Cbc(&arena, (string_view)aes_iv, client_write_key, (string_view)aes_input);

    array_view test_state = {.count = 16, .data = ArenaPushArray(&arena, 16, u8)};
    StringViewToBytes(STRING_VIEW("63 47 a2 f0 f2 0a 22 5c 01 01 01 01 c6 c6 c6 c6"), test_state);
    MixColumns(test_state);
    StringViewToBytes(STRING_VIEW("63 47 a2 f0 f2 0a 22 5c 01 01 01 01 c6 c6 c6 c6"), test_state);
    ShiftRows(test_state);

    array_view test_key = TextBytesToMemory(&arena, STRING_VIEW("2b 7e 15 16 28 ae d2 a6 ab f7 15 88 09 cf 4f 3c"));
    array_view test_input = TextBytesToMemory(&arena, STRING_VIEW("32 43 f6 a8 88 5a 30 8d 31 31 98 a2 e0 37 07 34"));
    array_view null_iv = {.count = 16, .data = (u8*)"\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00"};
    string_view encrypted2 = Aes128Cbc(&arena, null_iv, test_key, test_input);


    string_view decrypted = InvAes128Cbc(&arena, aes_iv, client_write_key, encrypted);
    array_view expected_msg = TextBytesToMemory(&arena, STRING_VIEW("14 00 00 0c cf 91 96 26 f1 36 0c 53 6a aa d7 3a"));
    AreStringsEqual(decrypted, expected_msg);


    const char temp_str[] =
#include "message_history_sample.inl"
    ;
    string all_messages = STRING_VIEW(temp_str);
    all_messages = TextBytesToMemory(&arena, all_messages);


    string all_messages_hash = Sha256(&arena, all_messages);
    seed = Concat(&arena, STRING_VIEW("client finished"), all_messages_hash);
    a0 = seed;
    a1 = HmacSha256(&arena, master_secret, a0);
    p1 = HmacSha256(&arena, master_secret, Concat(&arena, a1, seed));
    string verify_data = FirstNBytes(p1, 12);

    string fin_data = Concat(&arena, TextBytesToMemory(&arena, STRING_VIEW("14 00 00 0c")), verify_data);

    string mac = TextBytesToMemory(&arena, STRING("0000000000000000 16 03 03 00 10"));
    string mac_fin = Concat(&arena, mac, fin_data);
    string mac_sha = HmacSha1(&arena, client_write_mac_key, mac_fin);

    string prefix = TextBytesToMemory(&arena, STRING_VIEW("14 00 00 0c"));
    prefix = Concat(&arena, prefix, verify_data);
    prefix = Concat(&arena, prefix, mac_sha);
    prefix = Aes128Cbc(&arena, aes_iv, client_write_key, prefix);
    

    printf("SUCCESS\n");
    
    return 0;
}
// TODO: remember to change the arguments order of that one function that copies into memory!!!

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

// main1 - establish connection and complete the tls handshake
int main1()
{
    MemoryArena arena;
    u32 arena_size = MEGABYTES(100);
    InitializeArena(&arena, arena_size, malloc(arena_size));
    
    // Step 1: initialize windows socket
    // https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-wsastartup
    
    WORD wVersionRequested = MAKEWORD(2, 2);
    WSADATA wsaData;
    int err = WSAStartup(wVersionRequested, &wsaData);	
    ASSERT(err == 0);
	
    ASSERT(LOBYTE(wsaData.wVersion) == 2 && HIBYTE(wsaData.wVersion) == 2);
    printf("The Winsock 2.2 initialized\n");
    SOCKET sock = INVALID_SOCKET;
    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Socket creation failed: %d\n", WSAGetLastError());
        //WSACleanup();
        return 1;
    }
    
    // Set up hints for getaddrinfo
    addrinfo *result = 0;
    addrinfo *ptr = 0;
    addrinfo hints = {};
    hints.ai_family = AF_INET;        // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    hints.ai_protocol = IPPROTO_TCP;
    
    // Resolve the server address and port
    char *hostname = (char*)"google.com";
    printf("Resolving %s...\n", hostname);
    if (getaddrinfo(hostname, "443", &hints, &result) != 0) {
        printf("getaddrinfo failed: %d\n", WSAGetLastError());
        //WSACleanup();
        return 1;
    }
    
    // Attempt to connect to the first address returned
    for (ptr = result; ptr != NULL; ptr = ptr->ai_next) {
        // Create a socket
        sock = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        if (sock == INVALID_SOCKET) {
            printf("Socket creation failed: %d\n", WSAGetLastError());
            freeaddrinfo(result);
            WSACleanup();
            return 1;
        }
        
        // Connect to server
        printf("Connecting to %s...\n", hostname);
        if (connect(sock, ptr->ai_addr, (int)ptr->ai_addrlen) == SOCKET_ERROR) {
            closesocket(sock);
            sock = INVALID_SOCKET;
            continue;  // Try next address
        }
        break;  // Success
    }
    
    freeaddrinfo(result);  // Free the address info
    ASSERT(sock != INVALID_SOCKET);
    printf("Connected to %s successfully!\n\n", HOSTNAME);


    string client_random = TextBytesToMemory(&arena, STRING("00 01 02 03 04 05 06 07 08 09 0a 0b 0c 0d 0e 0f 10 11 12 13 14 15 16 17 18 19 1a 1b 1c 1d 1e 1f"));
    ASSERT(client_random.count == 32);
	
	// Step 2: send client hello
	// https://tls12.xargs.org/
    string_builder builder = {};
    /* TlsSpec tls_spec = DefaultTlsSpec(); */
	/* BuildClientHello(&builder, &tls_spec); */

    
    BuildClientHello(&builder, client_random);
    string_view client_hello = BuilderCompleteString(&builder, &arena);
    WriteStringToFile(client_hello, "last__client_hello.bin");
	
	// ASSERT(client_hello.count == 170);
			 
    
    //printf("Sending HTTP request:\n%s\n", http_request);
    printf("Sending client hello\n");
    SendString(sock, client_hello);
    
	
	// Step 3: recieve server hello
    
    printf("\nReceiving response...\n");
    printf("========================================\n");

    string_view server_hello = RecieveNextRecord(&arena, sock);
    printf("Server hello fully recieved\n");
    WriteStringToFile(server_hello, "last_server_hello.bin");
    parsed_server_hello *parsed_server_hello = ParseServerHello(&arena, server_hello);

    // Step 4: recieve server certificate
    string_view server_certificate = RecieveNextRecord(&arena, sock);
    printf("Server certificate fully recieved\n");
    WriteStringToFile(server_certificate, "last_server_certificate.bin");
    
    string_view server_key_exchange = RecieveNextRecord(&arena, sock);
    WriteStringToFile(server_key_exchange, "last_server_key_exchange.bin");

    string_view server_hello_done = RecieveNextRecord(&arena, sock);
    WriteStringToFile(server_hello_done, "last_server_hello_done.bin");

    // Client's turn
    string client_private_key = TextBytesToMemory(&arena, STRING("202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"));

    u8 basepoint[32] = {9}; // base point for curve25519
    string client_public_key = {.count = 32, .data = ArenaPushArray(&arena, 32, u8)}; //
    crypto_scalarmult(client_public_key.data, client_private_key.data, basepoint);
    
    BuildClientKeyExchange(&builder, client_public_key);
    string client_key_exchange = BuilderCompleteString(&builder, &arena);
    WriteStringToFile(client_key_exchange, "last__client_key_exchange.bin");

    string client_change_cipher_spec = TextBytesToMemory(&arena, STRING("14 03 03 00 01 01"));

    string_list list = {};
    StringListAppend(&arena, &list, TrimLeft(client_hello, 5));
    StringListAppend(&arena, &list, TrimLeft(server_hello, 5));
    StringListAppend(&arena, &list, TrimLeft(server_certificate, 5));
    StringListAppend(&arena, &list, TrimLeft(server_key_exchange, 5));
    StringListAppend(&arena, &list, TrimLeft(server_hello_done, 5));
    StringListAppend(&arena, &list, TrimLeft(client_key_exchange, 5));
    //StringListAppend(&arena, &list, TrimLeft(client_change_cipher_spec, 5)); // not part of a hash
    string all_messages = ListCompleteString(&list, &arena);

    parsed_server_key_exchange *parsed_server_key_exchange = ParseServerKeyExchange(&arena, server_key_exchange);
    string server_random = String(32, parsed_server_hello->random_bytes);
    string server_public_key = parsed_server_key_exchange->server_public_key;
    string pre_master_secret = String(32, ArenaPushArray(&arena, 32, u8));
    crypto_scalarmult(pre_master_secret.data, client_private_key.data, server_public_key.data);
    
    StringListAppend(&arena, &list, STRING("master secret"));
    StringListAppend(&arena, &list, client_random);
    StringListAppend(&arena, &list, server_random);
    string seed = ListCompleteString(&list, &arena);
    string a0 = seed;
    string a1 = HmacSha256(&arena, pre_master_secret, a0);
    string a2 = HmacSha256(&arena, pre_master_secret, a1);
    string a1_seed = Concat(&arena, a1, seed);
    string a2_seed = Concat(&arena, a2, seed);
    string p1 = HmacSha256(&arena, pre_master_secret, a1_seed);
    string p2 = HmacSha256(&arena, pre_master_secret, a2_seed);
    string master_secret = Concat(&arena, p1, FirstNBytes(p2, 16));

    StringListAppend(&arena, &list, STRING("key expansion"));
    StringListAppend(&arena, &list, server_random);
    StringListAppend(&arena, &list, client_random);
    seed = ListCompleteString(&list, &arena);

    a0 = seed;
    a1 = HmacSha256(&arena, master_secret, a0);
    a2 = HmacSha256(&arena, master_secret, a1);
    string_view a3 = HmacSha256(&arena, master_secret, a2);
    string_view a4 = HmacSha256(&arena, master_secret, a3);
    p1 = HmacSha256(&arena, master_secret, Concat(&arena, a1, seed));
    p2 = HmacSha256(&arena, master_secret, Concat(&arena, a2, seed));
    string_view p3 = HmacSha256(&arena, master_secret, Concat(&arena, a3, seed));
    string_view p4 = HmacSha256(&arena, master_secret, Concat(&arena, a4, seed));

    StringListAppend(&arena, &list, p1);
    StringListAppend(&arena, &list, p2);
    StringListAppend(&arena, &list, p3);
    StringListAppend(&arena, &list, p4);
    string p = ListCompleteString(&list, &arena);

    string client_write_mac_key = String(20, p.data);
    string server_write_mac_key = String(20, client_write_mac_key.data+20);
    string client_write_key = String(16, server_write_mac_key.data+20);
    string server_write_key = String(16, client_write_key.data+16);
    //string client_write_iv = String(16, server_write_key.data+16); // not used
    //string server_write_iv = String(16, client_write_iv.data+16);  // ^

    string all_messages_hash = Sha256(&arena, all_messages);
    string iv = TextBytesToMemory(&arena, STRING("40 41 42 43 44 45 46 47 48 49 4a 4b 4c 4d 4e 4f"));
    string_view client_hanshake_finished = BuildClientHandshakeFinished(&arena, iv, all_messages_hash, master_secret, client_write_key, client_write_mac_key);
    WriteStringToFile(client_hanshake_finished, "last__client_hanshake_finished.bin");

    printf("Sending rest of the tls handshake messages...\n");
    SendString(sock, client_key_exchange);
    SendString(sock, client_change_cipher_spec);
    SendString(sock, client_hanshake_finished);

    // Server's turn
    string_view server_change_cipher_spec = RecieveNextRecord(&arena, sock);
    WriteStringToFile(server_change_cipher_spec, "last_server_change_cipher_spec.bin");
    string_view server_hanshake_finished = RecieveNextRecord(&arena, sock);
    WriteStringToFile(server_hanshake_finished, "last_server_hanshake_finished.bin");

    // At this point we are done with the tls handshake and can send normal http data

    // Send HTTP GET request
	string http_request = STRING(
             "GET / HTTP/1.1\r\n"
             "User-Agent: Handmade TLS\r\n" // NOTE: should probably give this a name
             "Host: www.google.com\r\n"
             "Connection: close\r\n"
             "\r\n");

    string tls_data = BuildEncryptedMessage(&arena, iv, client_write_key, client_write_mac_key, http_request, 1);

    printf("Sending the http request\n");
    WriteStringToFile(tls_data, "last_encrypted_http_request.bin");
    SendString(sock, tls_data);

    string_view encrypted_http_response = RecieveNextRecord(&arena, sock);
    WriteStringToFile(encrypted_http_response, "last_encrypted_http_response.bin");
    string response = DecryptMessage(&arena, server_write_key, encrypted_http_response);
    WriteStringToFile(response, "last_decrypted_http_response.bin");
    
    string_view encrypted_http_response2 = RecieveNextRecord(&arena, sock);
    string response2 = DecryptMessage(&arena, server_write_key, encrypted_http_response2);
    WriteStringToFile(response2, "last_decrypted_http_response2.bin");

    string_view encrypted_http_response3 = RecieveNextRecord(&arena, sock);
    string response3 = DecryptMessage(&arena, server_write_key, encrypted_http_response3);
    WriteStringToFile(response3, "last_decrypted_http_response3.bin");

    string_view encrypted_http_response4 = RecieveNextRecord(&arena, sock);
    string response4 = DecryptMessage(&arena, server_write_key, encrypted_http_response4);
    WriteStringToFile(response4, "last_decrypted_http_response4.bin");

    printf("SUCCESS\n");
    
    return 0;
}

// static void DumpString_(string str, char *filename)
// {
//     WriteStringToFile(str, filename);
    
// }
#define Stringify_(x) #x
#define Stringify(x) Stringify_(x)
#define DumpString(str) WriteStringToFile((str), "dumps/" Stringify(str) "_" __FUNCTION__)

struct tls_shared_secret
{
    string master_secret;
    
    string client_write_mac_key;
    string server_write_mac_key;
    string client_write_key;
    string server_write_key;
    //string client_write_iv;  // not used
    //string server_write_iv;  // not used
};

struct tls_connection
{
    b32 handshake_complete;

    SOCKET sock;
    char *hostname;

    u64 next_send_sequence;
    u64 next_revieve_sequence;
    
    //string client_random;
    //string server_random;

    tls_shared_secret shared_secret;
};

static string GenerateClientPublicKey(MemoryArena *arena, string client_private_key)
{
    u8 basepoint[32] = {9}; // base point for curve25519
    string client_public_key = {.count = 32, .data = ArenaPushArray(arena, 32, u8)}; //
    crypto_scalarmult(client_public_key.data, client_private_key.data, basepoint);
    return client_private_key;
}

static tls_shared_secret GenerateSharedSecret(MemoryArena *arena, string client_random, string server_random, string client_private_key, string server_public_key)
{
    tls_shared_secret result = {};
    string_list list = {};
    
    string pre_master_secret = String(32, ArenaPushArray(arena, 32, u8));
    crypto_scalarmult(pre_master_secret.data, client_private_key.data, server_public_key.data);

    string seed, a0, a1, a2, a3, a4, p1, p2, p3, p4, a1_seed, a2_seed;
    StringListAppend(arena, &list, STRING("master secret"));
    StringListAppend(arena, &list, client_random);
    StringListAppend(arena, &list, server_random);
    seed = ListCompleteString(&list, arena);
    a0 = seed;
    a1 = HmacSha256(arena, pre_master_secret, a0);
    a2 = HmacSha256(arena, pre_master_secret, a1);
    a1_seed = Concat(arena, a1, seed);
    a2_seed = Concat(arena, a2, seed);
    p1 = HmacSha256(arena, pre_master_secret, a1_seed);
    p2 = HmacSha256(arena, pre_master_secret, a2_seed);
    string master_secret = Concat(arena, p1, FirstNBytes(p2, 16));

    
    StringListAppend(arena, &list, STRING("key expansion"));
    StringListAppend(arena, &list, server_random);
    StringListAppend(arena, &list, client_random);
    seed = ListCompleteString(&list, arena);
    
    a0 = seed;
    a1 = HmacSha256(arena, master_secret, a0);
    a2 = HmacSha256(arena, master_secret, a1);
    a3 = HmacSha256(arena, master_secret, a2);
    a4 = HmacSha256(arena, master_secret, a3);
    p1 = HmacSha256(arena, master_secret, Concat(arena, a1, seed));
    p2 = HmacSha256(arena, master_secret, Concat(arena, a2, seed));
    p3 = HmacSha256(arena, master_secret, Concat(arena, a3, seed));
    p4 = HmacSha256(arena, master_secret, Concat(arena, a4, seed));

    StringListAppend(arena, &list, p1);
    StringListAppend(arena, &list, p2);
    StringListAppend(arena, &list, p3);
    StringListAppend(arena, &list, p4);
    string p = ListCompleteString(&list, arena);
    
    result.client_write_mac_key = String(20, p.data);
    result.server_write_mac_key = String(20, result.client_write_mac_key.data+20);
    result.client_write_key = String(16, result.server_write_mac_key.data+20);
    result.server_write_key = String(16, result.client_write_key.data+16);
    //result.client_write_iv = String(16, result.server_write_key.data+16); // not used
    //result.server_write_iv = String(16, result.client_write_iv.data+16);  // ^

    result.master_secret = master_secret;

    return result;
}



static void PerformHandshake(MemoryArena *arena, tls_connection *tls)
{
    WORD wVersionRequested = MAKEWORD(2, 2);
    WSADATA wsaData;
    int err = WSAStartup(wVersionRequested, &wsaData);	
    ASSERT(err == 0);
    ASSERT(LOBYTE(wsaData.wVersion) == 2 && HIBYTE(wsaData.wVersion) == 2);
    
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    ASSERT(sock != INVALID_SOCKET);

    addrinfo *result = 0;
    addrinfo *ptr = 0;
    addrinfo hints = {};
    hints.ai_family = AF_INET;        // IPv4
    hints.ai_socktype = SOCK_STREAM;  // TCP
    hints.ai_protocol = IPPROTO_TCP;

    INT getaddrinfo_result = getaddrinfo(tls->hostname, "443", &hints, &result);
    ASSERT(getaddrinfo_result);

    for (ptr = result; ptr != NULL; ptr = ptr->ai_next)
    {
        sock = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        ASSERT(sock != INVALID_SOCKET);
        
        if (connect(sock, ptr->ai_addr, (int)ptr->ai_addrlen) == SOCKET_ERROR)
        {
            closesocket(sock);
            sock = INVALID_SOCKET;
            continue;
        }
        break;
    }

    freeaddrinfo(result);
    ASSERT(INVALID_SOCKET);
    tls->sock = sock;
    
    string client_random = TextBytesToMemory(arena, STRING("00 01 02 03 04 05 06 07 08 09 0a 0b 0c 0d 0e 0f 10 11 12 13 14 15 16 17 18 19 1a 1b 1c 1d 1e 1f"));
    ASSERT(client_random.count == 32);

    // Client -----------------------> Server
    //             Client Hello
    string_builder builder = {};
    BuildClientHello(&builder, client_random);
    string client_hello = BuilderCompleteString(&builder, arena);
    SendString(sock, client_hello);
    
    // Client <----------------------- Server
    //             Server Hello, etc.
    string server_hello = RecieveNextRecord(arena, sock);
    string server_certificate = RecieveNextRecord(arena, sock);
    string server_key_exchange = RecieveNextRecord(arena, sock);
    string server_hello_done = RecieveNextRecord(arena, sock);

    
    parsed_server_hello *parsed_server_hello = ParseServerHello(arena, server_hello);
    string server_random = String(32, parsed_server_hello->random_bytes);

    string client_private_key = TextBytesToMemory(arena, STRING("202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"));
    string client_public_key = GenerateClientPublicKey(arena, client_private_key);
    
    BuildClientKeyExchange(&builder, client_public_key);
    string client_key_exchange = BuilderCompleteString(&builder, arena);

    string client_change_cipher_spec = TextBytesToMemory(arena, STRING("14 03 03 00 01 01"));
    
    
    parsed_server_key_exchange *parsed_server_key_exchange = ParseServerKeyExchange(arena, server_key_exchange);
    string server_public_key = parsed_server_key_exchange->server_public_key;
    

    tls->shared_secret = GenerateSharedSecret(arena, client_random, server_random, client_private_key, server_public_key);
    
    string_list list = {};
    StringListAppend(arena, &list, TrimLeft(client_hello, 5));
    StringListAppend(arena, &list, TrimLeft(server_hello, 5));
    StringListAppend(arena, &list, TrimLeft(server_certificate, 5));
    StringListAppend(arena, &list, TrimLeft(server_key_exchange, 5));
    StringListAppend(arena, &list, TrimLeft(server_hello_done, 5));
    StringListAppend(arena, &list, TrimLeft(client_key_exchange, 5));
    //StringListAppend(arena, &list, TrimLeft(client_change_cipher_spec, 5)); // not part of a hash
    string all_messages = ListCompleteString(&list, arena);
    string all_messages_hash = Sha256(arena, all_messages);
    
    string iv = TextBytesToMemory(arena, STRING("40 41 42 43 44 45 46 47 48 49 4a 4b 4c 4d 4e 4f"));
    string client_hanshake_finished = BuildClientHandshakeFinished(arena, iv, all_messages_hash, tls->shared_secret.master_secret, tls->shared_secret.client_write_key, tls->shared_secret.client_write_mac_key);

    // Client -----------------------> Server
    //        Client Key Exchange, etc.
    SendString(sock, client_key_exchange);
    SendString(sock, client_change_cipher_spec);
    SendString(sock, client_hanshake_finished);

    // Client <----------------------- Server
    //        Server Hanshake Finished, etc.
    string server_change_cipher_spec = RecieveNextRecord(arena, sock);
    string server_hanshake_finished = RecieveNextRecord(arena, sock);

    tls->next_send_sequence = 1;
    tls->handshake_complete = true;
}

static void InitializeTlsConnection(tls_connection *tls, char *hostname)
{
    tls->hostname = hostname;
}

static void SendTlsMessage(MemoryArena *arena, tls_connection *tls, string message)
{
    if (!tls->handshake_complete)
    {
        PerformHandshake(arena, tls);
    }

    string iv = TextBytesToMemory(&arena, STRING("40 41 42 43 44 45 46 47 48 49 4a 4b 4c 4d 4e 4f")); // TODO: this should be random!
    string client_write_key = tls->shared_secret.client_write_key;
    string client_write_mac_key = tls->shared_secret.client_write_mac_key;
    string tls_data = BuildEncryptedMessage(arena, iv, client_write_key, client_write_mac_key, message, tls->next_send_sequence);
    tls->next_send_sequence++;
    SendString(tls->sock, tls_data);
}

static string RecieveTlsMessage(MemoryArena *arena, tls_connection *tls)
{
    if (!tls->handshake_complete)
    {
        PerformHandshake(arena, tls);
    }

    string_view encrypted_response = RecieveNextRecord(arena, sock);
    string response = DecryptMessage(arena, tls->shared_secret.server_write_key, encrypted_response);
    return response;
}

// use everything we've done as a pseudo tls library
int main()
{
    tls_connection tls = {};
    string http_request = STRING(
             "GET / HTTP/1.1\r\n"
             "User-Agent: Handmade TLS\r\n" // NOTE: should probably give this a name
             "Host: www.google.com\r\n"
             "Connection: close\r\n"
             "\r\n");
    InitializeTlsConnection("google.com");
    SendTlsMessage(tls, http_request);
    string response = RecieveTlsMessage(&tls);
    DumpString(response);
}
