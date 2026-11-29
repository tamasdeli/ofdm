
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "subcarrier_demapper_impl.h"

#include <gnuradio/io_signature.h>

#include <algorithm>
#include <stdexcept>

namespace gr {
namespace ofdm {

subcarrier_demapper::sptr subcarrier_demapper::make(
    int subcarrier_count)
{
    return gnuradio::make_block_sptr<subcarrier_demapper_impl>(
        subcarrier_count);
}

subcarrier_demapper_impl::subcarrier_demapper_impl(
    int subcarrier_count)
    : gr::sync_interpolator(
          "subcarrier_demapper",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * subcarrier_count),
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex)),
          subcarrier_count),
      d_subcarrier_count(subcarrier_count)
{
    if (subcarrier_count <= 0) {
        throw std::invalid_argument(
            "Subcarrier count must be positive");
    }
}

subcarrier_demapper_impl::~subcarrier_demapper_impl() = default;

int subcarrier_demapper_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    const int input_vectors =
        noutput_items / d_subcarrier_count;

    const int complex_count =
        input_vectors * d_subcarrier_count;

    std::copy_n(
        input,
        complex_count,
        output);

    return complex_count;
}

} // namespace ofdm
} // namespace gr
