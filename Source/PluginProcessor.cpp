#include "PluginProcessor.h"
#include "dsp/AlphaSafety.h"
#include "PluginEditor.h"

using namespace alpha;

AlphaSynthoxProcessor::AlphaSynthoxProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AlphaSynthox", createLayout()),
      seedCounter (juce::Time::currentTimeMillis())
{
    for (int i = 0; i < numParams; ++i)
    {
        params[(size_t) i] = apvts.getParameter (spec (i).id);
        raw[(size_t) i] = apvts.getRawParameterValue (spec (i).id);
        jassert (params[(size_t) i] != nullptr && raw[(size_t) i] != nullptr);
    }

    // Start with a generated sound so the plugin makes music right away
    const auto first = PatchGenerator::generate ((int) raw[(size_t) P::Gen_Genre]->load(),
                                                 (int) raw[(size_t) P::Gen_Type]->load(), 20261209);
    Snapshot s;
    s.values = first.values;
    s.macros = first.macros;
    s.name = first.name;
    normaliseLoudness (s);
    applySnapshot (s);
    pushHistory (s);
}

//==============================================================================
void AlphaSynthoxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = juce::jmax (32, samplesPerBlock);
    scratch.setSize (2, maxBlock, false, true, false);
    chunkMidi.ensureSize (8192);
    engine.prepare (sampleRate);
    effects.prepare (sampleRate, maxBlock);
}

bool AlphaSynthoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return layouts.getMainInputChannelSet().isDisabled() || layouts.inputBuses.isEmpty();
}

void AlphaSynthoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numOut = buffer.getNumChannels();

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);

    // ---- parameters + macro modulation
    if (macroMapDirty.load (std::memory_order_acquire))
    {
        const juce::SpinLock::ScopedTryLockType lock (macroLock);
        if (lock.isLocked())
        {
            audioMacroMap = macroMap;
            macroMapDirty.store (false, std::memory_order_release);
        }
    }

    for (int i = 0; i < numParams; ++i)
        values[(size_t) i] = raw[(size_t) i]->load (std::memory_order_relaxed);

    float offsets[numParams];
    bool touched[numParams];
    std::fill (std::begin (touched), std::end (touched), false);
    for (int m = 0; m < numMacros; ++m)
    {
        const float amount = (values[(size_t) P::Macro1 + (size_t) m] - 0.5f) * 2.0f;
        const auto& slot = audioMacroMap.slots[m];
        for (int t = 0; t < slot.numTargets; ++t)
        {
            const int idx = slot.target[t];
            if (idx < 0 || idx >= numParams) continue;
            if (! touched[idx]) { touched[idx] = true; offsets[idx] = 0.0f; }
            offsets[idx] += amount * slot.depth[t];
        }
    }
    for (int i = 0; i < numParams; ++i)
        if (touched[i] && std::abs (offsets[i]) > 1.0e-9f)
        {
            const auto& range = params[(size_t) i]->getNormalisableRange();
            const float n = range.convertTo0to1 (values[(size_t) i]) + offsets[i];
            values[(size_t) i] = range.convertFrom0to1 (juce::jlimit (0.0f, 1.0f, n));
        }

    // ---- host timing
    dsp::HostTiming timing;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) timing.bpm = juce::jlimit (20.0, 999.0, *bpm);
            if (auto ppq = pos->getPpqPosition()) { timing.ppq = *ppq; timing.hasPpq = true; }
            timing.playing = pos->getIsPlaying();
        }

    // ---- render in chunks no larger than the prepared block size
    float peak = 0.0f;
    for (int start = 0; start < numSamples; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, numSamples - start);
        scratch.setSize (2, n, false, false, true);
        scratch.clear();

        chunkMidi.clear();
        for (const auto meta : midi)
            if (meta.samplePosition >= start && meta.samplePosition < start + n)
                chunkMidi.addEvent (meta.data, meta.numBytes, meta.samplePosition - start);

        engine.render (scratch, chunkMidi, values, timing);

        // self-healing: a NaN / Inf in a voice (filter, string, DC blocker) stays there forever,
        // and the soft clipper of the FX turns an Inf into a constant full-scale signal, so check
        // the voices before the FX: on a fault, silence this chunk and reset the voices
        if (! alpha_safety::isClean (scratch.getArrayOfReadPointers(), 2, n))
        {
            scratch.clear();
            engine.reset();
            effects.reset();
            ++recoveries;
        }

        effects.process (scratch, values, timing.bpm);

        if (! alpha_safety::isClean (scratch.getArrayOfReadPointers(), 2, n))
        {
            scratch.clear();
            engine.reset();
            effects.reset();
            ++recoveries;
        }
        timing.ppq += (double) n / getSampleRate() * timing.bpm / 60.0;

        const float* L = scratch.getReadPointer (0);
        const float* R = scratch.getReadPointer (1);
        if (numOut >= 2)
        {
            buffer.copyFrom (0, start, L, n);
            buffer.copyFrom (1, start, R, n);
            for (int ch = 2; ch < numOut; ++ch)
                buffer.clear (ch, start, n);
        }
        else if (numOut == 1)
        {
            float* d = buffer.getWritePointer (0, start);
            for (int i = 0; i < n; ++i)
                d[i] = 0.5f * (L[i] + R[i]);
        }

        // scope (decimated by 2) + peak meter
        int w = scopeWrite.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            const float m = 0.5f * (L[i] + R[i]);
            peak = juce::jmax (peak, std::abs (L[i]), std::abs (R[i]));
            if (++scopeDecimator >= 2)
            {
                scopeDecimator = 0;
                scope[w] = m;
                w = (w + 1) & (scopeSize - 1);
            }
        }
        scopeWrite.store (w, std::memory_order_release);
    }
    scratch.setSize (2, maxBlock, false, false, true);

    const float prev = outputLevel.load (std::memory_order_relaxed);
    outputLevel.store (juce::jmax (peak, prev * 0.92f), std::memory_order_relaxed);
}

