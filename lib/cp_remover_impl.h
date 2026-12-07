/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_CP_REMOVER_IMPL_H
#define INCLUDED_OFDM_CP_REMOVER_IMPL_H

#include <gnuradio/ofdm/cp_remover.h>

namespace gr {
namespace ofdm {

// A az általános GNU blokkból leszármazó cp_remover-ből származik le az implementációs osztály
class cp_remover_impl : public cp_remover
{
private:
    int d_fft_size;
    int d_cp_length;
    int d_symbol_length;

public:
    cp_remover_impl(int fft_size, int cp_length);
    ~cp_remover_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items) override;
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_CP_REMOVER_IMPL_H */
