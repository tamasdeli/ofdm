
/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SUBCARRIER_DEMAPPER_H
#define INCLUDED_OFDM_SUBCARRIER_DEMAPPER_H

#include <gnuradio/ofdm/api.h>
#include <gnuradio/sync_interpolator.h>

namespace gr {
namespace ofdm {

class OFDM_API subcarrier_demapper
    : virtual public gr::sync_interpolator
{
public:
    typedef std::shared_ptr<subcarrier_demapper> sptr;

    static sptr make(int subcarrier_count);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_SUBCARRIER_DEMAPPER_H */