void AlphaSynthoxProcessor::copyScope (float* dest, int num) const noexcept
{
    int r = scopeWrite.load (std::memory_order_acquire) - num;
    for (int i = 0; i < num; ++i)
        dest[i] = scope[(size_t) ((r + i) & (scopeSize - 1))];
}

//==============================================================================
AlphaSynthoxProcessor::Snapshot AlphaSynthoxProcessor::captureSnapshot() const
{
    Snapshot s;
    for (int i = 0; i < numParams; ++i)
        s.values[(size_t) i] = raw[(size_t) i]->load();
    s.macros = getMacroMap();
    s.name = getPatchName();
    return s;
}

void AlphaSynthoxProcessor::applySnapshot (const Snapshot& s)
{
    for (int i = 0; i < numParams; ++i)
    {
        auto* p = params[(size_t) i];
        const float n = p->convertTo0to1 (s.values[(size_t) i]);
        if (std::abs (p->getValue() - n) > 1.0e-6f)
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (n);
            p->endChangeGesture();
        }
    }
    setMacroMap (s.macros);
    {
        const juce::SpinLock::ScopedLockType lock (nameLock);
        patchName = s.name;
    }
    sendChangeMessage();
}

// Renders the patch offline for a moment and sets the master level so that every
// generated sound arrives at a consistent loudness without clipping.
void AlphaSynthoxProcessor::normaliseLoudness (Snapshot& s)
{
    constexpr double sr = 48000.0;
    constexpr int block = 256;
    constexpr float refMasterDb = -12.0f;

    dsp::ParamValues v {};
    for (int i = 0; i < numParams; ++i)
        v[(size_t) i] = s.values[(size_t) i];
    v[(size_t) P::Master] = refMasterDb;

    dsp::SynthEngine eng;
    dsp::EffectsChain fx;
    eng.prepare (sr);
    fx.prepare (sr, block);

    const int type = (int) std::lround (v[(size_t) P::Gen_Type]);
    const bool poly = std::lround (v[(size_t) P::Voice_Mode]) == 0;
    const bool bassType = type <= 3;

    juce::MidiBuffer midi;
    if (poly)
        for (int n : { 48, 52, 55 })
            midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
    else
        midi.addEvent (juce::MidiMessage::noteOn (1, bassType ? 36 : 60, (juce::uint8) 100), 0);

    const double seconds = juce::jlimit (0.6, 2.5, (double) v[(size_t) P::AEnv_A] * 1.2 + 0.6);
    const int total = (int) (sr * seconds);
    const int window = (int) (sr * 0.1);
    juce::AudioBuffer<float> buf (2, block);
    dsp::HostTiming timing;
    double winSum = 0.0, maxWin = 0.0;
    int winCount = 0;
    float peak = 0.0f;

    for (int pos = 0; pos < total; pos += block)
    {
        buf.clear();
        eng.render (buf, midi, v, timing);
        fx.process (buf, v, timing.bpm);
        midi.clear();
        for (int i = 0; i < block; ++i)
        {
            const float l = buf.getSample (0, i), r = buf.getSample (1, i);
            peak = juce::jmax (peak, std::abs (l), std::abs (r));
            winSum += 0.5 * ((double) l * l + (double) r * r);
            if (++winCount == window)
            {
                maxWin = juce::jmax (maxWin, winSum / window);
                winSum = 0.0;
                winCount = 0;
            }
        }
    }

    if (maxWin <= 1.0e-12 || peak <= 1.0e-6f)
        return;

    const float rmsDb = juce::Decibels::gainToDecibels ((float) std::sqrt (maxWin));
    const float peakDb = juce::Decibels::gainToDecibels (peak);
    const float target = bassType ? -13.0f : (poly ? -16.0f : -15.0f);
    float delta = target - rmsDb;
    delta = juce::jmin (delta, -2.0f - peakDb);   // keep headroom for the reference note / chord
    s.values[(size_t) P::Master] = juce::jlimit (-36.0f, 6.0f, refMasterDb + delta);
}

