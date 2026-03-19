#ifndef E3_CONNECTOR_H
#define E3_CONNECTOR_H

#include <string>
#include <vector>
#include <cstdint>
#include <chrono>

#include "dapp.hpp"

enum class E3LinkLayer {
    ZMQ,
    POSIX
};

enum class E3TransportLayer {
    SCTP,
    TCP,
    IPC
};

std::string to_string(E3LinkLayer link_layer);
std::string to_string(E3TransportLayer transport_layer);
E3TransportLayer E3TransportLayer_from_string(const std::string& transport_layer_str);

class E3Connector {
public:
    static E3Connector* setup_connector(E3LinkLayer link_layer, E3TransportLayer transport_layer);

    virtual std::vector<uint8_t>* send_setup_request(const std::vector<uint8_t>* payload) = 0;
    virtual void setup_inbound_connection() = 0;
    virtual std::vector<uint8_t>* receive(struct CollectionsTimes *collect) = 0;
    virtual void setup_outbound_connection() = 0;
    virtual void send(const std::vector<uint8_t>* payload) = 0;
    virtual void dispose() = 0;

    virtual ~E3Connector() = default;
};

class POSIXConnector : public E3Connector {
public:
    POSIXConnector(E3TransportLayer transport_layer);
    std::vector<uint8_t>* send_setup_request(const std::vector<uint8_t>* payload) override;
    void setup_inbound_connection() override;
    std::vector<uint8_t>* receive(struct CollectionsTimes *collect) override;
    void setup_outbound_connection() override;
    void send(const std::vector<uint8_t>* payload) override;
    void dispose() override;

private:
    E3TransportLayer transport_layer;
    std::vector<uint8_t>* receive_in_chunks(int conn, struct CollectionsTimes *collect);
    int setup_socket;
    int inbound_socket;
    int outbound_socket;
    int inbound_connection;
};

#endif // E3_CONNECTOR_H