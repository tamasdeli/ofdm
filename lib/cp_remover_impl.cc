
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "cp_remover_impl.h"

#include <gnuradio/io_signature.h>
#include <gnuradio/gr_complex.h>

#include <cstring>
#include <stdexcept>

namespace gr {
namespace ofdm {

// Factory
cp_remover::sptr cp_remover::make(
    int fft_size,
    int cp_length)
{
    return gnuradio::make_block_sptr<cp_remover_impl>(
        fft_size,
        cp_length);
}

// Constructor
cp_remover_impl::cp_remover_impl(
    int fft_size,
    int cp_length)
    : gr::sync_block(
          "cp_remover",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length)),
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * fft_size)),
      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbol_length(fft_size + cp_length)
{
    if (fft_size <= 0) {
        throw std::invalid_argument(
            "FFT size must be positive");
    }

    if (cp_length < 0 || cp_length > fft_size) {
        throw std::invalid_argument(
            "CP length must be between 0 and FFT size");
    }

    set_tag_propagation_policy(TPP_DONT);
}

// Destructor
cp_remover_impl::~cp_remover_impl() = default;

// Work
int cp_remover_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    for (int i = 0; i < noutput_items; ++i) {

        // Start of the current OFDM symbol.
        const gr_complex* input_symbol =
            input + i * d_symbol_length;

        // Skip the cyclic prefix.
        const gr_complex* useful_samples =
            input_symbol + d_cp_length;

        // Start of the output vector.
        gr_complex* output_symbol =
            output + i * d_fft_size;

        // Copy only the useful FFT samples.
        std::memcpy(
            output_symbol,
            useful_samples,
            sizeof(gr_complex) * d_fft_size);
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
