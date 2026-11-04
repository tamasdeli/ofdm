/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_PREAMBLE_DETECTOR_IMPL_H
#define INCLUDED_OFDM_PREAMBLE_DETECTOR_IMPL_H

#include <gnuradio/ofdm/preamble_detector.h>

namespace gr {
namespace ofdm {

class preamble_detector_impl : public preamble_detector
{
private:
    int d_fft_size;
    int d_half_size;

    float d_threshold;

    bool d_in_detection;
    int d_samples_since_detection;

public:
    preamble_detector_impl(int fft_size, float threshold);
    ~preamble_detector_impl();

    // Where all the action really happens
    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_PREAMBLE_DETECTOR_IMPL_H */
