#include "dd_channel_equalizer_impl.h"

#include <gnuradio/io_signature.h>
#include <cmath>
#include <complex>
#include <algorithm>
#include <stdexcept>
#include <limits>

namespace gr {
namespace ofdm {

static int checked_grid_size(int M, int N)
{
    if (M <= 0 || N <= 0 ||
        M > std::numeric_limits<int>::max() / N)
    {
        throw std::invalid_argument(
            "Invalid grid dimensions"
        );
    }

    return M * N;
}

dd_channel_equalizer::sptr
dd_channel_equalizer::make(
    int M,
    int N,
    int pilot_delay,
    int pilot_doppler,
    int guard_delay,
    int guard_doppler,
    float pilot_amplitude
)
{
    return gnuradio::make_block_sptr<
        dd_channel_equalizer_impl
    >(
        M,
        N,
        pilot_delay,
        pilot_doppler,
        guard_delay,
        guard_doppler,
        pilot_amplitude
    );
}

dd_channel_equalizer_impl::
dd_channel_equalizer_impl(
    int M,
    int N,
    int pilot_delay,
    int pilot_doppler,
    int guard_delay,
    int guard_doppler,
    float pilot_amplitude
)
    : gr::sync_block(
        "dd_channel_equalizer",
        gr::io_signature::make(
            1, 1, sizeof(gr_complex)
                * checked_grid_size(M, N)
        ),
        gr::io_signature::make(
            1, 1, sizeof(gr_complex)
                * checked_grid_size(M, N)
        )
    ),
    d_M(M),
    d_N(N),
    d_grid_size(checked_grid_size(M, N)),
    d_pilot_delay(pilot_delay),
    d_pilot_doppler(pilot_doppler),
    d_guard_delay(guard_delay),
    d_guard_doppler(guard_doppler),
    d_pilot_amplitude(pilot_amplitude),
    d_estimated_delay(0),
    d_estimated_doppler(0),
    d_channel_gain(1.0f, 0.0f)
{
    if (
        pilot_delay < 0 || pilot_delay >= M ||
        pilot_doppler < 0 || pilot_doppler >= N ||
        guard_delay < 0 || guard_delay >= M / 2 ||
        guard_doppler < 0 || guard_doppler >= N / 2 ||
        !std::isfinite(pilot_amplitude) ||
        pilot_amplitude <= 0.0f
    )
    {
        throw std::invalid_argument(
            "Invalid pilot configuration"
        );
    }
}

dd_channel_equalizer_impl::
~dd_channel_equalizer_impl()
{
}

int dd_channel_equalizer_impl::wrap(
    int index,
    int size
) const
{
    return ((index % size) + size) % size;
}

gr_complex dd_channel_equalizer_impl::phase_factor(int k, int l) const
{
    constexpr float two_pi = 6.28318530717958647692f;

    float phase = two_pi * static_cast<float>(d_estimated_doppler) * static_cast<float>(l - d_estimated_delay) / static_cast<float>(d_grid_size);

    if (l < d_estimated_delay)
    {
        phase -= two_pi * static_cast<float>(k - d_estimated_doppler) / static_cast<float>(d_N);
    }

    return std::polar(1.0f, phase);
}

//                      DELAY (l)
//                 <------ M = 6 ------>
//
//            l=0   l=1   l=2   l=3   l=4   l=5
//          +-----+-----+-----+-----+-----+-----+
//      k=0 |  0  |  1  |  2  |  3  |  4  |  5  |  ^
//          +-----+-----+-----+-----+-----+-----+  |
//      k=1 |  6  |  7  |  8  |  9  | 10  | 11  |  |
//          +-----+-----+-----+-----+-----+-----+  |
//      k=2 | 12  | 13  | 14  | 15  | 16  | 17  | N = 5
//          +-----+-----+-----+-----+-----+-----+  |
//      k=3 | 18  | 19  | 20  | 21  | 22  | 23  |  |
//          +-----+-----+-----+-----+-----+-----+  |
//      k=4 | 24  | 25  | 26  | 27  | 28  | 29  |  v
//          +-----+-----+-----+-----+-----+-----+
//
//          DOPPLER (k)
bool dd_channel_equalizer_impl::estimate_channel(const gr_complex* in)
{
    float max_power = 0.0f; // Az eddig talált legnagyobb teljesítmény változója

    int best_delay = 0; // A pilothoz képesti relatív koordináták
    int best_doppler = 0;

    gr_complex received_pilot(0.0f, 0.0f); // A talált pilot értéke lesz

    // Ha a doppler guard 2 akkor -2-től 2-ig megyünk
    for (int dk = -d_guard_doppler; dk <= d_guard_doppler; dk++)
    {
        for (int dl = 0; dl <= d_guard_delay; dl++)
        {
            // Ha kicsúsznánk a mátrix szélére akkor visszatérünk, ez gyakorlatilag a jelenlegi
            // esetben, mivel csak a guard részt nézzük nem történhet meg.
            int k = wrap(d_pilot_doppler + dk, d_N);
            int l = wrap(d_pilot_delay + dl, d_M);

            gr_complex value = in[k * d_M + l];

            float power = std::norm(value); // abszolút érték négyzet

            if (power > max_power)
            {
                max_power = power;

                best_doppler = dk;
                best_delay = dl;

                received_pilot = value;
            }
        }
    }

    // Nem találtunk pilot-ot
    if (max_power < 1e-12f)
    {
        return false;
    }

    d_estimated_doppler = best_doppler;
    d_estimated_delay = best_delay;

    int received_k = wrap(d_pilot_doppler + best_doppler, d_N); // Abszolút hely a mátrixban a pilotra
    int received_l = wrap(d_pilot_delay + best_delay, d_M);

    gr_complex pilot_phase = phase_factor(received_k, received_l); // Korrekció koordináta függő fázissal

    d_channel_gain = received_pilot / (d_pilot_amplitude * pilot_phase);

    return std::norm(d_channel_gain) > 1e-12f; // Csak akkor sikeres a pilot keresés, ha kiszámolt channel gain nem nagyon kicsi
}

/*
 * Delay-Doppler equalization
 */
void dd_channel_equalizer_impl::equalize(
    const gr_complex* in,
    gr_complex* out
)
{
    for (int k = 0; k < d_N; k++)
    {
        for (int l = 0; l < d_M; l++)
        {
            int received_k = wrap(
                k + d_estimated_doppler,
                d_N
            );

            int received_l = wrap(
                l + d_estimated_delay,
                d_M
            );

            gr_complex received_value =
                in[received_k * d_M + received_l];

            gr_complex correction =
                d_channel_gain *
                phase_factor(
                    received_k,
                    received_l
                );

            out[k * d_M + l] =
                received_value / correction;
        }
    }
}

int dd_channel_equalizer_impl::work(
    int noutput_items,
    gr_vector_const_void_star& input_items,
    gr_vector_void_star& output_items
)
{
    const gr_complex* in =
        static_cast<const gr_complex*>(
            input_items[0]
        );

    gr_complex* out =
        static_cast<gr_complex*>(
            output_items[0]
        );

    for (int i = 0; i < noutput_items; i++)
    {
        const gr_complex* frame_in =
            in + i * d_grid_size;

        gr_complex* frame_out =
            out + i * d_grid_size;

        if (estimate_channel(frame_in))
        {
            equalize(frame_in, frame_out);
        }
        else
        {
            std::fill_n(
                frame_out,
                d_grid_size,
                gr_complex(0.0f, 0.0f)
            );
        }
    }

    return noutput_items;
}

}
}