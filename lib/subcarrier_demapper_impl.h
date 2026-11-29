
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SUBCARRIER_DEMAPPER_IMPL_H
#define INCLUDED_OFDM_SUBCARRIER_DEMAPPER_IMPL_H

#include <gnuradio/ofdm/subcarrier_demapper.h>

namespace gr {
namespace ofdm {

class subcarrier_demapper_impl
    : public subcarrier_demapper
{
private:
    int d_subcarrier_count;

public:
    subcarrier_demapper_impl(int subcarrier_count);

    ~subcarrier_demapper_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items) override;
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_SUBCARRIER_DEMAPPER_IMPL_H */
