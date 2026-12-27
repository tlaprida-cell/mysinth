#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using APVTS = juce::AudioProcessorValueTreeState;

static const char* ids[] = {"wave","unison","detune","cutoff","res","attack","decay","sustain","release","gain","drive"};
struct Preset { const char* name; float v[11]; };
static const Preset presets[] = {
    //            onda uni det  corte  res   A      D     S     R     vol
    {"Lead",      {0, 3, 12,  6000, 1.2f, 0.01f, 0.2f, 0.8f, 0.2f, 0.5f}},
    {"Supersaw",  {0, 7, 25,  9000, 0.7f, 0.02f, 0.3f, 0.9f, 0.4f, 0.5f}},
    {"Pad",       {0, 5, 15,  2500, 0.7f, 0.8f,  1.0f, 0.7f, 1.5f, 0.5f}},
    {"Bajo",      {1, 1, 0,    600, 1.5f, 0.005f,0.2f, 0.7f, 0.1f, 0.7f}},
    {"Pluck",     {0, 3, 10,  4000, 1.0f, 0.002f,0.25f,0.0f, 0.25f,0.6f}},
    {"Flauta",    {2, 1, 0,   8000, 0.7f, 0.08f, 0.2f, 0.9f, 0.3f, 0.6f}},
    {"Rage (estilo FE!N)", {0, 5, 28, 4500, 2.5f, 0.002f, 0.2f, 0.9f, 0.12f, 0.5f, 0.7f}}
};

struct Sound : juce::SynthesiserSound {
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

struct Voice : juce::SynthesiserVoice {
    APVTS& p;
    juce::ADSR env;
    juce::dsp::StateVariableTPTFilter<float> filter;
    double phase[7] = {}, freq = 440.0, bend = 1.0;
    float level = 0;
    juce::Random rnd;
    Voice(APVTS& s) : p(s) {}
    float get(const char* id) { return p.getRawParameterValue(id)->load(); }
    void prepare(double sr, int block) {
        env.setSampleRate(sr);
        filter.prepare({sr, (juce::uint32) block, 1});
    }
    bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<Sound*>(s) != nullptr; }
    void startNote(int note, float vel, juce::SynthesiserSound*, int wheel) override {
        freq = juce::MidiMessage::getMidiNoteInHertz(note);
        level = vel;
        pitchWheelMoved(wheel);
        for (auto& ph : phase) ph = rnd.nextDouble();
        filter.reset();
        env.reset();
        env.setParameters({get("attack"), get("decay"), get("sustain"), get("release")});
        env.noteOn();
    }
    void stopNote(float, bool tail) override {
        if (tail) env.noteOff();
        else { env.reset(); clearCurrentNote(); }
    }
    void pitchWheelMoved(int w) override { bend = std::pow(2.0, ((w - 8192) / 8192.0) * 2.0 / 12.0); }
    void controllerMoved(int, int) override {}
    static double blep(double t, double dt) {
        if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }
    void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override {
        if (! isVoiceActive()) return;
        const int wave = (int) get("wave"), uni = (int) get("unison");
        const float det = get("detune"), gain = get("gain");
        env.setParameters({get("attack"), get("decay"), get("sustain"), get("release")});
        filter.setCutoffFrequency(juce::jmin(get("cutoff"), (float) getSampleRate() * 0.45f));
        filter.setResonance(get("res"));
        double inc[7];
        for (int u = 0; u < uni; ++u) {
            double spread = uni > 1 ? (2.0 * u / (uni - 1) - 1.0) : 0.0;
            inc[u] = freq * bend * std::pow(2.0, spread * det / 1200.0) / getSampleRate();
        }
        for (int i = start; i < start + num; ++i) {
            double s = 0;
            for (int u = 0; u < uni; ++u) {
                double t = phase[u], dt = inc[u];
                if (wave == 0)      s += 2.0 * t - 1.0 - blep(t, dt);
                else if (wave == 1) s += (t < 0.5 ? 1.0 : -1.0) + blep(t, dt) - blep(std::fmod(t + 0.5, 1.0), dt);
                else                s += std::sin(juce::MathConstants<double>::twoPi * t);
                phase[u] += dt;
                if (phase[u] >= 1.0) phase[u] -= 1.0;
            }
            float x = filter.processSample(0, (float) (s / std::sqrt((double) uni)));
            const float drive = 1.0f + get("drive") * 10.0f;
            if (drive > 1.0f) x = std::tanh(x * drive);
            x *= env.getNextSample() * level * gain * 0.3f;
            for (int c = 0; c < out.getNumChannels(); ++c) out.addSample(c, i, x);
            if (! env.isActive()) { clearCurrentNote(); break; }
        }
    }
};

