
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_PREAMBLE_DETECTOR_H
#define INCLUDED_OFDM_PREAMBLE_DETECTOR_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>

#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API preamble_detector : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<preamble_detector> sptr;

static sptr make(int fft_size,
                 int cp_length,
                 int symbols_per_frame,
                 float threshold);
};

} // namespace ofdm
} // namespace gr

#endif
