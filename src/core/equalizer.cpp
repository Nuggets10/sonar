#include "core/equalizer.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstring>

namespace
{
    constexpr ma_uint32 BAND_COUNT = 5;
    constexpr double Q_FACTOR = 0.2;
    constexpr int MIN_GAIN_DB = -15;
    constexpr int MAX_GAIN_DB = 15;

    constexpr double BAND_FREQUENCIES[BAND_COUNT] =
    {
        60.0,
        230.0,
        910.0,
        3600.0,
        14000.0
    };

    constexpr int GAINS_DB[BAND_COUNT] =
    {
        0, 0, 0, 0, 0
    };

    struct EqualizerNode
    {
        ma_node_base base;
        ma_peak2 filters[BAND_COUNT];
        ma_uint32 channels = 0;
        ma_uint32 sampleRate = 0;
        ma_uint32 initializedFilterCount = 0;

        // Read/written only by the audio thread after initialization.
        int appliedGainsDb[BAND_COUNT] = {};
    };

    static EqualizerNode g_equalizer{};
    static bool g_nodeInitialized = false;

    // The UI thread writes these values the audio callback reads them. Keeping the values atomic avoids a data race between those threads.
    static std::atomic<int> g_requestedGainsDb[BAND_COUNT] =
    {
        ATOMIC_VAR_INIT(GAINS_DB[0]),
        ATOMIC_VAR_INIT(GAINS_DB[1]),
        ATOMIC_VAR_INIT(GAINS_DB[2]),
        ATOMIC_VAR_INIT(GAINS_DB[3]),
        ATOMIC_VAR_INIT(GAINS_DB[4])
    };

    int clampGain(int gainDb)
    {
        return std::max(MIN_GAIN_DB, std::min(gainDb, MAX_GAIN_DB));
    }

    ma_peak2_config makeFilterConfig(ma_uint32 band, int gainDb)
    {
        const double maxFrequency = static_cast<double>(g_equalizer.sampleRate) * 0.45;
        const double frequency = std::min(BAND_FREQUENCIES[band], maxFrequency);

        return ma_peak2_config_init(
                   ma_format_f32,
                   g_equalizer.channels,
                   g_equalizer.sampleRate,
                   static_cast<double>(gainDb),
                   Q_FACTOR,
                   frequency
               );
    }

    void uninitFilters()
    {
        while (g_equalizer.initializedFilterCount > 0)
        {
            --g_equalizer.initializedFilterCount;
            ma_peak2_uninit(
                &g_equalizer.filters[g_equalizer.initializedFilterCount],
                nullptr
            );
        }

        g_equalizer.channels = 0;
        g_equalizer.sampleRate = 0;
    }

    void equalizerProcess(
        ma_node* node,
        const float **framesIn,
        ma_uint32* frameCountIn,
        float **framesOut,
        ma_uint32* frameCountOut)
    {
        auto* eq = reinterpret_cast<EqualizerNode *>(node);

        if (framesIn[0] == nullptr || framesOut[0] == nullptr)
        {
            frameCountIn[0] = 0;
            frameCountOut[0] = 0;
            return;
        }

        const ma_uint32 frameCount = std::min(frameCountIn[0], frameCountOut[0]);

        if (frameCount == 0)
        {
            frameCountIn[0] = 0;
            frameCountOut[0] = 0;
            return;
        }

        const size_t sampleCount =
            static_cast<size_t>(frameCount) * static_cast<size_t>(eq->channels);

        std::memcpy(
            framesOut[0],
            framesIn[0],
            sampleCount * sizeof(float)
        );

        for (ma_uint32 band = 0; band < BAND_COUNT; ++band)
        {
            const int requestedGain = clampGain(
                                          g_requestedGainsDb[band].load(std::memory_order_relaxed)
                                      );

            if (requestedGain != eq->appliedGainsDb[band])
            {
                const ma_peak2_config config = makeFilterConfig(band, requestedGain);

                if (ma_peak2_reinit(&config, &eq->filters[band]) == MA_SUCCESS)
                {
                    eq->appliedGainsDb[band] = requestedGain;
                }
            }

            ma_peak2_process_pcm_frames(
                &eq->filters[band],
                framesOut[0],
                framesOut[0],
                frameCount
            );
        }

        frameCountIn[0] = frameCount;
        frameCountOut[0] = frameCount;
    }

