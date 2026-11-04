/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_PREAMBLE_IMPL_H
#define INCLUDED_OFDM_PREAMBLE_IMPL_H

#include <gnuradio/ofdm/preamble.h>
#include <vector>

namespace gr {
namespace ofdm {

class preamble_impl : public preamble
{
private:
    int d_fft_size;
    int d_cp_length;
    int d_frame_length;
    int d_preamble_length;

    std::vector<gr_complex> d_preamble;
    void generate_preamble();

public:
    preamble_impl(int fft_size, int cp_length, int symbols_per_frame);
    ~preamble_impl();

    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_PREAMBLE_IMPL_H */
