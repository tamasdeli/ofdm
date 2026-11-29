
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

    bool d_in_detection;
    uint64_t d_plateau_start;
    uint64_t d_plateau_end;

    // Input samples used for Schmidl-Cox correlation.
    std::deque<gr_complex> d_correlation_buffer;

    // Delayed complex output stream.
    std::deque<gr_complex> d_delay_buffer;

    // Absolute output offsets awaiting a payload_start tag.
    std::deque<uint64_t> d_pending_tags;

public:
    preamble_detector_impl(
        int fft_size,
        int cp_length,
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
