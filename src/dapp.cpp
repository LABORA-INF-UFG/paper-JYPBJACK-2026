#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <fcntl.h>
#include <iostream>
#include <ratio>
#include <unistd.h>
#include <vector>

#include "../eigen/Eigen/Dense"
#include "dapp.hpp"


bool control = true;
int FFT_SIZE = 1536;
int Average_over_frames = 10;
int First_carrier_offset = 900;
int Num_car_prb = 12;
int prb_thrs = 100;
double noise_floor_threshold = 40.0;

Eigen::ArrayXd abs_iq_av = Eigen::ArrayXd::Zero(0);
int control_count = 1;

std::vector<uint8_t> * get_iqs_from_ran(const std::vector<int16_t> *data, struct CollectionsTimes *collect) {
  //auto start_collect = std::chrono::high_resolution_clock::now();

  if (data->empty()) {
    std::cerr << "Error: Empty data buffer!" << std::endl;
    return nullptr;
  }

  // Map raw uint16_t buffer to Eigen array
  Eigen::Map<const Eigen::Array<int16_t, Eigen::Dynamic, 1>> iq_arr(
      data->data(), data->size());

  //auto end_collect = std::chrono::high_resolution_clock::now();
  //result.times.collect_time_micros =
  //    std::chrono::duration<double, std::micro>(end_collect - start_collect)
  //        .count();

  if (control) {
    //auto start_process = std::chrono::high_resolution_clock::now();
    // Extract complex I/Q data
    Eigen::ArrayXd iq_real =
        iq_arr(Eigen::seq(0, Eigen::indexing::last, 2)).cast<double>();
    Eigen::ArrayXd iq_imag =
        iq_arr(Eigen::seq(1, Eigen::indexing::last, 2)).cast<double>();
    Eigen::ArrayXcd iq_comp = iq_real + std::complex<double>(0, 1) * iq_imag;

    // Compute absolute magnitude
    Eigen::ArrayXd abs_iq = iq_comp.abs();

    // Certifique-se de que abs_iq_av tem o mesmo tamanho que abs_iq antes da
    // soma
    if (abs_iq_av.size() != abs_iq.size()) {
      abs_iq_av.resize(abs_iq.size()); // Redimensiona antes da soma
    }
    abs_iq_av += abs_iq;
    control_count++;

    //auto end_process = std::chrono::high_resolution_clock::now();
    //result.times.process_time_micros =
    //    std::chrono::duration<double, std::micro>(end_process - start_process)
    //        .count();

    if (control_count == Average_over_frames) {
      auto start_control = std::chrono::high_resolution_clock::now();
      // Compute log-scale magnitude (dB)
      Eigen::ArrayXd abs_iq_av_db =
          20 * ((abs_iq_av / Average_over_frames) + 1).log10();

      Eigen::ArrayXd abs_iq_av_db_offset_correct(FFT_SIZE);

      // Copia a parte de [first_carrier_offset:fft_size] para o início do
      // resultado
      abs_iq_av_db_offset_correct.head(FFT_SIZE - First_carrier_offset) =
          abs_iq_av_db.segment(First_carrier_offset,
                               FFT_SIZE - First_carrier_offset);
      // Copia a parte de [0:first_carrier_offset] para o final do resultado
      abs_iq_av_db_offset_correct.tail(First_carrier_offset) =
          abs_iq_av_db.head(First_carrier_offset);

      // Identify subcarriers exceeding threshold
      std::vector<int> blklist_sub_carrier;
      for (int i = 0; i < FFT_SIZE; i++) {
        if (abs_iq_av_db_offset_correct(i) > noise_floor_threshold) {
          blklist_sub_carrier.push_back(i);
        }
      }

      std::sort(blklist_sub_carrier.begin(), blklist_sub_carrier.end());

      // Compute PRB blacklist
      std::vector<uint16_t> prb_blk_list;
      for (auto &sc : blklist_sub_carrier) {
        uint16_t prb = static_cast<uint16_t>(std::floor(sc / Num_car_prb));
        if (std::find(prb_blk_list.begin(), prb_blk_list.end(), prb) ==
            prb_blk_list.end()) {
          prb_blk_list.push_back(prb);
        }
      }

      // Filter PRBs above threshold
      std::vector<uint16_t> prb_filtered;
      for (auto prb : prb_blk_list) {
        if (prb > prb_thrs) {
          prb_filtered.push_back(prb);
        }
      }

      // Convert PRB list to big-endian byte format
      auto prb_bytes = new std::vector<uint8_t>();
      uint16_t size = prb_filtered.size();
      prb_bytes->push_back(size & 0xFF);
      prb_bytes->push_back((size >> 8) & 0xFF);
      for (auto prb : prb_filtered) {
        prb_bytes->push_back((prb >> 8) & 0xFF);
        prb_bytes->push_back(prb & 0xFF);
      }

      // Reset variables
      abs_iq_av = Eigen::ArrayXd::Zero(FFT_SIZE);
      control_count = 1;

      //auto end_control = std::chrono::high_resolution_clock::now();
      //result.times.control_time_micros =
      //    std::chrono::duration<double, std::micro>(end_control - start_control)
      //        .count();

      return prb_bytes;
    }
  }
  return nullptr;
}