static APVTS::ParameterLayout layout() {
    APVTS::ParameterLayout l;
    auto f = [&](const char* id, const char* name, float lo, float hi, float def, float skew = 1.0f) {
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
              juce::NormalisableRange<float>(lo, hi, 0.0f, skew), def));
    };
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"wave", 1}, "Onda",
          juce::StringArray{"Sierra", "Cuadrada", "Seno"}, 0));
    l.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"unison", 1}, "Unison", 1, 7, 3));
    f("detune", "Desafinado", 0, 50, 12);
    f("cutoff", "Filtro", 40, 18000, 6000, 0.3f);
    f("res", "Resonancia", 0.5f, 8, 1.2f, 0.5f);
    f("attack", "Ataque", 0.001f, 3, 0.01f, 0.4f);
    f("decay", "Caida", 0.001f, 3, 0.2f, 0.4f);
    f("sustain", "Sostenido", 0, 1, 0.8f);
    f("release", "Release", 0.001f, 5, 0.2f, 0.4f);
    f("gain", "Volumen", 0, 1, 0.5f);
    f("drive", "Distorsion", 0, 1, 0);
    return l;
}

struct Processor : juce::AudioProcessor {
    APVTS params{*this, nullptr, "MiSynth", layout()};
    juce::Synthesiser synth;
    Processor() : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
        synth.addSound(new Sound());
        for (int i = 0; i < 16; ++i) synth.addVoice(new Voice(params));
    }
    void prepareToPlay(double sr, int block) override {
        synth.setCurrentPlaybackSampleRate(sr);
        for (int i = 0; i < synth.getNumVoices(); ++i)
            static_cast<Voice*>(synth.getVoice(i))->prepare(sr, block);
    }
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override {
        juce::ScopedNoDenormals nd;
        b.clear();
        synth.renderNextBlock(b, m, 0, b.getNumSamples());
    }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MiSynth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override {
        if (auto xml = params.copyState().createXml()) copyXmlToBinary(*xml, d);
    }
    void setStateInformation(const void* d, int n) override {
        if (auto xml = getXmlFromBinary(d, n)) params.replaceState(juce::ValueTree::fromXml(*xml));
    }
};

struct Editor : juce::AudioProcessorEditor {
    juce::ComboBox box;
    juce::GenericAudioProcessorEditor knobs;
    Editor(Processor& p) : AudioProcessorEditor(p), knobs(p) {
        for (int i = 0; i < juce::numElementsInArray(presets); ++i) box.addItem(presets[i].name, i + 1);
        box.setTextWhenNothingSelected("Elegir sonido...");
        box.onChange = [this, &p] {
            int n = box.getSelectedId() - 1;
            if (n < 0) return;
            for (int i = 0; i < 11; ++i) {
                auto* q = p.params.getParameter(ids[i]);
                q->setValueNotifyingHost(q->convertTo0to1(presets[n].v[i]));
            }
        };
        addAndMakeVisible(box);
        addAndMakeVisible(knobs);
        setSize(500, 340);
    }
    void paint(juce::Graphics& g) override { g.fillAll(juce::Colour(0xff1e1e2e)); }
    void resized() override {
        auto r = getLocalBounds();
        box.setBounds(r.removeFromTop(44).reduced(8));
        knobs.setBounds(r);
    }
};

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
