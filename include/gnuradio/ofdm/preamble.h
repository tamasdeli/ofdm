/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_PREAMBLE_H
#define INCLUDED_OFDM_PREAMBLE_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace ofdm {

// A preamble az általános blokkból származik le
class OFDM_API preamble : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<preamble> sptr;
    static sptr make(int fft_size, int cp_length, int symbols_per_frame);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_PREAMBLE_H */
