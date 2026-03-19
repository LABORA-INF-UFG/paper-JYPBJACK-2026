#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <cstring>
#include <arpa/inet.h>

#include "e3_connector.h"
#include "net.h"
#include "dapp.hpp"

#define SETUP_ENDPOINT    "172.22.0.25:9990"
#define INBOUND_ENDPOINT  "172.22.0.40:9991"
#define OUTBOUND_ENDPOINT "172.22.0.25:9999"
//#define SETUP_ENDPOINT    "127.0.0.1:9990"
//#define INBOUND_ENDPOINT  "127.0.0.1:9991"
//#define OUTBOUND_ENDPOINT "127.0.0.1:9999"

std::string to_string(E3LinkLayer link_layer) {
    switch (link_layer) {
        case E3LinkLayer::ZMQ: return "zmq";
        case E3LinkLayer::POSIX: return "posix";
        default: 
            std::cout << "Invalid link layer" << std::endl;
            exit(1);
    }
}

std::string to_string(E3TransportLayer transport_layer) {
    switch (transport_layer) {
        case E3TransportLayer::SCTP: return "sctp";
        case E3TransportLayer::TCP: return "tcp";
        case E3TransportLayer::IPC: return "ipc";
        default:
            std::cout << "Invalid transport layer" << std::endl;
            exit(1);
    }
}

E3TransportLayer E3TransportLayer_from_string(const std::string& transport_layer_str) {
    if (transport_layer_str == "sctp") return E3TransportLayer::SCTP;
    if (transport_layer_str == "tcp") return E3TransportLayer::TCP;
    if (transport_layer_str == "ipc") return E3TransportLayer::IPC;
    std::cout << "Invalid transport layer: " << transport_layer_str << std::endl;
    exit(1);
}

// POSIXConnector class definition

E3Connector* E3Connector::setup_connector(E3LinkLayer link_layer, E3TransportLayer transport_layer) {
    if (link_layer != E3LinkLayer::POSIX || transport_layer != E3TransportLayer::TCP) {
        std::cout << "Invalid configuration: Link Layer=" << to_string(link_layer) << ", Transport Layer=" << to_string(transport_layer) << std::endl;
        exit(1);
    }
    E3Connector *connector = new POSIXConnector(transport_layer);
    return connector;
}

// POSIXConnector class implementation

POSIXConnector::POSIXConnector(E3TransportLayer transport_layer) : transport_layer(transport_layer) {
    this->transport_layer = transport_layer;
}

std::vector<uint8_t>* POSIXConnector::send_setup_request(const std::vector<uint8_t>* payload) {
    const char *addr = SETUP_ENDPOINT;
    int addr_size = strlen(addr);
    setup_socket = e3_sock_connect(addr, addr_size);
    e3_sock_write(setup_socket, payload->data(), payload->size());
    std::vector<uint8_t>* res = receive_in_chunks(setup_socket, nullptr);
    e3_sock_stream_close(setup_socket);
    return res;
}

void POSIXConnector::setup_inbound_connection() {
    const char *addr = INBOUND_ENDPOINT;
    int addr_size = strlen(addr);
    inbound_socket = e3_sock_bind(addr, addr_size);
    inbound_connection = e3_sock_accept(inbound_socket);
}

std::vector<uint8_t>* POSIXConnector::receive_in_chunks(int conn, struct CollectionsTimes *collect) {
    uint32_t buffer_size;
    std::vector <uint8_t> chunk(8192);
    std::vector<uint8_t> *buffer = new std::vector<uint8_t>();

    e3_sock_read_exact(conn, (uint8_t*)&buffer_size, sizeof(buffer_size));
    
    buffer_size = ntohl(buffer_size);
    //std::cout << "Buffer size: " << buffer_size << std::endl;

    while (buffer->size() < buffer_size) {
        size_t chunk_size = std::min(buffer_size - buffer->size(), chunk.size());
        //std::cout << "Trying to read: " << chunk_size << std::endl;
        int res = e3_sock_read_exact(conn, chunk.data(), chunk_size);
        //std::cout << "Result: " << res << std::endl;
        if (res != 0) {
            std::cout << "Connection closed unexpectedly" << std::endl;
            exit(1);
        }
        buffer->insert(buffer->end(), chunk.begin(), chunk.begin() + chunk_size);
    }

    if (collect) {
        collect->start_receive_time = std::chrono::high_resolution_clock::now();
    }

    return buffer;
}

std::vector<uint8_t>* POSIXConnector::receive(struct CollectionsTimes *collect) {
    return receive_in_chunks(inbound_connection, collect);
}

void POSIXConnector::setup_outbound_connection() {
    const char *addr =  OUTBOUND_ENDPOINT;
    int addr_size = strlen(addr);
    outbound_socket = e3_sock_connect(addr, addr_size);
}

void POSIXConnector::send(const std::vector<uint8_t>* payload) {
    e3_sock_write(outbound_socket, payload->data(), payload->size());
}

void POSIXConnector::dispose() {
    e3_sock_stream_close(outbound_socket);
    e3_sock_listener_close(inbound_socket);
    e3_sock_stream_close(inbound_connection);
}