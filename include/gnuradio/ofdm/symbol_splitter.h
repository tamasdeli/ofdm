
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SYMBOL_SPLITTER_H
#define INCLUDED_OFDM_SYMBOL_SPLITTER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_interpolator.h>
#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API symbol_splitter : virtual public gr::sync_interpolator
{
public:
    typedef std::shared_ptr<symbol_splitter> sptr;

    static sptr make(
        int fft_size,
        int cp_length,
        int symbols_per_frame);
};

} // namespace ofdm
} // namespace gr

#endif
