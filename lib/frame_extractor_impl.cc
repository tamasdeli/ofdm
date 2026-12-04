
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "frame_extractor_impl.h"

#include <gnuradio/io_signature.h>
#include <pmt/pmt.h>

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace gr {
namespace ofdm {

// ------------------------------------------------------------
// Factory
// ------------------------------------------------------------

frame_extractor::sptr frame_extractor::make(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
{
    return gnuradio::make_block_sptr<frame_extractor_impl>(
        fft_size,
        cp_length,
        symbols_per_frame
    );
}

// ------------------------------------------------------------
// Constructor
// ------------------------------------------------------------

frame_extractor_impl::frame_extractor_impl(
    int fft_size,
    int cp_length,
    int symbols_per_frame)
    : gr::block(
          "frame_extractor",

          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex)
          ),

          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex) *
                  (fft_size + cp_length) *
                  symbols_per_frame
          )
      ),

      d_state(State::SEARCHING),

      d_fft_size(fft_size),
      d_cp_length(cp_length),
      d_symbols_per_frame(symbols_per_frame),

      d_frame_length(
          (fft_size + cp_length) * symbols_per_frame
      ),

      d_samples_collected(0),

      d_frame_buffer(d_frame_length),

      d_frame_cfo(0.0f)
{
    if (fft_size <= 0 ||
        cp_length < 0 ||
        symbols_per_frame <= 0)
    {
        throw std::invalid_argument(
            "Invalid frame_extractor parameters"
        );
    }

    // Tags are handled explicitly by this block.
    set_tag_propagation_policy(TPP_DONT);
}

// ------------------------------------------------------------
// Destructor
// ------------------------------------------------------------

frame_extractor_impl::~frame_extractor_impl()
{
}

// ------------------------------------------------------------
// Forecast
// ------------------------------------------------------------

void frame_extractor_impl::forecast(
    int noutput_items,
    gr_vector_int& ninput_items_required)
{
    // Samples are buffered internally.
    ninput_items_required[0] = 1;
}

// ------------------------------------------------------------
// General Work
// ------------------------------------------------------------

int frame_extractor_impl::general_work(
    int noutput_items,
    gr_vector_int& ninput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    gr_complex* output =
        static_cast<gr_complex*>(output_items[0]);

    const int available_input = ninput_items[0];

    int consumed = 0;
    int produced = 0;

    // Absolute position of first input sample.
    const uint64_t absolute_start = nitems_read(0);

    // Find payload_start tags.
    std::vector<tag_t> tags;

    get_tags_in_range(
        tags,
        0,
        absolute_start,
        absolute_start + available_input,
        pmt::intern("payload_start")
    );

    std::size_t tag_index = 0;

    while (consumed < available_input &&
           produced < noutput_items)
    {
        const uint64_t current_offset =
            absolute_start +
            static_cast<uint64_t>(consumed);

        // ----------------------------------------------------
        // 1. SEARCHING
        // ----------------------------------------------------

        if (d_state == State::SEARCHING)
        {
            // Skip tags behind current position.
            while (tag_index < tags.size() &&
                   tags[tag_index].offset < current_offset)
            {
                ++tag_index;
            }

            if (tag_index >= tags.size())
            {
                consumed = available_input;
                break;
            }

            const tag_t& start_tag = tags[tag_index];

            const uint64_t next_tag_offset =
                start_tag.offset;

            const int samples_to_skip =
                static_cast<int>(
                    next_tag_offset - current_offset
                );

            consumed += samples_to_skip;

            // -----------------------------------------------
            // NEW: Read CFO from payload_start tag.
            // -----------------------------------------------

            if (!pmt::is_real(start_tag.value))
            {
                throw std::runtime_error(
                    "frame_extractor: payload_start "
                    "must contain a real CFO estimate"
                );
            }

            d_frame_cfo = static_cast<float>(
                pmt::to_double(start_tag.value)
            );

            // Start collecting frame samples.
            d_state = State::COLLECTING;
            d_samples_collected = 0;

            ++tag_index;

            continue;
        }

        // ----------------------------------------------------
        // 2. COLLECTING
        // ----------------------------------------------------

        if (d_state == State::COLLECTING)
        {
            const int samples_remaining =
                d_frame_length - d_samples_collected;

            const int input_remaining =
                available_input - consumed;

            const int samples_to_copy =
                std::min(
                    samples_remaining,
                    input_remaining
                );

            std::copy_n(
                input + consumed,
                samples_to_copy,
                d_frame_buffer.begin() + d_samples_collected
            );

            d_samples_collected += samples_to_copy;
            consumed += samples_to_copy;

            // ------------------------------------------------
            // 3. FRAME COMPLETE
            // ------------------------------------------------

            if (d_samples_collected == d_frame_length)
            {
                gr_complex* frame_output =
                    output + produced * d_frame_length;

                std::copy(
                    d_frame_buffer.begin(),
                    d_frame_buffer.end(),
                    frame_output
                );

                // --------------------------------------------
                // NEW: Attach CFO tag to output frame item.
                // --------------------------------------------

                const uint64_t frame_output_offset =
                    nitems_written(0) +
                    static_cast<uint64_t>(produced);

                add_item_tag(
                    0,
                    frame_output_offset,
                    pmt::intern("payload_start"),
                    pmt::from_float(d_frame_cfo)
                );

                ++produced;

                // Reset for next frame.
                d_state = State::SEARCHING;
                d_samples_collected = 0;
                d_frame_cfo = 0.0f;
            }
        }
    }

    consume_each(consumed);

    return produced;
}

} /* namespace ofdm */
} /* namespace gr */
