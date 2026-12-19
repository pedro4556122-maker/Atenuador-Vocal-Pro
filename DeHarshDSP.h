#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <algorithm>
#include <vector>

class DeHarshDSP
{
public:
    void prepare(double sampleRate, int samplesPerBlock, int numChannels)
    {
        sr = sampleRate;
        juce::dsp::ProcessSpec spec{ sampleRate, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(numChannels) };

        hpf.prepare(spec);
        bodyEq.prepare(spec);
        harshDetector.prepare(spec);
        harshCutEq.prepare(spec);
        presenceEq.prepare(spec);
        airEq.prepare(spec);

        envFollower.assign(numChannels, 0.0f);
        currentReductionDb = 0.0f;
        updateFilters(95.0f, 1.5f, 3400.0f, 2.5f, 1.0f, 1.5f);
    }

    void updateFilters(float hpfFreq, float bodyDb, float harshFreq, float harshQ, float presenceDb, float airDb)
    {
        if (sr <= 0.0) return;

        *hpf.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, juce::jlimit(20.0f, 250.0f, hpfFreq), 0.75f);
        *bodyEq.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, 220.0f, 1.0f, juce::Decibels::decibelsToGain(bodyDb));
        *harshDetector.state = *juce::dsp::IIR::Coefficients<float>::makeBandPass(sr, juce::jlimit(1500.0f, 7500.0f, harshFreq), harshQ);
        *presenceEq.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, 2800.0f, 1.1f, juce::Decibels::decibelsToGain(presenceDb));
        *airEq.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf(sr, 10500.0f, 0.75f, juce::Decibels::decibelsToGain(airDb));

        lastHarshFreq = harshFreq;
        lastHarshQ = harshQ;
    }

    void process(juce::AudioBuffer<float>& buffer,
                 float hpfFreq,
                 float bodyDb,
                 float harshFreq,
                 float harshQ,
                 float thresholdDb,
                 float maxCutDb,
                 float speedPct,
                 float presenceDb,
                 float airDb,
                 float outGainDb)
    {
        updateFilters(hpfFreq, bodyDb, harshFreq, harshQ, presenceDb, airDb);

        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        // 1. Limpieza de graves y calidez
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> ctx(block);
        hpf.process(ctx);
        bodyEq.process(ctx);

        // 2. Detección de banda chillona (copia temporal para medir energía en medios-altos)
        detectBuffer.setSize(numChannels, numSamples, false, false, true);
        for (int ch = 0; ch < numChannels; ++ch)
            detectBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

        juce::dsp::AudioBlock<float> detBlock(detectBuffer);
        juce::dsp::ProcessContextReplacing<float> detCtx(detBlock);
        harshDetector.process(detCtx);

        // Coeficientes de ataque/relajación del atenuador
        const float atkMs = juce::jmap(speedPct, 0.0f, 100.0f, 12.0f, 0.8f);
        const float relMs = juce::jmap(speedPct, 0.0f, 100.0f, 140.0f, 35.0f);
        const float atkCoef = 1.0f - std::exp(-1.0f / (static_cast<float>(sr) * (atkMs * 0.001f)));
        const float relCoef = 1.0f - std::exp(-1.0f / (static_cast<float>(sr) * (relMs * 0.001f)));

        float peakEnv = 0.0f;
        for (int i = 0; i < numSamples; ++i)
        {
            float sampleMag = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sampleMag = std::max(sampleMag, std::abs(detectBuffer.getSample(ch, i)));

            float& env = envFollower[0];
            env += (sampleMag - env) * (sampleMag > env ? atkCoef : relCoef);
            peakEnv = std::max(peakEnv, env);
        }

        const float envDb = juce::Decibels::gainToDecibels(peakEnv + 1e-6f);
        const float overDb = std::max(0.0f, envDb - thresholdDb);
        const float targetCut = -std::min(maxCutDb, overDb * 1.35f);
        currentReductionDb = currentReductionDb * 0.7f + targetCut * 0.3f;

        // 3. Aplicar corte dinámico exacto en la frecuencia chillona
        *harshCutEq.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(
            sr,
            juce::jlimit(1500.0f, 7500.0f, lastHarshFreq),
            lastHarshQ,
            juce::Decibels::decibelsToGain(currentReductionDb));

        harshCutEq.process(ctx);

        // 4. Claridad vocal (Presencia suave + Aire) y ganancia final
        presenceEq.process(ctx);
        airEq.process(ctx);

        buffer.applyGain(juce::Decibels::decibelsToGain(outGainDb));
    }

    float getReductionDb() const noexcept { return currentReductionDb; }

private:
    double sr = 48000.0;
    float lastHarshFreq = 3400.0f;
    float lastHarshQ = 2.5f;
    float currentReductionDb = 0.0f;

    std::vector<float> envFollower;
    juce::AudioBuffer<float> detectBuffer;

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filter hpf, bodyEq, harshDetector, harshCutEq, presenceEq, airEq;
};
