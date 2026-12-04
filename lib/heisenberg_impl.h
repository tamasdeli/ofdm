/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_HEISENBERG_IMPL_H
#define INCLUDED_OFDM_HEISENBERG_IMPL_H

#include <gnuradio/ofdm/heisenberg.h>
#include <gnuradio/fft/fft.h>
#include <gnuradio/gr_complex.h>

namespace gr {
namespace ofdm {

class heisenberg_impl : public heisenberg
{
private:
    int d_M;
    int d_N;
    int d_grid_size;

    float d_normalization;

    gr::fft::fft_complex_rev d_ifft;

    static int calculate_grid_size(int M, int N);

public:
    heisenberg_impl(int M, int N);

    ~heisenberg_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items
    ) override;
};

} // namespace ofdm
} // namespace gr

#endif