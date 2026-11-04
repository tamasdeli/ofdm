/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "symbol_aggregator_impl.h"
#include <gnuradio/io_signature.h>

namespace gr {
namespace ofdm {


symbol_aggregator::sptr symbol_aggregator::make(int symbol_length, int symbols_per_group)
{
    return gnuradio::make_block_sptr<symbol_aggregator_impl>(symbol_length,
                                                             symbols_per_group);
}

symbol_aggregator_impl::symbol_aggregator_impl(
    int symbol_length,
    int symbols_per_group)
    : gr::sync_decimator(
          "symbol_aggregator",
          gr::io_signature::make(
              1, 1, sizeof(gr_complex) * symbol_length),
          gr::io_signature::make(
              1, 1, sizeof(gr_complex) * symbol_length * symbols_per_group),
          symbols_per_group)
{
    d_symbol_length = symbol_length;
    d_symbols_per_group = symbols_per_group;
}

symbol_aggregator_impl::~symbol_aggregator_impl() {}

int symbol_aggregator_impl::work(int noutput_items,
                                 gr_vector_const_void_star& input_items,
                                 gr_vector_void_star& output_items)
{
    const gr_complex* in =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* out =
        static_cast<gr_complex*>(output_items[0]);

    const size_t total_samples =
        static_cast<size_t>(noutput_items) *
        d_symbol_length * d_symbols_per_group;

    std::copy(in, in + total_samples, out);

    return noutput_items;
}

} /* namespace ofdm */
} /* namespace gr */
