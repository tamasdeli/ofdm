/* -*- c++ -*- */
/*
 * Copyright 2026 Tamas Deli.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_OFDM_SUBCARRIER_MAPPER_H
#define INCLUDED_OFDM_SUBCARRIER_MAPPER_H

#include <gnuradio/block.h>
#include <gnuradio/ofdm/api.h>

namespace gr {
namespace ofdm {

/*
 * A subcarrier mapper egy item-be rendezi a kiszámolt QAM szimbólumokat, mint komplex számokat.
 * TODO: pilot elhelyezésével lehetne equalization
 */

class OFDM_API subcarrier_mapper : virtual public gr::block
{
public:
    typedef std::shared_ptr<subcarrier_mapper> sptr;
    static sptr make(int subcarrier_count);
};

} // namespace ofdm
} // namespace gr

#endif /* INCLUDED_OFDM_SUBCARRIER_MAPPER_H */
