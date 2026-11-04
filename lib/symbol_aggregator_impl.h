/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SYMBOL_AGGREGATOR_IMPL_H
#define INCLUDED_OFDM_SYMBOL_AGGREGATOR_IMPL_H

#include <gnuradio/ofdm/symbol_aggregator.h>

namespace gr {
namespace ofdm {

class symbol_aggregator_impl : public symbol_aggregator
{
private:
    int d_symbol_length;
    int d_symbols_per_group;

public:
    symbol_aggregator_impl(int symbol_length, int symbols_per_group);
    ~symbol_aggregator_impl();

    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_SYMBOL_AGGREGATOR_IMPL_H */
