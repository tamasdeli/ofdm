/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_PREAMBLE_DETECTOR_IMPL_H
#define INCLUDED_OFDM_PREAMBLE_DETECTOR_IMPL_H

#include <gnuradio/ofdm/preamble_detector.h>
#include <gnuradio/gr_complex.h>

#include <cstdint>
#include <deque>
#include <utility>

namespace gr {
namespace ofdm {

class preamble_detector_impl : public preamble_detector
{
private:
    int d_fft_size;
    int d_half_size;
    int d_cp_length;

    int d_delay_samples;
    int d_min_plateau_width;

    float d_threshold;

    int d_symbols_per_frame;

    bool d_in_detection;

    uint64_t d_plateau_start;
    uint64_t d_plateau_end;

    float d_plateau_cfo;

    bool d_have_last_preamble = false;

    uint64_t d_last_preamble_start = 0;

    std::deque<gr_complex> d_correlation_buffer;

    std::deque<std::pair<uint64_t, float>> d_metric_history;

    std::deque<gr_complex> d_delay_buffer;

    struct pending_tag_t {
        uint64_t offset;
        float cfo;
    };

    std::deque<pending_tag_t> d_pending_tags;

    uint64_t estimate_plateau_start(uint64_t search_start, uint64_t search_end) const;

public:
    preamble_detector_impl(
        int fft_size,
        int cp_length,
        int symbols_per_frame,
        float threshold);

    ~preamble_detector_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items) override;
};

} // namespace ofdm
} // namespace gr

#endif