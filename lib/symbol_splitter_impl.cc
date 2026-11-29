
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "symbol_splitter_impl.h"

#include <gnuradio/io_signature.h>
#include <gnuradio/gr_complex.h>

#include <cstring>
#include <stdexcept>

namespace gr {
namespace ofdm {

// Factory
symbol_splitter::sptr symbol_splitter::make(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
{
    return gnuradio::make_block_sptr<symbol_splitter_impl>(
        fft_size,
        cp_length,
        symbols_per_frame);
}

// Constructor
symbol_splitter_impl::symbol_splitter_impl(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
    : gr::sync_interpolator(
          "symbol_splitter",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) *
                  symbols_per_frame),
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length)),
          symbols_per_frame),
      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbols_per_frame(symbols_per_frame),
      d_symbol_length(fft_size + cp_length),
      d_frame_length(
          (fft_size + cp_length) * symbols_per_frame)
{
    if (fft_size <= 0) {
        throw std::invalid_argument(
            "FFT size must be positive");
    }

    if (cp_length < 0) {
        throw std::invalid_argument(
            "CP length cannot be negative");
    }

    if (symbols_per_frame <= 0) {
        throw std::invalid_argument(
            "Symbols per frame must be positive");
    }

    // The output is a newly organized vector stream.
    set_tag_propagation_policy(TPP_DONT);
}

// Destructor
symbol_splitter_impl::~symbol_splitter_impl() = default;

// Work
int symbol_splitter_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    // GNU Radio's sync_interpolator scheduler requests
    // a multiple of the interpolation factor.
    const int input_frames =
        noutput_items / d_symbols_per_frame;

    const std::size_t samples_to_copy =
        static_cast<std::size_t>(input_frames) *
        static_cast<std::size_t>(d_frame_length);

    std::memcpy(
        output,
        input,
        samples_to_copy * sizeof(gr_complex));

    return input_frames * d_symbols_per_frame;
}

} // namespace ofdm
} // namespace gr
