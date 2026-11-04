/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SYMBOL_AGGREGATOR_H
#define INCLUDED_OFDM_SYMBOL_AGGREGATOR_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_decimator.h>

namespace gr {
namespace ofdm {

class OFDM_API symbol_aggregator : virtual public gr::sync_decimator
{
public:
    typedef std::shared_ptr<symbol_aggregator> sptr;
    static sptr make(int symbol_length, int symbols_per_group);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_SYMBOL_AGGREGATOR_H */