void AlphaSynthoxProcessor::pushHistory (const Snapshot& s)
{
    if (historyIndex + 1 < (int) history.size())
        history.erase (history.begin() + historyIndex + 1, history.end());
    history.push_back (s);
    if (history.size() > 100)
        history.erase (history.begin());
    historyIndex = (int) history.size() - 1;
}

void AlphaSynthoxProcessor::generate()
{
    const int genre = (int) std::lround (raw[(size_t) P::Gen_Genre]->load());
    const int type = (int) std::lround (raw[(size_t) P::Gen_Type]->load());
    // keep the current history entry up to date with any user tweaks before moving on
    if (historyIndex >= 0 && historyIndex < (int) history.size())
        history[(size_t) historyIndex] = captureSnapshot();

    const auto g = PatchGenerator::generate (genre, type, ++seedCounter * 7919);
    Snapshot s;
    s.values = g.values;
    s.macros = g.macros;
    s.name = g.name;
    normaliseLoudness (s);
    applySnapshot (s);
    pushHistory (s);
}

void AlphaSynthoxProcessor::vary (float amount)
{
    if (historyIndex >= 0 && historyIndex < (int) history.size())
        history[(size_t) historyIndex] = captureSnapshot();
    auto s = captureSnapshot();
    PatchGenerator::mutate (s.values, amount, ++seedCounter * 104729);
    for (int m = 0; m < numMacros; ++m)
        s.values[(size_t) P::Macro1 + (size_t) m] = 0.5f;
    if (! s.name.endsWith ("*"))
        s.name << " *";
    normaliseLoudness (s);
    applySnapshot (s);
    pushHistory (s);
}

void AlphaSynthoxProcessor::goBack()
{
    if (! canGoBack()) return;
    history[(size_t) historyIndex] = captureSnapshot();
    applySnapshot (history[(size_t) --historyIndex]);
}

void AlphaSynthoxProcessor::goForward()
{
    if (! canGoForward()) return;
    history[(size_t) historyIndex] = captureSnapshot();
    applySnapshot (history[(size_t) ++historyIndex]);
}

juce::String AlphaSynthoxProcessor::getPatchName() const
{
    const juce::SpinLock::ScopedLockType lock (nameLock);
    return patchName;
}

alpha::MacroMap AlphaSynthoxProcessor::getMacroMap() const
{
    const juce::SpinLock::ScopedLockType lock (macroLock);
    return macroMap;
}

juce::String AlphaSynthoxProcessor::getMacroName (int index) const
{
    const juce::SpinLock::ScopedLockType lock (macroLock);
    const auto n = macroMap.slots[juce::jlimit (0, numMacros - 1, index)].name;
    return n.isEmpty() ? "MACRO " + juce::String (index + 1) : n;
}

void AlphaSynthoxProcessor::setMacroMap (const alpha::MacroMap& m)
{
    {
        const juce::SpinLock::ScopedLockType lock (macroLock);
        macroMap = m;
    }
    macroMapDirty.store (true, std::memory_order_release);
}

//==============================================================================
juce::ValueTree AlphaSynthoxProcessor::macrosToTree() const
{
    const auto m = getMacroMap();
    juce::ValueTree t ("Macros");
    for (int i = 0; i < numMacros; ++i)
    {
        juce::ValueTree slot ("Slot");
        slot.setProperty ("name", m.slots[i].name, nullptr);
        for (int k = 0; k < m.slots[i].numTargets; ++k)
        {
            const int idx = m.slots[i].target[k];
            if (idx < 0 || idx >= numParams) continue;
            juce::ValueTree target ("Target");
            target.setProperty ("param", juce::String (spec (idx).id), nullptr);
            target.setProperty ("depth", m.slots[i].depth[k], nullptr);
            slot.appendChild (target, nullptr);
        }
        t.appendChild (slot, nullptr);
    }
    return t;
}

