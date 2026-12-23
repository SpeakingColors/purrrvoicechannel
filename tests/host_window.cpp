// Host window test: loads the built .vst3 like a DAW, opens its editor inside a host window, plays sound through it, closes and
// opens it again, and saves and restores the project state. Usage: pvc_host_test <plugin.vst3> [seconds to keep the window open]
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <iostream>
using namespace juce;
struct Host : JUCEApplication, Timer
{
    const String getApplicationName() override { return "pvc_host_test"; }
    const String getApplicationVersion() override { return "1"; }
    struct Win : DocumentWindow { Win() : DocumentWindow ("Host window (test)", Colours::darkgrey, 7) { setUsingNativeTitleBar (true); } void closeButtonPressed() override {} };
    void say (bool ok, const String& s) { std::cout << (ok ? "ok    " : "FAIL  ") << s << std::endl; if (! ok) ++bad; }
    bool open()
    {
        auto* e = plug->createEditorIfNeeded(); if (e == nullptr) return false;
        win = std::make_unique<Win>(); win->setContentOwned (e, true); win->setTopLeftPosition (0, 0); win->setVisible (true); return e->getWidth() > 200 && e->getHeight() > 100;
    }
    void initialise (const String& cmd) override
    {
        const auto a = StringArray::fromTokens (cmd, true); keep = a.size() > 1 ? a[1].getIntValue() : 2;
        VST3PluginFormat fmt; OwnedArray<PluginDescription> d; fmt.findAllTypesForFile (d, a[0].unquoted());
        say (d.size() == 1, "the host finds the plugin" + (d.size() ? ": " + d[0]->name + " " + d[0]->version : String())); if (d.isEmpty()) { quit(); return; }
        String err; plug = fmt.createInstanceFromDescription (*d[0], 48000, 512, err); say (plug != nullptr, "it loads " + err); if (! plug) { quit(); return; }
        plug->enableAllBuses(); plug->setRateAndBufferSizeDetails (48000, 512); plug->prepareToPlay (48000, 512);
        say (plug->hasEditor(), "it reports a window of its own"); say (open(), "the window opens"); if (auto* e = plug->getActiveEditor()) std::cout << "      size " << e->getWidth() << " x " << e->getHeight() << ", resizable " << (int) e->isResizable() << std::endl;
        startTimer (10); t0 = Time::getMillisecondCounter();
    }
    void timerCallback() override
    {
        AudioBuffer<float> b (jmax (2, plug->getTotalNumInputChannels(), plug->getTotalNumOutputChannels()), 512); MidiBuffer m; b.clear();
        for (int i = 0; i < 512; ++i) { const float v = 0.25f * std::sin ((float) ph) * (0.6f + 0.4f * std::sin ((float) ph * 0.013f)); ph += 0.03; b.setSample (0, i, v); b.setSample (1, i, v); }
        plug->processBlock (b, m); peak = jmax (peak, b.getMagnitude (0, 512));
        const auto el = Time::getMillisecondCounter() - t0;
        if (stage == 0 && el > (uint32) keep * 1000)
        {
            say (peak > 0.05f, "sound passes while the window is open"); MemoryBlock st; plug->getStateInformation (st); say (st.getSize() > 100, "the project state is saved");
            win.reset(); say (plug->getActiveEditor() == nullptr, "the window closes"); plug->setStateInformation (st.getData(), (int) st.getSize()); say (open(), "it opens again after a project load"); stage = 1; t0 = Time::getMillisecondCounter();
        }
        else if (stage == 1 && el > 700) {
            // close in steps, like a DAW: window, then plugin, then the app. JUCE's own host event loop on Linux can still have an event
            // waiting for a window that closed in the same step, and would crash here, in the test host, not in the plugin.
            stopTimer(); win.reset(); plug->releaseResources();
            Timer::callAfterDelay (200, [this] { plug.reset(); Timer::callAfterDelay (200, [this] { std::cout << (bad ? "HOST TEST FAILED" : "host test ok") << std::endl; setApplicationReturnValue (bad); quit(); }); });
        }
    }
    void shutdown() override { win.reset(); plug.reset(); }
    std::unique_ptr<Win> win; std::unique_ptr<AudioPluginInstance> plug; int bad = 0, stage = 0, keep = 2; uint32 t0 = 0; double ph = 0; float peak = 0;
};
START_JUCE_APPLICATION (Host)
