#include <iostream>
#include <memory>

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "e3_interface.h"
#include "e3.h"
#include "dapp.hpp"

#include <cmath>  // for std::llround

E3Interface::~E3Interface() {
    if (stop_event) {
        terminate_connections();
        delete e3_connector;
    }
}

E3Interface::E3Interface() {
    stop_event = false;
    e3_connector = E3Connector::setup_connector(E3LinkLayer::POSIX, E3TransportLayer::TCP);
    inbound_thread = std::thread(&E3Interface::inbound_connection, this);
}

void E3Interface::send_setup_request(int dappId, std::vector<long> *ranFunctions) {
    //std::cout << "Start setup request" << std::endl;
    std::vector<uint8_t> *payload = create_setup_request(dappId, ranFunctions);

    std::vector<uint8_t> *response = e3_connector->send_setup_request(payload);
    E3_PDU_t *pdu = e3_decode_E3_PDU(response->data(), response->size());
    if (pdu == nullptr) {
        std::cout << "Invalid setup response" << std::endl;
        return;
    }

    if (pdu->present == E3_PDU_PR_setupResponse) {
        E3_SetupResponse_t *setup_response = pdu->choice.setupResponse;
        long response_code = e3_parse_setup_response(setup_response);
        if (response_code == 0) {
            //std::cout << "Setup response received" << std::endl;
            setup_connections();
        } else {
            std::cout << "Setup response error: " + std::to_string(response_code) << std::endl;
            exit(1);
        }
    }
    else {
        std::cout << "Invalid setup response" << std::endl;
        exit(1);
    }

    e3_free_E3_PDU(pdu);
    delete payload;
}

void E3Interface::inbound_connection() {
    //std::cout << "Start inbound connection" << std::endl;
    e3_connector->setup_inbound_connection();
    //std::cout << "Start inbound loop" << std::endl;

    while (!stop_event) {
        struct CollectionsTimes *collect = new struct CollectionsTimes();
    
        std::vector<uint8_t> *data = e3_connector->receive(collect);
        if (data->empty()) {
            std::cout << "No data received, connection closed, end" << std::endl;
            exit(1);
        }

       //std::cout << "Received data size: " + std::to_string(data->size()) << std::endl;

        E3_PDU_t *pdu = e3_decode_E3_PDU(data->data(), data->size());
        if (pdu == nullptr) {
            std::cout << "Invalid setup response" << std::endl;
            return;
        }

        if (pdu->present == E3_PDU_PR_indicationMessage) {
            E3_IndicationMessage_t *e3_indication_message = pdu->choice.indicationMessage;
            std::vector<int8_t> *protocolData = new std::vector<int8_t>(
                e3_indication_message->protocolData.buf,
                e3_indication_message->protocolData.buf + e3_indication_message->protocolData.size);

            collect->end_receive_time = std::chrono::high_resolution_clock::now();
            collect->start_process_time = std::chrono::high_resolution_clock::now();

            handle_incoming_data(protocolData, collect);

            e3_free_E3_PDU(pdu);
            delete protocolData;
        } else {
            std::cout << "Unrecognized value" << std::endl;
            exit(1);
        }

        delete data;
    }

    std::cout << "Close inbound connection" << std::endl;
}

void E3Interface::outbound_connection() {
    //std::cout << "Start outbound connection" << std::endl;
    e3_connector->setup_outbound_connection();
    //std::cout << "Start outbound loop" << std::endl;

    std::tuple<ControlMessage, std::vector<uint8_t>*, struct CollectionsTimes*> *msg;
    struct CollectionsTimes *collect;

    while (!stop_event) {
        {
            std::unique_lock guard(outbound_queue_lock);
            //std::cout << "Outbound queue size: " << outbound_queue.size() << std::endl;
            if (outbound_queue.empty()) {
                outbound_queue_cv.wait(guard);
                continue;
            }
            msg = outbound_queue.front();
            outbound_queue.pop();
            collect = std::get<2>(*msg);
            collect->start_control_time = std::chrono::high_resolution_clock::now();
        }

        //std::cout << "Processing outbound message: " << msg->first << std::endl;
        if (std::get<0>(*msg) != ControlMessage::CONTROL) {
            std::cout << "Unrecognized outcomming type" << std::endl;
            exit(1);
        }

        std::vector<uint8_t> *payload = create_control_action(std::get<1>(*msg));
        collect->end_control_time = std::chrono::high_resolution_clock::now();

        e3_connector->send(payload);
        collect->end_deliver_time = std::chrono::high_resolution_clock::now();

        double collect_time_micros = std::chrono::duration<double, std::micro>(collect->end_receive_time - collect->start_receive_time).count();
        double process_time_micros = std::chrono::duration<double, std::micro>(collect->end_process_time - collect->start_process_time).count();
        double control_time_micros = std::chrono::duration<double, std::micro>(collect->end_control_time - collect->start_control_time).count();
        double deliver_time_micros = std::chrono::duration<double, std::micro>(collect->end_deliver_time - collect->start_deliver_time).count();

        //Tempo de fila mais o tempo de send
        deliver_time_micros -= control_time_micros;

        // Get current time
        auto now = std::chrono::system_clock::now();
        std::time_t currentTime = std::chrono::system_clock::to_time_t(now);

        // Format time as "YYYY-MM-DD HH:MM:SS"
        std::stringstream ss;
        ss << std::put_time(std::localtime(&currentTime), "%Y-%m-%d %H:%M:%S");

        std::string formattedTime = ss.str();
        std::cout << formattedTime << " ";

        std::cout << "Decoding time: " << std::llround(collect_time_micros) << " us, "
          << "Process time: " << std::llround(process_time_micros) << " us, "
          << "Enconding time: " << std::llround(control_time_micros) << " us, "
          << "Transmission time: " << std::llround(deliver_time_micros) << " us" << std::endl;
    
        delete payload;
        delete std::get<1>(*msg);
        delete collect;
        delete msg;
    }

    std::cout << "Close outbound connection" << std::endl;
}

