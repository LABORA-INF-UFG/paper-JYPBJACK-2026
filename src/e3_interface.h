#ifndef E3_INTERFACE_H
#define E3_INTERFACE_H

#include <cstdint>
#include <vector>
#include <string>
#include <queue>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>

#include "e3_connector.h"

typedef void (*CallbackFunc)(std::vector<int8_t>*, struct CollectionsTimes *);

enum ControlMessage {
    CONTROL = 0,
    REPORT  = 1
};

class E3Interface {
public:
    E3Interface();
    ~E3Interface();

    void set_callback(CallbackFunc callback);
    void send_setup_request(int dappId, std::vector<long> *ranFunctions);
    void schedule_control(ControlMessage kind, std::vector<uint8_t>* payload, struct CollectionsTimes *collect);
    void terminate_connections();

private:
    void setup_connections();
    void inbound_connection();
    void outbound_connection();

    void handle_incoming_data(std::vector<int8_t>* data, struct CollectionsTimes *collect);

    std::vector<uint8_t>* create_control_action(std::vector<uint8_t>* actionData);
    std::vector<uint8_t>* create_setup_request(int ranId, std::vector<long> *ranFunctions);

    E3Connector *e3_connector;

    std::thread inbound_thread;
    std::thread outbound_thread;

    std::atomic<bool> stop_event;
    std::mutex outbound_queue_lock;
    std::condition_variable outbound_queue_cv;
    std::queue<std::tuple<ControlMessage,std::vector<uint8_t>*,struct CollectionsTimes*>*> outbound_queue;

    std::atomic<CallbackFunc> callback_func;
};

#endif
