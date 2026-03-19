#include <chrono>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#include <ctime>

#include "dapp.hpp"
#include "e3_interface.h"

E3Interface *e3_interface;
int count = 0;

void callback(std::vector<int8_t> *data, struct CollectionsTimes *collect) {
  count++;
  std::vector<int16_t> *v = reinterpret_cast<std::vector<int16_t> *>(data);

  //DappResult ret = get_iqs_from_ran(v, collect);
  std::vector<uint8_t> *prb_bytes = get_iqs_from_ran(v, collect);

  if (prb_bytes) {
   // auto start = std::chrono::high_resolution_clock::now();
    // e3_interface will free 'ret'
    e3_interface->schedule_control(CONTROL, prb_bytes, collect);

    //auto end_deliver = std::chrono::high_resolution_clock::now();
    //ret.times.deliver_time_micros =
    //    std::chrono::duration<double, std::micro>(end_deliver - start).count();
  }

  //std::cout << count << "," << ret.times.collect_time_micros << ","
  //          << ret.times.process_time_micros << ","
  //          << ret.times.control_time_micros << ","
  //          << ret.times.deliver_time_micros << std::endl;
}

int main() {
  e3_interface = new E3Interface();
  //std::cout << "#" << "," << "Collect data" << ","
  //          << "Process data" << ","
  //          << "Create control" << ","
  //          << "Deliver control" << std::endl;

  e3_interface->set_callback(callback);

  std::vector<long> ranFunctions;
  e3_interface->send_setup_request(1, &ranFunctions);
  std::this_thread::sleep_for(std::chrono::seconds(10000));
}
