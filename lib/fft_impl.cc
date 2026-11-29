
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "fft_impl.h"

#include <gnuradio/io_signature.h>
#include <algorithm>
#include <stdexcept>

namespace gr {
namespace ofdm {

// Factory
fft::sptr fft::make(int fft_size)
{
    return gnuradio::make_block_sptr<fft_impl>(fft_size);
}

// Constructor
fft_impl::fft_impl(int fft_size)
    : gr::sync_block(
          "fft",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * fft_size),
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) * fft_size)),
      d_fft_size(fft_size)
{
    if (fft_size <= 0) {
        throw std::invalid_argument(
            "FFT size must be positive");
    }

    d_fft =
        std::make_unique<gr::fft::fft_complex_fwd>(
            fft_size);
}

// Destructor
fft_impl::~fft_impl() = default;

// Work
int fft_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input_buffer =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output_buffer =
        static_cast<gr_complex*>(output_items[0]);

    for (int i = 0; i < noutput_items; ++i) {

        // Current input OFDM symbol.
        const gr_complex* input_vector =
            input_buffer + i * d_fft_size;

        // Current output frequency-domain vector.
        gr_complex* output_vector =
            output_buffer + i * d_fft_size;

        // Copy time-domain samples into FFT buffer.
        std::copy_n(
            input_vector,
            d_fft_size,
            d_fft->get_inbuf());

        // Execute forward FFT.
        d_fft->execute();

        // Copy frequency-domain samples to output.
        std::copy_n(
            d_fft->get_outbuf(),
            d_fft_size,
            output_vector);
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
