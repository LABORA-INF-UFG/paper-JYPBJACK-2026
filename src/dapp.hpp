#ifndef DAPP_H
#define DAPP_H

#include <cstdint>
#include <vector>

struct ExecutionTimes {
  double collect_time_micros;
  double process_time_micros;
  double control_time_micros;
  double deliver_time_micros;
};

struct DappResult {
  std::vector<uint8_t> *prb_bytes;
  ExecutionTimes times;
};

struct CollectionsTimes {
  std::chrono::time_point<std::chrono::high_resolution_clock> start_receive_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> end_receive_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> start_process_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> end_process_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> start_control_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> end_control_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> start_deliver_time;
  std::chrono::time_point<std::chrono::high_resolution_clock> end_deliver_time;
};

std::vector<uint8_t> *get_iqs_from_ran(const std::vector<int16_t> *data, struct CollectionsTimes *collect);

#endif