    ma_node_vtable g_equalizerVTable =
    {
        equalizerProcess,
        nullptr,
        1,
        1,
        0
    };
}

ma_result initEqualizer(ma_engine* engine)
{
    if (engine == nullptr)
    {
        return MA_INVALID_ARGS;
    }

    if (g_nodeInitialized)
    {
        return MA_SUCCESS;
    }

    g_equalizer.channels = ma_engine_get_channels(engine);
    g_equalizer.sampleRate = ma_engine_get_sample_rate(engine);

    if (g_equalizer.channels == 0 || g_equalizer.sampleRate == 0)
    {
        return MA_INVALID_ARGS;
    }

    // Build the five peaking EQ filters.
    for (ma_uint32 band = 0; band < BAND_COUNT; ++band)
    {
        const int initialGain = clampGain(
                                    g_requestedGainsDb[band].load(std::memory_order_relaxed)
                                );
        const ma_peak2_config filterConfig = makeFilterConfig(band, initialGain);

        const ma_result result = ma_peak2_init(
                                     &filterConfig,
                                     nullptr,
                                     &g_equalizer.filters[band]
                                 );

        if (result != MA_SUCCESS)
        {
            uninitFilters();
            return result;
        }

        g_equalizer.appliedGainsDb[band] = initialGain;
        ++g_equalizer.initializedFilterCount;
    }

    // The engine node graph processes float32 audio. Both buses use the engine's channel count so the sound can be connected without conversion.
    const ma_uint32 inputChannels[1] = { g_equalizer.channels };
    const ma_uint32 outputChannels[1] = { g_equalizer.channels };

    ma_node_config nodeConfig = ma_node_config_init();
    nodeConfig.vtable = &g_equalizerVTable;
    nodeConfig.pInputChannels = inputChannels;
    nodeConfig.pOutputChannels = outputChannels;

    ma_node* eqNode = reinterpret_cast<ma_node *>(&g_equalizer.base);
    ma_result result = ma_node_init(
                           ma_engine_get_node_graph(engine),
                           &nodeConfig,
                           nullptr,
                           eqNode
                       );

    if (result != MA_SUCCESS)
    {
        uninitFilters();
        return result;
    }

    g_nodeInitialized = true;

    result = ma_node_attach_output_bus(
                 eqNode,
                 0,
                 ma_engine_get_endpoint(engine),
                 0
             );

    if (result != MA_SUCCESS)
    {
        ma_node_uninit(eqNode, nullptr);
        g_nodeInitialized = false;
        uninitFilters();
        return result;
    }

    return MA_SUCCESS;
}

void uninitEqualizer()
{
    if (g_nodeInitialized)
    {
        ma_node_uninit(reinterpret_cast<ma_node *>(&g_equalizer.base), nullptr);
        g_nodeInitialized = false;
    }

    uninitFilters();
}

ma_result attachSoundToEqualizer(ma_sound* sound)
{
    if (sound == nullptr || !g_nodeInitialized)
    {
        return MA_INVALID_ARGS;
    }

    // ma_sound is a node in the engine graph. Attaching it to the EQ moves
    // its output away from the endpoint and into the EQ's input bus.
    return ma_node_attach_output_bus(
               reinterpret_cast<ma_node *>(sound),
               0,
               reinterpret_cast<ma_node *>(&g_equalizer.base),
               0
           );
}

void setEqualizerGains(const int values[5])
{
    if (values == nullptr)
    {
        return;
    }

    for (ma_uint32 band = 0; band < BAND_COUNT; ++band)
    {
        g_requestedGainsDb[band].store(
            clampGain(values[band]),
            std::memory_order_relaxed
        );
    }
}
