#ifndef INCLUDED_OFDM_DD_CHANNEL_EQUALIZER_IMPL_H
#define INCLUDED_OFDM_DD_CHANNEL_EQUALIZER_IMPL_H

#include <gnuradio/ofdm/dd_channel_equalizer.h>
#include <gnuradio/gr_complex.h>

namespace gr {
namespace ofdm {

class dd_channel_equalizer_impl
    : public dd_channel_equalizer
{
private:
    int d_M;
    int d_N;
    int d_grid_size;

    int d_pilot_delay;
    int d_pilot_doppler;

    int d_guard_delay;
    int d_guard_doppler;

    float d_pilot_amplitude;

    int d_estimated_delay;
    int d_estimated_doppler;

    gr_complex d_channel_gain;

    int wrap(int index, int size) const;

    gr_complex phase_factor(
        int k,
        int l
    ) const;

    bool estimate_channel(
        const gr_complex* in
    );

    void equalize(
        const gr_complex* in,
        gr_complex* out
    );

public:
    dd_channel_equalizer_impl(
        int M,
        int N,
        int pilot_delay,
        int pilot_doppler,
        int guard_delay,
        int guard_doppler,
        float pilot_amplitude
    );

    ~dd_channel_equalizer_impl() override;

    int work(
        int noutput_items,
        gr_vector_const_void_star& input_items,
        gr_vector_void_star& output_items
    ) override;
};

}
}

#endif