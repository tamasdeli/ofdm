/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "preamble_detector_impl.h"
#include <gnuradio/io_signature.h>

namespace gr {
namespace ofdm {

preamble_detector::sptr preamble_detector::make(
    int fft_size,
    float threshold)
{
    return gnuradio::make_block_sptr<preamble_detector_impl>(
        fft_size,
        threshold
    );
}


preamble_detector_impl::preamble_detector_impl(
    int fft_size,
    float threshold)
    : gr::sync_block(
          "preamble_detector",
          gr::io_signature::make(
              1,
              1,
              sizeof(gr_complex)
          ),
          gr::io_signature::makev(
              3,
              3,
              std::vector<int>{
                  sizeof(float),
                  sizeof(float),
                  sizeof(uint8_t)
              }
          )
      ),
      d_fft_size(fft_size),
      d_half_size(fft_size / 2),
      d_threshold(threshold),
      d_in_detection(false),
      d_samples_since_detection(0)
{
    if (fft_size < 4 || fft_size % 2 != 0) {
        throw std::invalid_argument(
            "FFT size must be even and >= 4"
        );
    }

    if (threshold <= 0.0f || threshold >= 1.0f) {
        throw std::invalid_argument(
            "Threshold must be between 0 and 1"
        );
    }

    set_history(fft_size);
}


preamble_detector_impl::~preamble_detector_impl()
{
}


int preamble_detector_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items)
{
    const gr_complex* input =
        static_cast<const gr_complex*>(input_items[0]);

    float* metric_output =
        static_cast<float*>(output_items[0]);

    float* cfo_output =
        static_cast<float*>(output_items[1]);

    uint8_t* sync_output =
        static_cast<uint8_t*>(output_items[2]);

    const int L = d_half_size;

    const float epsilon = 1e-12f;

    const float pi = 3.14159265358979323846f;

    for (int i = 0; i < noutput_items; ++i)
    {
        std::complex<float> P(0.0f, 0.0f);

        float R = 0.0f;

        // Calculate correlation and energy.
        for (int m = 0; m < L; ++m)
        {
            const gr_complex a = input[i + m];

            const gr_complex b = input[i + m + L];

            P += std::conj(a) * b;

            R += std::norm(b);
        }

        // Schmidl-Cox metric.
        const float metric =
            std::norm(P) / (R * R + epsilon);

        metric_output[i] = metric;

        const float normalized_cfo =
            std::arg(P) / (2.0f * pi * L);

        cfo_output[i] = normalized_cfo;

        sync_output[i] = 0;

        // Threshold detection.
        if (metric >= d_threshold)
        {
            if (!d_in_detection)
            {
                sync_output[i] = 1;

                d_in_detection = true;

                d_samples_since_detection = 0;
            }
        }
        else
        {
            d_in_detection = false;
        }

        ++d_samples_since_detection;
    }

    return noutput_items;
}

} /* namespace ofdm */
} /* namespace gr */
