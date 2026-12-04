/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_ISFFT_IMPL_H
#define INCLUDED_OFDM_ISFFT_IMPL_H

#include <gnuradio/ofdm/isfft.h>
#include <gnuradio/fft/fft.h>
#include <gnuradio/gr_complex.h>

#include <vector>

namespace gr {
namespace ofdm {

class isfft_impl : public isfft
{
private:

    int d_M;
    int d_N;

    int d_grid_size;

    float d_normalization;

    /*
     * FFT objects
     */

    gr::fft::fft_complex_rev d_doppler_ifft;

    gr::fft::fft_complex_fwd d_delay_fft;

    /*
     * Intermediate matrix
     */

    std::vector<gr_complex> d_intermediate;

    /*
     * Parameter validation
     */

    static int calculate_grid_size(int M, int N);

public:

    isfft_impl(int M, int N);

    ~isfft_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items
    ) override;
};

} // namespace ofdm
} // namespace gr

#endif