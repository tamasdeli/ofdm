/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_DD_CHANNEL_EQUALIZER_H
#define INCLUDED_OFDM_DD_CHANNEL_EQUALIZER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_block.h>
#include <memory>

namespace gr {
namespace ofdm {

class OFDM_API dd_channel_equalizer
    : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<dd_channel_equalizer> sptr;

    static sptr make(
        int M,
        int N,
        int pilot_delay,
        int pilot_doppler,
        int guard_delay,
        int guard_doppler,
        float pilot_amplitude
    );
};

}
}

#endif