void E3Interface::schedule_control(ControlMessage kind, std::vector<uint8_t>* payload, struct CollectionsTimes *collect) {
    //std::vector<uint8_t>* data = new std::vector<uint8_t>(*payload);
    {
        collect->end_process_time = std::chrono::high_resolution_clock::now();
        collect->start_deliver_time = std::chrono::high_resolution_clock::now();
        std::lock_guard guard(outbound_queue_lock);
        outbound_queue.push(new std::tuple<ControlMessage, std::vector<uint8_t>*, struct CollectionsTimes *>(kind, payload, collect));
    }
    outbound_queue_cv.notify_one();
    //std::cout << "Control message scheduled" << std::endl;
}

void E3Interface::terminate_connections() {
    //std::cout << "Stop event" << std::endl;
    stop_event = true;

    if (inbound_thread.joinable()) {
        inbound_thread.join();
    }

    if (outbound_thread.joinable()) {
        outbound_thread.join();
    }

    e3_connector->dispose();
}

void E3Interface::setup_connections() {
    outbound_thread = std::thread(&E3Interface::outbound_connection, this);
}

void E3Interface::set_callback(CallbackFunc callback) {
    this->callback_func = callback;
}

void E3Interface::handle_incoming_data(std::vector<int8_t>* data, struct CollectionsTimes *collect) {
    CallbackFunc callback_func = this->callback_func;
    if (callback_func) {
        callback_func(data, collect);
    }
    else {
        std::cout << "No callback function set" << std::endl;
    }
}

std::vector<uint8_t>* E3Interface::create_setup_request(int ranId, std::vector<long> *ranFunctions) {
    uint8_t buffer[4096];
    size_t buffer_size = sizeof(buffer);
    E3_PDU_t *pdu = e3_create_setup_request(ranId, (long*)ranFunctions->data(), ranFunctions->size());
    if (!pdu) {
        std::cout << "Invalid setup request" << std::endl;
        exit(1);
    }
    int ret = e3_encode_E3_PDU(pdu, buffer, &buffer_size);
    if (ret != 0) {
        std::cout << "Failed to encode setup request" << std::endl;
        exit(1);
    }
    e3_free_E3_PDU(pdu);
    std::vector<uint8_t>* vec = new std::vector<uint8_t>(buffer, buffer + buffer_size);
    return vec;
}

std::vector<uint8_t>* E3Interface::create_control_action(std::vector<uint8_t> *actionData) {
    //std::cout << "Creating control action" << std::endl;
    //std::cout << "Control action size: " + std::to_string(actionData->size()) << std::endl;
    uint8_t buffer[4096];
    size_t buffer_size = sizeof(buffer);
    E3_PDU_t *pdu = e3_create_control_action(actionData->data(), actionData->size());
    if (!pdu) {
        std::cout << "Invalid control action" << std::endl;
        exit(1);
    }
    int ret = e3_encode_E3_PDU(pdu, buffer, &buffer_size);
    if (ret != 0) {
        std::cout << "Failed to encode control action" << std::endl;
        exit(1);
    }
    e3_free_E3_PDU(pdu);
    std::vector<uint8_t>* vec = new std::vector<uint8_t>(buffer, buffer + buffer_size);
    return vec;
}