void AlphaSynthoxProcessor::macrosFromTree (const juce::ValueTree& t)
{
    if (! t.isValid())
    {
        setMacroMap (PatchGenerator::defaultMacros());
        return;
    }
    MacroMap m;
    for (int i = 0; i < juce::jmin (numMacros, t.getNumChildren()); ++i)
    {
        const auto slot = t.getChild (i);
        m.slots[i].name = slot.getProperty ("name").toString().substring (0, 16);
        for (int k = 0; k < slot.getNumChildren() && m.slots[i].numTargets < maxMacroTargets; ++k)
        {
            const auto target = slot.getChild (k);
            const int idx = indexOfId (target.getProperty ("param").toString());
            if (idx < 0 || ! isMacroTarget ((P) idx)) continue;
            m.slots[i].target[m.slots[i].numTargets] = idx;
            m.slots[i].depth[m.slots[i].numTargets] = juce::jlimit (-1.0f, 1.0f, (float) target.getProperty ("depth"));
            ++m.slots[i].numTargets;
        }
    }
    setMacroMap (m);
}

void AlphaSynthoxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::ValueTree extra ("Extra");
    extra.setProperty ("patchName", getPatchName(), nullptr);
    extra.setProperty ("uiScale", uiScale.load(), nullptr);
    extra.setProperty ("version", JucePlugin_VersionString, nullptr);
    extra.appendChild (macrosToTree(), nullptr);

    if (auto old = state.getChildWithName ("Extra"); old.isValid())
        state.removeChild (old, nullptr);
    state.appendChild (extra, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AlphaSynthoxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);
    const auto extra = tree.getChildWithName ("Extra");
    tree.removeChild (extra, nullptr);
    apvts.replaceState (tree);

    if (extra.isValid())
    {
        {
            const juce::SpinLock::ScopedLockType lock (nameLock);
            patchName = extra.getProperty ("patchName", "Init").toString();
        }
        uiScale.store (juce::jlimit (0.5f, 2.5f, (float) extra.getProperty ("uiScale", 1.0f)));
        macrosFromTree (extra.getChildWithName ("Macros"));
    }

    juce::MessageManager::callAsync ([safe = juce::WeakReference<AlphaSynthoxProcessor> (this)]
    {
        if (auto* self = safe.get())
        {
            self->history.clear();
            self->historyIndex = -1;
            self->pushHistory (self->captureSnapshot());
            self->sendChangeMessage();
        }
    });
}

//==============================================================================
juce::File AlphaSynthoxProcessor::getPresetFolder()
{
    auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                   .getChildFile ("Alpha Synthox").getChildFile ("Presets");
    dir.createDirectory();
    return dir;
}

bool AlphaSynthoxProcessor::savePreset (const juce::File& file)
{
    juce::MemoryBlock mb;
    getStateInformation (mb);
    auto xml = getXmlFromBinary (mb.getData(), (int) mb.getSize());
    if (xml == nullptr) return false;
    {
        const juce::SpinLock::ScopedLockType lock (nameLock);
        patchName = file.getFileNameWithoutExtension();
    }
    if (auto* extra = xml->getChildByName ("Extra"))
        extra->setAttribute ("patchName", file.getFileNameWithoutExtension());
    const bool ok = xml->writeTo (file);
    sendChangeMessage();
    return ok;
}

bool AlphaSynthoxProcessor::loadPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    if (historyIndex >= 0 && historyIndex < (int) history.size())
        history[(size_t) historyIndex] = captureSnapshot();

    auto tree = juce::ValueTree::fromXml (*xml);
    const auto extra = tree.getChildWithName ("Extra");

    // apply through the snapshot path so the host gets notified of every change
    Snapshot s = captureSnapshot();
    for (int i = 0; i < numParams; ++i)
    {
        const auto child = tree.getChildWithProperty ("id", juce::String (spec (i).id));
        if (child.isValid())
            s.values[(size_t) i] = (float) child.getProperty ("value", s.values[(size_t) i]);
    }
    s.name = extra.isValid() ? extra.getProperty ("patchName", file.getFileNameWithoutExtension()).toString()
                             : file.getFileNameWithoutExtension();
    applySnapshot (s);
    macrosFromTree (extra.getChildWithName ("Macros"));
    s.macros = getMacroMap();
    pushHistory (s);
    sendChangeMessage();
    return true;
}

//==============================================================================
juce::AudioProcessorEditor* AlphaSynthoxProcessor::createEditor()
{
    return new AlphaSynthoxEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AlphaSynthoxProcessor();
}
