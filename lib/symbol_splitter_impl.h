
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SYMBOL_SPLITTER_IMPL_H
#define INCLUDED_OFDM_SYMBOL_SPLITTER_IMPL_H

#include <gnuradio/ofdm/symbol_splitter.h>

namespace gr {
namespace ofdm {

class symbol_splitter_impl : public symbol_splitter
{
private:
    int d_fft_size;
    int d_cp_length;
    int d_symbols_per_frame;

    int d_symbol_length;
    int d_frame_length;

public:
    symbol_splitter_impl(
        int fft_size,
        int cp_length,
        int symbols_per_frame);

    ~symbol_splitter_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items) override;
};

} // namespace ofdm
} // namespace gr

#endif
