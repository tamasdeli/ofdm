
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "cfo_corrector_impl.h"

#include <gnuradio/io_signature.h>
#include <pmt/pmt.h>

#include <cmath>
#include <complex>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace gr {
namespace ofdm {

// ------------------------------------------------------------
// Factory
// ------------------------------------------------------------

cfo_corrector::sptr cfo_corrector::make(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
{
    return gnuradio::make_block_sptr<cfo_corrector_impl>(
        fft_size,
        cp_length,
        symbols_per_frame);
}

// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------

cfo_corrector_impl::cfo_corrector_impl(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
    : gr::sync_block(
          "cfo_corrector",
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
                  (fft_size + cp_length) *
                  symbols_per_frame)),
      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbols_per_frame(symbols_per_frame),
      d_frame_length(
          (fft_size + cp_length) * symbols_per_frame)
{
    if (fft_size <= 0 ||
        cp_length < 0 ||
        symbols_per_frame <= 0) {
        throw std::invalid_argument(
            "cfo_corrector: invalid parameters");
    }

    // We handle tags explicitly.
    set_tag_propagation_policy(TPP_DONT);
}

// ------------------------------------------------------------
// Destructor
// ------------------------------------------------------------

cfo_corrector_impl::~cfo_corrector_impl() = default;

// ------------------------------------------------------------
// Work
// ------------------------------------------------------------

int cfo_corrector_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    const float pi = std::acos(-1.0f);

    const uint64_t input_start = nitems_read(0);

    std::vector<tag_t> tags;

    get_tags_in_range(
        tags,
        0,
        input_start,
        input_start +
            static_cast<uint64_t>(noutput_items),
        pmt::intern("payload_start"));

    std::size_t tag_index = 0;

    // --------------------------------------------------------
    // Process each frame
    // --------------------------------------------------------

    for (int frame = 0; frame < noutput_items; ++frame) {

        const uint64_t frame_offset =
            input_start + static_cast<uint64_t>(frame);

        // ----------------------------------------------------
        // 1. Find CFO tag
        // ----------------------------------------------------

        while (tag_index < tags.size() &&
               tags[tag_index].offset < frame_offset) {
            ++tag_index;
        }

        if (tag_index >= tags.size() ||
            tags[tag_index].offset != frame_offset) {
            throw std::runtime_error(
                "cfo_corrector: missing CFO tag");
        }

        if (!pmt::is_real(tags[tag_index].value)) {
            throw std::runtime_error(
                "cfo_corrector: CFO must be real");
        }

        const float normalized_cfo =
            static_cast<float>(
                pmt::to_double(tags[tag_index].value));

        if (!std::isfinite(normalized_cfo)) {
            throw std::runtime_error(
                "cfo_corrector: non-finite CFO");
        }

        ++tag_index;

        // ----------------------------------------------------
        // 2. Locate frame vector
        // ----------------------------------------------------

        const gr_complex* frame_input =
            input + frame * d_frame_length;

        gr_complex* frame_output =
            output + frame * d_frame_length;

        // ----------------------------------------------------
        // 3. Apply CFO correction
        // ----------------------------------------------------

        const float phase_increment =
            -2.0f * pi * normalized_cfo;

        for (int k = 0; k < d_frame_length; ++k) {

            const float phase =
                phase_increment * static_cast<float>(k);

            const gr_complex rotation(
                std::cos(phase),
                std::sin(phase));

            frame_output[k] =
                frame_input[k] * rotation;
        }
    }

    return noutput_items;
}

} // namespace ofdm
} // namespace gr
